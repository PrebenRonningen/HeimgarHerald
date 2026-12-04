// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_Character.h"

#include "Components/GameFrameworkComponentManager.h"

AHH_Character::AHH_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = true;
}

void AHH_Character::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void AHH_Character::BeginPlay()
{
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, UGameFrameworkComponentManager::NAME_GameActorReady);

	Super::BeginPlay();
}

void AHH_Character::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	Super::EndPlay(EndPlayReason);
}

void AHH_Character::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
}

void AHH_Character::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);
}

void AHH_Character::TickMove(double InRight, double InForward)
{
	AController* CharacterController = GetController();
	if (!IsValid(CharacterController)) return;

	AddMovementInput(GetActorRightVector(), Right);
	AddMovementInput(GetActorForwardVector(), Forward);
}

void AHH_Character::TickLook(double InYaw, double InPitch)
{
	AController* CharacterController = GetController();
	if (!IsValid(CharacterController)) return;

	AddControllerYawInput(Yaw);
	AddControllerPitchInput(Pitch);
}

void AHH_Character::TickLean(double InRight)
{
}

void AHH_Character::TickSneak()
{
}

void AHH_Character::EndSneak()
{
}

void AHH_Character::TickRun()
{
}

void AHH_Character::EndRun()
{
}

void AHH_Character::TickCrouch()
{
}

void AHH_Character::EndCrouch()
{
}

void AHH_Character::TickJump()
{
	// pass Jump to the character
	Jump();
}

void AHH_Character::EndJump()
{
	// pass StopJumping to the character
	StopJumping();
}
