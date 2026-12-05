// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_Character.h"

#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/GameFrameworkComponentManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "ShaderPrintParameters.h"

// Lifted from First PErson Template
AHH_Character::AHH_Character(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	UCapsuleComponent* CharacterCapsuleComponent = GetCapsuleComponent();
	if (!ensure(IsValid(CharacterCapsuleComponent))) return;

	CharacterCapsuleComponent->InitCapsuleSize(55.f, 96.0f);

	FirstPersonMesh = CreateDefaultSubobject<USkeletalMeshComponent>(TEXT("First Person Mesh"));

	if(!ensure(IsValid(FirstPersonMesh))) return;

	FirstPersonMesh->SetupAttachment(GetMesh());
	FirstPersonMesh->SetOnlyOwnerSee(true);
	FirstPersonMesh->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::FirstPerson;
	FirstPersonMesh->SetCollisionProfileName(FName(TEXT("NoCollision")));

	FirstPersonCameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("First Person Camera"));
	if(!ensure(IsValid(FirstPersonCameraComponent))) return;

	if (!ensure(FirstPersonMesh->DoesSocketExist(HeadSocketName))) return;
	
	FirstPersonCameraComponent->SetupAttachment(FirstPersonMesh, HeadSocketName);
	FirstPersonCameraComponent->SetRelativeLocationAndRotation(FVector(12.628817, 13.543427, 0), FRotator(0.0f, 90.0f, -90.0f));
	FirstPersonCameraComponent->bUsePawnControlRotation = true;
	FirstPersonCameraComponent->bEnableFirstPersonFieldOfView = true;
	FirstPersonCameraComponent->bEnableFirstPersonScale = true;
	FirstPersonCameraComponent->FirstPersonFieldOfView = 70.0f;
	FirstPersonCameraComponent->FirstPersonScale = 0.6f;

	USkeletalMeshComponent* SkeletalMeshComponent = GetMesh();
	if(!ensure(IsValid(SkeletalMeshComponent))) return;
	
	SkeletalMeshComponent->SetOwnerNoSee(true);
	SkeletalMeshComponent->FirstPersonPrimitiveType = EFirstPersonPrimitiveType::WorldSpaceRepresentation;

	CharacterCapsuleComponent->SetCapsuleSize(34.0f, 96.0f);

	UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement();
	if(!ensure(IsValid(CharacterMovementComponent))) return;

	CharacterMovementComponent->AirControl = 0.5f;
	CharacterMovementComponent->BrakingDecelerationFalling = 1500.0f;
	CharacterMovementComponent->bCrouchMaintainsBaseLocation = true;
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
	if (!CanCrouch()) return;

	UCharacterMovementComponent* CharacterMovementComponent = GetCharacterMovement();
	if (!ensure(IsValid(CharacterMovementComponent))) return;
	CharacterMovementComponent->Crouch();

	Crouch();
}

void AHH_Character::EndCrouch()
{
	UnCrouch();
}

void AHH_Character::TickJump()
{
	Jump();
}

void AHH_Character::EndJump()
{
	StopJumping();
}
