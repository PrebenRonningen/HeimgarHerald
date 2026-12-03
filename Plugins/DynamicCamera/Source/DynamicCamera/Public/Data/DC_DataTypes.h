// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "GameplayTagContainer.h"
#include "Math/BoxSphereBounds.h"

#include "DC_Enums.h"
#include "DC_DataTypes.generated.h"

USTRUCT(BlueprintType, meta = (DisplayName = "DC Frame Margin Config", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct DYNAMICCAMERA_API FDC_FrameMargin
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (UIMin = 0.0, UIMax = 2.0, Units = "Times", Tooltip = "Entry frustum margine to consider Target for framing"))
	FVector2D EntryZone = FVector2D(1.05f, 1.05f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (UIMin = 0.0, UIMax = 2.0, Units = "Times", Tooltip = "Exit frustum margine to consider removing Target for framing"))
	FVector2D ExitZone = FVector2D(1.10f, 1.10f);

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (UIMin = 0.0, UIMax = 5.0, Units = "Seconds", Tooltip = "Time Required outside ExitZone to be no longer viable for framing, to avoid frequent entering and exiting."))
	float ExitLingerTime = 2.5f;

};

USTRUCT(BlueprintType, meta = (DisplayName = "DC Frame Target Config", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct DYNAMICCAMERA_API FDC_FrameTargetConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (FullyExpand, DisplayName = "Tag Container"))
	FGameplayTagContainer TagContainer{};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	EDC_FrameTargetPriority Priority = EDC_FrameTargetPriority::None;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ToolTip = "Will be considerd even if other actors have higher Priorities."))
	bool bForcePriority = false;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (UIMin = 0.0, UIMax = 1.0))
	double Weight = 0.5;

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	FDC_FrameMargin FrameFrustumBufferMargin{};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (UIMin = 0.0, UIMax = 5.0, Units = "Seconds", Tooltip = "How long the Actor Target should still be considered for framing after Destruction."))
	double LocationLingerTime = 2.0;

};

USTRUCT(BlueprintType, meta = (DisplayName = "Frame Target Class Config", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct DYNAMICCAMERA_API FDC_FrameTargetClassConfig
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ForceInlineRow, ShowTreeView, BlueprintBaseOnly, OnlyPlaceable))
	TSoftClassPtr<AActor> TargetClass{};

	UPROPERTY(EditDefaultsOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "TargetClass != nullptr", EditConditionHides))
	FDC_FrameTargetConfig FrameTargetConfig{};

	UPROPERTY(VisibleAnywhere, Category = "EditorOnly")
	FString DisplayName = TEXT("NAME_None");

	/**
	* Compares two Frame Target Class Configs for equality.
	*
	* @param Rhs The other Frame Target Class Config to compare with.
	* @return true if the TargetClass' are equal, false otherwise.
	*/
	[[nodiscard]] FORCEINLINE bool operator==(const FDC_FrameTargetClassConfig& Rhs) const
	{
		return (TargetClass == Rhs.TargetClass);
	}

	/**
	* Compares two Frame Target Class Configs for inequality.
	*
	* @param Rhs The other Frame Target Class Config to compare with.
	* @return true if the TargetClass' are not equal, false otherwise.
	*/
	[[nodiscard]] FORCEINLINE bool operator!=(const FDC_FrameTargetClassConfig& Rhs) const
	{
		return !(*this == Rhs);
	}

#if WITH_EDITOR
	void UpdateDisplayName()
	{
		DisplayName = TargetClass.IsValid() ? TargetClass.ToSoftObjectPath().GetAssetName() : TEXT("NAME_None");
	}
#endif

};

FORCEINLINE uint32 GetTypeHash(const FDC_FrameTargetClassConfig& Config)
{
	return GetTypeHash(Config.TargetClass);
}

USTRUCT(BlueprintType, meta = (DisplayName = "Frame Target", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct DYNAMICCAMERA_API FDC_FrameTarget
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Dynamic Camera")
	TWeakObjectPtr<AActor> Target = nullptr;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera")
	FVector LastKnownLocation = FVector{};

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera")
	FBoxSphereBounds Bounds{};

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Dynamic Camera|Data")
	FDC_FrameTargetConfig FrameTargetConfig{};

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera|Data")
	double TimeSinceInvalid = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera|Data")
	double TimeSinceExit = 0.0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera|Data")
	uint8 bIsValid : 1 = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera|Data")
	uint8 bInFrame : 1 = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dynamic Camera|Data")
	uint8 bInExitZone : 1 = 0;

};

struct FFramingFrustumData
{
	double NearPlane{10.0};
	double FarPlane{300000.0};
	double AspectRatioPOV{16.0 / 9.0};
	double AspectRatioViewport{NAN};
	double AspectRatio{NAN};
	double FOV{NAN};

	FVector2D HalfFOVradXY = FVector2D(0.0, 0.0);
	FVector2D AxisMultiplier = FVector2D(1.0, 1.0);
	FVector2D CenterProjectionOffset = FVector2D(0.0, 0.0);

	FMatrix ViewRotationMatrix{FMatrix::Identity};
	FMatrix ProjectionMatrix{FMatrix::Identity};
	FMatrix ViewProjectionMatrix{FMatrix::Identity};

	FVector Location;
	FRotator Rotation;
};
