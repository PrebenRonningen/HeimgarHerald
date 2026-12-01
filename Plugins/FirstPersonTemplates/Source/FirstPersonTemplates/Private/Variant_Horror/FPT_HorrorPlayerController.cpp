// Copyright Epic Games, Inc. All Rights Reserved.

#include "Variant_Horror/FPT_HorrorPlayerController.h"
#include "EnhancedInputSubsystems.h"
#include "Engine/LocalPlayer.h"
#include "InputMappingContext.h"
#include "FirstPersonTemplateCameraManager.h"
#include "Variant_Horror/FPT_HorrorCharacter.h"
#include "Variant_Horror/UI/FPT_HorrorUI.h"
#include "FirstPersonTemplate.h"
#include "Widgets/Input/SVirtualJoystick.h"

AFPT_HorrorPlayerController::AFPT_HorrorPlayerController()
{
	// set the player camera manager class
	PlayerCameraManagerClass = AFirstPersonTemplateCameraManager::StaticClass();
}

void AFPT_HorrorPlayerController::BeginPlay()
{
	Super::BeginPlay();
}

void AFPT_HorrorPlayerController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);

	// only spawn UI on local player controllers
	if (!IsLocalPlayerController()) return;

	// set up the UI for the character
	AFPT_HorrorCharacter* HorrorCharacter = Cast<AFPT_HorrorCharacter>(InPawn);
	if (!IsValid(HorrorCharacter)) return;

	// create the UI
	if (!IsValid(HorrorUI))
	{
		HorrorUI = CreateWidget<UFPT_HorrorUI>(this, HorrorUIClass);
		HorrorUI->AddToPlayerScreen(0);
	}

	HorrorUI->SetupCharacter(HorrorCharacter);
}

void AFPT_HorrorPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();

	// only add IMCs for local player controllers
	if (!IsLocalPlayerController()) return;

	ULocalPlayer* LocalPlayer = GetLocalPlayer();
	if (!IsValid(LocalPlayer)) return;

	// Add Input Mapping Contexts
	UEnhancedInputLocalPlayerSubsystem* Subsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(LocalPlayer);
	if (!IsValid(Subsystem)) return;

	for (UInputMappingContext* CurrentContext : DefaultMappingContexts)
	{
		Subsystem->AddMappingContext(CurrentContext, 0);
	}

	// only add these IMCs if we're not using mobile touch input
	if (!ShouldUseTouchControls())
	{
		for (UInputMappingContext* CurrentContext : MobileExcludedMappingContexts)
		{
			Subsystem->AddMappingContext(CurrentContext, 0);
		}
	}

	if (!ShouldUseTouchControls()) return;
	// spawn the mobile controls widget
	MobileControlsWidget = CreateWidget<UUserWidget>(this, MobileControlsWidgetClass);

	UE_CLOG(!MobileControlsWidget, LogFirstPersonTemplate, Error, TEXT("Could not spawn mobile controls widget."));
	if (!MobileControlsWidget) return;

	// add the controls to the player screen
	MobileControlsWidget->AddToPlayerScreen(0);
}

bool AFPT_HorrorPlayerController::ShouldUseTouchControls() const
{
	// are we on a mobile platform? Should we force touch?
	return SVirtualJoystick::ShouldDisplayTouchInterface() || bForceTouchControls;
}
