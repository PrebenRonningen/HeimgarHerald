// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_Modifier.h"

#include "Data/DC_GameplayTags.h"

UDC_Modifier::UDC_Modifier(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier);
}

void UDC_Modifier::DisableModifier(bool bImmediate)
{
	Super::DisableModifier(bImmediate);

	if (bImmediate) ResetAlpha();
}

void UDC_Modifier::EnableModifier()
{
	Super::EnableModifier();

	ResetAlpha();
}

void UDC_Modifier::ToggleCameraModifier()
{
	ToggleModifier();
}

void UDC_Modifier::ReTriggerModifier()
{
	DisableModifier(true);
	EnableModifier();
}
