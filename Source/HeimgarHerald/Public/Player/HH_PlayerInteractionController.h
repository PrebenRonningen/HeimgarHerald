// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Control/HH_ControllerComponent.h"
#include "HH_PlayerInteractionController.generated.h"

class UEnhancedInputComponent;
class UInputAction;

struct FInputActionValue;

UCLASS(BlueprintType, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HH_API UHH_PlayerInteractionController : public UHH_ControllerComponent
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> InteractAction = nullptr;

public:

	UHH_PlayerInteractionController();

	//~ Begin UActorComponent Interface
	virtual void BeginPlay() override;
	//~ End UActorComponent Interface

	void InteractInput(const FInputActionValue& InValue);

protected:

	//~ Begin UHH_ControllerComponent interface
	virtual void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn) override;
	virtual void NewPawnAssigned(APawn* NewPawn) override;
	virtual bool SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent) override;
	//~ End UHH_ControllerComponent interface

};
