// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "UObject/UObjectGlobals.h"

#include "DC_Modifier.h"
#include "DC_ModifierOffset.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "DC Offset Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierOffsetSettings
{
	GENERATED_BODY()

public:

	/**
	 * Relative offset to View-Location in World-Space.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FVector AbsoluteOffset = FVector::ZeroVector;

	/**
	 * Relative offset to View-Location in Local-Space respecting the orientation of the View-Rotation.
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FVector LocalOffset = FVector::ZeroVector;

};

UCLASS(HideDropdown, meta = (DisplayName = "Offset Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierOffset : public UDC_Modifier
{
	GENERATED_BODY()

public:

	UDC_ModifierOffset(const FObjectInitializer& ObjectInitializer);

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;

public:

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetAbsoluteOffset(const FVector& InAbsoluteOffset);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	void SetLocalOffset(const FVector& InLocalOffset);

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Absolut Offset"))
	FVector GetAbsoluteOffset() const;

	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Dynamic Camera", meta = (ReturnDisplayName = "Local Offset"))
	FVector GetLocalOffset() const;

protected:

	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierOffsetSettings Settings{};

};
