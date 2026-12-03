// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Components/GameFrameworkComponent.h"
#include "DC_PlayerCameraManagerComponent.generated.h"

class APlayerCameraManager;
class APlayerController;

namespace DyncamicCamera
{
	namespace EventTags
	{
		static const FName ComponenetAdded(TEXT("DynamicCamer.CameraManagerComponentAdded"));
		static const FName ComponenetRemoved(TEXT("DynamicCamer.CameraManagerComponentRemoved"));
	}
}


UCLASS(Blueprintable, BlueprintType, Within=PlayerCameraManager, meta = (BlueprintSpawnableComponent, DisplayName = "DC Player Camera Manager Component", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_PlayerCameraManagerComponent : public UGameFrameworkComponent
{
	GENERATED_BODY()

	friend class ADC_PlayerCameraManager;

public:

	UDC_PlayerCameraManagerComponent(const FObjectInitializer& ObjectInitializer = FObjectInitializer::Get());

	virtual void InitializeComponent() override;
	virtual void BeginPlay() override;
	//virtual void TickComponent(float DeltaTime, enum ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) overri

protected:

	/**
	* Called when a component is registered, after Scene is set, but before CreateRenderState_Concurrent or OnCreatePhysicsState are called.
	*/
	virtual void OnRegister() override;

	/**
	 * Called when a component is unregistered. Called after DestroyRenderState_Concurrent and OnDestroyPhysicsState are called.
	 */
	//virtual void OnUnregister() override;

public:

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	APlayerCameraManager* GetPlayerCameraManager() const;

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	APlayerController* GetPlayerController() const;

protected:

	virtual void PreApplyCameraModifiers(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dynamic Camera")
	void PreApplyCameraModifiers_Blueprint(FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV, float DeltaTime);

	virtual void PostApplyCameraModifiers(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV);

	UFUNCTION(BlueprintImplementableEvent, Category = "Dynamic Camera")
	void PostApplyCameraModifiers_Blueprint(FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV, float DeltaTime);

private:

	void ComponentPreModiyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV);
	void ComponentPostModiyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV);

	void UpdateOwningPlayerCameraManager();
	void UpdateOwningPlayerController();

protected:

	UPROPERTY(BlueprintReadWrite, Category = "Dynamic Camera")
	TArray<TObjectPtr<UCameraModifier>> RuntimeModifierList{};
	UPROPERTY()
	APlayerCameraManager* OwningPlayerCameraManager = nullptr;
	UPROPERTY()
	APlayerController* OwningPlayerController = nullptr;

};
