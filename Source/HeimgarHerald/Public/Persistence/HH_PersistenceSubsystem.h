// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Persistence/HH_SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Templates/SubclassOf.h"
#include "HH_PersistenceSubsystem.generated.h"

UCLASS()
class HH_API UHH_PersistenceSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintReadWrite, Category = "Persistence Subsystem")
	TSubclassOf<UHH_SaveGame> DefaultSaveGameClass;

	UPROPERTY(BlueprintReadOnly, Category = "Persistence Subsystem")
	TObjectPtr<UHH_SaveGame> CurrentlyLoadedSaveGame;

	//~ Begin USubsystem interface
	virtual bool ShouldCreateSubsystem(UObject* Outer) const override;
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	//~ End USubsystem interface
};
