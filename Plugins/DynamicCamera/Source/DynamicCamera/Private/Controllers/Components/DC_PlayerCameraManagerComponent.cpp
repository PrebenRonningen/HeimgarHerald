// Copyright Meteor Games. All Rights Reserved.


#include "Controllers/Components/DC_PlayerCameraManagerComponent.h"

#include "Components/GameFrameworkComponentManager.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"

#include "Utilities/DC_LogCategories.h"

UDC_PlayerCameraManagerComponent::UDC_PlayerCameraManagerComponent(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bWantsInitializeComponent = true;
}

void UDC_PlayerCameraManagerComponent::InitializeComponent()
{
	Super::InitializeComponent();
}

void UDC_PlayerCameraManagerComponent::BeginPlay()
{
	Super::BeginPlay();

	UpdateOwningPlayerCameraManager();
	UpdateOwningPlayerController();

	//if(UGameFrameworkComponentManager* GFCManager = UGameFrameworkComponentManager::GetForActor(OwningPlayerCameraManager))
	//{
	//	//UInputComponent* InputComponent = OwningPlayerCameraManager->InputComponent;
	//	//if(ensureAlways(InputComponent))
	//	//{
	//	//	UE_LOG(LogTemp, Warning, TEXT("APlayerCameraManager has InputComponent"));
	//	//}
	//	
	//	GFCManager->SendExtensionEvent(OwningPlayerCameraManager, DyncamicCamera::EventTags::ComponenetAdded);
	//}
}

void UDC_PlayerCameraManagerComponent::OnRegister()
{
	Super::OnRegister();
}

void UDC_PlayerCameraManagerComponent::PreApplyCameraModifiers(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{}

void UDC_PlayerCameraManagerComponent::PostApplyCameraModifiers(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV)
{}

void UDC_PlayerCameraManagerComponent::ComponentPreModiyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	PreApplyCameraModifiers(DeltaTime, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV);
	PreApplyCameraModifiers_Blueprint(InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, DeltaTime);
}

void UDC_PlayerCameraManagerComponent::ComponentPostModiyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	PostApplyCameraModifiers(DeltaTime, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV);
	PostApplyCameraModifiers_Blueprint(InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, InOutPOV.Location, InOutPOV.Rotation, InOutPOV.FOV, DeltaTime);
}

APlayerCameraManager* UDC_PlayerCameraManagerComponent::GetPlayerCameraManager() const
{
	return OwningPlayerCameraManager;
}

APlayerController* UDC_PlayerCameraManagerComponent::GetPlayerController() const
{
	return OwningPlayerController;
}

void UDC_PlayerCameraManagerComponent::UpdateOwningPlayerCameraManager()
{
	if(APlayerCameraManager* Outer = CastChecked<APlayerCameraManager>(GetOuter()))
	{
		OwningPlayerCameraManager = Outer;
	}
	else if(APlayerCameraManager* Owner = CastChecked<APlayerCameraManager>(GetOwner()))
	{
		OwningPlayerCameraManager = Owner;
	}

	ensureAlways(OwningPlayerCameraManager);
}

void UDC_PlayerCameraManagerComponent::UpdateOwningPlayerController()
{
	if(OwningPlayerCameraManager)
	{
		OwningPlayerController = OwningPlayerCameraManager->GetOwningPlayerController();
	}
	else if(!OwningPlayerController)
	{
		if(UGameInstance* GameInstance = GetGameInstance<UGameInstance>())
		{
			OwningPlayerController = GameInstance->GetFirstLocalPlayerController(GetWorld());
		}
	}

	ensureAlways(OwningPlayerController);
}
