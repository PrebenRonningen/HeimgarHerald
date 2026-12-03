// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_GameState.h"

#include "Components/GameFrameworkComponentManager.h"
#include "Components/GameStateComponent.h"

AHH_GameState::AHH_GameState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AHH_GameState::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void AHH_GameState::BeginPlay()
{
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, UGameFrameworkComponentManager::NAME_GameActorReady);

	Super::BeginPlay();
}

void AHH_GameState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	Super::EndPlay(EndPlayReason);
}

void AHH_GameState::HandleMatchHasStarted()
{
	Super::HandleMatchHasStarted();

	TInlineComponentArray<UGameStateComponent*> ModularComponents(this);
	for (UGameStateComponent* Component : ModularComponents)
	{
		if (!IsValid(Component)) continue;

		Component->HandleMatchHasStarted();
	}
}
