// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierFOV.h"

#include "Data/DC_GameplayTags.h"
#include "Utilities/DC_BlueprintFunctionLibrary.h"

UDC_ModifierFOV::UDC_ModifierFOV(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_FOV);
}

bool UDC_ModifierFOV::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	return Super::ModifyCamera(DeltaTime, InOutPOV);
}

void UDC_ModifierFOV::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	if(Settings.bUseInterpolation)
	{
		if(!Settings.HasReachedTarget())
		{
			UDC_InterpUtils::InterpolationData InterpData
			{
				Settings.GetInitialFOV(),
				Settings.GetCurrentFOV(),
				Settings.TargetFOV,
				Settings.InterpolationType,
				Settings.InterpolationModifier,
				&ElapsedTime
			};

			if(Settings.bIsUsingInterpolationCurve)
			{
				InterpData.SetCurve(Settings.InterpolationCurve.GetRichCurveConst());
			}

			UDC_InterpUtils::Interpolate(InterpData, DeltaTime);

			if(InterpData.OutData.Updated)
			{
				SetCurrentFOV(InterpData.OutData.Value, InterpData.OutData.TargetReached);
			}
		}
	}
	else
	{
		SetCurrentFOV(Settings.TargetFOV, true);
	}

	NewFOV = Settings.GetCurrentFOV();
}

void UDC_ModifierFOV::AddedToCamera(APlayerCameraManager* Camera)
{
	Super::AddedToCamera(Camera);

	SetCurrentFOV(0);
	SetTargetFOV(Settings.TargetFOV);
}

#pragma region Setters & Getters

#pragma region Setters

void UDC_ModifierFOV::SetTargetFOV(double InTargetFOV)
{
	Settings.SetInitialFOV(Settings.GetCurrentFOV());
	Settings.TargetFOV = InTargetFOV;

	ElapsedTime = 0;
}

void UDC_ModifierFOV::SetCurrentFOV(double InFOV, bool InIsTarget)
{
	Settings.SetCurrentFOV(InFOV);
	if(InIsTarget) { SetTargetFOV(InFOV); }
}

void UDC_ModifierFOV::SetUseInterpolation(bool InUseInterpolation)
{
	Settings.bUseInterpolation = InUseInterpolation;
}

void UDC_ModifierFOV::SetInterpolationModifier(double InInterpolationModifier)
{
	Settings.InterpolationModifier = InInterpolationModifier;
}

void UDC_ModifierFOV::SetUseInterpolationCurve(bool InUseInterpolationCurve)
{
	Settings.bIsUsingInterpolationCurve = InUseInterpolationCurve;
}

void UDC_ModifierFOV::SetInterpolationCurve(const FRuntimeFloatCurve& InInterpolationCurve)
{
	Settings.InterpolationCurve = InInterpolationCurve;
}

void UDC_ModifierFOV::SetInterpolationType(const EDC_InterpolationType& InInterpolationType)
{
	Settings.InterpolationType = InInterpolationType;
}

#pragma endregion Setters

#pragma region Getters

double UDC_ModifierFOV::GetTargetFOV() const
{
	return Settings.TargetFOV;
}

double UDC_ModifierFOV::GetCurrentFOV() const
{
	return Settings.GetCurrentFOV();
}

double UDC_ModifierFOV::GetInitialFOV() const
{
	return Settings.GetInitialFOV();
}

bool UDC_ModifierFOV::IsUseingInterpolation() const
{
	return Settings.bUseInterpolation;
}

double UDC_ModifierFOV::GetInterpolationModifier() const
{
	return Settings.InterpolationModifier;
}

bool UDC_ModifierFOV::IsUsingInterpolationCurve() const
{
	return Settings.bIsUsingInterpolationCurve;
}

const FRuntimeFloatCurve& UDC_ModifierFOV::GetInterpolationCurve() const
{
	return Settings.InterpolationCurve;
}

EDC_InterpolationType UDC_ModifierFOV::GetInterpolationType() const
{
	return Settings.InterpolationType;
}
#pragma endregion Getters

#pragma endregion Setters & Getters
