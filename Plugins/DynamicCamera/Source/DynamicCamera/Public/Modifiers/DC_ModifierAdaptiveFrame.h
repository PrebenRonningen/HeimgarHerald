// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/DC_Follower.h"

#include "DC_Modifier.h"
#include "Data/DC_DataTypes.h"
#include "DC_ModifierAdaptiveFrame.generated.h"

enum EDC_FrustumUpdateReason : uint8;

struct FFramingFrustumData;

UCLASS(HideDropdown, meta = (DisplayName = "DC Adaptive-Frame Modifier", Category = "Dynamic Camera", ShortTooltop = "ToDo:"))
class DYNAMICCAMERA_API UDC_ModifierAdaptiveFrame : public UDC_Modifier
{
	GENERATED_BODY()

public:

	UDC_ModifierAdaptiveFrame(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

	/** true = Exploration mode (continuous FOV/distance solve); false = Combat mode (constant push). Set by BP after AddManualFrameTarget/ClearManualFrameTarget. */
	UPROPERTY(BlueprintReadWrite, Category = "Dynamic Camera")
	bool bCameraModeFocus = false;

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;
	static FBoxSphereBounds ComputeTargetBoundingBox(const AActor* TargetActor, double BoundsPadding);

	virtual void WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;
	virtual void ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

private:

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void AddManualFrameTarget(const FDC_FrameTarget& InNewTargetConfig);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void ClearManualFrameTarget();

#if WITH_EDITOR
	void GetFrustumSizeAtDistance(float InFOV, float InDistance, float InAspectRatio, FVector2D& OutSize) const;
	void DebugDrawFrustum(const FMinimalViewInfo& InPOV, const FMatrix& InViewProjMatrix, const double InNearClipPlane, const double InFarClipPlane) const;
#endif

	static bool IsFrustumUpdateRequired(const FFramingFrustumData& InFrustumData, const FMinimalViewInfo& InPOV, EDC_FrustumUpdateReason& OutUpdateReason);

	static void UpdateFrustum(const EDC_FrustumUpdateReason& InUpdateReason, const FMinimalViewInfo& InPOV, const UWorld* InWorld, double InFarClipPlane, FFramingFrustumData& OutFrustumData);

	bool CalculateTargetsFramable(const FMatrix& InViewProjectionMatrix, const FVector& InFramingTargetLocation, const FVector& InViewTargetLocation, const double InWeight = 0.5, const double InIsTargetValid = true, const double InFrustumTargetScale = 1.0, const double InFrustumViewScale = 1.0) const;
	bool TargetInFrustum(const FMatrix& InViewProjectionMatrix, const FVector& InTargetLocation, const double InFrustumScale = 1.0) const;

	/**
	 * Exploration-mode solver (closed-form, runs every frame). Player-priority, in one pass:
	 * 1) Caps the weighted XY pan so the ViewTarget can never leave the WIDEST achievable frustum
	 *    (base FOV + FOVPushed, pulled back DistancePushed) - the player stays in frame by construction.
	 * 2) Reports whether the FrameTarget fits that widest frustum at the capped pan, evaluated at the
	 *    entry and exit margin scales (drives the engage-hysteresis in ModifyCamera).
	 * 3) Solves the single coupled push factor U in [-2, +1] containing player + target at the capped pan
	 *    (FOV delta = U * FOVPushed, distance delta = U * DistancePushed) - out when far, in when close.
	 */
	void SolveExplorationFrame(const FVector& ViewLocation, const double FOV, const double DesiredPan, const FVector& TargetDirection, const FVector2D& EntryMarginScale, const FVector2D& ExitMarginScale, FVector& OutPanTarget, double& OutU,bool& OutTargetFitsInner, bool& OutTargetFitsEntry, bool& OutTargetFitsExit) const;

	void DrawFrustumFootprint(const FFramingFrustumData& InFrustum, const FVector2D& InNDCScale, const FColor& Color, float Thickness) const;

protected:
	
	UPROPERTY()
	TArray<FDC_FrameTarget> DynamicFrameTargets{};

	UPROPERTY()
	FDC_FrameTarget ManualFrameTarget{};

	/** ViewTarget (player) framing bounds, captured alongside the FrameTarget's in AddManualFrameTarget. Used by the Exploration solve. */
	FBoxSphereBounds ViewTargetBounds{ForceInit};

	/** The time it takes move the frame the Target */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (Units = "Seconds"))
	double FrameTargetDuration = 1.0;

	/** The time it takes to return the frame back to the ViewTarget */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (Units = "Seconds"))
	double FrameReturnDuration = 0.5;

	/** How much to adjust the FOV by when framing a target */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (Units = "Degrees"))
	double FOVPushed = 10;

	/** How far back to push the camera from its original position when framing a target*/
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	double DistancePushed = 20000;

	/** Frustum Far-Plane distance, Not render clip plane, used to determin if something is in the frustum and should be considerd for framing. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera")
	double FarClipPlane = 300000.0;

	/** Exploration only: world-unit padding added around ViewTarget's bounds before solving the fit (breathing room). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	double BoundsPaddingVT = 0.0;

	/** Exploration only: world-unit padding added around FrameTarget's bounds before solving the fit (breathing room). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	double BoundsPaddingFT = 0.0;

	/**
	 * Exploration only: safe-area fraction of the frame the solve may fill. 1.0 fits the pair exactly to
	 * the frame edges (tightest crop - subjects ride the border and transients push them out); lower values
	 * keep both subjects within the central fraction of the screen.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ClampMin = 0.01, ClampMax = 1.0))
	FVector2D FrameFillFraction{0.75};

	/**
	 * Exploration only: maximum pull-in below base, as a multiple of FOVPushed/DistancePushed.
	 * The camera-modes spec says 2.0; lower it for gentler close-ups, 0 disables pull-in entirely.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ClampMin = 0.0, UIMax = 3.0))
	double PullInScale = 2.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ClampMin = -1.0, ClampMax = 1.0))
	FVector2D FramingBiasOffset = FVector2D::ZeroVector;

	void ReturnOffsets();
	
private:

	FDC_FollowerVector TrackedFrameOffset{};
	FDC_FollowerDouble TrackedFovOffset{};
	FDC_FollowerDouble TrackedDistanceOffset{};

	EDC_FrustumUpdateReason UpdateReason{};
	FFramingFrustumData FrustumData{};
	FMinimalViewInfo OriginalMVI;
};
