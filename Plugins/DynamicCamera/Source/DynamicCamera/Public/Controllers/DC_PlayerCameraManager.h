// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Camera/PlayerCameraManager.h"
#include "DC_PlayerCameraManager.generated.h"

class UCameraModifier_CameraShake;
class UDC_ModifierStackData;
class UDC_Modifier; 
class UDC_BaseModifier;
class UDC_PlayerCameraManagerComponent;

class AActor;
class APlayerController;

class FDelegateHandle;
struct FViewTargetTransitionParams;
struct FComponentRequestHandle;

UCLASS(meta = (DisplayName = "C-Beams Player Camera Manager", Category = "C-Beams|Dynamic Camera"))
class DYNAMICCAMERA_API ADC_PlayerCameraManager : public APlayerCameraManager
{
	GENERATED_BODY()

public:

	ADC_PlayerCameraManager(const FObjectInitializer& ObjectInitializer);

	virtual void BeginPlay() override;

	virtual void PreInitializeComponents() override;
	virtual void PostInitializeComponents() override;

	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	virtual void InitializeFor(APlayerController* PC) override;

	virtual void SetViewTarget(AActor* NewViewTarget, FViewTargetTransitionParams TransitionParams = FViewTargetTransitionParams()) override;
	virtual void DisplayDebug(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

	virtual void UpdateCamera(float DeltaTime) override;


	virtual void ApplyCameraModifiers(float DeltaTime, FMinimalViewInfo& InOutPOV) override;

protected:
	
	virtual void DoUpdateCamera(float DeltaTime) override;
	virtual void UpdateViewTarget(FTViewTarget& OutVT, float DeltaTime) override;

public:

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera|Shake")
	void SetCameraShakeDriver(const TSubclassOf<UCameraModifier_CameraShake>& InCameraShakeDriverClass);

	// // Temporary function for cam shake MVP/trailer.
	// UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera|Shake")
	// void PlayCameraShake(float DamageAmount, TSubclassOf<UCameraShakeBase> InShakeClass);

	/**
	 * @brief Takes a single DCModifier as a source, duplicates the source if RuntimeModifier is not valid. Adds RuntimeModifier to Stack.
	 * @details \c RuntimeModifier in \p InNewModifier is a \c TWeakObjectPtr to the duplicat if \c AddModifier return true.
	 * @param[in] UDC_Modifier* InNewModifier an instantiated DCModifier object.
	 * @return \c true if modifier was successfully added to stack, \c false otherwise.
	 */
	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Add Modifier"))
	bool AddModifier_Blueprint(UDC_Modifier* InNewModifier);
	bool AddModifier(UDC_Modifier* InNewModifier);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Remove Modifier"))
	bool RemoveModifier_Blueprint(UDC_Modifier* InModifier, bool bImmediate = false);
	bool RemoveModifier(const UDC_Modifier* InModifier, bool bImmediate = false);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Add Modifier Stack Data", ReturnDisplayName = "bSuccess"))
	bool AddModifierStackData_Blueprint(UDC_ModifierStackData* InModifierStackData, bool& bOutAllModifierAdded);
	bool AddModifierStackData(UDC_ModifierStackData* InModifierStackData, bool& bOutAllModifierAdded);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Remove Modifier Stack Data", ReturnDisplayName = "bSuccess"))
	bool RemoveModifierStackData_Blueprint(UDC_ModifierStackData* InModifierStackData, bool& bOutAllModifiersRemoved, bool bImmidiate = false);
	bool RemoveModifierStackData(const UDC_ModifierStackData* InModifierStackData, bool& bOutAllModifiersRemoved, bool bImmidiate = false);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Clear All Modifier Stack Data", ReturnDisplayName = "bSuccess"))
	bool ClearAllModifierStackData_Blueprint(bool& bOutAllStacksRemoved, bool bImmidiate = true);
	bool ClearAllModifierStackData(bool& bOutAllStacksRemoved, bool bImmidiate = true);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Set Default Modifier Stack Data", ReturnDisplayName = "bSuccess"))
	bool SetDefaultModifierStackData_Blueprint(UDC_ModifierStackData* InNewDefaultModifierStack, bool bReplaceExisting = false);
	bool SetDefaultModifierStackData(UDC_ModifierStackData* InNewDefaultModifierStack, bool bReplaceExisting = false);

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Apply Default Modifier Stack Data", ReturnDisplayName = "bSuccess"))
	bool ApplyDefaultModifierStackData_Blueprint();
	bool ApplyDefaultModifierStackData();

	UFUNCTION(BlueprintCallable, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Get Active Modifier Stack Data", ReturnDisplayName = "Active Modifier Stack Data"))
	const UDC_ModifierStackData* GetActiveModifierStackData() const;

protected:

	/** ~DEBUG~ */
	void WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos);
	void ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos);
	/** ~DEBUG~ */

private:

	void HandleActorExtension(AActor* Actor, FName EventName);

	/** ~HELPER FUNCTIONS~ */
	UDC_BaseModifier* FindOrCreateRuntimeModifier(UDC_Modifier* InModifier);

#if WITH_EDITORONLY_DATA	
	void UpdateDebugRuntimeModifierListView();
#endif
	/** ~HELPER FUNCTIONS~ */

protected:

	TArray<TSharedPtr<FComponentRequestHandle>> ComponentRequestHandles{};

	// // Temporary Property for cam shake MVP/trailer.
	// // Eventually we'll have a way to apply different shake patterns for different contexts.
	// // For now, just this one.
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera|Shake")
	// TSubclassOf<UCameraShakeBase> DamageShakeClass;

	// // Temporary Property for cam shake MVP/trailer.
	// // At this upper limit of damage, the shake effect plays at 100%.
	// // Any damage above this doesn't affect shake magnitude.
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera|Shake")
	// float DamageShakeMaxDamage = 100.f;

	// // Temporary Property for cam shake MVP/trailer.
	// // If DamageAmount is lower than this number * DamageShakeMaxDamage, then there will be no shake.
	// UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera|Shake")
	// float DamageShakeMinScale = 0.1f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Default Modifier Stack", ShowInnerProperties, DisplayAfter = "bAutoApplyDefaultModifierStack"))
	TObjectPtr<UDC_ModifierStackData> DefaultModifierStackData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera")
	TEnumAsByte<EAspectRatioAxisConstraint> AspectRatioConstraint = EAspectRatioAxisConstraint::AspectRatio_MaintainYFOV;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera", meta = (DisplayName = "Active Modifier Stack", ShowInnerProperties))
	TObjectPtr<UDC_ModifierStackData> ActiveModifierStackData;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera")
	TArray<UDC_PlayerCameraManagerComponent*> PlayerCameraManagerComponents{};

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "C-Beams|Dynamic Camera", meta = (ShowInnerProperties, DisplayAfter = "bAutoApplyDefaultModifierStack"))
	uint8 bAutoApplyDefaultModifierStack : 1;
	
#if WITH_EDITORONLY_DATA
	UPROPERTY(EditAnywhere, Category = "C-Beams|Dynamic Camera|Debug", meta = (AllowPrivateAccess = "true", ShowInnerProperties))
	TArray<UDC_Modifier*> DebugRuntimeModifierListView{};

	UPROPERTY(EditAnywhere, Category = "C-Beams|Dynamic Camera|Debug", meta = (AllowPrivateAccess = "true"))
	bool bViewModifierList = false;

#endif
};
