// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_PlayerController.h"

#include "Components/ControllerComponent.h"
#include "Components/GameFrameworkComponentManager.h"
#include "EnhancedInputSubsystems.h"
#include "InputMappingContext.h"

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

void AHH_PlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// Only add IMCs for local player controllers
	if (!IsLocalPlayerController()) return;

	// Add Input Mapping Context
	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!IsValid(LocalPlayer)) return;

	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!IsValid(Subsystem)) return;

	for (UInputMappingContext* MappingContext : DefaultMappingContexts)
	{
		Subsystem->AddMappingContext(MappingContext, 0);
	}
}
