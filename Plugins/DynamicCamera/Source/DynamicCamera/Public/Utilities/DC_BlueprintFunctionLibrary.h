// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "DC_LogCategories.h"
#include "Data/DC_Enums.h"

#include "Kismet/BlueprintFunctionLibrary.h"
#include "DC_BlueprintFunctionLibrary.generated.h"

class APlayerCameraManager;
class APlayerController;

UCLASS(meta = (DisplayName = "DC Controller Blueprint Library", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ControllerUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	UFUNCTION(BlueprintPure, Category = "Dynamic Camera", DisplayName = "Get Player Camera Manager as", meta = (DeterminesOutputType = "InAsClass", HidePin = "WorldContextObject", DefaultToSelf = "WorldContextObject", InAsClass = "/Script/Camera.PlayerCameraManager"))
	static APlayerCameraManager* GetPlayerCameraManager(const UObject* WorldContextObject, TSubclassOf<APlayerCameraManager> InAsClass = nullptr);

	UFUNCTION(BlueprintPure, Category = "Dynamic Camera", DisplayName = "Get Player Controller as", meta = (DeterminesOutputType = "InAsClass", HidePin = "WorldContextObject", DefaultToSelf = "WorldContextObject", InAsClass = "/Script/GameFramework.PlayerController"))
	static APlayerController* GetPlayerController(const UObject* WorldContextObject, TSubclassOf<APlayerController> InAsClass = nullptr);

};

UCLASS(meta = (DisplayName = "DC Modifier Blueprint Library", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:

	static FViewport* GetWorldViewport(const UWorld* InWorld);

	UFUNCTION(BlueprintCallable, Category = "Dynamic Camera")
	static double GetDesktopScaleForGameWindow();
};

struct FRitchCurve;
class UCurveFloat;
enum class EDC_InterpolationType : uint8;

/**
 * @todo Reconsider implementation of Interpolation.
 * @todo Remove raw binary values/entries -> Replace with enum bitmask for named flags
 */
UCLASS(meta = (DisplayName = "DC Interpolation Blueprint Library", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_InterpUtils : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

	enum class EDC_CurveRangeType : uint8
	{
		Time,
		Value,
		None,
	};

public:

	struct InterpolationData
	{
		friend class UDC_InterpUtils;
		InterpolationData(double InInitial = 0.0, double InCurrent = 0.0, double InTarget = 0.0, EDC_InterpolationType InInterpolationType = EDC_InterpolationType::None, double InInterpolationModifier = 1, double* InElapsedTime = nullptr)
			: Initial{InInitial}
			, Current{InCurrent}
			, Target{InTarget}
			, Modifier{InInterpolationModifier}
			, ElapsedTime{InElapsedTime}
			, InterpolationType{InInterpolationType}
			, ValidCurveRanges{false}
		{
			InitialInterval = TInterval<double>
			{
				FMath::Min(Initial, Target),
				FMath::Max(Initial, Target)
			};

			CheckIntervalValidity(InitialInterval, Initial, Target, Current);
		};

		void SetCurve(const FRichCurve* InCurve)
		{
			if(!ensureMsgf(InCurve, TEXT("Invalid Curve provided.")))
			{
				return;
			}

			Curve = InCurve;

			UE_LOG(LogDCUtils, Verbose, TEXT("Provided Curve Has any Data: \"%s\"."), Curve->HasAnyData() ? TEXT("TRUE") : TEXT("FALSE"));

			ValidCurveRanges = true;
			ValidCurveRanges &= !CheckCurveRange(CurveTimeInterval, *Curve, EDC_CurveRangeType::Time);
			ValidCurveRanges &= !CheckCurveRange(CurveValueInterval, *Curve, EDC_CurveRangeType::Value);

			UE_LOG(LogDCUtils, Verbose, TEXT("Curve Ranges: %s"), ValidCurveRanges ? TEXT("Valid") : TEXT("Invalid"));
		}

		struct FDC_ProcessedData
		{
			bool Updated = false;
			bool TargetReached = false;
			double Value = 0;
		} OutData;

	private:

		double Initial = 0.0;
		double Current = 0.0;
		double Target = 0.0;

	protected:

		double Modifier = 1.0;
		double* ElapsedTime;

		TInterval<double> InitialInterval = TInterval<double>{};
		TInterval<double> CurveTimeInterval = TInterval<double>{};
		TInterval<double> CurveValueInterval = TInterval<double>{};

		EDC_InterpolationType InterpolationType = EDC_InterpolationType::None;

		const FRichCurve* Curve = nullptr;

		bool ValidCurveRanges = false;
	};

	static void Interpolate(const InterpolationData& InOutInterpolationData, double DeltaTime);

private:

	static bool CheckCurveRange(TInterval<double>& InInterval, const FRichCurve& InCurve, EDC_CurveRangeType InType = EDC_CurveRangeType::None);

	/** @todo use scoped enums for flag clarity */
	static bool CheckIntervalValidity(const TInterval<double>& InInterval, double InMin = 0, double InMax = 0, double InCurrent = 0);

	static bool ConditionalLog(const TInterval<double>& InInterval, const TCHAR* InLabel = TEXT(""));

};
