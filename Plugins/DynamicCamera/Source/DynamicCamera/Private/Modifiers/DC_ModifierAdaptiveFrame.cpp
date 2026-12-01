// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierAdaptiveFrame.h"

#include "DisplayDebugHelpers.h"
#include "DrawDebugHelpers.h"
#include "Data/DC_GameplayTags.h"
#include "Engine/Canvas.h"
#include "Kismet/GameplayStatics.h"
#include "Math/TranslationMatrix.h"
#include "Utilities/DC_BlueprintFunctionLibrary.h"

// convenience
const FVector2D OneVector2D = FVector2D(1, 1);

#if WITH_EDITOR
	TStringBuilderWithBuffer<WIDECHAR, 512> StringBuilder{};
	static bool bDebugDrawEnabledInModifier = false;
#endif

// Used internally to determin what needs updating
enum EDC_FrustumUpdateReason : uint8
{
	None = 0,

	ChangeLocation = 1 << 0,
	ChangeRotation = 1 << 1,
	ChangeFOV = 1 << 2,
	ChangeAspectRatio = 1 << 3,
	ChangeOffCenterOffset = 1 << 4,
	ChangeFarClip = 1 << 5,

	// 0x1F / 0b0011 1111
	All = (ChangeLocation | ChangeRotation | ChangeFOV | ChangeAspectRatio | ChangeOffCenterOffset | ChangeFarClip)
};

// Projects the frame (optionally scaled/shifted in NDC) onto the gameplay plane as a quad.
void UDC_ModifierAdaptiveFrame::DrawFrustumFootprint(const FFramingFrustumData& InFrustum, const FVector2D& InNDCScale, const FColor& Color, const float Thickness) const
{
	const UWorld* World = GetWorld();
	if (!IsValid(World)) return;
	
	// old // The solver's safe area sits around the CenterShift-ed frame center; in NDC that is a
	// old // +-Fill box shifted by -c * (1 - Fill).
	const FVector2D SafeAreaNDCOffset = (-FrustumData.CenterProjectionOffset * (FVector2D::One() - InNDCScale)) - FramingBiasOffset;
	
	const FMatrix InvViewProjection = InFrustum.ViewProjectionMatrix.Inverse();
	FVector Points[4];
	for (int32 i = 0; i < 4; ++i)
	{
		const FVector2D Corners[4] = {{-1.0, -1.0}, {1.0, -1.0}, {1.0, 1.0}, {-1.0, 1.0}};
		// Unproject a mid-depth point on the corner ray (reversed-Z), then intersect the ray
		// from the camera through it with the gameplay plane.
		const FVector4 Unprojected = InvViewProjection.TransformFVector4(FVector4(Corners[i].X * InNDCScale.X + SafeAreaNDCOffset.X, Corners[i].Y * InNDCScale.Y + SafeAreaNDCOffset.Y, 0.5, 1.0));
		const FVector Through = FVector(Unprojected.X, Unprojected.Y, Unprojected.Z) / Unprojected.W;
		const FVector Direction = (Through - InFrustum.Location).GetSafeNormal();
		const double Distance = (FMath::Abs(Direction.Z) > UE_DOUBLE_KINDA_SMALL_NUMBER) ? -InFrustum.Location.Z / Direction.Z : 0.0;
		Points[i] = (Distance > 0.0) ? (InFrustum.Location + Direction * Distance) : Through;
	}

	for (int32 i = 0; i < 4; ++i)
	{
		DrawDebugLine(World, Points[i], Points[(i + 1) % 4], Color, false, -1.f, 0, Thickness);
	}
};

UDC_ModifierAdaptiveFrame::UDC_ModifierAdaptiveFrame(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_AdaptiveFrame);
}

bool UDC_ModifierAdaptiveFrame::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	OriginalMVI = InOutPOV;
	if (IsFrustumUpdateRequired(FrustumData, InOutPOV, UpdateReason))
	{
		// const FVector2D Fill = FrameFillFraction.ClampAxes(0.01, 1.0);
		/** @note temporary solution until UpdateFrustum has been reorganized to only update what's needed */
		InOutPOV.FOV += TrackedFovOffset.Target;
		InOutPOV.Location += (-TrackedDistanceOffset.Target * InOutPOV.Rotation.Vector());

		UpdateFrustum(UpdateReason, InOutPOV, GetWorld(), FarClipPlane, FrustumData);

		InOutPOV.FOV -= TrackedFovOffset.Target;
		InOutPOV.Location -= (-TrackedDistanceOffset.Target * InOutPOV.Rotation.Vector());
	}

	return Super::ModifyCamera(DeltaTime, InOutPOV);
}

void UDC_ModifierAdaptiveFrame::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	if (!GetWorld()) return;
	if (!IsValid(CameraOwner)) return;

	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	FDC_FrameTarget& FrameTarget = ManualFrameTarget;
	const AActor* Target = FrameTarget.Target.Get();
	
	if (IsValid(Target))
	{
		FrameTarget.LastKnownLocation = Target->GetActorLocation();
	}
	else if (FrameTarget.bIsValid)
	{
		FrameTarget.TimeSinceInvalid += DeltaTime;

		// Only executed once when required time has elapsed
		if (FrameTarget.TimeSinceInvalid > FrameTarget.FrameTargetConfig.LocationLingerTime)
		{
			// FrameTarget.bIsValid = false;
			FrameTarget = FDC_FrameTarget{}; 
			ReturnOffsets();
		}
	}

	/**
	 * @note Consider factoring out to function.
	 * @note Consider adding option to accept either Target or ViewTarget to be acceptable as an option for bIsFramable as valid, not forcing both to be in frame.
	 */
	const FVector ViewTargetLocation = ViewTarget->GetActorLocation();

	// Refresh the framing bounds from the live world-space AABBs (rotation-correct). While the target
	// actor is gone, keep the last extents and follow LastKnownLocation.
	{

		const FBox ViewTargetBox = ViewTarget->GetComponentsBoundingBox();
		if (ViewTargetBox.IsValid)
		{
			ViewTargetBounds = ComputeTargetBoundingBox(ViewTarget, BoundsPaddingVT);
		}
		else
		{
			ViewTargetBounds.Origin = ViewTargetLocation;
		}

		const AActor* TargetActor = FrameTarget.Target.Get();

		const FBox TargetBox = TargetActor ? TargetActor->GetComponentsBoundingBox() : FBox();
		if (TargetBox.IsValid)
		{
			// Seed the framing bounds now (world-space AABBs); ModifyCamera refreshes them every frame.
			FrameTarget.Bounds = ComputeTargetBoundingBox(TargetActor, BoundsPaddingFT);
		}
		else
		{
			FrameTarget.Bounds.Origin = FrameTarget.LastKnownLocation;
		}
	}

	const double FullDistance = FVector::DistXY(FrameTarget.LastKnownLocation, ViewTargetLocation);
	const double DesiredPan = FullDistance * FrameTarget.FrameTargetConfig.Weight;
	const FVector TargetDirection = (FrameTarget.LastKnownLocation - ViewTargetLocation).GetSafeNormal2D();

	const FVector TargetTranslationDirection = TargetDirection * DesiredPan;
	const FMatrix TranslatedViewProjection = (FTranslationMatrix(-TargetTranslationDirection) * FrustumData.ViewProjectionMatrix);

	// const FVector2D Fill = FrameFillFraction.ClampAxes(0.01, 1.0);
	// DrawFrustumFootprint(FrustumData, Fill, FColor::Emerald, 500.f);

	// Per-mode framability. Combat keeps the baseline point tests against the current framing frustum
	// at the full weighted pan. Exploration asks the solver instead: the player is safe by construction
	// (capped pan), so only the target gates - tested against the WIDEST achievable frustum at that pan.
	FVector ExplorationPan = FVector::ZeroVector;
	double ExplorationU = 0.0;
	bool bEntryFrameable = false;
	bool bExitFrameable = false;
	bool bFrameable = false;

	const FDC_FrameMargin& Margin = FrameTarget.FrameTargetConfig.FrameFrustumBufferMargin;
	if (FrameTarget.bIsValid)
	{
		if (bCameraModeFocus)
		{
			bool bTargetFitsInner = false;
			bool bTargetFitsEntry = false;
			bool bTargetFitsExit = false;

			SolveExplorationFrame(ViewLocation, FOV, DesiredPan, TargetDirection, Margin.EntryZone, Margin.ExitZone, ExplorationPan, ExplorationU, bTargetFitsInner, bTargetFitsEntry, bTargetFitsExit);
			bFrameable		= bTargetFitsInner;
			bEntryFrameable	= bTargetFitsEntry;
			bExitFrameable	= bTargetFitsExit;
		}
		else
		{
			const bool bViewTargetFramable = TargetInFrustum(TranslatedViewProjection, ViewTargetLocation);
			bFrameable		= bViewTargetFramable && TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation);
			bEntryFrameable	= TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation, Margin.EntryZone.GetMax());
			bExitFrameable	= TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation, Margin.ExitZone.GetMax());
		}
	}

	const bool bNotInFrame = !(bFrameable || bEntryFrameable || bExitFrameable);
	// Engage-hysteresis: engage inside the EntryZone margin, stay engaged while inside the ExitZone
	// margin, give up only after ExitLingerTime spent outside it (per the ExitLingerTime tooltip).

	if (FrameTarget.bIsValid)
	{
		if (!FrameTarget.bInFrame && bFrameable)
		{
			FrameTarget.TimeSinceExit = 0.0;
		}

		FrameTarget.bInFrame = bFrameable;

		if (!FrameTarget.bInFrame)
		{
			if (!bEntryFrameable && bExitFrameable)
			{
				// Combat only re-targets while the strict test passes and holds inside the exit band.
				// Exploration always re-targets while engaged - its pan is player-capped, so always safe.
				FrameTarget.TimeSinceExit += DeltaTime;
				if (FrameTarget.TimeSinceExit > Margin.ExitLingerTime)
				{
					ReturnOffsets();
				}
			}
		}
	}

	if (bFrameable)
	{
		if (bCameraModeFocus)
		{
			// Exploration: player-capped pan + one coupled push factor, continuous and bidirectional.
			TrackedFrameOffset.SetTarget(ExplorationPan);
			TrackedFovOffset.SetTarget(ExplorationU * FOVPushed);
			TrackedDistanceOffset.SetTarget(ExplorationU * DistancePushed);
		}
		else
		{
			// Combat: full weighted pan plus the constant authored push - the binary wide overview.
			TrackedFrameOffset.SetTarget(TargetDirection * DesiredPan);
			TrackedFovOffset.SetTarget(FOVPushed);
			TrackedDistanceOffset.SetTarget(DistancePushed);
		}
	}
	else if (bNotInFrame)
	{
		ReturnOffsets();
	}

	{
		const double FramingDuration = FrameTarget.bInFrame ? FrameTargetDuration : FrameReturnDuration;

		if (!TrackedFrameOffset.HasReachedTarget())		TrackedFrameOffset.InterpolateToTarget(DeltaTime,	 FramingDuration);
		if (!TrackedDistanceOffset.HasReachedTarget())	TrackedDistanceOffset.InterpolateToTarget(DeltaTime, FramingDuration);
		if (!TrackedFovOffset.HasReachedTarget())		TrackedFovOffset.InterpolateToTarget(DeltaTime,		 FramingDuration);
	}

	NewViewLocation = ViewLocation + TrackedFrameOffset.Current + (ViewRotation.Vector() * -TrackedDistanceOffset.Current);
	NewFOV = FOV + TrackedFovOffset.Current;
}

FBoxSphereBounds UDC_ModifierAdaptiveFrame::ComputeTargetBoundingBox(const AActor* TargetActor, double BoundsPadding)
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
		MeshBounds = MeshBounds.ExpandBy(-FVector{0, 0, 0.95 * MeshBounds.GetExtent().Z});
	}

	return FBoxSphereBounds(MeshBounds);
}

void UDC_ModifierAdaptiveFrame::AddManualFrameTarget(const FDC_FrameTarget& InNewTargetConfig)
{
	ManualFrameTarget.bInFrame = false;

	const AActor* ViewTarget = GetViewTarget();
	if (!ViewTarget) return;

	const AActor* TargetActor = InNewTargetConfig.Target.Get();
	if (!IsValid(TargetActor)) return;
	
	ManualFrameTarget = InNewTargetConfig;

	ManualFrameTarget.bIsValid = true;
	ManualFrameTarget.LastKnownLocation = TargetActor->GetActorLocation();

	// Seed the framing bounds now (world-space AABBs); ModifyCamera refreshes them every frame.
	ViewTargetBounds = ComputeTargetBoundingBox(ViewTarget, BoundsPaddingVT);

	ManualFrameTarget.Bounds = ComputeTargetBoundingBox(TargetActor, BoundsPaddingFT);
}

void UDC_ModifierAdaptiveFrame::ClearManualFrameTarget()
{
	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	ManualFrameTarget.Target.Reset();
}

/** @todo Update to take Box/Sphere not just a Point */
bool UDC_ModifierAdaptiveFrame::TargetInFrustum(const FMatrix& InViewProjectionMatrix, const FVector& InTargetLocation, const double InFrustumScale) const
{
	const FVector4 TargetViewClip = InViewProjectionMatrix.TransformFVector4(FVector4(InTargetLocation, 1.0));

	// Scale the clip-space tolerance (relative to depth via W), NOT the world-space point.
	// (e.g. ExitZone 1.10) means "10% of the frame".
	const double ScaledW = TargetViewClip.W * InFrustumScale;

	return	(TargetViewClip.X >= -ScaledW) && (TargetViewClip.X <= ScaledW) &&
			(TargetViewClip.Y >= -ScaledW) && (TargetViewClip.Y <= ScaledW) &&
			(TargetViewClip.Z >= 0) && (TargetViewClip.Z <= TargetViewClip.W);
}

/** @todo Consider removing if nolonger useful */
bool UDC_ModifierAdaptiveFrame::CalculateTargetsFramable(const FMatrix& InViewProjectionMatrix, const FVector& InFramingTargetLocation, const FVector& InViewTargetLocation, const double InWeight, const double InIsTargetValid, const double InFrustumTargetScale, const double InFrustumViewScale) const
{
	if (!InIsTargetValid) return false;

	// remove Z component
	const FVector TargetTranslationDirection = (InFramingTargetLocation - InViewTargetLocation) * FVector(InWeight, InWeight,0);
	const FMatrix TranslatedViewProjection = (FTranslationMatrix(-TargetTranslationDirection) * InViewProjectionMatrix);

	const bool bTargetFramable = TargetInFrustum(TranslatedViewProjection, InFramingTargetLocation, InFrustumTargetScale);
	const bool bViewTargetFramable = TargetInFrustum(TranslatedViewProjection, InViewTargetLocation, InFrustumViewScale);

	return bTargetFramable && bViewTargetFramable;
}

void UDC_ModifierAdaptiveFrame::SolveExplorationFrame(const FVector& ViewLocation, const double FOV, const double DesiredPan, const FVector& TargetDirection, const FVector2D& EntryMarginScale, const FVector2D& ExitMarginScale, FVector& OutPanTarget, double& OutU,bool& OutTargetFitsInner, bool& OutTargetFitsEntry, bool& OutTargetFitsExit) const
{
	OutPanTarget = FVector::ZeroVector;
	OutU = 0.0;
	OutTargetFitsInner = false;
	OutTargetFitsEntry = false;
	OutTargetFitsExit = false;

	const double TanHalfFOV = FMath::Tan(FMath::DegreesToRadians(FOV * 0.5));
	const double TanHalfFrustumFOV = (FrustumData.FOV > 0.0) ? FMath::Tan(FMath::DegreesToRadians(FrustumData.FOV * 0.5)) : 0.0;
	if (TanHalfFOV <= 0.0 || TanHalfFrustumFOV <= 0.0) return;

	// FrustumData is built at the currently-pushed FOV. Both axis tangents scale with the driving tangent
	// (UpdateFrustum derives one axis from the other), so rescale them back to the incoming base FOV.
	// HalfFOVradXY matches the render exactly (UpdateFrustum mirrors the engine's horizontal-FOV
	// convention from CameraStackTypes.cpp), so these ARE the real screen's per-axis half-angle tangents.
	const double BaseScale = TanHalfFOV / TanHalfFrustumFOV;
	const double TanX = FMath::Tan(FrustumData.HalfFOVradXY.X) * BaseScale;
	const double TanY = FMath::Tan(FrustumData.HalfFOVradXY.Y) * BaseScale;
	if (TanX <= 0.0 || TanY <= 0.0) return;

	// Widest achievable frustum (U = +1): base FOV + FOVPushed, pulled back DistancePushed. RMax scales
	// both tangents to it exactly. Rho is the conservative linear FOV-scale for the coupled solve: the
	// tangent line of a convex function never over-states the frame, so the solve never under-frames.
	const double RMax = FMath::Tan(FMath::DegreesToRadians((FOV + FOVPushed) * 0.5)) / TanHalfFOV; // Max FOV Zoom
	const double Rho = FMath::DegreesToRadians(FOVPushed) / FMath::Sin(FMath::DegreesToRadians(FOV)); // Remaining FOV Zoom 

	// Off-center projection (CenterShift): the frame center sits at +CenterProjectionOffset in NDC, so the
	// allowance toward the shift is (1 + c) halfwidths and (1 - c) away from it. FrameFillFraction shrinks
	// every lateral allowance to the safe area - the solve then keeps subjects within the central fraction
	// of the frame (pan cap, fit tests and the U solve all inherit it), instead of a tightest edge-to-edge
	// crop that leaves the binding subject riding the frame border.
	const FVector2D Fill = FrameFillFraction.ClampAxes(0.1, 1.0);
	const FVector2D SafeCenter = (FrustumData.CenterProjectionOffset);

	const FVector2D SidePos = {
		(FMath::Max(1.0 + SafeCenter.X, 0.01) * Fill.X) - FramingBiasOffset.X,
		(FMath::Max(1.0 + SafeCenter .Y, 0.01) * Fill.Y) - FramingBiasOffset.Y};

	const FVector2D SideNeg = {
		(FMath::Max(1.0 - SafeCenter.X, 0.01) * Fill.X) + FramingBiasOffset.X,
		(FMath::Max(1.0 - SafeCenter .Y, 0.01) * Fill.Y) + FramingBiasOffset.Y};

	// View space (FrustumData.ViewRotationMatrix): X = horizontal, Y = vertical, Z = depth.
	const FMatrix ViewMatrix = FTranslationMatrix(-ViewLocation) * FrustumData.ViewRotationMatrix;
	const FBoxSphereBounds PlayerVS = ViewTargetBounds.TransformBy(ViewMatrix);
	const FBoxSphereBounds TargetVS = ManualFrameTarget.Bounds.TransformBy(ViewMatrix);
	const FVector PanView = FrustumData.ViewRotationMatrix.TransformVector(TargetDirection);

	// ---- 1) Player-priority pan cap --------------------------------------------------------------
	// At pan distance t the player's view position is Origin - PanView * t, so every containment side of
	// the widest frustum is one linear inequality P*t <= Q. Narrow [Lo, Hi] with all of them.
	double Lo = 0.0;
	double Hi = DesiredPan;
	const double PushDistDelta = DistancePushed;

	const auto NarrowUpper = [&Lo, &Hi](const double P, const double Q)
	{
		if (FMath::Abs(P) < UE_DOUBLE_SMALL_NUMBER)
		{
			if (Q < 0.0) { Lo = 0.0; Hi = -1.0; }
			return;
		}

		const double Bound = Q / P;
		if (P > 0.0) { Hi = FMath::Min(Hi, Bound); }
		else		{ Lo = FMath::Max(Lo, Bound); }
	};

	const FVector& O = PlayerVS.Origin;
	const FVector& E = PlayerVS.BoxExtent;
	// The box's near face binds (the frustum widens with depth), evaluated at the max pull-back.

	const double DepthAtMax = O.Z /*- E.Z*/ + PushDistDelta;

	// Depth must stay in front of the pulled-back camera.
	NarrowUpper(PanView.Z, DepthAtMax - UE_DOUBLE_KINDA_SMALL_NUMBER);

	const auto NarrowAxis = [&RMax, &PanView, &DepthAtMax, &NarrowUpper](const double InOrigin, const double InExtent, const double InPan, const double InTan0, const double InSidePos, const double InSideNeg)
	{
		const double KPos = InTan0 * RMax * InSidePos;
		const double KNeg = InTan0 * RMax * InSideNeg;
		//  (Origin - Pan*t) + Extent <= (DepthAtMax - PanView.Z*t) * KPos
		NarrowUpper(PanView.Z * KPos - InPan, DepthAtMax * KPos - InOrigin - InExtent);
		// -(Origin - Pan*t) + Extent <= (DepthAtMax - PanView.Z*t) * KNeg
		NarrowUpper(PanView.Z * KNeg + InPan, DepthAtMax * KNeg + InOrigin - InExtent);
	};
	NarrowAxis(O.X, E.X, PanView.X, TanX, SidePos.X, SideNeg.X);
	NarrowAxis(O.Y, E.Y, PanView.Y, TanY, SidePos.Y, SideNeg.Y);

	// Lo > 0 means zero pan already leaves the player outside the widest frustum (transient states) - pan at least Lo to bring it back in.
	// Infeasible interval -> don't pan at all.
	const double CappedPan = (Hi >= Lo) ? FMath::Clamp(DesiredPan, Lo, Hi) : 0.0;
	OutPanTarget = TargetDirection * CappedPan;

	// ---- 2) Target framability at the capped pan, widest frustum, entry/exit margins -------------
	const FVector TargetPos = TargetVS.Origin - PanView * CappedPan;
	const double TargetDepth = TargetPos.Z /*- TargetVS.BoxExtent.Z*/ + PushDistDelta;
	const double FarPlane = FrustumData.FarPlane;
	
	const auto TargetFits = [&TargetDepth, &TargetPos, &TargetVS, &SidePos, &SideNeg, &TanX, &TanY, &RMax, &FarPlane](const FVector2D MarginScale)
	{
		if (TargetDepth <= 0.0 || TargetDepth > FarPlane) return false;

		const double WX = TargetDepth * TanX * RMax * MarginScale.X;
		const double WY = TargetDepth * TanY * RMax * MarginScale.Y;

		return	(  TargetPos.X + TargetVS.BoxExtent.X  <= WX * SidePos.X) &&
				(-(TargetPos.X - TargetVS.BoxExtent.X) <= WX * SideNeg.X) &&
				(  TargetPos.Y + TargetVS.BoxExtent.Y  <= WY * SidePos.Y) &&
				(-(TargetPos.Y - TargetVS.BoxExtent.Y) <= WY * SideNeg.Y);
	};

	// ToDo: Aspectrati/Shape not accounting for offset properly
	// const FVector2D InnerMarginScale = FVector2D::UnitVector - FramingBiasOffset.GetAbs(); 
	OutTargetFitsInner	= TargetFits(FVector2D::UnitVector); // target is in view
	OutTargetFitsEntry	= TargetFits(EntryMarginScale); // target is in EnterZone
	OutTargetFitsExit	= TargetFits(ExitMarginScale);  // target is in ExitZone

	// ---- 3) Coupled zoom: minimal U containing player + target at the capped pan ------------------
	// Halfwidth on an axis: (Depth + U*PushDistDelta) * Tan * (1 + U*Rho) * (1 +- c) - each containment side is
	// one quadratic in U; take its crossing root, keep the largest requirement over both bounds. The
	// positivity limits keep the pull-in from ever crossing the subject plane or collapsing the FOV.
	const double PlayerDepthBase = PlayerVS.Origin.Z - PanView.Z * CappedPan/* - PlayerVS.BoxExtent.Z*/;
	const double TargetDepthBase = TargetPos.Z/* - TargetVS.BoxExtent.Z*/;
	double MinU = -FMath::Max(PullInScale, 0.0);

	constexpr double SafetyMarginU = 0.8; // Keep >=20% of baseline depth/FOV-multiplier remaining at max pull-in.

	// Depth
	if (PushDistDelta > UE_DOUBLE_SMALL_NUMBER)
	{
		MinU = FMath::Max(MinU, -SafetyMarginU * FMath::Min(PlayerDepthBase, TargetDepthBase) / PushDistDelta);
	}

	// FOV
	if (Rho > UE_DOUBLE_SMALL_NUMBER)	
	{
		MinU = FMath::Max(MinU, -SafetyMarginU / Rho);
	}

	MinU = FMath::Min(MinU, 1.0);

	double NeededU = MinU;
	const auto AccumulateU = [&NeededU, MinU, Rho, PushDistDelta](const double Depth, const double Edge, const double K)
	{
		if (Edge <= 0.0 || K <= 0.0) return;

		// (Depth + U*PushDistDelta) * (1 + U*Rho) * K >= Edge
		const double A = PushDistDelta * Rho * K;
		const double B = (Depth * Rho + PushDistDelta) * K;
		const double C = Depth * K - Edge;
		double Req = MinU;

		if (A > UE_DOUBLE_SMALL_NUMBER)
		{
			const double Disc = B * B - 4.0 * A * C;
			if (Disc < 0.0)
			{
				return; // satisfied for every U
			}
			Req = (-B + FMath::Sqrt(Disc)) / (2.0 * A);
		}
		else if (B > UE_DOUBLE_SMALL_NUMBER)
		{
			Req = -C / B;
		}
		else if (C < 0.0)
		{
			Req = 1.0;
		}

		NeededU = FMath::Max(NeededU, Req);
	};

	const auto AccumulateBounds = [&](const FBoxSphereBounds& VSBounds)
	{
		const FVector Pos = VSBounds.Origin - PanView * CappedPan;
		const double Depth = FMath::Max(Pos.Z /*- VSBounds.BoxExtent.Z*/, 1.0);
		AccumulateU(Depth, Pos.X + VSBounds.BoxExtent.X, TanX * SidePos.X);
		AccumulateU(Depth, -(Pos.X - VSBounds.BoxExtent.X), TanX * SideNeg.X);
		AccumulateU(Depth, Pos.Y + VSBounds.BoxExtent.Y, TanY * SidePos.Y);
		AccumulateU(Depth, -(Pos.Y - VSBounds.BoxExtent.Y), TanY * SideNeg.Y);
	};

	AccumulateBounds(PlayerVS);
	AccumulateBounds(TargetVS);

	OutU = FMath::Clamp(NeededU, MinU, 1.0);
}

void UDC_ModifierAdaptiveFrame::ReturnOffsets()
{
	TrackedFrameOffset.Return();
	TrackedFovOffset.Return();
	TrackedDistanceOffset.Return();	
}

#pragma region Frustm Debug
#if WITH_EDITOR
void UDC_ModifierAdaptiveFrame::GetFrustumSizeAtDistance(float InFOV, float InDistance, float InAspectRatio, FVector2D& OutSize) const
{
	const double HalfVFovRadians = FMath::DegreesToRadians(InFOV) * 0.5f;
	const double Height = InDistance * FMath::Tan(HalfVFovRadians);
	const double Width = Height * InAspectRatio;

	OutSize.X = Width;
	OutSize.Y = Height;
}

void UDC_ModifierAdaptiveFrame::DebugDrawFrustum(const FMinimalViewInfo& InPOV, const FMatrix& InViewProjMatrix, const double InNearClipPlane, const double InFarClipPlane) const
{
	constexpr double DrawThickness = 5;

	DrawDebugFrustum(GetWorld(), InViewProjMatrix.InverseFast(), FColor::Red, false, -1, 0, DrawThickness);

	FConvexVolume ViewFrustum{};
	GetViewFrustumBounds(ViewFrustum, InViewProjMatrix, true, true);

	constexpr int8 PlaneIndex = 0; // disabled for now
	//for (int32 i = 0; i < ViewFrustum.Planes.Num(); i++)
	if (!ViewFrustum.Planes.IsValidIndex(PlaneIndex)) return;

	constexpr double PlaneSize = 5000.0;

	const double AspectRatio = FrustumData.AspectRatioViewport > 0 ? FrustumData.AspectRatioViewport : FrustumData.AspectRatioPOV;

	const double FOV = FrustumData.FOV;
	const FVector Location = InPOV.Location;
	const FRotator Rotation = InPOV.Rotation;
	const FVector PovForward = Rotation.Vector();
	const FVector2D CenterShift = FrustumData.CenterProjectionOffset;

	const double MidDistance = (InNearClipPlane + InFarClipPlane) * 0.5f;
	const FVector MidCenter = Location + (PovForward * MidDistance);
	const FVector PovRight = FRotationMatrix(Rotation).GetScaledAxis(EAxis::Y);
	const FVector PovUp = FRotationMatrix(Rotation).GetScaledAxis(EAxis::Z);

	const FPlane& Plane = ViewFrustum.Planes[PlaneIndex];

	// Calculate appropriate center points for each plane type
	switch (PlaneIndex)
	{
		case 0: // Near plane
		{
			for (int8 i = 1; i <= 2; ++i)
			{
				constexpr double Dist = 55000.0;
				const FVector NearCenter = Location + (PovForward * InNearClipPlane);

				FVector2D FrustumSize{};
				GetFrustumSizeAtDistance(FOV, (Dist * i), AspectRatio, FrustumSize);
				FrustumSize /= AspectRatio;
				const FVector2D NearShiftOffset = FrustumSize * CenterShift;
				const FVector OffsetShift = ((PovRight * NearShiftOffset.X) + (PovUp * NearShiftOffset.Y));

				FVector PlaneCenter = NearCenter + OffsetShift;
				DrawDebugSolidPlane(GetWorld(), Plane.TranslateBy(-Plane.GetNormal() * (Dist * i)), PlaneCenter, FrustumSize, FColor::Purple, false, -1.0f, 0);
			}
		}
		break;
		case 1: // Left plane
		case 2: // Right plane
		case 3: // Top plane
		case 4: // Bottom plane
		{
			// For side planes, use a point at middle distance
			FVector2D FrustumSize{};
			GetFrustumSizeAtDistance(FOV, MidDistance, AspectRatio, FrustumSize);
			FrustumSize /= AspectRatio;
			const FVector2D CenterShiftOffset = FrustumSize * CenterShift;
			const FVector OffsetShift = ((PovRight * CenterShiftOffset.X) + (PovUp * CenterShiftOffset.Y));

			// Project onto the plane
			const FVector PlaneCenter = (MidCenter + OffsetShift) - (FVector::DotProduct(MidCenter - Plane.GetOrigin(), Plane) * Plane);

			DrawDebugSolidPlane(GetWorld(), Plane, PlaneCenter, FrustumSize, FColor::Blue, false, -1.0f, 0);
		}
		break;
		case 5: // Far plane
		{
			const double FarClipPlaneThird = InFarClipPlane /*/ 3.0*/;
			{
				double Dist = InFarClipPlane;
				const FVector FarCenter = Location + (PovForward * Dist);

				FVector2D FrustumSize{};
				GetFrustumSizeAtDistance(FOV, Dist, AspectRatio, FrustumSize);
				FrustumSize /= AspectRatio;

				const FVector2D CenterShiftOffset = FrustumSize * CenterShift;
				const FVector OffsetShift = ((PovRight * CenterShiftOffset.X) + (PovUp * CenterShiftOffset.Y));

				const FVector PlaneCenter = FarCenter + OffsetShift;

				DrawDebugSolidPlane(GetWorld(), Plane, PlaneCenter, FrustumSize, FColor::Blue, false, -1.0f, 0);
			}
		}
		break;
		default:
			break;
	}
}
#endif
#pragma endregion

void UDC_ModifierAdaptiveFrame::WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	Super::WorldSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);

	const UWorld* World = GetWorld();
	if (!IsValid(World)) return;

	const AActor* ViewTarget = GetViewTarget();
	if (!IsValid(ViewTarget)) return;

	const FVector ViewTargetLocation = ViewTarget->GetActorLocation();
	const double PlaneZ = ViewTargetLocation.Z;

	if (!IsValid(CameraOwner)) return;

	const FVector2D Fill = FrameFillFraction.ClampAxes(0.01, 1.0);
	// old // The solver's safe area sits around the CenterShift-ed frame center; in NDC that is a
	// old // +-Fill box shifted by -c * (1 - Fill).
	const FVector2D SafeAreaNDCOffset = (-FrustumData.CenterProjectionOffset * (FVector2D::One() - Fill)) - FramingBiasOffset;

	// scales the asymmetric frustum by FrameFillFraction.
	// The resulting safe region is a ±Fill box centered at CenterProjectionOffset * Fill (before framing bias),
	// so the debug footprint matches the solver exactly.
	// const FVector2D SafeAreaNDCOffset = (FrustumData.CenterProjectionOffset * Fill) - FramingBiasOffset;

	FMinimalViewInfo MVI = OriginalMVI;//CameraOwner->GetLastFrameCameraCacheView();
	const FVector& ViewLocation = OriginalMVI.Location;
	const FRotator& ViewRotation = OriginalMVI.Rotation;
	const double& FOV = OriginalMVI.FOV;

	const FMinimalViewInfo& NewMVI = CameraOwner->GetCameraCacheView();
	const FVector& NewViewLocation = NewMVI.Location;
	const FRotator& NewViewRotation = NewMVI.Rotation;
	const double& NewFOV = NewMVI.FOV;

	const FDC_FrameTarget& FrameTarget = ManualFrameTarget;
	const double FullDistance = FVector::DistXY(FrameTarget.LastKnownLocation, ViewTargetLocation);
	const double DesiredPan = FullDistance * FrameTarget.FrameTargetConfig.Weight;
	const FVector TargetDirection = (FrameTarget.LastKnownLocation - ViewTargetLocation).GetSafeNormal2D();

	const FVector TargetTranslationDirection = TargetDirection * DesiredPan;
	const FMatrix TranslatedViewProjection = (FTranslationMatrix(-TargetTranslationDirection) * FrustumData.ViewProjectionMatrix);
	const bool bViewTargetFramable = TargetInFrustum(TranslatedViewProjection, ViewTargetLocation);

	FVector ExplorationPan = FVector::ZeroVector;
	double ExplorationU = 0.0;
	bool bEntryFrameable = false;
	bool bExitFrameable = false;
	bool bFrameable = false;

	const FDC_FrameMargin& Margin = FrameTarget.FrameTargetConfig.FrameFrustumBufferMargin;

	if (FrameTarget.bIsValid)
	{
		if (bCameraModeFocus)
		{
			bool bTargetFitsInner = false;
			bool bTargetFitsEntry = false;
			bool bTargetFitsExit = false;

			SolveExplorationFrame(ViewLocation, FOV, DesiredPan, TargetDirection, Margin.EntryZone, Margin.ExitZone, ExplorationPan, ExplorationU, bTargetFitsInner, bTargetFitsEntry, bTargetFitsExit);
			bFrameable		= bTargetFitsInner;
			bEntryFrameable	= bTargetFitsEntry;
			bExitFrameable	= bTargetFitsExit;
		}
		else
		{
			bFrameable		= bViewTargetFramable && TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation);
			bEntryFrameable	= TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation, Margin.EntryZone.GetMax());
			bExitFrameable	= TargetInFrustum(TranslatedViewProjection, FrameTarget.LastKnownLocation, Margin.ExitZone.GetMax());
		}
	}

	FFramingFrustumData DebugFrustumData{FrustumData};
	MVI.Rotation = ViewRotation;

	// Base camera (no framing offsets): thin white frustum for reference.
	// MVI.Location = ViewLocation;
	// MVI.FOV = FOV;
	// UpdateFrustum(UpdateReason, MVI, GetWorld(), FarClipPlane, DebugFrustumData);
	// DrawDebugFrustum(World, DebugFrustumData.ViewProjectionMatrix.Inverse(), FColor::White, false, -1, 0, 10);


	// Destination (Target offsets): yellow frustum, orange frame footprint - where the camera is heading.
	//MVI.Location += TrackedFrameOffset.Current - (TrackedDistanceOffset.Current * ViewRotation.Vector());
	//MVI.FOV += TrackedFovOffset.Current;
	//UpdateFrustum(UpdateReason, MVI, GetWorld(), FarClipPlane, DebugFrustumData);
	//// DrawDebugFrustum(World, DebugFrustumData.ViewProjectionMatrix.Inverse(), FColor::Yellow, false, -1, 0, 15);
	//DrawFrustumFootprint(DebugFrustumData, FVector2D(1.0, 1.0), FVector2D::ZeroVector, FColor::Orange, 40.f);
	//MVI.Location -= TrackedFrameOffset.Current - (TrackedDistanceOffset.Current * ViewRotation.Vector());
	//MVI.FOV -= TrackedFovOffset.Current;

	if (bCameraModeFocus)
	{
		// Exploration: the widest achievable frame (U = +1, full pull-back) at the capped-pan
		// destination, drawn at the safe-area scale - the hard envelope the player can never leave.

		MVI.Location = ViewLocation + TrackedFrameOffset.Target + (-TrackedDistanceOffset.Target * ViewRotation.Vector());
		MVI.FOV = FOV + TrackedFovOffset.Target;
		//MVI.Location += -(TrackedDistanceOffset.Current * ViewRotation.Vector());
		//MVI.FOV += TrackedFovOffset.Target;
		UpdateFrustum(UpdateReason, MVI, GetWorld(), FarClipPlane, DebugFrustumData);
		DrawFrustumFootprint(DebugFrustumData, Fill * Margin.EntryZone, FColor::Blue, 25.f);
		DrawFrustumFootprint(DebugFrustumData, Fill * Margin.ExitZone, FColor::Red, 25.f);
		//MVI.Location -= -(TrackedDistanceOffset.Current * ViewRotation.Vector());
		//MVI.FOV -= TrackedFovOffset.Target;
	}
	else
	{
		// Combat: the gate frustum (current frame translated to the full weighted pan), by pass/fail.
		DrawDebugFrustum(World, TranslatedViewProjection.Inverse(), bFrameable ? FColor::Green : FColor::Red, false, -1, 0, 15);
	}

	// Applied camera this frame: green frustum, green frame footprint ("the screen on the plane"),
	// plus the cyan safe-area footprint the exploration solve keeps both subjects inside.
	MVI.Location = NewViewLocation;
	MVI.FOV = NewFOV;
	UpdateFrustum(UpdateReason, MVI, GetWorld(), FarClipPlane, DebugFrustumData);
	// DrawDebugFrustum(World, DebugFrustumData.ViewProjectionMatrix.Inverse(), FColor::Green, false, -1, 0, 25);
	// DrawFrustumFootprint(DebugFrustumData, FVector2D(1.0, 1.0), FVector2D::ZeroVector, FColor::Green, 60.f);
	if (bCameraModeFocus)
	{
		DrawFrustumFootprint(DebugFrustumData, Fill, FColor::Cyan, 40.f);
		UpdateFrustum(UpdateReason, NewMVI, GetWorld(), FarClipPlane, DebugFrustumData);
		DrawFrustumFootprint(DebugFrustumData, Fill, FColor::Cyan, 40.f);
	}

	// Pan gauge on the gameplay plane: current (green) / destination (orange) / desired (white);
	// the red stub is the part the player-priority cap refused.
	// GROUND TRUTH: deproject the real screen corners through the engine's own render view (one frame old) and drop them onto the plane - the RED quad is the actually visible area.
	// If RED disagrees with the GREEN model quad (especially vertically with a pitched camera), the plugin's frustum model mismatches the render;
	// measured half-FOVs print on the last readout line - compare while the camera is settled (truth lags the model by one frame while moving).
	double TrueHalfFovH = -1.0;
	double TrueHalfFovV = -1.0;
	APlayerController* PC = CameraOwner->GetOwningPlayerController();
	if (!IsValid(PC )) return;

	int32 SizeX = 0;
	int32 SizeY = 0;
	PC->GetViewportSize(SizeX, SizeY);

	if (SizeX <= 0 || SizeY <= 0) return;

	const FVector2D ScreenCorners[4] = {
		{0.0, 0.0},
		{static_cast<double>(SizeX), 0.0},
		{static_cast<double>(SizeX), static_cast<double>(SizeY)},
		{0.0, static_cast<double>(SizeY)}
	};

	FVector TruthPoints[4];
	bool bAllValid = true;
	for (int32 i = 0; i < 4; ++i)
	{
		FVector RayOrigin = FVector::ZeroVector;
		FVector RayDir = FVector::ZeroVector;
		bAllValid &= UGameplayStatics::DeprojectScreenToWorld(PC, ScreenCorners[i], RayOrigin, RayDir);
		const double T = (FMath::Abs(RayDir.Z) > UE_DOUBLE_KINDA_SMALL_NUMBER) ? (PlaneZ - RayOrigin.Z) / RayDir.Z : -1.0;
		TruthPoints[i] = (T > 0.0) ? RayOrigin + RayDir * T : RayOrigin + RayDir * FrustumData.FarPlane;
	}

	if (bAllValid)
	{
		for(int32 i = 0; i < 4; ++i)
		{
			DrawDebugLine(World, TruthPoints[i], TruthPoints[(i + 1) % 4], FColor::Red, false, -1.f, 0, 30.f);
		}

		FVector Unused = FVector::ZeroVector;
		FVector CenterDir = FVector::ZeroVector;
		FVector TopDir = FVector::ZeroVector;
		FVector LeftDir = FVector::ZeroVector;

		UGameplayStatics::DeprojectScreenToWorld(PC, FVector2D(SizeX * 0.5, SizeY * 0.5), Unused, CenterDir);
		UGameplayStatics::DeprojectScreenToWorld(PC, FVector2D(SizeX * 0.5, 0.0), Unused, TopDir);
		UGameplayStatics::DeprojectScreenToWorld(PC, FVector2D(0.0, SizeY * 0.5), Unused, LeftDir);

		TrueHalfFovV = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(CenterDir, TopDir), -1.0, 1.0)));
		TrueHalfFovH = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(FVector::DotProduct(CenterDir, LeftDir), -1.0, 1.0)));
	}

	const FVector PanBase = FVector(ViewLocation.X, ViewLocation.Y, PlaneZ);
	const FVector DesiredPoint = PanBase + TargetDirection * DesiredPan;
	const FVector TargetPoint = PanBase + FVector(TrackedFrameOffset.Target.X, TrackedFrameOffset.Target.Y, 0.0);
	const FVector CurrentPoint = PanBase + FVector(TrackedFrameOffset.Current.X, TrackedFrameOffset.Current.Y, 0.0);
	DrawDebugLine(World, PanBase, TargetPoint, FColor::Orange, false, -1.f, 0, 30.f);
	DrawDebugLine(World, TargetPoint, DesiredPoint, FColor::Red, false, -1.f, 0, 30.f);
	DrawDebugSphere(World, DesiredPoint, 2500.0, 12, FColor::White, false, -1.f, 0, 15.f);
	DrawDebugSphere(World, TargetPoint, 2500.0, 12, FColor::Orange, false, -1.f, 0, 15.f);
	DrawDebugSphere(World, CurrentPoint, 2500.0, 12, FColor::Green, false, -1.f, 0, 15.f);

	// Bounds boxes + engagement state ring (green engaged, orange lingering, red disengaged,
	// silver invalid). Blue ring = the player, whose framing is guaranteed by the pan cap.
	DrawDebugBox(World, ViewTargetBounds.Origin, ViewTargetBounds.BoxExtent, FColor::Blue, false, -1.f, 0, 25.f);
	DrawDebugBox(World, FrameTarget.Bounds.Origin, FrameTarget.Bounds.BoxExtent, FColor::Yellow, false, -1.f, 0, 25.f);
	const FColor StateColor = !FrameTarget.bIsValid ? FColor::Silver : (FrameTarget.bInFrame ? (bExitFrameable ? FColor::Green : FColor::Orange) : FColor::Red);
	const FVector PlaneAxisX = FVector::XAxisVector;
	const FVector PlaneAxisY = FVector::YAxisVector;
	DrawDebugCircle(World, FrameTarget.Bounds.Origin, FrameTarget.Bounds.SphereRadius * 1.1, 48, StateColor, false, -1.f, 0, 40.f, PlaneAxisY, PlaneAxisX, false);
	DrawDebugCircle(World, ViewTargetBounds.Origin, ViewTargetBounds.SphereRadius * 1.1, 48, FColor::Blue, false, -1.f, 0, 40.f, PlaneAxisY, PlaneAxisX, false);

	const double UCurrent = (FOVPushed != 0.0) ? (TrackedFovOffset.Current / FOVPushed) : 0.0;
	const bool bCapBinding = bCameraModeFocus && FrameTarget.bInFrame && (TrackedFrameOffset.Target.Length() < DesiredPan - 1.0);

	if (!IsValid(Canvas)) return;
	FDisplayDebugManager& DisplayDebugManager = Canvas->DisplayDebugManager;

	float Indent = DisplayDebugManager.GetXPos();
	const FIndenter FrameIndent(Indent);
	DisplayDebugManager.SetDrawColor(FColor::Red);
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Render TRUTH halfFOV H=%.2f V=%.2f | Model H=%.2f V=%.2f (compare settled)"),
		TrueHalfFovH, TrueHalfFovV,	// TRUTH halfFOV
		FMath::RadiansToDegrees(FrustumData.HalfFOVradXY.X), FMath::RadiansToDegrees(FrustumData.HalfFOVradXY.Y)), Indent);

	const FIndenter FrustumFrameIndent(Indent);
	DisplayDebugManager.SetDrawColor(FColor::White);
	DisplayDebugManager.DrawString(FString::Printf(TEXT("Frame FOV=%.1f Aspect=%.2f Fill=%.2f, %.2f | Offset=%.2f, %.2f | Separation=%.0f"),
		FOV,
		FrustumData.AspectRatio,
		FrameFillFraction.X, FrameFillFraction.Y,
		SafeAreaNDCOffset.X, SafeAreaNDCOffset.Y,
		FullDistance), Indent);

	DisplayDebugManager.DrawString(FString::Printf(TEXT("Pan cur=%.0f tgt=%.0f desired=%.0f%s"),
		TrackedFrameOffset.Current.Length(),
		TrackedFrameOffset.Target.Length(),
		DesiredPan, bCapBinding ? TEXT("[CAPPED]") : TEXT("")), Indent);

	DisplayDebugManager.DrawString(FString::Printf(TEXT("U cur=%+.2f tgt=%+.2f | FovDelta %+.1f -> %+.1f | DistDelta %+.0f -> %+.0f"),
		UCurrent,
		ExplorationU,
		TrackedFovOffset.Current, TrackedFovOffset.Target,
		TrackedDistanceOffset.Current, TrackedDistanceOffset.Target), Indent);

	DisplayDebugManager.DrawString(FString::Printf(TEXT("AdaptiveFrame [%s] Valid=%d VT=%d InFrame=%d EntryFramable=%d ExitFramable=%d Linger=%.2f/%.2f"),
		bCameraModeFocus ? TEXT("Exploration") : TEXT("Combat"), // AdaptiveFrame
		FrameTarget.bIsValid ? 1 : 0,							 // Valid
		bViewTargetFramable ? 1 : 0,							 // VT
		FrameTarget.bInFrame ? 1 : 0,							 // InFrame
		bEntryFrameable ? 1 : 0,								 // EntryFramable
		bExitFrameable ? 1 : 0,									 // ExitFramable
		FrameTarget.TimeSinceExit,								 // Linger
		Margin.ExitLingerTime), Indent);
}

void UDC_ModifierAdaptiveFrame::ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	Super::ScreenSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);
}

bool UDC_ModifierAdaptiveFrame::IsFrustumUpdateRequired(const FFramingFrustumData& InFrustumData, const FMinimalViewInfo& InPOV, EDC_FrustumUpdateReason& OutUpdateReason)
{
	uint8 reason = 0;

	reason |= ChangeLocation * !InPOV.Location.Equals(InFrustumData.Location);
	reason |= ChangeRotation * !InPOV.Rotation.Equals(InFrustumData.Rotation);

	reason |= ChangeFOV * (InFrustumData.FOV != InPOV.FOV);
	reason |= ChangeAspectRatio * (InFrustumData.AspectRatioPOV != InPOV.AspectRatio);
	reason |= ChangeOffCenterOffset * (InFrustumData.CenterProjectionOffset != InPOV.OffCenterProjectionOffset);
	reason |= ChangeFarClip * (InFrustumData.FarPlane != InPOV.OrthoFarClipPlane);

	OutUpdateReason = static_cast<EDC_FrustumUpdateReason>(reason);

	return static_cast<bool>(reason);
}

void UDC_ModifierAdaptiveFrame::UpdateFrustum(const EDC_FrustumUpdateReason& InUpdateReason, const FMinimalViewInfo& InPOV, const UWorld* InWorld, double InFarClipPlane, FFramingFrustumData& OutFrustumData)
{
	/** @todo separate and Limit only what's needed to be updated. */
	const double AspectPOV = OutFrustumData.AspectRatioPOV = InPOV.AspectRatio;
	const double FOV = OutFrustumData.FOV = InPOV.FOV;
	const FVector2D CenterOffset = OutFrustumData.CenterProjectionOffset = InPOV.OffCenterProjectionOffset;

	const double NearPlane = OutFrustumData.NearPlane = InPOV.GetFinalPerspectiveNearClipPlane();
	const double FarPlane = OutFrustumData.FarPlane = InFarClipPlane;

	FMatrix& ProjectionMatrix = OutFrustumData.ProjectionMatrix;
	ProjectionMatrix = InPOV.CalculateProjectionMatrix();

	FIntPoint ViewPortXY = FIntPoint::ZeroValue;
	if (const FViewport* Viewport = UDC_ModifierUtils::GetWorldViewport(InWorld))
	{
		ViewPortXY = Viewport->GetSizeXY();
	}
	
	const bool bViewport = (ViewPortXY != FIntPoint::ZeroValue);
	
	const double AspectVP = OutFrustumData.AspectRatioViewport = bViewport ? (static_cast<double>(ViewPortXY.X) / static_cast<double>(ViewPortXY.Y)) : 0.0;
	
	const double AspectRatioPOV = (AspectPOV > 0) ? AspectPOV : 0.0;
	const double Aspect = OutFrustumData.AspectRatio = bViewport ? AspectVP : AspectPOV;

	TEnumAsByte<enum EAspectRatioAxisConstraint> AspectRatioAxisConstraint{};
	AspectRatioAxisConstraint = InPOV.AspectRatioAxisConstraint.Get(AspectRatioAxisConstraint);

	// If x is bigger, and we're respecting x or major axis, AND mobile isn't forcing us to be Y axis aligned
	const bool bMaintainXFOV = ((Aspect >= 1.0/*ViewPortXY.X > ViewPortXY.Y*/) &&
			(AspectRatioAxisConstraint == AspectRatio_MajorAxisFOV)) ||
		(AspectRatioAxisConstraint == AspectRatio_MaintainXFOV);

	/**   bMaintainXFOV == false // If the viewport is taller than it is wide */
	const double AxisMultiplierX = OutFrustumData.AxisMultiplier.X = (bMaintainXFOV ? 1.0 : (1.0 / Aspect)); // Y/X
	/** bMaintainXFOV == true // If the viewport is wider than it is tall */
	const double AxisMultiplierY = OutFrustumData.AxisMultiplier.Y = (bMaintainXFOV ? Aspect : 1.0);         // X/Y

	FVector2D HalfFovRadXY = FVector2D(1.0, 1.0);
	const double HalfHorFovRad = FMath::Max(0.001, FOV) * UE_DOUBLE_PI / 360.0;

	if (!bMaintainXFOV)
	{
		/**
		 * The view-info FOV is HORIZONTAL (FMinimalViewInfo::FOV, CameraTypes.h). With a vertical aspect
		 * constraint, the render derives the vertical half-FOV from the aspect the FOV was authored with
		 * (AspectPOV), then widens horizontally to the effective viewport aspect. Mirrors
		 * CameraStackTypes.cpp, CalculateProjectionMatrixGivenViewRectangle, non-legacy MaintainYFOV path
		 * (r.UseLegacyMaintainYFOVViewMatrix defaults to false; when AspectPOV is unavailable the fallback
		 * below matches the legacy path, exactly as the engine does).
		 */
		HalfFovRadXY.Y = (AspectRatioPOV > 0.0) ? FMath::Atan(FMath::Tan(HalfHorFovRad) / AspectRatioPOV) : HalfHorFovRad;
		HalfFovRadXY.X = FMath::Atan(FMath::Tan(HalfFovRadXY.Y) * Aspect);
	}
	else
	{
		/**
		 * Maintain-X: the horizontal FOV drives the X axis directly; the vertical half-FOV follows the
		 * effective viewport aspect. Matches the engine's bMaintainXFOV path.
		 * Note the division by 360 instead of 180 because we want the half-FOV.
		 */
		HalfFovRadXY.X = HalfHorFovRad;
		HalfFovRadXY.Y = FMath::Atan(FMath::Tan(HalfFovRadXY.X) / Aspect);
	}

	OutFrustumData.HalfFOVradXY = HalfFovRadXY;

	/**
	 * FReversedZPerspectiveMatrix(
	 * HalfFOVX, HalfFOVY	| HalfFOVradXY.X, HalfFOVradXY.Y,
	 * MultFOVX, MultFOVY	| 1.0, 1.0, // AxisMultiplier.X AxisMultiplier.Y
	 * MinZ, MaxZ			| NearPlane, FarPlane )
	 * @note Possible to factor out scale from FOV
	 */
	ProjectionMatrix = FReversedZPerspectiveMatrix(
		// HalfFOVX, HalfFOVY
		HalfFovRadXY.X, HalfFovRadXY.Y,
		// MultFOVX, MultFOVY - HalfFovRadXY already encodes the aspect (X = FOV/2, Y = atan(tan(X)/Aspect)),
		// so the multipliers must be 1,1. Using Aspect here applied it twice, making the framing frustum
		// ~1/Aspect too narrow, so the ViewTarget read as "out of frame" while still inside the real view.
		1.0, 1.0,
		// MinZ, MaxZ
		NearPlane, FarPlane);

	if (!CenterOffset.IsZero())
	{
		const double Left = -1.0f + CenterOffset.X;
		const double Right = Left + 2.0f;
		const double Bottom = -1.0f + CenterOffset.Y;
		const double Top = Bottom + 2.0f;

		ProjectionMatrix.M[2][0] = (Left + Right) / (Left - Right);
		ProjectionMatrix.M[2][1] = (Bottom + Top) / (Bottom - Top);
	}

	/** @note to Ben, by Ben
	* Not needed when using D3D/Metal/Vulkan, might be required if OpenGL is used
	* ProjectionMatrix = AdjustProjectionMatrixForRHI(ProjectionMatrix);
	*
	* @code{.c++}
	* else
	* {
	* 	//Not needed when using D3D/Metal/Vulkan, might be required if OpenGL is used
	* 	//ProjectionMatrix = AdjustProjectionMatrixForRHI(ProjectionMatrix);
	* 	//Add Farplane, otherwise it's just nearplane and suuuper small
	*
	* 	ProjectionMatrix.M[2][2] = NearPlane / (NearPlane - FarPlane);
	* 	ProjectionMatrix.M[3][2] = (-FarPlane * NearPlane) / (NearPlane - FarPlane);
	* }
	* @endcode
	*/
	OutFrustumData.Rotation = InPOV.Rotation;

	OutFrustumData.ViewRotationMatrix = FInverseRotationMatrix(InPOV.Rotation) * FMatrix(
		FPlane(0, 0, 1, 0),
		FPlane(1, 0, 0, 0),
		FPlane(0, 1, 0, 0),
		FPlane(0, 0, 0, 1)
	);

	OutFrustumData.Location = InPOV.Location;
	const FMatrix ViewMatix = FTranslationMatrix(-OutFrustumData.Location) * OutFrustumData.ViewRotationMatrix;

	OutFrustumData.ViewProjectionMatrix = ViewMatix * OutFrustumData.ProjectionMatrix;
}
