// Copyright Meteor Games. All Rights Reserved.

#include "Framework/HH_PlayerState.h"

#include "Components/GameFrameworkComponentManager.h"
#include "Components/PlayerStateComponent.h"

AHH_PlayerState::AHH_PlayerState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
}

void AHH_PlayerState::PreInitializeComponents()
{
	Super::PreInitializeComponents();

	UGameFrameworkComponentManager::AddGameFrameworkComponentReceiver(this);
}

void AHH_PlayerState::BeginPlay()
{
	UGameFrameworkComponentManager::SendGameFrameworkComponentExtensionEvent(this, UGameFrameworkComponentManager::NAME_GameActorReady);

	Super::BeginPlay();
}

void AHH_PlayerState::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	UGameFrameworkComponentManager::RemoveGameFrameworkComponentReceiver(this);

	Super::EndPlay(EndPlayReason);
}

void AHH_PlayerState::Reset()
{
	Super::Reset();

	TInlineComponentArray<UPlayerStateComponent*> ModularComponents(this);
	for (UPlayerStateComponent* Component : ModularComponents)
	{
		if (!IsValid(Component)) continue;

		Component->Reset();
	}
}

void AHH_PlayerState::CopyProperties(APlayerState* PlayerState)
{
	Super::CopyProperties(PlayerState);
	if (!IsValid(PlayerState)) return;

	TInlineComponentArray<UPlayerStateComponent*> PlayerStateComponents(this);
	for (UPlayerStateComponent* SourcePSComp : PlayerStateComponents)
	{
		if (!IsValid(SourcePSComp)) continue;

		UObjectBase* OuterObjectBase = FindObjectWithOuter(PlayerState, SourcePSComp->GetClass(), SourcePSComp->GetFName());
		UObject* ObjectWithOuter = static_cast<UObject*>(OuterObjectBase);
		if (!IsValid(ObjectWithOuter)) continue;

		UPlayerStateComponent* TargetComp = Cast<UPlayerStateComponent>(ObjectWithOuter);
		if (!IsValid(TargetComp)) continue;

		SourcePSComp->CopyProperties(TargetComp);
	}
}
