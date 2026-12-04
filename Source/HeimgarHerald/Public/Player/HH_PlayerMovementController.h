// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Control/HH_ControllerComponentBase.h"
#include "HH_PlayerMovementController.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HEIMGARHERALD_API UHH_PlayerMovementController : public HH_ControllerComponentBase
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputMappingContext* DefaultMappingContext = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputAction* MoveAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputAction* TurnAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	UInputAction* MiningAction = nullptr;

protected:

	UPROPERTY(EditAnywhere)
	double MovementSpeed = 250;

	UPROPERTY(EditAnywhere)
	double RotationSpeed = 50;

public:

	UHH_PlayerMovementController();

	virtual void BeginPlay() override;
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	void TickMoveInput(const FInputActionValue& InValue);
	void TickTurnInput(const FInputActionValue& InValue);

};
