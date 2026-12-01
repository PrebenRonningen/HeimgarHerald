// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_BaseModifier.h"

#include "UObject/ObjectSaveContext.h"

UDC_BaseModifier::UDC_BaseModifier(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	AlphaInTime = 1;
	AlphaOutTime = 1;
	Alpha = 0;

	bCustomPriority = false;
	bIsDormant = false;
}

void UDC_BaseModifier::AddedToCamera(APlayerCameraManager* Camera)
{
	Super::AddedToCamera(Camera);

	ResetAlpha();
}

bool UDC_BaseModifier::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	return Super::ModifyCamera(DeltaTime, InOutPOV);
}

bool UDC_BaseModifier::ProcessViewRotation(AActor* ViewTarget, float DeltaTime, FRotator& OutViewRotation, FRotator& OutDeltaRot)
{
	return Super::ProcessViewRotation(ViewTarget, DeltaTime, OutViewRotation, OutDeltaRot);
}

void UDC_BaseModifier::UpdateAlpha(float DeltaTime)
{
	Super::UpdateAlpha(DeltaTime);
}

void UDC_BaseModifier::PostLoad()
{
	Super::PostLoad();
}

void UDC_BaseModifier::BeginDestroy()
{
	Super::BeginDestroy();
}

void UDC_BaseModifier::PreSave(FObjectPreSaveContext SaveContext)
{
	RuntimeModifier = nullptr;

	SourceModifier.Reset();
	ModifierStackSource.Reset();

	Super::PreSave(SaveContext);
}

void UDC_BaseModifier::DisplayDebug(class UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
	if(IsDisabled()) return;

	Super::DisplayDebug(Canvas, DebugDisplay, YL, YPos);

	WorldSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);
	ScreenSpaceDebugDrawing(Canvas, DebugDisplay, YL, YPos);
}

void UDC_BaseModifier::WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{}

void UDC_BaseModifier::ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{}

bool UDC_BaseModifier::ModifyDynamicCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	return false;
}

float UDC_BaseModifier::GetTargetAlpha()
{
	return Super::GetTargetAlpha();
}

void UDC_BaseModifier::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	NewViewLocation = ViewLocation;
	NewViewRotation = ViewRotation;
	NewFOV = FOV;
}

void UDC_BaseModifier::ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings)
{
	Super::ModifyPostProcess(DeltaTime, PostProcessBlendWeight, PostProcessSettings);
}

void UDC_BaseModifier::ModifyDynamicCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{}

void UDC_BaseModifier::ModifyDynamicPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings)
{}
