// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierUIEvasion.h"

#include "DisplayDebugHelpers.h"
#include "DrawDebugHelpers.h"
#include "Binding/States/WidgetStateSettings.h"
#include "Blueprint/GameViewportSubsystem.h"
#include "Blueprint/SlateBlueprintLibrary.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/ListView.h"
#include "Data/DC_GameplayTags.h"
#include "Engine/Canvas.h"
#include "Slate/SceneViewport.h"
#include "Utilities/DC_BlueprintFunctionLibrary.h"
#include "Utilities/DC_LogCategories.h"

// Todo: Move Helpres to UtilityLibrary 
#pragma region Helper

// Lifterd from UGameplayStatics::ProjectWorldToScreen
// Modified to also use FSceneView::ProjectWorldToScreen's optional bShouldCalcOutsideViewPosition
static bool ProjectWorldSpaceToScreenSpace(APlayerController const* Player, const FVector& WorldPosition, FVector2D& ScreenPosition, bool bShouldCalcOutsideViewPosition = false, bool bPlayerViewportRelative = false)
{
	ScreenPosition = FVector2D::ZeroVector;

	const ULocalPlayer* const LP = Player ? Player->GetLocalPlayer() : nullptr;
	if (!IsValid(LP) || !IsValid(LP->ViewportClient)) return false;

	// get the projection data
	FSceneViewProjectionData ProjectionData;
	if (!LP->GetProjectionData(LP->ViewportClient->Viewport, /*out*/ ProjectionData)) return false;

	FMatrix const ViewProjectionMatrix = ProjectionData.ComputeViewProjectionMatrix();
	const bool bProjected = FSceneView::ProjectWorldToScreen(WorldPosition, ProjectionData.GetConstrainedViewRect(), ViewProjectionMatrix, ScreenPosition, bShouldCalcOutsideViewPosition);

	ScreenPosition -= bPlayerViewportRelative ? FVector2D(ProjectionData.GetConstrainedViewRect().Min) : FVector2D::ZeroVector;

	const bool bPostProcess = Player->PostProcessWorldToScreen(WorldPosition, ScreenPosition, bPlayerViewportRelative);
	const bool bResult = bProjected && bPostProcess;

	return bResult;
}

// Lifterd from UGameplayStatics::DeprojectScreenToWorld
static bool DeprojectScreenToWorld(APlayerController const* Player, const FVector2D& ScreenPosition, FVector& WorldPosition, FVector& WorldDirection)
{
	// something went wrong, zero things and return false
	WorldPosition = FVector::ZeroVector;
	WorldDirection = FVector::ZeroVector;

	const ULocalPlayer* const LP = Player ? Player->GetLocalPlayer() : nullptr;
	if (!LP || !LP->ViewportClient) return false;

	// get the projection data
	FSceneViewProjectionData ProjectionData;
	if (!LP->GetProjectionData(LP->ViewportClient->Viewport, /*out*/ ProjectionData)) return false;

	FMatrix const InvViewProjMatrix = ProjectionData.ComputeViewProjectionMatrix().InverseFast();
	FSceneView::DeprojectScreenToWorld(ScreenPosition, ProjectionData.GetConstrainedViewRect(), InvViewProjMatrix, /*out*/ WorldPosition, /*out*/ WorldDirection);

	return true;
}

static FVector DeprojectToWorldPlane(const FVector& InPos, const FVector& InDir)
{
	return InPos + ((InPos.Z / -InDir.Z) * InDir);
}

static FBoxSphereBounds ComputeTargetBoundingBox(const AActor* TargetActor, double BoundsPadding)
{
	FBox MeshBounds(ForceInit); // starts invalid

	auto AccumulateMeshBounds = [&MeshBounds](const AActor* Actor)
	{
		TInlineComponentArray<UMeshComponent*> MeshComponents(Actor);
		for (const UMeshComponent* MeshComp : MeshComponents)
		{
			if (!MeshComp || !MeshComp->IsRegistered() || !MeshComp->GetCollisionEnabled()) continue;
			MeshBounds += MeshComp->Bounds.GetBox();
		}
	};

	AccumulateMeshBounds(TargetActor);
	TargetActor->ForEachAttachedActors([&AccumulateMeshBounds](const AActor* AttachedActor) -> bool
	{
		AccumulateMeshBounds(AttachedActor);
		return true;
	});

	if (MeshBounds.IsValid)
	{
		MeshBounds = MeshBounds.ExpandBy(MeshBounds.GetExtent() * BoundsPadding);
		MeshBounds = MeshBounds.ExpandBy(-FVector{0, 0, MeshBounds.GetExtent().Z});
	}

	return FBoxSphereBounds(MeshBounds);
}

static bool IsFiltered(UDC_ModifierUIEvasion* FilterModifier, const UWidget* InWidget)
{
	// Note: Not using !IsValid(InWidget) as this will be filtering a lot and only need to exit if nullptr, not validate the state of a non-nullptr
	if (InWidget == nullptr) return false;
	if ((FilterModifier == nullptr) || FilterModifier->WidgetIgnoreFilter.IsEmpty()) return false;

	for (const TSubclassOf<UWidget>& WidgetClass : FilterModifier->WidgetIgnoreFilter)
	{
		if (WidgetClass && InWidget->IsA(WidgetClass)) return true;
	}

	return false;
}

static bool IsVisibleForPaint(const UWidget* InWidget)
{
	if (!IsValid(InWidget)) return false;

	if (!InWidget->GetIsEnabled()) return false;
	if (!InWidget->IsVisible()) return false;
	if (!InWidget->IsRendered()) return false;
	if (FMath::IsNearlyZero(InWidget->GetRenderOpacity(), 0.01)) return false;

	const ESlateVisibility Visibility = InWidget->GetVisibility();
	if (Visibility == ESlateVisibility::Collapsed || Visibility == ESlateVisibility::Hidden) return false;

	const FGeometry& Geometry = InWidget->GetCachedGeometry();
	const FVector2D LocalSize = Geometry.GetLocalSize();

	if (LocalSize.IsNearlyZero()) return false;

	return true;
}

static void TryBindToOnSceneViewportResize(UDC_ModifierUIEvasion* InObject, void (UDC_ModifierUIEvasion::*InFunc)(FVector2D InSize))
{
	if (!IsValid(InObject)) return;
	if (!InFunc) return;

	const UWorld* World = InObject->GetWorld();;
	if (!IsValid(World)) return;

	const UGameInstance* GameInstance = World->GetGameInstance();
	if (!IsValid(GameInstance)) return;

	UGameViewportClient* GameViewportClient = GameInstance->GetGameViewportClient();
	if (!IsValid(GameViewportClient)) return;

	FSceneViewport* SceneViewport = GameViewportClient->GetGameViewport();
	if (!SceneViewport) return;

	const FOnSceneViewportResize Delegate = FOnSceneViewportResize::CreateUObject(InObject, InFunc);

	SceneViewport->SetOnSceneViewportResizeDel(Delegate);
}

static void TryBindToOnViewportResize(UDC_ModifierUIEvasion* InObject, void (UDC_ModifierUIEvasion::*InFunc)(FViewport* InViewport, uint32 InValue), FDelegateHandle& InHandle, bool bInUnbind = false)
{
	if (InHandle.IsValid())
	{
		FViewport::ViewportResizedEvent.Remove(InHandle);
		InHandle.Reset();
	}

	if (!bInUnbind && InFunc && InObject)
	{
		InHandle = FViewport::ViewportResizedEvent.AddUObject(InObject, InFunc);
	}
}

#pragma endregion

FDC_TrackedWidgetState::FDC_TrackedWidgetState(const UWidget* InWidget)
{
	if (const UWidgetStateSettings* wss = UWidgetStateSettings::Get())
	{
		StateBitfield = wss->GetInitialRegistrationBitfield(InWidget);
	}
	UpdateAtributes(InWidget);
}

UDC_ModifierUIEvasion::UDC_ModifierUIEvasion(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
	, ViewTargetBounds(ForceInit)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_UIEvasion);

	// FBox ViewTargetBounds is still invalid after FBox::Init().
	ViewTargetBounds.Init();
}

void UDC_ModifierUIEvasion::AddedToCamera(APlayerCameraManager* Camera)
{
	Super::AddedToCamera(Camera);

	TryBindToOnSceneViewportResize(this, &ThisClass::OnSceneViewportResize);
	TryBindToOnViewportResize(this, &ThisClass::OnViewportResize, ViewportResizeHandle);

	if (!WidgetStateChangedHandle.IsBoundToObject(this))
	{
		WidgetStateChangedHandle = UWidget::FOnWidgetStateBroadcast::FDelegate::CreateUObject(this, &ThisClass::OnWidgetStateChanged);
	}

	// Empty old info in the UI coverage
	DelayUIClear();
}

bool UDC_ModifierUIEvasion::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	return Super::ModifyCamera(DeltaTime, InOutPOV);
}

void UDC_ModifierUIEvasion::EnableModifier()
{
	Super::EnableModifier();

	TryBindToOnSceneViewportResize(this, &ThisClass::OnSceneViewportResize);
	TryBindToOnViewportResize(this, &ThisClass::OnViewportResize, ViewportResizeHandle);

	if (UGameViewportSubsystem* GameViewportSubsystem = UGameViewportSubsystem::Get())
	{
		// subscribe to UGameViewportSubsystem for widgets being added and removed
		GameViewportSubsystem->OnWidgetAdded.Remove(WidgetAddedHandle);
		WidgetAddedHandle = GameViewportSubsystem->OnWidgetAdded.AddUObject(this, &ThisClass::WidgetAdded);

		GameViewportSubsystem->OnWidgetRemoved.Remove(WidgetRemovedHandle);
		WidgetRemovedHandle = GameViewportSubsystem->OnWidgetRemoved.AddUObject(this, &ThisClass::WidgetRemoved);
	}
	// Empty old info in the UI coverage
	DelayUIClear();
}

void UDC_ModifierUIEvasion::DisableModifier(bool bImmediate)
{
	Super::DisableModifier(bImmediate);
	// only unsubscribe when completely disabled
	if (bPendingDisable) return;

	if (UGameViewportSubsystem::Get()->OnWidgetRemoved.IsBoundToObject(this))
	{
		UGameViewportSubsystem::Get()->OnWidgetRemoved.Remove(WidgetRemovedHandle);
	}

	if (UGameViewportSubsystem::Get()->OnWidgetAdded.IsBoundToObject(this))
	{
		UGameViewportSubsystem::Get()->OnWidgetAdded.Remove(WidgetAddedHandle);
	}

	TryBindToOnViewportResize(this, nullptr, ViewportResizeHandle, true);
	TryBindToOnSceneViewportResize(this, nullptr);

	// Empty old info in the UI coverage
	DelayUIClear();
}

void UDC_ModifierUIEvasion::BeginDestroy()
{
	FTSTicker::GetCoreTicker().RemoveTicker(RepeatingUIClearHandle);
	RepeatingUIClearHandle.Reset();

	if (UGameViewportSubsystem* GameViewportSubsystem = UGameViewportSubsystem::Get())
	{
		if (GameViewportSubsystem->OnWidgetRemoved.IsBoundToObject(this))
		{
			GameViewportSubsystem->OnWidgetRemoved.Remove(WidgetRemovedHandle);
		}

		if (GameViewportSubsystem->OnWidgetAdded.IsBoundToObject(this))
		{
			GameViewportSubsystem->OnWidgetAdded.Remove(WidgetAddedHandle);
		}
	}

	TryBindToOnViewportResize(this, nullptr, ViewportResizeHandle, true);
	TryBindToOnSceneViewportResize(this, nullptr);

	Super::BeginDestroy();
}

void UDC_ModifierUIEvasion::ResetEvasionOffset()
{
	RequiredUIOffset.Return();
	HoldTime = 0;
}

void UDC_ModifierUIEvasion::OnSceneViewportResize(FVector2D InSize)
{
	const double GameWindowDesctopScale = UDC_ModifierUtils::GetDesktopScaleForGameWindow();
	PreviousViewportSize = (InSize / GameWindowDesctopScale).IntPoint();

	DelayUIClear();
}

void UDC_ModifierUIEvasion::OnViewportResize(FViewport* InViewport, uint32 InValue)
{
	const double GameWindowDesctopScale = UDC_ModifierUtils::GetDesktopScaleForGameWindow();
	const FInt32Point ViewportSizeXY = InViewport->GetSizeXY();
	PreviousViewportSize = (FVector2D(ViewportSizeXY) / GameWindowDesctopScale).IntPoint();

	DelayUIClear();
}

void UDC_ModifierUIEvasion::OnWidgetStateChanged(UWidget* InWidget, const FWidgetStateBitfield& InStateBitfield)
{
	if (!InWidget || !this) return;
	static const FWidgetStateBitfield MaskDisabled(TEXT("Disabled"));
	//	FWidgetStateBitfield Disabled{}; Disabled.SetBinaryState(UWidgetDisabledStateRegistration::Bit, true);

	FDC_TrackedWidgetState* State = TrackedWidget.Find(InWidget);
	if (!State) return;

	// if ~previouslyState & newState to filters only changed bits, if result & mask != 0, State has changed.
	// Prev: 1001, New: &1101, Mask: 0100
	// ~Prev & New : 0110 & 1101 -> Result: 0100
	// Result & Mask : 0100 & 0100 -> 0100 != 0
	if (((~State->StateBitfield).Intersect(InStateBitfield)).Intersect(MaskDisabled))
	{
		// State we look for changed
		// Improve to only change it's coresponding Widget
		if (IsDisabled()) return;
		DelayUIClear();
	}

	// updateState
	State->StateBitfield = InStateBitfield;
	State->UpdateAtributes(InWidget);
}

void UDC_ModifierUIEvasion::RegisterWidgetListener(UWidget* InWidget)
{
	if (!WidgetStateChangedHandle.IsBoundToObject(this))
	{
		WidgetStateChangedHandle = UWidget::FOnWidgetStateBroadcast::FDelegate::CreateUObject(this, &UDC_ModifierUIEvasion::OnWidgetStateChanged);
	}

	if (!TrackedWidget.Contains(InWidget))
	{
		TrackedWidget.Add(InWidget, FDC_TrackedWidgetState{InWidget});

		InWidget->RegisterPostStateListener(WidgetStateChangedHandle, false);
	}
}

void UDC_ModifierUIEvasion::DelayUIClear()
{
	// This somehow started the ticker when the Editor startedup
	// Added a lot of checks.
	if (!IsDisabled() && !bIsDormant && GetWorld() && GetWorld()->GetBegunPlay())
	{
		const bool bSameObject = RepeatingUIClearHandle.HasSameObject(this);
		if (!bSameObject)
		{
			DelayGrowthWait = DelayUIClearTime;
		}

		if (RepeatingUIClearHandle.IsValid())
		{
			FTSTicker::GetCoreTicker().RemoveTicker(RepeatingUIClearHandle);
			RepeatingUIClearHandle.Reset();
		}

		DelayGrowthWait = DelayUIClearTime;
		RepeatingUIClearHandle =
			FTSTicker::GetCoreTicker().AddTicker(TEXT("UDC_ModifierUIEvasion"), DelayGrowthWait, [&](float) -> bool
			{
				DelayGrowthWait += DelayUIClearTime / 10;
				CollectScreenUICoverage();
				return bRepeatUIClear;
			});
	}
}

void UDC_ModifierUIEvasion::PrintDebugPrune(const TArrayView<FDC_WidgetBoundsUI>& InContainer, const FBox2D& InViewportRect) const
{
	static bool bPrint = true;
	if (bPrint && !IsDisabled() && InContainer.Num() > 70)
	{
		bPrint = false;
		TMap<FDC_WidgetBoundsUI*, TArray<FDC_WidgetBoundsUI*>> DiscardBucket{};
		DiscardBucket.Reserve(InContainer.Num());
		FString TestPair{};

		auto ResultStr = [](const bool& bResult)-> FString
		{
			return (bResult) ? TEXT("True") : TEXT("False");
		};

		UE_LOG(LogDCModifier, Warning, TEXT("===== Prun Comp ====="));
		UE_LOG(LogDCModifier, Warning, TEXT("===== START START START ====="));
		for (int32 i = 0; i < InContainer.Num(); ++i)
		{
			if (!InContainer.IsValidIndex(i) || InContainer[i].bIsRoot)
			{
				continue;
			}
			const FDC_WidgetBoundsUI& TestWidget = InContainer[i];
			const FBox2D& TestBounds = TestWidget.Bounds;
			const double TestArea = TestBounds.GetArea();
			TestPair = (i % 2 == 0) ? TEXT("A") : TEXT("B");
			const bool bTestInVP = InViewportRect.IsInside(TestBounds);

			UE_LOG(LogDCModifier, Warning, TEXT("%s - TestWidget %s | Bounds %s | Area %f | Root %s | InVP %s"), *TestPair, *GetNameSafe(TestWidget.Widget), *TestBounds.ToString(), TestArea, *GetNameSafe(TestWidget.RootWidget), *ResultStr(bTestInVP));
			for (int32 j = i + 1; j < InContainer.Num(); ++j)
			{
				if (!InContainer.IsValidIndex(j) || InContainer[j].bIsRoot)
				{
					continue;
				}
				const FDC_WidgetBoundsUI& OtherWidget = InContainer[j];
				const FBox2D& OtherBounds = TestWidget.Bounds;
				const double OtherArea = TestBounds.GetArea();
				const bool bOtherInVP = InViewportRect.IsInside(OtherBounds);
				UE_LOG(LogDCModifier, Warning, TEXT("%s - OtherWidget %s | Bounds %s | Area %f | InVP %s"), *TestPair, *GetNameSafe(OtherWidget.Widget), *OtherBounds.ToString(), OtherArea, *ResultStr(bOtherInVP));

				const bool bHasSameRoot = OtherWidget.RootWidget == TestWidget.RootWidget;
				const bool bIntersects = TestBounds.Intersect(OtherBounds);
				const bool bIsInside = TestBounds.IsInside(OtherBounds);
				const bool bIsOnTop = TestBounds.IsInsideOrOn(OtherBounds.Min) && TestBounds.IsInsideOrOn(OtherBounds.Max);

				const FBox2D OverlapArea = TestBounds.Overlap(OtherBounds);
				UE_LOG(LogDCModifier, Warning, TEXT("%s --- SameRoot %s | Intersect %s | IsInside %s | IsOnTop %s"), *TestPair, *ResultStr(bHasSameRoot), *ResultStr(bIntersects), *ResultStr(bIsInside), *ResultStr(bIsOnTop));

				if (bHasSameRoot && (bIsInside || bIsOnTop))
				{
					UE_LOG(LogDCModifier, Warning, TEXT("| --- Discarded --- (Inside %s | Ontop %s)"), *ResultStr(bIsInside), *ResultStr(bIsOnTop));
					TArray<FDC_WidgetBoundsUI*>& Bucket = DiscardBucket.FindOrAdd(&InContainer[i]);
					Bucket.Add(&InContainer[j]);
				}
			}
		}

		UE_LOG(LogDCModifier, Warning, TEXT("===== END END END END ====="));
		UE_LOG(LogDCModifier, Warning, TEXT("===== Prun Result ====="));

		for (auto& [Discarder, Bucket] : DiscardBucket)
		{
			UE_LOG(LogDCModifier, Warning, TEXT("| %i Discarded by - %s"), Bucket.Num(), *GetNameSafe(Discarder->Widget));
		}

		UE_LOG(LogDCModifier, Warning, TEXT("===== Prun List ====="));
		for (auto& [Discarder, Bucket] : DiscardBucket)
		{

			UE_LOG(LogDCModifier, Warning, TEXT("| ---- %s ---- | Root %s |"), *GetNameSafe(Discarder->Widget), *GetNameSafe(Discarder->RootWidget));
			for (const FDC_WidgetBoundsUI* Other : Bucket)
			{
				UE_LOG(LogDCModifier, Warning, TEXT("| ->->->->-> %s |"), *GetNameSafe(Other->Widget));
			}
		}

		UE_LOG(LogDCModifier, Warning, TEXT("=+=+=+=+= FIN FIN FIN FIN =+=+=+=+="));
	}
};

void UDC_ModifierUIEvasion::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	if (!IsValid(CameraOwner)) return;

	const UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	const bool bIsInSeamlessTravel = World->IsInSeamlessTravel();
	const bool bHasAnyLevelMakingInvisible = World->HasAnyLevelMakingInvisible();
	const bool bHasStreamingLevelsToConsider = World->HasStreamingLevelsToConsider();
	if (bIsInSeamlessTravel || bHasAnyLevelMakingInvisible || bHasStreamingLevelsToConsider) return;

	const APlayerController* PC = CameraOwner->GetOwningPlayerController();
	if (!IsValid(PC)) return;

	if (WidgetRects.IsEmpty()) { CollectScreenUICoverage(); }

	const FVector VTLocation = ViewTarget->GetActorLocation();
	const FQuat VTRotation = ViewTarget->GetActorTransform().GetRotation();

	bool bHasOverlap = false;

	// update bounds if they're ever invalidated
	if (!ViewTargetBounds.IsValid)
	{
		FBox VTBounds = ComputeTargetBoundingBox(ViewTarget, 0).GetBox();

		if (VTBounds.IsValid)
		{
			VTBounds = VTBounds.ExpandBy(-FVector{0, 0, 0.95 * VTBounds.GetExtent().Z});

			const FTransform& VTTransform = ViewTarget->GetActorTransform();
			ViewTargetBounds = VTBounds.InverseTransformBy(VTTransform);
		}
	}

	if (ViewTargetBounds.IsValid)
	{
		// update on screen bounding box
		FBox2D ScreenBB(ForceInit);
		{
			FVector BoundingBoxVertices[8]{};
			ViewTargetBounds.GetVertices(BoundingBoxVertices);
			const TArrayView<FVector> VerticesArraytView = BoundingBoxVertices;

			for (const FVector& Vertex : VerticesArraytView)
			{
				const FVector WorldPosition = VTLocation + VTRotation.RotateVector(Vertex);

				FVector2D VertexScreenLocation{};
				// If bValidProjection == false, this means the WorldLocation happen to be outside of the Viewport/ViewProjectionMatrix.
				const bool bValidProjection = ProjectWorldSpaceToScreenSpace(PC, WorldPosition, VertexScreenLocation, true, false);
				// Which is fine.
				const bool bOutsideViewport = VertexScreenLocation.ComponentwiseAllLessThan(FVector2D::Zero());
				if (!bValidProjection || bOutsideViewport) continue;

				ScreenBB += VertexScreenLocation;
			}
			ScreenBB = FBox2D::BuildAABB(ScreenBB.GetCenter(), ScreenBB.GetExtent() * ScreenBoundsSizeMultiplier);

			if (ensureAlways(ScreenBB.bIsValid))
			{
				const double DesktopWindowScale = UDC_ModifierUtils::GetDesktopScaleForGameWindow();
				ScreenBB.Min /= DesktopWindowScale;
				ScreenBB.Max /= DesktopWindowScale;
				ViewTargetScreenBounds = ScreenBB;
			}
		}

		FVector CameraLocation;
		FRotator CameraRotation;
		CameraOwner->GetCameraViewPoint(CameraLocation, CameraRotation);
		const FVector ScreenCenter = DeprojectToWorldPlane(CameraLocation, CameraRotation.Vector());
		FVector2D ScreenCenter2D;
		FVector2D VTScreenPos2D;
		ProjectWorldSpaceToScreenSpace(PC, VTLocation, VTScreenPos2D);
		ProjectWorldSpaceToScreenSpace(PC, ScreenCenter, ScreenCenter2D);

		if (ViewTargetScreenBounds.bIsValid)
		{
			// Find all overlapping ui rects
			// TArray, not TArrayView: FilterByPredicate returns a temporary - a view of it would dangle.
			const TArray<FDC_WidgetBoundsUI> ViewTargetWidgetOverlap = WidgetRects.FilterByPredicate([&ScreenBB](const FDC_WidgetBoundsUI& WidgetRect) -> bool
			{
				return !WidgetRect.bIsRoot && WidgetRect.Bounds.Overlap(ScreenBB).bIsValid;
			});

			if (!ViewTargetWidgetOverlap.IsEmpty())
			{
				FVector2D ScreenSpaceOverlap{};
				int32 NumValidOverlaps{};
				for (const FDC_WidgetBoundsUI& WidgetRect : ViewTargetWidgetOverlap)
				{
					// ignore potential overlays and and UI elements intentionally placed over ViewTarget
					if (ViewTargetScreenBounds.IsInside(WidgetRect.Bounds) || WidgetRect.Bounds.IsInside(ViewTargetScreenBounds)) continue;

					const FBox2D& OverlapRect = WidgetRect.Bounds.Overlap(ViewTargetScreenBounds);
					if (!OverlapRect.bIsValid) continue;

					bHasOverlap = true;

					ScreenSpaceOverlap += OverlapRect.GetClosestPointTo(ScreenCenter2D) - ScreenCenter2D;
					// get the square distance of the overlap
					++NumValidOverlaps;
				}

				if (NumValidOverlaps != 0)
				{
					const FVector2D ScreenSpaceDirection = ScreenSpaceOverlap / NumValidOverlaps;
					const FVector2D ScreenSpaceOffsetCorrection = ScreenSpaceDirection * OffsetCorrectionMultiplyer;
					const FVector2D ScreenSpaceOffset = (ScreenCenter2D + ScreenSpaceOffsetCorrection);

					FVector WorldTargetLocation{}, WorldTargetDirection{};
					DeprojectScreenToWorld(PC, ScreenSpaceOffset, WorldTargetLocation, WorldTargetDirection);
					const FVector DeprojectTarget = DeprojectToWorldPlane(WorldTargetLocation, WorldTargetDirection);

					WorldTargetLocation = (DeprojectTarget - ScreenCenter) * FVector(1, 1, 0);

					RequiredUIOffset.SetTarget(WorldTargetLocation + RequiredUIOffset.Current);
				}
			}
		}
	}

	constexpr double TargetTolerance = 10;

	if (RequiredUIOffset.HasReachedTarget(TargetTolerance) && (RequiredUIOffset.Target != RequiredUIOffset.Initial))
	{
		if (!bHasOverlap)
		{
			HoldTime += DeltaTime;
		}
	}

	if (HoldTime >= CorrectionHoldTime)
	{
		ResetEvasionOffset();
	}

	if (!RequiredUIOffset.HasReachedTarget(TargetTolerance))
	{
		RequiredUIOffset.InterpolateToTarget(DeltaTime, OffsetCorrectionTime, TargetTolerance);
	}

	NewViewLocation = ViewLocation + RequiredUIOffset.Current;

	ScreenDebugOverlaps.Reset();
}

void UDC_ModifierUIEvasion::CollectScreenUICoverage_Blueprint()
{
	CollectScreenUICoverage();
}

void UDC_ModifierUIEvasion::CollectScreenUICoverage()
{
	if (!CameraOwner) return;

	APlayerController* PlayerController = CameraOwner->GetOwningPlayerController();
	if (!PlayerController) return;

	const double GameWindowDesctopScale = UDC_ModifierUtils::GetDesktopScaleForGameWindow();
	const FVector2D ViewportSize = UWidgetLayoutLibrary::GetViewportSize(this) / GameWindowDesctopScale;

	FBox2D ViewportRect{};
	{
		FInt32Point SizeXY{static_cast<int32>(ViewportSize.X), static_cast<int32>(ViewportSize.Y)};
		PreviousViewportSize = (PreviousViewportSize != SizeXY) ? SizeXY : PreviousViewportSize;
		ViewportRect = FBox2D(FVector2D::ZeroVector, PreviousViewportSize);
	}

	if (!ViewportRect.bIsValid) return;

	TArray<UUserWidget*> RootWidgets{};
	UWidgetBlueprintLibrary::GetAllWidgetsOfClass(this, RootWidgets, UUserWidget::StaticClass(), bConsiderTopLevelWidgetOnly);

	if (RootWidgets.IsEmpty()) return;

	TArray<FDC_WidgetBoundsUI> Container{};
	Container.Reserve(RootWidgets.Num());
	for (UUserWidget* RootWidget : RootWidgets)
	{
		if (!IsValid(RootWidget)) continue;
		if (!WidgetIgnoreFilter.IsEmpty() && WidgetIgnoreFilter.Contains(RootWidget->GetClass())) continue;
		if (!IsVisibleForPaint(RootWidget)) continue;
		if (!RootWidget->IsInViewport()) continue;

		const UWidgetTree* WidgetTree = RootWidget->WidgetTree;
		if (!IsValid(WidgetTree)) continue;

		// traverse widget tree
		WidgetTree->ForEachWidget([&Container, &RootWidget, &ViewportRect, &GameWindowDesctopScale, this](UWidget* Widget)
		{
			if (!IsValid(Widget)) return;
			if (IsFiltered(this, RootWidget)) return;
			if (!IsVisibleForPaint(Widget)) return;
			if (Widget->IsA<UPanelWidget>()) return;

			const FGeometry& Geometry = Widget->GetCachedGeometry();
			const FVector2D LocalSize = Geometry.GetLocalSize();
			// check size of Geometry is valid.
			if (LocalSize.IsNearlyZero()) return;

			// Widget Local-space -> Absolute-space
			const FVector2D AbsTopLeft = Geometry.LocalToAbsolute(FVector2D::ZeroVector);
			const FVector2D AbsBottomRight = Geometry.LocalToAbsolute(LocalSize);

			FVector2D PixelTopLeft{}, ViewportTopLef{};
			FVector2D PixelBottomRight{}, ViewportBottomRight{};

			// Widget Absplute-space -> Screen-space
			USlateBlueprintLibrary::AbsoluteToViewport(Widget, AbsTopLeft, PixelTopLeft, ViewportTopLef);
			USlateBlueprintLibrary::AbsoluteToViewport(Widget, AbsBottomRight, PixelBottomRight, ViewportBottomRight);

			PixelTopLeft /= GameWindowDesctopScale;
			PixelBottomRight /= GameWindowDesctopScale;

			const bool bIsInsideViewport = ViewportRect.IsInside(PixelTopLeft) && ViewportRect.IsInside(PixelBottomRight);

			if (!bIsInsideViewport) return;

			FBox2D Bounds(ForceInit);
			Bounds.Min = FVector2D(FMath::Min(PixelTopLeft.X, PixelBottomRight.X), FMath::Min(PixelTopLeft.Y, PixelBottomRight.Y));
			Bounds.Max = FVector2D(FMath::Max(PixelTopLeft.X, PixelBottomRight.X), FMath::Max(PixelTopLeft.Y, PixelBottomRight.Y));
			//FDC_WidgetBoundsUI
			// register widget state
			Container.Emplace(FDC_WidgetBoundsUI{
				.RootWidget = RootWidget,
				.Widget     = Widget,
				.Bounds     = Bounds,
				.bIsRoot    = false
			});
		});

		const FGeometry& Geometry = RootWidget->GetCachedGeometry();
		FVector2D LocalSize = Geometry.GetLocalSize();

		if (LocalSize.IsNearlyZero()) continue;

		FVector2D AbsTopLeft = Geometry.LocalToAbsolute(FVector2D::ZeroVector);
		FVector2D AbsBottomRight = Geometry.LocalToAbsolute(LocalSize);

		FVector2D PixelTopLeft{}, ViewportTopLef{};
		FVector2D PixelBottomRight{}, ViewportBottomRight{};

		USlateBlueprintLibrary::AbsoluteToViewport(this, AbsTopLeft, PixelTopLeft, ViewportTopLef);
		USlateBlueprintLibrary::AbsoluteToViewport(this, AbsBottomRight, PixelBottomRight, ViewportBottomRight);

		PixelTopLeft /= GameWindowDesctopScale;
		PixelBottomRight /= GameWindowDesctopScale;

		FBox2D Bounds(ForceInit);
		Bounds.Min = FVector2D(FMath::Min(PixelTopLeft.X, PixelBottomRight.X), FMath::Min(PixelTopLeft.Y, PixelBottomRight.Y));
		Bounds.Max = FVector2D(FMath::Max(PixelTopLeft.X, PixelBottomRight.X), FMath::Max(PixelTopLeft.Y, PixelBottomRight.Y));

		Container.Emplace(FDC_WidgetBoundsUI{
			.RootWidget = RootWidget,
			.Widget     = RootWidget,
			.Bounds     = Bounds,
			.bIsRoot    = true
		});
	}

	Algo::Reverse(Container);
	TSet<TSubclassOf<UWidget>>& Filter = WidgetIgnoreFilter;

	Container.RemoveAll([&Filter](const FDC_WidgetBoundsUI& WidgetUIBounds)
	{
		if (IsValid(WidgetUIBounds.Widget)) { return Filter.Contains(WidgetUIBounds.Widget->GetClass()); }
		if (IsValid(WidgetUIBounds.RootWidget)) { return Filter.Contains(WidgetUIBounds.RootWidget->GetClass()); }

		return false;
	});

	//coppy to prune
	TArray<FDC_WidgetBoundsUI> CopyContainer = Container;
	for (const FDC_WidgetBoundsUI& UIWidget : Container)
	{
		if (UIWidget.bIsRoot) continue;

		// Check if the screen area is already covered.
		CopyContainer.RemoveAll([&UIWidget](const FDC_WidgetBoundsUI& W) -> bool
		{
			if (!IsValid(W.RootWidget)) return false;
			if (!IsValid(W.Widget)) return false;

			return UIWidget.Bounds.IsInside(W.Bounds);
		});
	}

	// Make sure Widgets are in viewport.
	CopyContainer.RemoveAll([&ViewportRect](const FDC_WidgetBoundsUI& W)
	{
		return !W.bIsRoot && !ViewportRect.IsInside(W.Bounds);
	});

	for (const FDC_WidgetBoundsUI& UIWidget : CopyContainer)
	{
		if (!IsValid(UIWidget.Widget) || UIWidget.bIsRoot) continue;
		RegisterWidgetListener(UIWidget.Widget);
	}

	CopyContainer.Shrink();
	WidgetRects = CopyContainer;
}

void UDC_ModifierUIEvasion::WidgetAdded(UWidget* Widget, ULocalPlayer* LocalPlayer)
{
	// currently just clear everything.
	if (IsDisabled()) return;

	DelayUIClear();
}

void UDC_ModifierUIEvasion::WidgetRemoved(UWidget* Widget)
{
	// currently just clear everything.
	if (IsDisabled()) return;

	DelayUIClear();
}

#pragma region Debug

void UDC_ModifierUIEvasion::WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	Super::WorldSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);

	const UWorld* World = GetWorld();
	if (!IsValid(World) || !World->IsGameWorld()) return;

	if (!IsValid(CameraOwner)) return;
	if (WidgetRects.IsEmpty()) return;

	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	if (!IsValid(CameraOwner)) return;

	FVector CameraLocation;
	FRotator CameraRotation;
	CameraOwner->GetCameraViewPoint(CameraLocation, CameraRotation);

	const FVector ScreenCenter = DeprojectToWorldPlane(CameraLocation, CameraRotation.Vector());
	DrawDebugSphere(GetWorld(), ScreenCenter, 1500, 16, FColor::Cyan, false, -1, 0, 120);

	DrawDebugSphere(GetWorld(), ScreenCenter + RequiredUIOffset.Initial, 1350, 16, FColor::White, false, -1, 0, 80);
	DrawDebugSphere(GetWorld(), ScreenCenter + RequiredUIOffset.Current, 1500, 16, FColor::Blue, false, -1, 0, 80);
	DrawDebugSphere(GetWorld(), ScreenCenter + RequiredUIOffset.Target, 1350, 16, FColor::Green, false, -1, 0, 80);
	DrawDebugDirectionalArrow(GetWorld(), ScreenCenter + RequiredUIOffset.Initial, ScreenCenter + RequiredUIOffset.Target, 750, FColor::White, false, -1, 0, 70);
	DrawDebugSphere(GetWorld(), ScreenDebugOverlaps.WorldOffsetTarget, 1200, 16, FColor::Orange, false, -1, 0, 70);

	const FVector VTLocation = ViewTarget->GetActorLocation();
	const FQuat VTRotation = ViewTarget->GetActorTransform().GetRotation();
	DrawDebugBox(World, VTLocation + ViewTargetBounds.GetCenter(), ViewTargetBounds.GetExtent(), VTRotation, FColor::White, false, -1, 0, 20.0);
}

void UDC_ModifierUIEvasion::ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	Super::ScreenSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);

	const UWorld* World = GetWorld();
	if (!IsValid(World) || !World->IsGameWorld()) return;

	if (!IsValid(CameraOwner)) return;

	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	if (WidgetRects.IsEmpty()) return;

	const APlayerController* PC = CameraOwner->GetOwningPlayerController();
	if (!IsValid(PC)) return;

	const FBox2D& ScreenBB = ViewTargetScreenBounds;

	FBox2D RightLine = {{ScreenBB.Max.X, ScreenBB.Min.Y}, ScreenBB.Max};
	FBox2D BottomLine = {{ScreenBB.Min.X, ScreenBB.Max.Y}, ScreenBB.Max};
	FBox2D TopLine = {ScreenBB.Min, {ScreenBB.Max.X, ScreenBB.Min.Y}};
	FBox2D LeftLine = {ScreenBB.Min, {ScreenBB.Min.X, ScreenBB.Max.Y}};

	bool bViewTargetOverlapUI{};
	bool bTopL{}, bTopR{}, bBottomR{}, bBottomL{};
	bool bRight{}, bTop{}, bLeft{}, bBottom{};

	TArray<bool> IntersectedWidget{};
	IntersectedWidget.Reserve(WidgetRects.Num());

	TMap<UUserWidget*, bool> RootIntersected{};

	auto DebugColor = [](const bool bIsError) -> FColor
	{
		return bIsError ? FColor::Red : FColor::Green;
	};

	for (const FDC_WidgetBoundsUI& WidgetRect : WidgetRects)
	{
		if (!RootIntersected.Contains(WidgetRect.RootWidget))
		{
			RootIntersected.FindOrAdd(WidgetRect.RootWidget, false);
		}

		if (WidgetRect.bIsRoot) continue;

		bool bIntersetUI = false;

		bIntersetUI = WidgetRect.Bounds.Intersect(ScreenBB);

		bool& bIntersected = RootIntersected.FindOrAdd(WidgetRect.RootWidget);
		bIntersected |= bIntersetUI;

		bViewTargetOverlapUI |= bIntersetUI;
		if (bIntersetUI)
		{
			bTop |= WidgetRect.Bounds.Intersect(TopLine);
			bRight |= WidgetRect.Bounds.Intersect(RightLine);
			bBottom |= WidgetRect.Bounds.Intersect(BottomLine);
			bLeft |= WidgetRect.Bounds.Intersect(LeftLine);

			bTopL |= WidgetRect.Bounds.IsInsideOrOn(ScreenBB.Min);
			bTopR |= WidgetRect.Bounds.IsInsideOrOn({ScreenBB.Max.X, ScreenBB.Min.Y});
			bBottomR |= WidgetRect.Bounds.IsInsideOrOn(ScreenBB.Max);
			bBottomL |= WidgetRect.Bounds.IsInsideOrOn({ScreenBB.Min.X, ScreenBB.Max.Y});
		}

		DrawDebugCanvas2DBox(Canvas, WidgetRect.Bounds, DebugColor(bIntersetUI), 3);
		IntersectedWidget.Add(bIntersetUI);
	}

	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;
	float Indent = DisplayDebugManager.GetXPos();

	int32 widgetIndex = IntersectedWidget.Num() - 1;

	for (int32 i = WidgetRects.Num() - 1; i >= 0; --i)
	{
		const FDC_WidgetBoundsUI& WidgetRect = WidgetRects[i];
		FIndenter RootIndent(Indent);
		if (WidgetRect.bIsRoot || !IsValid(WidgetRect.RootWidget))
		{
			bool bIntersect = RootIntersected.FindRef(WidgetRect.RootWidget);
			DisplayDebugManager.SetDrawColor(DebugColor(bIntersect));
			DisplayDebugManager.DrawString(FString::Printf(TEXT("RootWidget: %s"), *GetFNameSafe(WidgetRect.RootWidget).ToString()), Indent);
		}
		else
		{
			YPos -= 2.1f;
			FIndenter ChildIndent(Indent);
			DisplayDebugManager.SetDrawColor(DebugColor(IntersectedWidget[widgetIndex--]));
			const FString PipeChar = (!WidgetRects.IsValidIndex(i - 1) || WidgetRects[i - 1].bIsRoot) ? TEXT("└") : TEXT("├");
			DisplayDebugManager.DrawString(FString::Printf(TEXT("%s %s    (%s)"),
				*PipeChar, *GetFNameSafe(WidgetRect.Widget).ToString(), *GetFNameSafe(WidgetRect.Widget->GetClass()).ToString()), Indent);
		}
	}

	{
		DisplayDebugManager.DrawString(FString::Printf(TEXT("UIEvasion Offset: %.2f"), HoldTime), Indent);
		FIndenter UIEvasionInfoIndent(Indent);
		DisplayDebugManager.DrawString(FString::Printf(TEXT("Evasion State: %s"), RequiredUIOffset.HasReachedTarget(10) ? TEXT("OnTarget") : TEXT("MovingToTarget")), Indent);
		FIndenter UIEvasionOffsetIndent(Indent);
		DisplayDebugManager.DrawString(FString::Printf(TEXT("Initial: %s"), *RequiredUIOffset.Initial.ToString()), Indent);
		DisplayDebugManager.DrawString(FString::Printf(TEXT("Current: %s"), *RequiredUIOffset.Current.ToString()), Indent);
		DisplayDebugManager.DrawString(FString::Printf(TEXT("Target: %s"), *RequiredUIOffset.Target.ToString()), Indent);
		DisplayDebugManager.DrawString(FString::Printf(TEXT("Alpha: %.2f"), RequiredUIOffset.Alpha), Indent);

		DisplayDebugManager.DrawString(FString::Printf(TEXT("Has Overlap: %s - Hold Time: %.2f"), ScreenDebugOverlaps.bIsOverlappingUI ? TEXT("TRUE") : TEXT("FALSE"), HoldTime), Indent);
	}

	constexpr float LineThicknessBox = 5;
	DrawDebugCanvas2DBox(Canvas, {FVector2D::ZeroVector, PreviousViewportSize}, FColor::Blue, LineThicknessBox);

	constexpr float LineThicknessLine = 4;
	DrawDebugCanvas2DLine(Canvas, TopLine.Min, TopLine.Max, DebugColor(bTop), LineThicknessLine);
	DrawDebugCanvas2DLine(Canvas, RightLine.Min, RightLine.Max, DebugColor(bRight), LineThicknessLine);
	DrawDebugCanvas2DLine(Canvas, BottomLine.Min, BottomLine.Max, DebugColor(bBottom), LineThicknessLine);
	DrawDebugCanvas2DLine(Canvas, LeftLine.Min, LeftLine.Max, DebugColor(bLeft), LineThicknessLine);

	constexpr float Radius = 8;
	constexpr int32 NumSides = 16;
	constexpr float LineThicknessCircle = 2;

	FVector ViewLocation;
	FRotator ViewRotation;
	CameraOwner->GetCameraViewPoint(ViewLocation, ViewRotation);
	const FVector ScreenCenter = DeprojectToWorldPlane(ViewLocation, ViewRotation.Vector());

	FVector2D ScreenCenter2D = FVector2D(Canvas->Project(ScreenCenter));

	DrawDebugCanvas2DCircle(Canvas, ScreenCenter2D, Radius, NumSides, FColor::Cyan, 2 * LineThicknessCircle);

	const FVector2D CircleCenterTR = {ScreenBB.Max.X, ScreenBB.Min.Y};
	const FVector2D CircleCenterTL = ScreenBB.Min;
	const FVector2D CircleCenterBL = {ScreenBB.Min.X, ScreenBB.Max.Y};
	const FVector2D CircleCenterBR = ScreenBB.Max;

	DrawDebugCanvas2DCircle(Canvas, CircleCenterTR, Radius, NumSides, DebugColor(bTopR), LineThicknessCircle);
	DrawDebugCanvas2DCircle(Canvas, CircleCenterTL, Radius, NumSides, DebugColor(bTopL), LineThicknessCircle);
	DrawDebugCanvas2DCircle(Canvas, CircleCenterBR, Radius, NumSides, DebugColor(bBottomR), LineThicknessCircle);
	DrawDebugCanvas2DCircle(Canvas, CircleCenterBL, Radius, NumSides, DebugColor(bBottomL), LineThicknessCircle);

	for (const FVector2D& OverlapDir : ScreenDebugOverlaps.OverlapDir)
	{
		DrawDebugCanvas2DLine(Canvas, ScreenCenter2D, ScreenCenter2D + OverlapDir, FColor::Cyan, 2);
		DrawDebugCanvas2DCircle(Canvas, ScreenCenter2D + OverlapDir, 4, 8, FColor::Cyan, 2);
	}

	DrawDebugCanvas2DLine(Canvas, ScreenCenter2D, ScreenCenter2D + ScreenDebugOverlaps.OffsetDirection, FColor::Yellow, 2);
	DrawDebugCanvas2DLine(Canvas, ScreenCenter2D + FVector2D(0, 5), ScreenCenter2D + ScreenDebugOverlaps.OffsetCorrection + FVector2D(0, 5), FColor::Magenta, 2);
	DrawDebugCanvas2DCircle(Canvas, ScreenDebugOverlaps.Offset, 4, 8, FColor::Purple, 2);

	for (const FVector2D& OverlapPoint : ScreenDebugOverlaps.OverlapPoint)
	{
		DrawDebugCanvas2DCircle(Canvas, OverlapPoint, 4, 8, FColor::Red, 2);
	}

	if (!ViewTargetScreenBounds.bIsValid) return;

	// Find all overlapping ui rects
	// TArray, not TArrayView: FilterByPredicate returns a temporary - a view of it would dangle.
	const TArray<FDC_WidgetBoundsUI> ViewTargetWidgetOverlap = WidgetRects.FilterByPredicate([&ScreenBB](const FDC_WidgetBoundsUI& WidgetRect) -> bool
	{
		return !WidgetRect.bIsRoot && WidgetRect.Bounds.Overlap(ScreenBB).bIsValid;
	});

	if (ViewTargetWidgetOverlap.IsEmpty()) return;
	bool& bIsOverlappingUI = ScreenDebugOverlaps.bIsOverlappingUI;
	uint32 NumValidOverlaps = 0;
	FVector2D AccumulatedOverlapDirection{};
	for (const FDC_WidgetBoundsUI& WidgetRect : ViewTargetWidgetOverlap)
	{
		// ignore potential overlays and and UI elements intentionally placed over ViewTarget
		if (ViewTargetScreenBounds.IsInside(WidgetRect.Bounds) || WidgetRect.Bounds.IsInside(ViewTargetScreenBounds)) continue;

		const FBox2D& OverlapRect = WidgetRect.Bounds.Overlap(ViewTargetScreenBounds);
		if (!OverlapRect.bIsValid) continue;

		ScreenDebugOverlaps.OverlapPoint.Add(OverlapRect.GetClosestPointTo(ScreenCenter2D));
		ScreenDebugOverlaps.OverlapDir.Add(OverlapRect.GetClosestPointTo(ScreenCenter2D) - ScreenCenter2D);

		AccumulatedOverlapDirection += OverlapRect.GetClosestPointTo(ScreenCenter2D) - ScreenCenter2D;
		// get the square distance of the overlap
		++NumValidOverlaps;
	}
	const bool bHasOverlapPoints = ScreenDebugOverlaps.OverlapPoint.IsEmpty();
	const bool bHasOverlapDirection = ScreenDebugOverlaps.OverlapDir.IsEmpty();
	bIsOverlappingUI |= bHasOverlapPoints;
	bIsOverlappingUI |= bHasOverlapDirection;
	bIsOverlappingUI &= static_cast<bool>(NumValidOverlaps); // avoid divide by 0

	if (bIsOverlappingUI) return;

	const FVector2D ScreenSpaceDirection = AccumulatedOverlapDirection / NumValidOverlaps;
	const FVector2D ScreenSpaceOffsetCorrection = ScreenSpaceDirection * OffsetCorrectionMultiplyer;
	const FVector2D ScreenSpaceOffset = (ScreenCenter2D + ScreenSpaceOffsetCorrection);

	FVector WorldTargetLocation{}, WorldTargetDirection{};
	Canvas->Deproject(ScreenSpaceOffset, WorldTargetLocation, WorldTargetDirection);
	const FVector DeprojectTarget = DeprojectToWorldPlane(WorldTargetLocation, WorldTargetDirection);

	WorldTargetLocation = (DeprojectTarget - ScreenCenter) * FVector(1, 1, 0);

	ScreenDebugOverlaps.OffsetDirection = ScreenSpaceDirection;
	ScreenDebugOverlaps.OffsetCorrection = ScreenSpaceOffsetCorrection;
	ScreenDebugOverlaps.Offset = ScreenSpaceOffset;

	ScreenDebugOverlaps.WorldOffsetTarget = WorldTargetLocation;
}

#pragma endregion
