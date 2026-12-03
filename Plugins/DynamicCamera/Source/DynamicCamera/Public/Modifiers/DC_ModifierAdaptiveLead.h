// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "DC_Modifier.h"
#include "DC_ModifierAdaptiveLead.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "DC Adaptive-Lead Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierAdaptiveLeadSettings
{
	GENERATED_BODY();

public:

	/** If FloatCurve should be used for interpolating Velocity/Offset. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Velocity Offset")
	bool bUseOffsetCurve = false;

	/** Velocity offset scale factor. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Velocity Offset", meta = (AllowPreserveRatio))
	FVector VelocityOffsetScaleFactor = FVector::OneVector;

	/** Velocity : Scale fact (If not using curve). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Velocity Offset", meta = (EditCondition = "!bUseOffsetCurve", EditConditionHides))
	double LinearVelocityScaleFactor = 1.0;

	/** X - Axis: Velocity m / s | Y - Axis : Offset in the Velocity Direction(Meters). */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Velocity Offset", meta = (EditCondition = "bUseOffsetCurve", EditConditionHides))
	FRuntimeFloatCurve VelocityOffsetCurve;

	/** If FloatCurve should be used for interpolating Velocity/Interp-Speed. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Interpolation")
	bool bUseInterpolationCurve = false;

	/** Interpolation Speed scale factor. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Interpolation")
	double InterpSpeedScale = 1.0;

	/** X-Axis: Velocity m/s | Y-Axis: Interpolation speed. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Interpolation", meta = (EditCondition = "bUseInterpolationCurve", EditConditionHides))
	FRuntimeFloatCurve InterpSpeedCurve;

	inline FVector GetTargetOffset() const
	{
		return TargetVelocityOffset;
	}

	inline void SetTargetOffset(const FVector& InTarget)
	{
		TargetVelocityOffset = InTarget;
	}

	inline FVector GetCurrentOffset()const
	{
		return CurrentVelocityOffset;
	}

	inline void SetCurrentOffset(const FVector& InCurrent)
	{
		CurrentVelocityOffset = InCurrent;
	}

private:

	/** The Target offset we are interpolating to. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	FVector TargetVelocityOffset = FVector::ZeroVector;
	/** The Current velocity offset. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	FVector CurrentVelocityOffset = FVector::ZeroVector;

};

struct FDC_VelocityData;

UCLASS(HideDropdown, meta = (DisplayName = "Adaptive-Lead Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierAdaptiveLead : public UDC_Modifier
{
	GENERATED_BODY()
public:

	UDC_ModifierAdaptiveLead(const FObjectInitializer& ObjectInitializer);

	virtual void EnableModifier() override;
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

private:

	bool GetViewTargetVelocity(FDC_VelocityData& InOutVelocityData);

	void UpdateTargetOnEnable();

protected:

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierAdaptiveLeadSettings Settings{};

private:

	TOptional<FVector> PreviousLocation{};

	FVector PreviousTargetcation{};

};
