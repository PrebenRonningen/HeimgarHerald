// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Control/HH_ControllerComponentBase.h"
#include "HH_PlayerInteractionController.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HH_API UHH_PlayerInteractionController : public UHH_ControllerComponentBase
{
	GENERATED_BODY()

public:

	UHH_PlayerInteractionController();

protected:

	virtual void BeginPlay() override;

public:

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
};
