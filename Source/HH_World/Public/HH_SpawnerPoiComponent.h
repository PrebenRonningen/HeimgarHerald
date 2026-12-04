// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "Components/GameFrameworkComponent.h"
#include "HH_SpawnerPoiComponent.generated.h"

UCLASS(Blueprintable, BlueprintType)
class HH_WORLD_API UHH_SpawnerPoiComponent : public UGameFrameworkComponent
{
	GENERATED_BODY()

protected:

	// ToDo: Add Gated Event Flags 
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "POI|Pickup")
	int SpawnGateFlags = -1;

public:

	UFUNCTION(BlueprintCallable, Category = "POI|Pickup")
	void NotifyFound();

	void ForceSpawn();

protected:

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:

	void Spawn();

};
