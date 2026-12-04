// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/SaveGame.h"
#include "HH_SaveGame.generated.h"

/**
 * 
 */
UCLASS()
class HH_API UHH_SaveGame : public USaveGame
{
	GENERATED_BODY()

public:

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Save Game")
	int32 SchemaVersion = -1;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Save Game")
	FDateTime DateCreated{};

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Save Game")
	FDateTime DateModified{};
};
