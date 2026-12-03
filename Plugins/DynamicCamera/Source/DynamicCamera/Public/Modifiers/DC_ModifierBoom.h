// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "UObject/ObjectMacros.h"

#include "Data/DC_Enums.h"

#include "DC_Modifier.h"
#include "DC_ModifierBoom.generated.h"

enum class EDC_InterpolationType : uint8;

USTRUCT(BlueprintType, meta = (DisplayName = "DC Boom Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierBoomSettings
{
	GENERATED_BODY();

	/** The Direction the Boom will translate the View. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FRotator Direction = FRotator::ZeroRotator;

	/** The Distanse the Boom will attempt to keep the View from the previous Modifier Location. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	double TargetDistance = 0.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	bool bUseInterpolation = false;

	/** Value used to modify the Curve evaluation. Each EDC_InterpolationType may use it different, designated tooltips will come shortly. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "bUseInterpolation", EditConditionHides))
	double InterpolationModifier = 2.0;

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "bUseInterpolation", EditConditionHides, ValidEnumValues = "None, Lerp, Rate, Duration"))
	EDC_InterpolationType InterpolationType = EDC_InterpolationType::Lerp;

	/** Should the assigned Curve be used for Interpolation. Interpolation will work without a Curve. Assigning a Curve gives more controll of the Interpolation. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "(bUseInterpolation && (InterpolationType != EDC_InterpolationType::None))", EditConditionHides))
	bool bUseInterpolationCurve = false;

	/**
	 * Curve to inform Interpolation. See EDC_InterpolationType for more information on how the Curve data is used and interpreted.
	 *
	 * @todo Add per Type Explanation to EDC_InterpolationType.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "(bUseInterpolation && (InterpolationType != EDC_InterpolationType::None) && bUseInterpolationCurve)", EditConditionHides))
	FRuntimeFloatCurve InterpolationCurve{};

	/** The position at which the boom stretches away from in the set Direction. */
	UPROPERTY(EditInstanceOnly, BlueprintReadOnly, Category = "Dynamic Camera")
	FVector BaseLocation = FVector::ZeroVector;

	/** The position at which the boom extends to from in View-Location. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera")
	FVector HeadLocation = FVector::ZeroVector;

private:

	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	double CurrentDistance = 0.0;

	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	double InitialDistance = 0.0;

public:

	void SetCurrentDistance(double InDistance) { CurrentDistance = InDistance; }

	double GetCurrentDistance() const { return CurrentDistance; }

	void SetInitialDistance(double InDistance) { InitialDistance = InDistance; }

	double GetInitialDistance() const { return InitialDistance; }

	bool HasReachedTarget() const { return FMath::IsNearlyEqual(TargetDistance, CurrentDistance); }

};

UCLASS(HideDropdown, meta = (DisplayName = "Boom Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierBoom : public UDC_Modifier
{
	GENERATED_BODY()

public:

	UDC_ModifierBoom(const FObjectInitializer& ObjectInitializer);

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;
	virtual void AddedToCamera(APlayerCameraManager* Camera) override;

public:

#pragma region Setters & Getters

#pragma region Setters

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetDirection(const FRotator& InDitection);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetTargetDistance(double InTargetDistance);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetCurrentDistance(double InCurrentDistance, bool InIsTarget = false);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetUseInterpolation(bool InUseInterpolation);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationModifier(double InInterpolationModifier);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationType(const EDC_InterpolationType& InInterpolationType);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetUseInterpolationCurve(bool InUseInterpolationCurve);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetInterpolationCurve(const FRuntimeFloatCurve& InInterpolationCurve);

#pragma endregion Setters

#pragma region Getters

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Direction"))
	FRotator GetDirection() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Target"))
	double GetTargetDistance() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Current"))
	double GetCurrentDistance() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Initial"))
	double GetInitialDistance() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Is Using Interpolation"))
	bool IsUseingInterpolation() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Modifier"))
	double GetInterpolationModifier() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Type"))
	EDC_InterpolationType GetInterpolationType() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Using Curve Interpolation"))
	bool IsUsingInterpolationCurve() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Interpolation Curve"))
	const FRuntimeFloatCurve& GetInterpolationCurve() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Base Location"))
	const FVector GetBaseLocation() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Head Location"))
	const FVector GetHeadLocation() const;

#pragma endregion Getters

#pragma endregion Setters & Getters

protected:

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierBoomSettings Settings{};

	double ElapsedTime = 0.0;
};
