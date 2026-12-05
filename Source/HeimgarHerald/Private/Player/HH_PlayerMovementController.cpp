// Copyright Meteor Games. All Rights Reserved.

#include "Player/HH_PlayerMovementController.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "Framework/HH_Character.h"
#include "HeimgarHeraldLogs.h"

#include "InputAction.h"
#include "InterchangeResult.h"

UHH_PlayerMovementController::UHH_PlayerMovementController()
{
}

void UHH_PlayerMovementController::BeginPlay()
{
	Super::BeginPlay();
}

void UHH_PlayerMovementController::TickMoveInput(const FInputActionValue& InValue)
{
	FVector2D MovementVector = InValue.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->TickMove(MovementVector.X, MovementVector.Y);
}

void UHH_PlayerMovementController::TickLookInput(const FInputActionValue& InValue)
{
	const FVector2D LookAxisVector = InValue.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->TickLook(LookAxisVector.X, LookAxisVector.Y);
}

void UHH_PlayerMovementController::TickLeanInput(const FInputActionValue& InValue)
{
	const FVector2D Value = InValue.Get<FVector2D>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickLean(Value.X, Value.Y);
}

void UHH_PlayerMovementController::TickSneakInput(const FInputActionValue& InValue)
{
	const float Value = InValue.Get<float>();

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
	const float Value = InValue.Get<float>();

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
	UE_CLOG(InValue.IsNonZero(), LogHH, Warning, TEXT("Tick Crouch Input Value != 0, %.2f"), InValue.Get<float>());
	if (!InValue.IsNonZero()) return;

	const float Value = InValue.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;

	PossessedCharacter->TickCrouch(Value);
}

void UHH_PlayerMovementController::EndCrouchInput(const FInputActionValue& InValue)
{
	UE_CLOG(InValue.IsNonZero(), LogHH, Warning, TEXT("End Crouch Input Value != 0, %.2f"), InValue.Get<float>());

	if (InValue.IsNonZero()) return;

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->EndCrouch();
}

void UHH_PlayerMovementController::TickJumpInput(const FInputActionValue& InValue)
{
	float Value = InValue.Get<float>();

	AHH_Character* PossessedCharacter = Cast<AHH_Character>(PossessedPawn);
	if (!IsValid(PossessedCharacter)) return;
	
	PossessedCharacter->TickJump();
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
	if (!IsValid(InEnhancedInputComponent)) return false;

	// Moving
	InEnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickMoveInput);

	// Look
	InEnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickLookInput);

	// Lean
	InEnhancedInputComponent->BindAction(LeanAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickLeanInput);

	// Sneak
	InEnhancedInputComponent->BindAction(SneakAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickSneakInput);
	InEnhancedInputComponent->BindAction(SneakAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndSneakInput);

	// Run
	InEnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickRunInput);
	InEnhancedInputComponent->BindAction(RunAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndRunInput);

	// Jumping
	InEnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickJumpInput);
	InEnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndJumpInput);

	// Crouch
	InEnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Triggered, this, &UHH_PlayerMovementController::TickCrouchInput);
	InEnhancedInputComponent->BindAction(CrouchAction, ETriggerEvent::Completed, this, &UHH_PlayerMovementController::EndCrouchInput);

	return bSetupSucceeded;
}
