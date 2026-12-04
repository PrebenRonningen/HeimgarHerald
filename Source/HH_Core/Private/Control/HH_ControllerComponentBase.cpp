// Copyright Meteor Games. All Rights Reserved.

#include "Control/HH_ControllerComponentBase.h"
#include "EnhancedInputComponent.h"

UHH_ControllerComponentBase::UHH_ControllerComponentBase()
{
	bAutoActivate = true;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
}

void UHH_ControllerComponentBase::BeginPlay()
{
	Super::BeginPlay();

	const AController* Controller = GetControllerChecked<AController>();
	if (!IsValid(Controller)) return;

	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}
void UHH_ControllerComponentBase::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AController* Controller = GetControllerChecked<AController>())
	{
		Controller->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::OnPossessedPawnChanged);
		Controller->GetOnNewPawnNotifier().Remove(NewPawnHandle);
	}

	Super::EndPlay(EndPlayReason)
}

void UHH_ControllerComponentBase::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}

void UHH_ControllerComponentBase::OnRegister()
{
	Super::OnRegister();

	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}

void UHH_ControllerComponentBase::ReceivedPlayer()
{
	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}

void UHH_ControllerComponentBase::PlayerTick(float DeltaTime)
{
	// PreProcessPlayerInput
	Super::PlayerTick(DeltaTime);
	// PostProcessPlayerInput
}


void UHH_ControllerComponentBase::HandlePossessedPawnChangedSignalBinding()
{
	AController* Controller = GetControllerChecked<AController>();
	if (!ensureAlways(IsValid(Controller))) return;

	if (Controller->OnPossessedPawnChanged.IsAlreadyBound(this, &ThisClass::OnPossessedPawnChanged)) return;
	Controller->OnPossessedPawnChanged.AddUniqueDynamic(this, &ThisClass::OnPossessedPawnChanged);
}

void UHH_ControllerComponentBase::OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	PossessedPawnChanged(OldPawn, NewPawn);

	ReceivePossessedPawnChanged(OldPawn, NewPawn);
}

void UHH_ControllerComponentBase::PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn)
{
	PropulsionBrain = nullptr;
	PossessedPawn = NewPawn;

	if (!IsValid(PossessedPawn)) return;
	PropulsionBrain = PossessedPawn->FindComponentByClass<USGSM_PropulsionBrain>();
	
	if (!IsValid(PropulsionBrain)) return;
	PropulsionBrain->SetIdleBoostMode(IdleBoostMode);
	
	if (!ensureAlwaysMsgf(SetupControllerInput(), TEXT("InputSetup for %s could not be completed."), *GetNameSafe(GetOwner()))) return;
}

void UHH_ControllerComponentBase::HandleNewPawnSignalBinding()
{
	AController* Controller = GetControllerChecked<AController>();
	if (!ensureAlways(IsValid(Controller))) return;

	if (Controller->GetOnNewPawnNotifier().IsBoundToObject(this)) return;
	NewPawnHandle = Controller->GetOnNewPawnNotifier().AddUObject(this, &ThisClass::OnNewPawnAssigned);
}

void UHH_ControllerComponentBase::OnNewPawnAssigned(APawn* NewPawn)
{
	NewPawnAssigned(NewPawn);

	ReceiveNewPawnAssigned(NewPawn);
}

bool UHH_ControllerComponentBase::SetupInputComponent(TObjectPtr<UInputComponent> InInputComponent)
{
	return IsValid(InInputComponent);
}

bool UHH_ControllerComponentBase::SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent)
{
	return IsValid(InEnhancedInputComponent);
}

bool UHH_ControllerComponentBase::SetupNonPlayerControllerInput()
{
	return true;
}

bool UHH_ControllerComponentBase::SetupControllerInput()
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
