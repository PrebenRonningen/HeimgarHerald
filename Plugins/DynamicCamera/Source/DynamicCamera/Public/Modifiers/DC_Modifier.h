// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "DC_BaseModifier.h"
#include "DC_Modifier.generated.h"

/**
 * @class   UDC_Modifier DC_Modifier.h "Modifiers/DC_Modifier.h"
 * @brief   DC_Modifier the Dynamic Camera's plank slate base Camera Modifier class that is intended to be extended by either C++ or Blueprint for custombe Camera Modifier behaviour.
 */
UCLASS(HideDropdown, BlueprintType, Blueprintable, meta = (DisplayName = "DC Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_Modifier : public UDC_BaseModifier
{
	GENERATED_BODY()

public:

	UDC_Modifier(const FObjectInitializer& ObjectInitializer);

	virtual void DisableModifier(bool bImmediate) override;
	virtual void EnableModifier() override;

	UFUNCTION(BlueprintCallable, DisplayName="ToggleModifier", Category="Dynamic Camera")
	void ToggleCameraModifier();
	
protected:

	UFUNCTION(BlueprintCallable, CallInEditor, Category="Dynamic Camera")
	void ReTriggerModifier();

	UPROPERTY(EditAnywhere, Category = Debug, meta = (DisplayAfter = "bDebug"))
	bool bDebugDraw = false;
};
