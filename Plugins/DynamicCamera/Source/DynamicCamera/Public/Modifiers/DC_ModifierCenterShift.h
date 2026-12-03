// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "DC_Modifier.h"
#include "DC_ModifierCenterShift.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "DC Center-Shift Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierCenterShiftSettings
{
	GENERATED_BODY()

	UPROPERTY(EditInstanceOnly, DisplayName = "Center Shift", Category = "Dynamic Camera", meta = (AllowPreserveRatio, UIMin = -1, UIMax = 1))
	FVector2D OffCenterProjectionOffset = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, DisplayName = "Center Shift - Pixel", Category = "Dynamic Camera")
	FVector2D CenterShift = FVector2D::ZeroVector;

	UPROPERTY(VisibleAnywhere, DisplayName = "AspectRatio", Category = "Dynamic Camera")
	double AspectRatio = 0;

	UPROPERTY(VisibleAnywhere, DisplayName = "Viewport Resolution - Pixel", Category = "Dynamic Camera")
	FIntPoint ViewportResolutionPixels = FIntPoint::ZeroValue;

	UPROPERTY(VisibleAnywhere, DisplayName = "Window Resolution - Pixel", Category = "Dynamic Camera")
	FIntPoint WindowResolutionPixels = FIntPoint::ZeroValue;

};

/** Shifts the Center of the Screen in the given XY-Axis direction proportional to the screen dimentions. */
UCLASS(HideDropdown, meta = (DisplayName = "Center-Shift Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierCenterShift : public UDC_Modifier
{
	GENERATED_BODY()

public:

	UDC_ModifierCenterShift(const FObjectInitializer& ObjectInitializer);
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

protected:

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

public:

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera")
	void SetScreenCenterShift(const FVector2D& InScreenCenterShift);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Screen Center Offset"))
	FVector2D GetScreenCenterShift() const;

protected:

	void OnViewportResize(class FViewport* InViewport, uint32 InValue);

	UFUNCTION(Category = "Dynamic Camera")
	void CalculateResolutionInfo();

protected:

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierCenterShiftSettings Settings{};

};
