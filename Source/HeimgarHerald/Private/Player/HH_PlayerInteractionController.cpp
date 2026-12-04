// Copyright Meteor Games. All Rights Reserved.

#include "Player/HH_PlayerInteractionController.h"

UHH_PlayerInteractionController::UHH_PlayerInteractionController()
{
	bAutoActivate = true;
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PrePhysics;
	SetAsyncPhysicsTickEnabled(true);
}

void UHH_PlayerInteractionController::BeginPlay()
{
	Super::BeginPlay();

	const AController* Controller = GetControllerChecked<AController>();
	if (!IsValid(Controller)) return;

	HandlePossessedPawnChangedSignalBinding();
	HandleNewPawnSignalBinding();
}

void UHH_PlayerInteractionController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AController* Controller = GetControllerChecked<AController>())
	{
		Controller->OnPossessedPawnChanged.RemoveDynamic(this, &ThisClass::OnPossessedPawnChanged);
		Controller->GetOnNewPawnNotifier().Remove(NewPawnHandle);
	}

	Super::EndPlay(EndPlayReason);
}

void UHH_PlayerInteractionController::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

}
