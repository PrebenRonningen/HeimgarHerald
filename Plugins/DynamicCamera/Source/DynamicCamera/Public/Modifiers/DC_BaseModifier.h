// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameplayTagContainer.h"

#include "Camera/CameraModifier.h"
#include "DC_BaseModifier.generated.h"

class UDC_Modifier;
class UDC_ModifierStackData;

struct FPropertyChangedEvent;
struct FPostCDOCompiledContext;

UCLASS(Abstract, EditInlineNew, DefaultToInstanced, NotBlueprintType, NotBlueprintable, AutoExpandCategories = "Dynamic Camera", meta = (IsBlueprintBase = false))
class DYNAMICCAMERA_API UDC_BaseModifier : public UCameraModifier
{
	GENERATED_BODY()

public:

	UDC_BaseModifier(const FObjectInitializer& ObjectInitializer);

	virtual void AddedToCamera(APlayerCameraManager* Camera) override;
	virtual bool ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV) override;
	virtual bool ProcessViewRotation(class AActor* ViewTarget, float DeltaTime, FRotator& OutViewRotation, FRotator& OutDeltaRot) override;

	virtual void UpdateAlpha(float DeltaTime) override;

	virtual void PostLoad() override;
	virtual void BeginDestroy() override;
	virtual void PreSave(FObjectPreSaveContext SaveContext) override;

	/**
	 * Extension of ACameraManager::DisplayDebug(), Called on every Enabled Camera Modifier in APlayerCameraManager's ModifierList
	 * 
	 * Allows camera modifiers to output debug text during "showdebug camera"
	 */
	virtual void DisplayDebug(class UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos) override;

protected:

	/** Called automatically by DC_BaseModifier::DisplayDebug() */
	virtual void WorldSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos);

	/** Called automatically by DC_BaseModifier::DisplayDebug() */
	virtual void ScreenSpaceDebugDrawing(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos);

public:

	UFUNCTION(BlueprintCallable)
	float GetAlpha() const { return Alpha; }

	UFUNCTION(BlueprintCallable)
	void ResetAlpha() { Alpha = 0; }
	
	UFUNCTION(BlueprintCallable)
	bool IsDebug() const { return bDebug; };

	// ToDo: Add/Finish CustomAlpha & Custom AlphaCurve

	// ToDo: Add a way to listen to when ViewTarget is Updated

	// ToDo: Add a way for Modfiers to Sepuku:tm: when finished

	virtual bool ModifyDynamicCamera(float DeltaTime, FMinimalViewInfo& InOutPOV);

protected:

	virtual float GetTargetAlpha() override;

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;
	virtual void ModifyPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings) override;

	UFUNCTION()
	virtual void ModifyDynamicCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV);

	UFUNCTION()
	virtual void ModifyDynamicPostProcess(float DeltaTime, float& PostProcessBlendWeight, FPostProcessSettings& PostProcessSettings);

public:

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (AllowPrivateAccess,DisplayName = "Tag Container"))
	FGameplayTagContainer ModifierGameplayTags;

	/** Transient Runtime Data */
	UPROPERTY(BlueprintReadOnly, Transient, DuplicateTransient, Category = "Dynamic Camera")
	TObjectPtr<UDC_BaseModifier> RuntimeModifier;

	UPROPERTY(BlueprintReadOnly, Transient, DuplicateTransient, Category = "Dynamic Camera")
	TWeakObjectPtr<const UDC_BaseModifier> SourceModifier;

	UPROPERTY(BlueprintReadOnly, Transient, DuplicateTransient, Category = "Dynamic Camera")
	TWeakObjectPtr<const UDC_ModifierStackData> ModifierStackSource;

	/** Transient Runtime Data */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "CameraModifier", meta = (DisplayAfter = "bExclusive"))
	uint8 bCustomPriority : 1;

	/**
	 * @brief If this modifier is be *dormant* the first time it's added to the modifier stack.
	 * If \c true the Modifier is *disabled* immidiately before being added to the modifier stack. Otherwise, the modifier starts as *enabled*
	 * @note If \c bIsDormant is \c true, it is *disabled* immediately, then \c bIsDormant is set to \c false
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Dynamic Camera|Advanced", AdvancedDisplay)
	uint8 bIsDormant : 1;
};
