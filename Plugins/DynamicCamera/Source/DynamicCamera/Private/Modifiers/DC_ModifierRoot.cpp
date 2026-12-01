// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierRoot.h"
#include <bit>
#include "Data/DC_GameplayTags.h"

/**
 * @todo Reset bValidSocketAvailable when ViewTargt change.
 * @todo OnPropertyChange For Socket - Consider adding a ClassField to give user Sockets to chose from
 */
UDC_ModifierRoot::UDC_ModifierRoot(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_Root);
}

void UDC_ModifierRoot::ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{
	Super::ModifyCamera(DeltaTime, ViewLocation, ViewRotation, FOV, NewViewLocation, NewViewRotation, NewFOV);

	if(!CameraOwner)
	{
		return;
	}

	FVector RootLocation = FVector::ZeroVector;
	FRotator RootRotation = FRotator::ZeroRotator;

	if(const AActor* ViewTarget = GetViewTarget())
	{
		switch(Settings.TargetSource)
		{
			case EDC_TargetSource::None:
				RootLocation = ViewLocation;
				RootRotation = ViewRotation;
				break;
			case EDC_TargetSource::ViewTarget:
				RootLocation = ViewTarget->GetActorLocation();
				RootRotation = ViewTarget->GetActorRotation();
				break;
			case EDC_TargetSource::EyeHeight:
				ViewTarget->GetActorEyesViewPoint(RootLocation, RootRotation);
				break;
			case EDC_TargetSource::Socket:
				if(CheckSocket(*ViewTarget))
				{
					GetSocketLocationAndRotation(RootLocation, RootRotation);
				}
				break;
			case EDC_TargetSource::Local:
				RootLocation = ViewTarget->GetActorLocation() + Settings.Position;
				break;
			case EDC_TargetSource::Absolute:
				RootLocation = Settings.Position;
				break;
			default:
				break;
		}

		if(Settings.bUseControlRotation)
		{
			if(APlayerController* PlayerController = CameraOwner->GetOwningPlayerController())
			{
				RootRotation = PlayerController->GetControlRotation();
			}
			else
			{
				UE_LOG(LogTemp, Error, TEXT("UseControllerRotation : %i | PlayerController Invalid!"), Settings.bUseControlRotation);
			}
		}
		RootRotation = ConstrainToRoationSettings(RootRotation);
	}

	NewViewLocation = RootLocation;
	NewViewRotation = RootRotation;
}

void UDC_ModifierRoot::AddedToCamera(APlayerCameraManager* Camera)
{
	Super::AddedToCamera(Camera);

	if(const AActor* ViewTarget = GetViewTarget())
	{
		CheckSocket(*ViewTarget);
	}
}

FRotator UDC_ModifierRoot::ConstrainToRoationSettings(const FRotator& InRotation) const
{
	const EDC_RotationAxesFlags RotationAxesFlags = Settings.GetRotationFlags();
	// Early exit: all axes are applied

	auto IsFlagSet = [&RotationAxesFlags](const EDC_RotationAxesFlags& InFlag) -> const TCHAR*
	{
		return (uint8(InFlag) & uint8(RotationAxesFlags)) ? TEXT("True") : TEXT("False");
	};

	
	if((RotationAxesFlags & EDC_RotationAxesFlags::All) == EDC_RotationAxesFlags::All)
	{
		return InRotation;
	}

	FRotator Rotation = FRotator::ZeroRotator;
	if((RotationAxesFlags & EDC_RotationAxesFlags::All) != EDC_RotationAxesFlags::None)
	{
		for(const EDC_RotationAxesFlags& Axis : TEnumRange<EDC_RotationAxesFlags>())
		{
			if((RotationAxesFlags & Axis) == Axis)
			{
				const EAxis::Type CurrentAxis = EAxis::Type(std::countr_zero(uint8(Axis))+1);
				Rotation.SetComponentForAxis(CurrentAxis, InRotation.GetComponentForAxis(CurrentAxis));
			}
		}
	}

	return Rotation;
}

bool UDC_ModifierRoot::CheckSocket(const AActor& InTarget)
{
	bool Result = false;
	if((Settings.TargetSource == EDC_TargetSource::Socket) && !Settings.SocketName.IsNone())
	{
		Result = true;
		if(!Settings.HasValidSocket())
		{
			Result = CacheSocketComponent(InTarget);
		}
	}

	return Result;
}

bool UDC_ModifierRoot::GetSocketLocationAndRotation(FVector& OutLocation, FRotator& OutRotation) const
{
	const USceneComponent* Component{};
	if(Settings.TryGetSocketComponent(Component))
	{
		const FTransform SocketTransform = Component->GetSocketTransform(Settings.SocketName, ERelativeTransformSpace::RTS_World);
		OutLocation = SocketTransform.GetTranslation();
		OutRotation = SocketTransform.Rotator();
		return true;
	}

	return false;
}

TArray<const USceneComponent*> UDC_ModifierRoot::GetSocketComponents(const AActor& InViewTarget, const FName& InSocketName, bool bIncludeFromChildActors) const
{
	TArray<const USceneComponent*> SocketComponents{};

	const auto AddIfSocketMatch = [&SocketComponents, &InSocketName](const USceneComponent* Component) -> bool
	{
		if(Component->HasAnySockets() && Component->DoesSocketExist(InSocketName))
		{
			SocketComponents.Add(Component);
		}
		// keep searching until the first match
		return SocketComponents.IsEmpty();
	};

	// The ViewTarget's own components first (the normal case), then actors attached to it as a fallback.
	InViewTarget.ForEachComponent<USceneComponent>(bIncludeFromChildActors, AddIfSocketMatch);

	if(SocketComponents.IsEmpty())
	{
		InViewTarget.ForEachAttachedActors([&SocketComponents, &AddIfSocketMatch, &bIncludeFromChildActors](const AActor* Actor) -> bool
		{
			Actor->ForEachComponent<USceneComponent>(bIncludeFromChildActors, AddIfSocketMatch);
			return SocketComponents.IsEmpty();
		});
	}

	return SocketComponents;
}

bool UDC_ModifierRoot::CacheSocketComponent(const AActor& InViewTarget)
{
	bool Result = false;

	if(Settings.HasValidSocket())
	{
		return Result;
	}

	const TArray<const USceneComponent*> SocketComponents = GetSocketComponents(InViewTarget, Settings.SocketName);

	if(SocketComponents.IsValidIndex(0))
	{
		Result = Settings.SetSocketComponent(SocketComponents[0]);
	}

	return Result;
}
