// Copyright Meteor Games. All Rights Reserved.

#include "Player/HH_PlayerInteractionController.h"


UHH_PlayerInteractionController::UHH_PlayerInteractionController()
{
	
}

void UHH_PlayerInteractionController::BeginPlay()
{
	Super::BeginPlay();
}

void UHH_PlayerInteractionController::InteractInput(const FInputActionValue& InValue)
{
}

void UHH_PlayerInteractionController::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	Super::PossessedPawnChanged(OldPawn, NewPawn);
}

void UHH_PlayerInteractionController::NewPawnAssigned(APawn* NewPawn)
{
	Super::NewPawnAssigned(NewPawn);
}

bool UHH_PlayerInteractionController::SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent)
{
	bool bSetupSucceeded = Super::SetupEnhancedInputComponent(InEnhancedInputComponent);
	if (!IsValid(InEnhancedInputComponent)) return false;

	// Intreract
	EnhancedInputComponent->BindAction(InteractAction, ETriggerEvent::Triggered, this, &ThisClass::InteractInput);

	return bSetupSucceeded;
}
