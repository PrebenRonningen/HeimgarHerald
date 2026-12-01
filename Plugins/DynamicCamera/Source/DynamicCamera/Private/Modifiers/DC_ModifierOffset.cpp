// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierOffset.h"
#include "Data/DC_GameplayTags.h"

UDC_ModifierOffset::UDC_ModifierOffset(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_Offset);
}

void UDC_ModifierOffset::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	FVector tempLocation = ViewLocation;

	tempLocation += Settings.AbsoluteOffset;

	tempLocation += FRotationMatrix(ViewRotation).TransformVector(Settings.LocalOffset);

	NewViewLocation = tempLocation;
}

void UDC_ModifierOffset::SetAbsoluteOffset(const FVector& InAbsoluteOffset)
{
	Settings.AbsoluteOffset = InAbsoluteOffset;
}

void UDC_ModifierOffset::SetLocalOffset(const FVector& InLocalOffset)
{
	Settings.LocalOffset = InLocalOffset;
}

FVector UDC_ModifierOffset::GetAbsoluteOffset() const
{
	return Settings.AbsoluteOffset;
}

FVector UDC_ModifierOffset::GetLocalOffset() const
{
	return Settings.LocalOffset;
}
