// Copyright Meteor Games. All Rights Reserved.

#include "HH_SpawnerPoiComponent.h"

void UHH_SpawnerPoiComponent::NotifyFound()
{
	if (!HasAuthority()) { return; }

	AActor* Owner = GetOwner();
	if (!ensure(IsValid(Owner))) return;

	Owner->SetActorHiddenInGame(true);
	Owner->SetActorEnableCollision(false);

	SpawnGateFlags |= 0x0001;
}

void UHH_SpawnerPoiComponent::ForceSpawn()
{
	if (!HasAuthority()) { return; }

	Spawn();
}

void UHH_SpawnerPoiComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}

void UHH_SpawnerPoiComponent::Spawn()
{
	AActor* Owner = GetOwner();
	if (!ensure(IsValid(Owner))) return;

	Owner->SetActorHiddenInGame(false);
	Owner->SetActorEnableCollision(true);

	SpawnGateFlags |= 0x0010;
}
