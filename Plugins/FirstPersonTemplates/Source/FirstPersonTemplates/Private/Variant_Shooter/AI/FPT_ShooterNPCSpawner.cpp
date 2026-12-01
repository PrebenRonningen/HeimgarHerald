// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Shooter/AI/FPT_ShooterNPCSpawner.h"
#include "Engine/World.h"
#include "Components/SceneComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/ArrowComponent.h"
#include "TimerManager.h"
#include "Variant_Shooter/AI/FPT_ShooterNPC.h"
#include "Kismet/GameplayStatics.h"
#include "Variant_Shooter/FPT_ShooterGameMode.h"

// Sets default values
AFPT_ShooterNPCSpawner::AFPT_ShooterNPCSpawner()
{
	PrimaryActorTick.bCanEverTick = false;

	// create the root
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// create the reference spawn capsule
	SpawnCapsule = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Spawn Capsule"));
	SpawnCapsule->SetupAttachment(RootComponent);

	SpawnCapsule->SetRelativeLocation(FVector(0.0f, 0.0f, 90.0f));
	SpawnCapsule->SetCapsuleSize(35.0f, 90.0f);
	SpawnCapsule->SetCollisionProfileName(FName("NoCollision"));

	SpawnDirection = CreateDefaultSubobject<UArrowComponent>(TEXT("Spawn Direction"));
	SpawnDirection->SetupAttachment(RootComponent);
}

void AFPT_ShooterNPCSpawner::BeginPlay()
{
	Super::BeginPlay();
	
	// ignore if enemies are disabled at the GameMode level
	if (AFPT_ShooterGameMode* GM = Cast<AFPT_ShooterGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
	{
		if (!GM->ShouldSpawnEnemyNPCs())
		{
			return;
		}
	}

	// ensure we don't spawn NPCs if our initial spawn count is zero
	if (SpawnCount > 0)
	{
		// schedule the first NPC spawn
		GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &AFPT_ShooterNPCSpawner::SpawnNPC, InitialSpawnDelay);
	}
}

void AFPT_ShooterNPCSpawner::EndPlay(EEndPlayReason::Type EndPlayReason)
{
	Super::EndPlay(EndPlayReason);

	// clear the spawn timer
	GetWorld()->GetTimerManager().ClearTimer(SpawnTimer);
}

void AFPT_ShooterNPCSpawner::SpawnNPC()
{
	// ensure the NPC class is valid
	if (IsValid(NPCClass))
	{
		// spawn the NPC at the reference capsule's transform
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

		AFPT_ShooterNPC* SpawnedNPC = GetWorld()->SpawnActor<AFPT_ShooterNPC>(NPCClass, SpawnCapsule->GetComponentTransform(), SpawnParams);

		// was the NPC successfully created?
		if (SpawnedNPC)
		{
			// subscribe to the death delegate
			SpawnedNPC->OnPawnDeath.AddDynamic(this, &AFPT_ShooterNPCSpawner::OnNPCDied);
		}
	}
}

void AFPT_ShooterNPCSpawner::OnNPCDied()
{
	// decrease the spawn counter
	--SpawnCount;

	// is this the last NPC we should spawn?
	if (SpawnCount <= 0)
	{
		return;
	}

	// schedule the next NPC spawn
	GetWorld()->GetTimerManager().SetTimer(SpawnTimer, this, &AFPT_ShooterNPCSpawner::SpawnNPC, RespawnDelay);
}
