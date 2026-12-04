// Copyright Meteor Games. All Rights Reserved.

#include "Player/HH_PlayerMovementController.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "Framework/HH_Character.h"

UHH_PlayerMovementController::UHH_PlayerMovementController()
{
}

void UHH_PlayerMovementController::BeginPlay()
{
	Super::BeginPlay();
}

void UHH_PlayerMovementController::TickMoveInput(const FInputActionValue& InValue)
{
	FVector2D MovementVector = Value.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->TickMove(LookAxisVector.X, LookAxisVector.Y);
}

void UHH_PlayerMovementController::TickLookInput(const FInputActionValue& InValue)
{
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->TickLook(LookAxisVector.X, LookAxisVector.Y);
}

void UHH_PlayerMovementController::TickLeanInput(const FInputActionValue& InValue)
{
	FVector2D Value = Value.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickLean(Value);
}

void UHH_PlayerMovementController::TickSneakInput(const FInputActionValue& InValue)
{
	float Value = Value.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickSneak(Value);
}

void UHH_PlayerMovementController::EndSneakInput(const FInputActionValue& InValue)
{
	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->EndSneak();
}

void UHH_PlayerMovementController::TickRunInput(const FInputActionValue& InValue)
{
	float Value = Value.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickRun(Value);
}

void UHH_PlayerMovementController::EndRunInput(const FInputActionValue& InValue)
{
	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->EndRun();
}

void UHH_PlayerMovementController::TickCrouchInput(const FInputActionValue& InValue)
{
	float Value = Value.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickCrouch(Value);
}

void UHH_PlayerMovementController::EndCrouchInput(const FInputActionValue& InValue)
{
	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->EndCrouch();
}

void UHH_PlayerMovementController::TickJumpInput(const FInputActionValue& InValue)
{
	float Value = Value.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickJump(Value);
}

void UHH_PlayerMovementController::EndJumpInput(const FInputActionValue& InValue)
{
	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->EndJump();
}


void UHH_PlayerMovementController::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	Super::PossessedPawnChanged(OldPawn, NewPawn);
}

void UHH_PlayerMovementController::NewPawnAssigned(APawn* NewPawn)
{
	Super::NewPawnAssigned(NewPawn);
}

bool UHH_PlayerMovementController::SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent)
{
	bool bSetupSucceeded = Super::SetupEnhancedInputComponent(InEnhancedInputComponent);

	// Set up action bindings
	UE_CLOG(!IsValid(InEnhancedInputComponent), LogFirstPersonTemplate, Error, TEXT("'%s' Failed to find an Enhanced Input Component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	if (!IsValid(InEnhancedInputComponent)) return false;

	// Moving
	InEnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::MoveInput);

	// Look
	InEnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::LookInput);

	// Lean
	InEnhancedInputComponent->BindAction(LeanAction, ETriggerEvent::Started, this, &UHH_PlayerMovementController::TickLeanInput);

	// Sneak
	InEnhancedInputComponent->BindAction(SneakAction, ETriggerEvent::Started, this, &UHH_PlayerMovementController::TickSneakInput);
	InEnhancedInputComponent->BindAction(SneakAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndSneakInput);

	// Run
	InEnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Started, this, &UHH_PlayerMovementController::TickRunInput);
	InEnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndRunInput);

	// Jumping
	InEnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &UHH_PlayerMovementController::TickCrouchInput);
	InEnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndCrouchInput);

	// Crouch
	InEnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Started, this, &UHH_PlayerMovementController::TickJumpInput);
	InEnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndJumpInput);

	return bSetupSucceeded;
}
