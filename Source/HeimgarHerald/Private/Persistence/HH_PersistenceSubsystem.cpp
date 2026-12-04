// Copyright Meteor Games. All Rights Reserved.

#include "Persistence/HH_PersistenceSubsystem.h"

bool UHH_PersistenceSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return Super::ShouldCreateSubsystem(Outer) && !IsRunningCommandlet();
}

void UHH_PersistenceSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
}
