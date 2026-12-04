// Copyright Meteor Games. All Rights Reserved.

#include "Control/HH_ControllerComponent.h"
#include "EnhancedInputComponent.h"

UHH_ControllerComponent::UHH_ControllerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryComponentTick.bStartWithTickEnabled = false;
	PrimaryComponentTick.bCanEverTick = false;
	// PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UHH_ControllerComponent::BeginPlay()
{
	Super::BeginPlay();

	const AController* Controller = GetControllerChecked<AController>();
	if (!IsValid(Controller)) return;

	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}
void UHH_ControllerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AController* Controller = GetControllerChecked<AController>())
	{
		Controller->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::OnPossessedPawnChanged);
		Controller->GetOnNewPawnNotifier().Remove(NewPawnHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UHH_ControllerComponent::OnRegister()
{
	Super::OnRegister();

	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}

void UHH_ControllerComponent::ReceivedPlayer()
{
	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}

void UHH_ControllerComponent::PlayerTick(float DeltaTime)
{
	// PreProcessPlayerInput
	Super::PlayerTick(DeltaTime);
	// PostProcessPlayerInput
}


void UHH_ControllerComponent::HandlePossessedPawnChangedSignalBinding()
{
	AController* Controller = GetControllerChecked<AController>();
	if (!ensureAlways(IsValid(Controller))) return;

	if (Controller->OnPossessedPawnChanged.IsAlreadyBound(this, &ThisClass::OnPossessedPawnChanged)) return;
	Controller->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChanged);
}

void UHH_ControllerComponent::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	PossessedPawnChanged(OldPawn, NewPawn);

	ReceivePossessedPawnChanged(OldPawn, NewPawn);
}

void UHH_ControllerComponent::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	PossessedPawn = NewPawn;
	
	if (!ensureAlwaysMsgf(SetupControllerInput(), TEXT("InputSetup for %s could not be completed."), *GetNameSafe(GetOwner()))) return;
}

void UHH_ControllerComponent::HandleNewPawnSignalBinding()
{
	AController* Controller = GetControllerChecked<AController>();
	if (!ensureAlways(IsValid(Controller))) return;

	if (Controller->GetOnNewPawnNotifier().IsBoundToObject(this)) return;
	NewPawnHandle = Controller->GetOnNewPawnNotifier().AddUObject(this, &ThisClass::OnNewPawnAssigned);
}

void UHH_ControllerComponent::OnNewPawnAssigned(APawn* NewPawn)
{
	NewPawnAssigned(NewPawn);

	ReceiveNewPawnAssigned(NewPawn);
}

bool UHH_ControllerComponent::SetupInputComponent(TObjectPtr<UInputComponent> InInputComponent)
{
	return IsValid(InInputComponent);
}

bool UHH_ControllerComponent::SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent)
{
	return IsValid(InEnhancedInputComponent);
}

bool UHH_ControllerComponent::SetupNonPlayerControllerInput()
{
	return true;
}

bool UHH_ControllerComponent::SetupControllerInput()
{
	const AController* Controller = GetControllerChecked<AController>();

	if (!IsValid(Controller)) return false;
	if (!Controller->IsPlayerController()) return SetupNonPlayerControllerInput();

	if (!IsValid(Controller->InputComponent)) return false;

	const TObjectPtr<UInputComponent> InputComponent = Controller->InputComponent;
	const TObjectPtr<UEnhancedInputComponent> EnhancedInputComponent = Cast<UEnhancedInputComponent>(InputComponent);

	const bool bInputSetupSucceeded = SetupInputComponent(InputComponent);
	const bool bEnhancedInputSetupSucceeded = SetupEnhancedInputComponent(EnhancedInputComponent);

	return bInputSetupSucceeded | bEnhancedInputSetupSucceeded;
}
