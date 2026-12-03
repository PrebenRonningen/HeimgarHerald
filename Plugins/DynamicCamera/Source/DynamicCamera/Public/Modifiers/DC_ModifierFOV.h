// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/DC_Enums.h"

#include "DC_Modifier.h"
#include "DC_ModifierFOV.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "DC FOV Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierFOVSettings
{
	GENERATED_BODY()

	void SetCurrentFOV(double InFOV)
	{
		CurrentFOV = InFOV;
	}

	double GetCurrentFOV() const
	{
		return CurrentFOV;
	}
	void SetInitialFOV(double InFOV) { InitialFOV = InFOV; }
	double GetInitialFOV() const { return InitialFOV; }
	bool HasReachedTarget() const { return FMath::IsNearlyEqual(TargetFOV, CurrentFOV); }

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (Units = "Degrees"))
	double TargetFOV = 90.0;
	double VFOV = 90.0;
	double HFOV = 90.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	bool bUseInterpolation = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "bUseInterpolation", EditConditionHides, Tooltip = "Value used to modify the Curve evaluation. Each EDC_InterpolationType may use it different, designated tooltips will come shortly."))
	double InterpolationModifier = 2.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "bUseInterpolation", EditConditionHides, ValidEnumValues = "None, Lerp, Rate, Duration"))
	EDC_InterpolationType InterpolationType = EDC_InterpolationType::Lerp;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "bUseInterpolation && (InterpolationType != EDC_InterpolationType::None)", EditConditionHides, Tooltip = "Should the assigned Curve be used for Interpolation. Interpolation will work without a Curve. Assigning a Curve gives more controll of the Interpolation."))
	bool bIsUsingInterpolationCurve = false;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera|Interpolation", meta = (EditCondition = "(bUseInterpolation && (InterpolationType != EDC_InterpolationType::None) && bIsUsingInterpolationCurve)", EditConditionHides, Tooltip = "Curve to inform Interpolation. See EDC_InterpolationType for more information on how the Curve data is used and interpreted ~~ToDo: Add per Type Explanation to EDC_InterpolationType~~."))
	FRuntimeFloatCurve InterpolationCurve{};

private:

	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	double CurrentFOV = 90.0;
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	double InitialFOV = 90.0;
};

UCLASS(HideDropdown, meta = (DisplayName = "Field-of-View Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierFOV : public UDC_Modifier
{
	GENERATED_BODY()

public:

	UDC_ModifierFOV(const FObjectInitializer& ObjectInitializer);

	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	virtual void AddedToCamera(APlayerCameraManager* Camera) override;

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

public:

#pragma region Setters & Getters

#pragma region Setters

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetTargetFOV(double InTargetFOV);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetCurrentFOV(double InFOV, bool InIsTarget = false);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetUseInterpolation(bool InUseInterpolation);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationModifier(double InInterpolationModifier);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetUseInterpolationCurve(bool InUseInterpolationCurve);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationCurve(const FRuntimeFloatCurve& InInterpolationCurve);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationType(const EDC_InterpolationType& InInterpolationType);

#pragma endregion Setters

#pragma region Getters

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Target"))
	double GetTargetFOV() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Current"))
	double GetCurrentFOV() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Initial"))
	double GetInitialFOV() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Is Interpolating"))
	bool IsUseingInterpolation() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Modifier"))
	double GetInterpolationModifier() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Type"))
	EDC_InterpolationType GetInterpolationType() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Is Using Curve"))
	bool IsUsingInterpolationCurve() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Curve"))
	const FRuntimeFloatCurve& GetInterpolationCurve() const;

#pragma endregion Getters

#pragma endregion Setters & Getters

protected:

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierFOVSettings Settings{};

	double ElapsedTime = 0.0;
};
