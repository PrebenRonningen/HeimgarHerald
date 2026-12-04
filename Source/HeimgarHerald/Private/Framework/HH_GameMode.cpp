// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_GameMode.h"

#include "Framework/HH_GameState.h"
#include "Framework/HH_Pawn.h"
#include "Framework/HH_PlayerController.h"
#include "Framework/HH_PlayerState.h"
#include "Framework/HH_HUD.h"

#include "Templates/SubclassOf.h"

AHH_GameMode::AHH_GameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	bPauseable = false;

	DefaultPawnClass = AHH_Pawn::StaticClass();
	GameStateClass = AHH_GameState::StaticClass();
	PlayerControllerClass = AHH_PlayerController::StaticClass();
	PlayerStateClass = AHH_PlayerState::StaticClass();
	HUDClass = AHH_HUD::StaticClass();
}
