// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameplayTagContainer.h" 

#include "Engine/DataAsset.h"
#include "DC_PlayerCameraManagerData.generated.h"

UCLASS(meta = (DisplayName = "DC Camera Manager Data", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_PlayerCameraManagerData : public UDataAsset
{
	GENERATED_BODY()

public:

	UDC_PlayerCameraManagerData(const FObjectInitializer& ObjectInitializer);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FGameplayTagContainer CameraManagerGameplayTags;

};
