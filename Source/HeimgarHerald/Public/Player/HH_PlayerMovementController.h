// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Control/HH_ControllerComponent.h"
#include "HH_PlayerMovementController.generated.h"

class UEnhancedInputComponent;
class UInputAction;

struct FInputActionValue;

UCLASS(BlueprintType, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HH_API UHH_PlayerMovementController : public UHH_ControllerComponent
{
	GENERATED_BODY()

public:

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> MoveAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> LookAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> SneakAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> RunAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> JumpAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> CrouchAction = nullptr;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = Input)
	TObjectPtr<UInputAction> LeanAction = nullptr;

protected:

	UPROPERTY(EditAnywhere)
	double MovementSpeed = 250;

	UPROPERTY(EditAnywhere)
	double RotationSpeed = 50;

public:

	UHH_PlayerMovementController();

	//~ Begin UActorComponent Interface
	virtual void BeginPlay() override;
	//~ End UActorComponent Interface

	void TickMoveInput(const FInputActionValue& InValue);
	void TickLookInput(const FInputActionValue& InValue);
	void TickLeanInput(const FInputActionValue& InValue);

	void TickSneakInput(const FInputActionValue& InValue);
	void EndSneakInput(const FInputActionValue& InValue);

	void TickRunInput(const FInputActionValue& InValue);
	void EndRunInput(const FInputActionValue& InValue);

	void TickCrouchInput(const FInputActionValue& InValue);
	void EndCrouchInput(const FInputActionValue& InValue);

	void TickJumpInput(const FInputActionValue& InValue);
	void EndJumpInput(const FInputActionValue& InValue);

protected:

	//~ Begin UHH_ControllerComponent interface
	virtual void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn) override;
	virtual void NewPawnAssigned(APawn* NewPawn) override;
	virtual bool SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent) override;
	//~ End UHH_ControllerComponent interface

// 	UFUNCTION()
// 	void HandleHardwareDeviceChanged(const FPlatformUserId UserId, const FInputDeviceId DeviceId);
//
// 	UFUNCTION()
// 	void HandleInputMethodChanged(ECommonInputType NewInputType) const;
//
// private:
//
// 	/** Removes bindings and rebinds delegates if bInBind == true
// 	 * @param bInBinding if true will Bind to HandleInputChangeEvents, removes bindings otherwise
// 	 * return true if (Un)Binding was successful according to bInBinding
// 	 */
// 	void UpdateInputChangedEvents(bool bInBind = true);

};
