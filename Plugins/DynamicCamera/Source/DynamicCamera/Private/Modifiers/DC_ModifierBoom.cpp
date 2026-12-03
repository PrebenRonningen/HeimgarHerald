// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierBoom.h"

#include "Data/DC_Enums.h"
#include "Data/DC_GameplayTags.h"
#include "Utilities/DC_BlueprintFunctionLibrary.h"

UDC_ModifierBoom::UDC_ModifierBoom(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_Boom);
	Settings.InterpolationType = EDC_InterpolationType::None;
}

void UDC_ModifierBoom::AddedToCamera(APlayerCameraManager* Camera)
{
	Super::AddedToCamera(Camera);
	SetCurrentDistance(Settings.TargetDistance, true);
}

void UDC_ModifierBoom::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	if(Settings.bUseInterpolation)
	{
		if(!Settings.HasReachedTarget())
		{
			UDC_InterpUtils::InterpolationData InterpData
			{
				Settings.GetInitialDistance(),
				Settings.GetCurrentDistance(),
				Settings.TargetDistance,
				Settings.InterpolationType,
				Settings.InterpolationModifier,
				&ElapsedTime
			};

			if(Settings.bUseInterpolationCurve)
			{
				InterpData.SetCurve(Settings.InterpolationCurve.GetRichCurveConst());
			}

			UDC_InterpUtils::Interpolate(InterpData, DeltaTime);

			if(InterpData.OutData.Updated)
			{
				SetCurrentDistance(InterpData.OutData.Value, InterpData.OutData.TargetReached);
			}
		}
	}
	else
	{
		SetCurrentDistance(Settings.TargetDistance, true);
	}

	const FVector NewLocation = ViewLocation + Settings.BaseLocation + ((ViewRotation + Settings.Direction).Vector() * -Settings.GetCurrentDistance());
	const FRotator NewRotation = ViewRotation + Settings.Direction;

	Settings.HeadLocation = Settings.BaseLocation + FMath::Lerp(ViewLocation, NewLocation, Alpha);

	NewViewLocation = Settings.HeadLocation;
	NewViewRotation = FQuat::Slerp(ViewRotation.Quaternion(), NewRotation.Quaternion(), Alpha).Rotator();
}

#pragma region Setters and Getters

#pragma region Setters

void UDC_ModifierBoom::SetDirection(const FRotator& InDirection)
{
	Settings.Direction = InDirection;
}

void UDC_ModifierBoom::SetTargetDistance(double InTargetDistance)
{
	Settings.SetInitialDistance(Settings.GetCurrentDistance());
	Settings.TargetDistance = InTargetDistance;

	ElapsedTime = 0;
}

void UDC_ModifierBoom::SetCurrentDistance(double InDistance, bool InIsTarget)
{
	Settings.SetCurrentDistance(InDistance);
	if(!InIsTarget) return;

	SetTargetDistance(Settings.GetCurrentDistance());
}

void UDC_ModifierBoom::SetUseInterpolation(bool InUseInterpolation)
{
	Settings.bUseInterpolation = InUseInterpolation;
}

void UDC_ModifierBoom::SetInterpolationModifier(double InInterpolationModifier)
{
	Settings.InterpolationModifier = InInterpolationModifier;
}

void UDC_ModifierBoom::SetInterpolationType(const EDC_InterpolationType& InInterpolationType)
{
	Settings.InterpolationType = InInterpolationType;
}

void UDC_ModifierBoom::SetUseInterpolationCurve(bool InUseInterpolationCurve)
{
	Settings.bUseInterpolationCurve = InUseInterpolationCurve;
}

void UDC_ModifierBoom::SetInterpolationCurve(const FRuntimeFloatCurve& InInterpolationCurve)
{
	Settings.InterpolationCurve = InInterpolationCurve;
}

#pragma endregion Setters

#pragma region Getters

FRotator UDC_ModifierBoom::GetDirection() const
{
	return Settings.Direction;
}

double UDC_ModifierBoom::GetTargetDistance() const
{
	return Settings.TargetDistance;
}

double UDC_ModifierBoom::GetCurrentDistance() const
{
	return Settings.GetCurrentDistance();
}

double UDC_ModifierBoom::GetInitialDistance() const
{
	return Settings.GetInitialDistance();
}

bool UDC_ModifierBoom::IsUseingInterpolation() const
{
	return Settings.bUseInterpolation;
}

double UDC_ModifierBoom::GetInterpolationModifier() const
{
	return Settings.InterpolationModifier;
}

EDC_InterpolationType UDC_ModifierBoom::GetInterpolationType() const
{
	return Settings.InterpolationType;
}

bool UDC_ModifierBoom::IsUsingInterpolationCurve() const
{
	return Settings.bUseInterpolationCurve;
}

const FRuntimeFloatCurve& UDC_ModifierBoom::GetInterpolationCurve() const
{
	return Settings.InterpolationCurve;
}

const FVector UDC_ModifierBoom::GetBaseLocation() const
{
	return Settings.BaseLocation;
}

const FVector UDC_ModifierBoom::GetHeadLocation() const
{
	return Settings.HeadLocation;
}

#pragma endregion Getters

#pragma endregion Setters & Getters
