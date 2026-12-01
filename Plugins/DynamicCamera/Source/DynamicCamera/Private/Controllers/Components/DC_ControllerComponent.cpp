// Copyright Meteor Games. All Rights Reserved.

#include "Controllers/Components/DC_ControllerComponent.h"
#include "Data/DC_GameplayTags.h"

#include "Utilities/DC_LogCategories.h"

UDC_ControllerComponent::UDC_ControllerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ControllerGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Component_Controller);
}

void UDC_ControllerComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UDC_ControllerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);
}
