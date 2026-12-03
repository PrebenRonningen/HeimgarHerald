// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameMode.h"
#include "HH_GameMode.generated.h"

/**
 * 
 */
UCLASS(BlueprintType, Blueprintable)
class HH_API AHH_GameMode : public AGameMode
{
	GENERATED_BODY()

public:

	AHH_GameMode(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

};
