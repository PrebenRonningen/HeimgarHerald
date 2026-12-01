// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierAdaptiveLead.h"
#include "Data/DC_GameplayTags.h"
#include "GenericPlatform/GenericPlatformMath.h"
#include "Misc/IntrusiveUnsetOptionalState.h"
#include "Utilities/DC_LogCategories.h"

struct FDC_VelocityData
{
	FVector Velocity = FVector::ZeroVector;
	FVector Direction = FVector::ZeroVector;
	float Magnitude = 0;
};

UDC_ModifierAdaptiveLead::UDC_ModifierAdaptiveLead(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_AdaptiveLead);
}

void UDC_ModifierAdaptiveLead::EnableModifier()
{
	// A pending-disable modifier is still active, so !IsDisabled() alone covers "already enabled".
	const bool bAlreadyEnabled = !IsDisabled();

	Super::EnableModifier();

	// Prevents needless recalculations from happening in the case the modifier is already enabled when ::EnableModifier is called
	if(bAlreadyEnabled) return;

	// Prevent snapping: seed from the ViewTarget when nothing is tracked yet, keep the current value otherwise.
	if(!PreviousLocation.IsSet())
	{
		const AActor* ViewTargetActor = GetViewTarget();
		if(IsValid(ViewTargetActor))
		{
			PreviousLocation = ViewTargetActor->GetActorLocation();
		}
	}

	UpdateTargetOnEnable();
}

bool UDC_ModifierAdaptiveLead::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	bool Result = false;

	if(const AActor* ViewTargetActor = GetViewTarget())
	{
		if(PreviousLocation.IsSet())
		{
			Result = Super::ModifyCamera(DeltaTime, InOutPOV);
		}
		PreviousLocation = ViewTargetActor->GetActorLocation();
	}

	return Result;
}

void UDC_ModifierAdaptiveLead::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	FDC_VelocityData VelocityData{};

	const bool bhasVelocity = GetViewTargetVelocity(VelocityData);

	VelocityData.Magnitude /= DeltaTime;
	VelocityData.Velocity /= DeltaTime;

	if(!bhasVelocity)
	{
		Settings.SetTargetOffset(FVector::ZeroVector);
	}
	else if(!Settings.bUseOffsetCurve)
	{
		Settings.SetTargetOffset(VelocityData.Velocity * Settings.LinearVelocityScaleFactor);
	}
	else
	{
		FVector VelocityDirection = FVector::ZeroVector;
		double VelocityLength = 1.0;
		VelocityData.Velocity.ToDirectionAndLength(VelocityDirection, VelocityLength);

		const double CurveVelocityScale = FMath::Max(0, Settings.VelocityOffsetCurve.GetRichCurveConst()->Eval(VelocityLength / 100));
		Settings.SetTargetOffset(VelocityDirection * CurveVelocityScale * Settings.VelocityOffsetScaleFactor);
	}

	const double CurveInterpValue = FMath::Max(0, Settings.InterpSpeedCurve.GetRichCurveConst()->Eval(VelocityData.Magnitude / 100));

	const double InterpSpeed = Settings.InterpSpeedScale * (Settings.bUseInterpolationCurve ? CurveInterpValue : 1);

	const FVector InterpValue = FMath::VInterpTo(Settings.GetCurrentOffset(), Settings.GetTargetOffset(), DeltaTime, InterpSpeed);
	Settings.SetCurrentOffset(InterpValue);

	NewViewLocation = ViewLocation + Settings.GetCurrentOffset();
}

bool UDC_ModifierAdaptiveLead::GetViewTargetVelocity(FDC_VelocityData& InOutVelocityData)
{
	const AActor* ViewTargetActor = GetViewTarget();
	if(!ViewTargetActor)
	{
		return false;
	}

	const FVector CurrentLocation = ViewTargetActor->GetActorLocation();

	/**
	 * TOptional<FVector> PreviousLocation
	 * TOptional::Get(const OptionalType& DefaultValue UE_LIFETIMEBOUND) returns the optional value when it set, DefaultValue otherwise
	 *
	 * Passing in `CurrentLocation` as `DefaultValue` to ensuring Distance == Fvector::ZeroVector if PreviousLocation is not set.
	 */
	const FVector Distance = CurrentLocation - PreviousLocation.Get(CurrentLocation);

	if(Distance.IsNearlyZero())
	{
		return false;
	}
	ensureAlways(!Distance.Equals(FVector::ZeroVector));

	InOutVelocityData.Magnitude = Distance.Length();
	InOutVelocityData.Direction = (Distance).GetSafeNormal();
	InOutVelocityData.Velocity = InOutVelocityData.Direction * InOutVelocityData.Magnitude;

	if(InOutVelocityData.Velocity.IsNearlyZero())
	{
		return false;
	}

	return true;
}

void UDC_ModifierAdaptiveLead::UpdateTargetOnEnable()
{
	const AActor* ViewTarget = GetViewTarget();
	if(!ViewTarget)
	{
		return;
	}

	const ETickingGroup CurrentTickGroup = GetWorld() ? GetWorld()->TickGroup.GetValue() : ETickingGroup::TG_MAX;
	if(CurrentTickGroup != TG_PrePhysics)
	{
		/**
		* Can't get velocity during physics tick without potentially freeing the Gamethread.
		* instead we invalidate the Previous location for it to delay it's use until the next tick where a velocity can be deduced.
		*
		* @note FVector{NAN} is accounted for in ::GetViewTargetVelocity
		*/
		UE_LOG(DCLogModifier, Error, TEXT("UDC_ModifierAdaptiveLead::EnableModifier() called outside of TG_PrePhysics, Current TickGroup : %s"), *UEnum::GetValueAsString(CurrentTickGroup));
		PreviousLocation.Reset();

		return;
	}

	PreviousLocation = ViewTarget->GetActorLocation();

	/**
	* Calling AActor::GetVelocity() here as we are in TG_PrePhysics, prior to any physics locks, this should not hault the GameThread as the Physics tick should not have started, and is free to be read from.
	* @note In the case a lag spike is noticed as this modifier is enabled, notify me.
	*/
	const FVector Velocity = ViewTarget->GetVelocity();

	if(FMath::IsNearlyZero(Velocity.SquaredLength())) return;

	if(!Settings.bUseOffsetCurve)
	{
		Settings.SetTargetOffset(Velocity * Settings.LinearVelocityScaleFactor);
	}
	else
	{
		FVector Direction{}; double Magnitude;
		Velocity.ToDirectionAndLength(Direction, Magnitude);

		const double CurveVelocityScale = Settings.VelocityOffsetCurve.GetRichCurveConst()->Eval(Magnitude / 100);
		Settings.SetTargetOffset(Direction * CurveVelocityScale * Settings.VelocityOffsetScaleFactor);
	}

	Settings.SetCurrentOffset(Settings.GetTargetOffset());
}
