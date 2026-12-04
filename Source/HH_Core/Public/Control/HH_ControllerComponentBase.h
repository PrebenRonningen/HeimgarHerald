// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/ControllerComponent.h"
#include "HH_ControllerComponentBase.generated.h"

class UEnhancedInputComponent;

UCLASS(BlueprintType, Blueprintable, ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class HH_CORE_API UHH_ControllerComponentBase : public UControllerComponent
{
	GENERATED_BODY()

protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite)
	TObjectPtr<APawn> PossessedPawn;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly)
	TObjectPtr<ULocalPlayer> LocalPlayer;

private:

	FDelegateHandle NewPawnHandle;

public:

	UHH_ControllerComponentBase(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	//~ Begin UActorComponent interface
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;
	//~ End UActorComponent interface

	//~ Begin UControllerComponent interface
	// PlayerController, Only happen if the controller is a PlayerController
	/** Called after the PlayerController's viewport/net connection is associated with this player controller. */
	virtual void ReceivedPlayer() override;
	/** PlayerTick is only called if the PlayerController has a PlayerInput object. Therefore, it will only be called for locally controlled PlayerControllers. */
	virtual void PlayerTick(float DeltaTime) override;
	// PlayerController, Only happen if the controller is a PlayerController
	//~ End UControllerComponent interface

protected:

	//~ BEGIN UActorComponent Interface
	virtual void OnRegister() override;
	//~ END UActorComponent Interface

	void HandlePossessedPawnChangedSignalBinding();

	UFUNCTION()
	void OnPossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	virtual void PossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);
	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="Possessed Pawn Changed"))
	void ReceivePossessedPawnChanged(APawn* OldPawn, APawn* NewPawn);

	void HandleNewPawnSignalBinding();

	UFUNCTION()
	void OnNewPawnAssigned(APawn* NewPawn);
	virtual void NewPawnAssigned(APawn* NewPawn) {};
	UFUNCTION(BlueprintImplementableEvent, meta=(DisplayName="New Pawn Assigned"))
	void ReceiveNewPawnAssigned(APawn* NewPawn);

	/** 
	 * \brief Standard input setup.
	 * 
	 * \param InInputComponent The input component to initialize.
	 * \return true if setup succeeded or was not required; false if setup was attempted and failed.
	 *
	 * \note The base implementation returns true.
	 * \note Subclasses that require input setup should override this function and return false when setup fails.
	 */
	virtual bool SetupInputComponent(TObjectPtr<UInputComponent> InInputComponent);

	/** 
	 * \brief Enhanced Input setup.
	 * 
	 * \param InEnhancedInputComponent The enhanced input component to initialize.
	 * \return true if setup succeeded or was not required; false if setup was attempted and failed.
	 *
	 * \note The base implementation returns true.
	 * \note Subclasses that require input setup should override this function and return false when setup fails.
	 */
	virtual bool SetupEnhancedInputComponent(TObjectPtr<UEnhancedInputComponent> InEnhancedInputComponent);

	/**
	 * \brief Mon-player controller input setup.
	 *
	 * \return true if setup succeeded or was not required; false if setup was attempted and failed.
	 *
	 * \note The base implementation returns true.
	 * \note Subclasses that do not override this function will be treated as having completed setup successfully.
	 */
	virtual bool SetupNonPlayerControllerInput();

private:

	/** return false if Input-Setup was not or could not be completed, true otherwise. */
	bool SetupControllerInput();
};
