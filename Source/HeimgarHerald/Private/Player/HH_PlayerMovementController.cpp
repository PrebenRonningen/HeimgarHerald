// Copyright Meteor Games. All Rights Reserved.

#include "Player/HH_PlayerMovementController.h"

#include "EnhancedInputSubsystems.h"
#include "EnhancedInputComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"

UHH_PlayerMovementController::UHH_PlayerMovementController()
{
}

void UHH_PlayerMovementController::BeginPlay()
{
	Super::BeginPlay();
}

void UHH_PlayerMovementController::TickMoveInput(const FInputActionValue& InValue)
{
	
}

void UHH_PlayerMovementController::TickLookInput(const FInputActionValue& InValue)
{

}

void UHH_PlayerMovementController::TickSneakLookInput(const FInputActionValue& InValue)
{
}

void UHH_PlayerMovementController::TickRunInput(const FInputActionValue& InValue)
{
}

void UHH_PlayerMovementController::TickCrouchInput(const FInputActionValue& InValue)
{
}

void UHH_PlayerMovementController::TickJumpInput(const FInputActionValue& InValue)
{
}

void UHH_PlayerMovementController::TickLeanInput(const FInputActionValue& InValue)
{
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
	if (!IsValid(InEnhancedInputComponent)) return false;

	// Moving
	// EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &ThisClass::TickMovementInput);

	return bSetupSucceeded;
}
