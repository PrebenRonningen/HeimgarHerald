// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_PlayerController.h"

#include "Components/ControllerComponent.h"
#include "Components/GameFrameworkComponentManager.h"

AHH_PlayerController::AHH_PlayerController(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AHH_PlayerController::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void AHH_PlayerController::BeginPlay()
{
	Super::BeginPlay();

}

void AHH_PlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	Super::EndPlay(EndPlayReason);
}

void AHH_PlayerController::ReceivedPlayer()
{
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, UGameFrameworkComponentManager::NAME_GameActorReady);

	Super::ReceivedPlayer();

	TInlineComponentArray<UControllerComponent*> ModularComponents(this);
	for (UControllerComponent* Component : ModularComponents)
	{
		if (!IsValid(Component)) continue;

		Component->ReceivedPlayer();
	}
}

void AHH_PlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);

	TInlineComponentArray<UControllerComponent*> ModularComponents(this);
	for (UControllerComponent* Component : ModularComponents)
	{
		if (!IsValid(Component)) continue;

		Component->PlayerTick(DeltaTime);
	}
}
