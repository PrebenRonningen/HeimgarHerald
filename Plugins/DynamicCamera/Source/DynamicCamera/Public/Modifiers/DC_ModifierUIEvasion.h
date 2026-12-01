// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/Widget.h"
#include "Data/DC_Follower.h"

#include "Modifiers/DC_Modifier.h"
#include "DC_ModifierUIEvasion.generated.h"

class UCanvas;
class ULocalPlayer;
class UUserWidget;
class UWidget;

class FViewport;

//struct FWidgetStateBitfield;

enum class ESlateVisibility : uint8;

USTRUCT()
struct DYNAMICCAMERA_API FDC_TrackedWidgetState
{
	GENERATED_BODY()

	FDC_TrackedWidgetState() = default;
	FDC_TrackedWidgetState(const UWidget* InWidget);

	void UpdateAtributes(const UWidget* InWidget)
	{
		const bool bEnabled = InWidget->GetIsEnabled();
		const bool bDirty = Check(InWidget);
		SetBitBit(bEnabled, bDirty);
		Opacity = InWidget->GetRenderOpacity();
		Visibility = InWidget->GetVisibility();
	};

	[[nodiscard]] FORCEINLINE bool Check(const UWidget* InWidget) const
	{
		if (!InWidget) return false;
		const bool bEnabledChanged = (InWidget->GetIsEnabled() != CheckBitState(true));
		const bool bOpacityChanged = (Opacity != InWidget->GetRenderOpacity());
		const bool bVisibilityChanged = (InWidget->GetVisibility() != Visibility);
		
		const bool dirty = bEnabledChanged || bOpacityChanged || bVisibilityChanged;
		return dirty;
	}

	[[nodiscard]] FORCEINLINE bool CheckBitState(bool FlagIsEnabled = false, bool FlagIsDirty = false) const
	{
		const uint8 flags = (static_cast<uint8>(FlagIsEnabled)|(static_cast<uint8>(FlagIsDirty) << 1));
		return (bitState & flags) == flags;
	}

	FORCEINLINE void SetBitBit(bool FlagIsEnabled = false, bool FlagIsDirty = false)
	{
		bitState |= (static_cast<uint8>(FlagIsEnabled)|(static_cast<uint8>(FlagIsDirty) << 1));
	}

	FWidgetStateBitfield StateBitfield{};
	float Opacity = 1.f;
	ESlateVisibility Visibility = ESlateVisibility::Visible;
	uint8 bitState : 2; // dirty | enabled 
};

USTRUCT(BlueprintType)
struct DYNAMICCAMERA_API FDC_WidgetBoundsUI
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Transient, BlueprintReadWrite, Category = "Dynamic Camera|UIEvasion")
	UUserWidget* RootWidget = nullptr;

	UPROPERTY(EditAnywhere, Transient, BlueprintReadWrite, Category = "Dynamic Camera|UIEvasion")
	UWidget* Widget = nullptr;

	UPROPERTY(EditAnywhere, Transient, BlueprintReadWrite, Category = "Dynamic Camera|UIEvasion")
	FBox2D Bounds { FVector2D::ZeroVector, FVector2D::ZeroVector };

	uint8 bIsRoot : 1;

	bool operator==(const FDC_WidgetBoundsUI& Other) const
	{
		bool bEqual = true;
		bEqual &= Other.RootWidget == RootWidget;
		bEqual &= Other.Widget == Widget;
		bEqual &= Other.Bounds == Bounds;
		bEqual &= Other.bIsRoot == bIsRoot;
	
		return bEqual;
	}

	bool operator!=(const FDC_WidgetBoundsUI& Other) const
	{
		return !(*this == Other);
	}
};

/**
 * @brief Nudges the camera to avoid UI elements obscuring ViewTarget.
 */
UCLASS(HideDropdown, meta = (DisplayName = "UI Evasion Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierUIEvasion : public UDC_Modifier
{
	GENERATED_BODY()
public:

	UDC_ModifierUIEvasion(const FObjectInitializer& ObjectInitializer);

	virtual void AddedToCamera(APlayerCameraManager* Camera) override;

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	virtual void EnableModifier() override;
	virtual void DisableModifier(bool bImmediate = false) override;
	virtual void BeginDestroy() override;

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	virtual void ResetEvasionOffset(); 
	
	void OnSceneViewportResize(FVector2D InValue);
	void OnViewportResize(FViewport* InViewport, uint32 InValue);
	void OnWidgetStateChanged(UWidget* InWidget, const FWidgetStateBitfield& InStateBitfield);

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

	virtual void WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;
	virtual void ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

public:

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void CollectScreenUICoverage_Blueprint();
	void CollectScreenUICoverage();

protected:

	void WidgetAdded(UWidget* Widget, ULocalPlayer* LocalPlayer);
	void WidgetRemoved(UWidget* Widget);

	void RegisterWidgetListener(UWidget* InWidget);

private:

	void DelayUIClear();

	void PrintDebugPrune(const TArrayView<FDC_WidgetBoundsUI>& InContainer, const FBox2D& InViewportRect) const;

public:

	/**
	 * @brief Size multiplier for the onscreen bounding box the Evasion should use to account for the evasion.
	 * @note This can be suplimented with a ScreenBoundsSizeAdjustment to do a fixed adjustment in pixels.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera", meta = (AllowPreserveRatio))
	FVector2D ScreenBoundsSizeMultiplier = FVector2D{1, 1};

	/** @brief The duration it will take reach the target offset. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	double OffsetCorrectionTime = 0.5;

	/** @brief Widget classes to ignore, including subclasses. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera", meta = (BlueprintBaseOnly, DisallowCreateNew))
	TSet<TSubclassOf<UWidget>> WidgetIgnoreFilter{};

	/**
	 * @brief Affects the magnitude of the final distance offset.
	 * Using square length.
	 * @note This can be updater to use a curve.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	double OffsetCorrectionMultiplyer = 1.0;

	/** @brief The time that the modifier waits at a target offset opsition before returning to initial position. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	double CorrectionHoldTime = 0.5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	double DelayUIClearTime = 0.5;
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	uint8 bRepeatUIClear : 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	uint8 bConsiderTopLevelWidgetOnly : 1;

protected:

	/**
	 * @brief Container holding the bounds of the onscreen widgetbounds.
	 * This is also used when displaying debug info and drawing.
	 * Should not add anything in this manually. Currently exposed for debugging and inspecting values in editor.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	TArray<FDC_WidgetBoundsUI> WidgetRects;

	UPROPERTY(Transient)
	FBox ViewTargetBounds;

	UPROPERTY(Transient)
	FBox2D ViewTargetScreenBounds;
	FDC_FollowerVector RequiredUIOffset;
	double HoldTime = 0;

	UPROPERTY(Transient)
	FIntPoint PreviousViewportSize;

	FDelegateHandle WidgetAddedHandle;
	FDelegateHandle WidgetRemovedHandle;
	FDelegateHandle ViewportResizeHandle;
	FTSTicker::FDelegateHandle RepeatingUIClearHandle;
	UWidget::FOnWidgetStateBroadcast::FDelegate WidgetStateChangedHandle;
	FDelegateHandle PropertyChangedHandle;

	UPROPERTY(Transient)
	TMap<TWeakObjectPtr<UWidget>, FDC_TrackedWidgetState> TrackedWidget;

	double DelayGrowthWait = 0;
	double ScaleAtZero = 0;

private:

	struct FDC_ScreenDebugOverlaps
	{
		TArray<FVector2D> OverlapDir;
		TArray<FVector2D> OverlapPoint;
		FVector2D Center;
		FVector2D OffsetDirection;
		FVector2D OffsetCorrection;
		FVector2D Offset;
		FVector WorldOffsetTarget;
		bool bIsOverlappingUI;

		void Reset()
		{
			OverlapDir.Empty();
			OverlapPoint.Empty();

			Center = FVector2D::ZeroVector;
			OffsetDirection = FVector2D::ZeroVector;
			OffsetCorrection = FVector2D::ZeroVector;
			Offset = FVector2D::ZeroVector;
			WorldOffsetTarget = FVector::ZeroVector;

			bIsOverlappingUI = false;
		}
	} ScreenDebugOverlaps;
};
