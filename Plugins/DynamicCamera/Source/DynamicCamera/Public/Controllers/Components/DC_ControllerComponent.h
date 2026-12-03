// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameplayTagContainer.h"

#include "Components/ControllerComponent.h"
#include "DC_ControllerComponent.generated.h"

UCLASS(Blueprintable, meta = (BlueprintSpawnableComponent, DisplayName = "DC Controller Component", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ControllerComponent : public UControllerComponent
{
	GENERATED_BODY()

public:

	UDC_ControllerComponent(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dynamic Camera")
	FGameplayTagContainer ControllerGameplayTags = FGameplayTagContainer::EmptyContainer;
};
