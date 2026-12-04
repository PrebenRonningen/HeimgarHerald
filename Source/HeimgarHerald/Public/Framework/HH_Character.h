// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "HH_Character.generated.h"

UCLASS(BlueprintType, Blueprintable)
class HH_API AHH_Character : public ACharacter
{
	GENERATED_BODY()

public:

	AHH_Character(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~ Begin AActor Interface
	virtual void PreInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaTime) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	//~ End AActor Interface

	void TickMove(double InRight, double InForward);
	void TickLook(double InYaw, double InPitch);
	void TickLean(double InRight, double InForward);

	void TickSneak(double Value);
	void EndSneak();

	void TickRun(double Value);
	void EndRun();

	void TickCrouch(double Value);
	void EndCrouch();

	void TickJump();
	void EndJump();
};
