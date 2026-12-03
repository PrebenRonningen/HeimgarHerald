// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "HH_HUD.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class HH_API AHH_HUD : public AHUD
{
	GENERATED_BODY()

public:
	
	AHH_HUD(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());
};
