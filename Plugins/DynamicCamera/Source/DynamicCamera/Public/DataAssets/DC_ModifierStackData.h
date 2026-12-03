// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameplayTagContainer.h"

#include "Engine/DataAsset.h"
#include "DC_ModifierStackData.generated.h"

class UDC_Modifier;

UCLASS(BlueprintType, meta = (DisplayName = "DC Modifier Stack Data", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierStackData : public UDataAsset
{
	GENERATED_BODY()

public:

	UDC_ModifierStackData(const FObjectInitializer& ObjectInitializer);

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FGameplayTagContainer ModifierStackGameplayTags;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Dynamic Camera|Modifiers", meta = (ShowInnerProperties))
	TArray<UDC_Modifier*> ModifierStack;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Dynamic Camera|PostProcess", meta = (ShowInnerProperties))
	TArray<UDC_Modifier*> PostProcessingStack;

	/** Optional CameraShakeDriverClass*/
	UPROPERTY(EditAnywhere, BlueprintReadOnly/*, Instanced*/, Category = "Dynamic Camera|Shake", meta = (ShowInnerProperties))
	TSubclassOf<UCameraModifier_CameraShake> CameraShakeDriverClass;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Instanced, Category = "Dynamic Camera|Shake", meta = (ShowInnerProperties))
	TArray<UCameraShakeBase*> CameraShakePresets;
};
