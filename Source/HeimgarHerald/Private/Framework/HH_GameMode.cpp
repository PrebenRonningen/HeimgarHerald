// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_GameMode.h"

#include "Framework/HH_GameState.h"
#include "Framework/HH_Pawn.h"
#include "Framework/HH_PlayerController.h"
#include "Framework/HH_PlayerState.h"

#include "Templates/SubclassOf.h"

AHH_GameMode::AHH_GameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	GameStateClass = AHH_GameState::StaticClass();
	DefaultPawnClass = AHH_Pawn::StaticClass();
	PlayerControllerClass = AHH_PlayerController::StaticClass();
	PlayerStateClass = AHH_PlayerState::StaticClass();
}
