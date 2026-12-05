// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_Character.h"

#include "Components/GameFrameworkComponentManager.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

// Lifted from First PErson Template
AHH_Character::AHH_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(55.f, 96.0f);

	// Create the first person mesh that will be viewed only by this character's owner
	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName("NoCollision"));
	
	// Create the Camera Component	
	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, FName("head"));
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(12.628817, 13.543427, 0), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	// configure the character comps
	GetMesh()->SetOwnerNoSee(true);
	GetMesh()->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	GetCapsuleComponent()->SetCapsuleSize(34.0f, 96.0f);

	// Configure character movement
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;
	GetCharacterMovement()->AirControl = 0.5f;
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

	AddMovementInput(GetActorRightVector(), InRight);
	AddMovementInput(GetActorForwardVector(), InForward);
}

void AHH_Character::TickLook(double InYaw, double InPitch)
{
	AController* CharacterController = GetController();
	if (!IsValid(CharacterController)) return;

	AddControllerYawInput(InYaw);
	AddControllerPitchInput(InPitch);
}

void AHH_Character::TickLean(double InRight, double InForward)
{
}

void AHH_Character::TickSneak(double InValue)
{
}

void AHH_Character::EndSneak()
{
}

void AHH_Character::TickRun(double InValue)
{
}

void AHH_Character::EndRun()
{
}

void AHH_Character::TickCrouch(double InValue)
{
	Crouch();
}

void AHH_Character::EndCrouch()
{
	UnCrouch();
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
