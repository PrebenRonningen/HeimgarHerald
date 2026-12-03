// Copyright Meteor Games. All Rights Reserved.

#include "Utilities/DC_BlueprintFunctionLibrary.h"

#include "Data/DC_Enums.h"

#include "Camera/PlayerCameraManager.h"
#include "GameFramework/PlayerController.h"
#include "GenericPlatform/GenericPlatformApplicationMisc.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Templates/SubclassOf.h"
#include "Runtime/Engine/Classes/Curves/CurveFloat.h"

//---------------------------------------------------------------------//
//                         DC Controller Utils                         //
//---------------------------------------------------------------------//
#pragma region DC Controller Utils
APlayerCameraManager* UDC_ControllerUtils::GetPlayerCameraManager(const UObject* WorldContextObject, TSubclassOf<APlayerCameraManager> InAsClass)
{
	if(!WorldContextObject)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObjectChecked(WorldContextObject);
	if(!World)
	{
		return nullptr;
	}

	const APlayerController* PlayerController = World->GetFirstPlayerController();
	if(!PlayerController)
	{
		return nullptr;
	}

	APlayerCameraManager* PlayerCameraManager = PlayerController->PlayerCameraManager;
	if(!PlayerCameraManager)
	{
		return nullptr;
	}

	return PlayerCameraManager;
}

APlayerController* UDC_ControllerUtils::GetPlayerController(const UObject* WorldContextObject, TSubclassOf<APlayerController> InAsClass)
{
	if(!WorldContextObject)
	{
		return nullptr;
	}

	const UWorld* World = GEngine->GetWorldFromContextObjectChecked(WorldContextObject);
	if(!World)
	{
		return nullptr;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if(!PlayerController)
	{
		return nullptr;
	}

	return PlayerController;
}

#pragma endregion DC Controller Utils

//---------------------------------------------------------------------//
//                           DC Interp Utils                           //
//---------------------------------------------------------------------//
#pragma region DC Interp Utils

#include "Curves/CurveFloat.h"

void UDC_InterpUtils::Interpolate(const InterpolationData& InOutInterpolationData, double DeltaTime)
{
	const InterpolationData& InData = InOutInterpolationData;
	InterpolationData::FDC_ProcessedData& OutData = const_cast<InterpolationData::FDC_ProcessedData&>(InOutInterpolationData.OutData);

	// early exit
	switch(InData.InterpolationType)
	{
		case EDC_InterpolationType::Duration:
		{
			const FRichCurve* Curve = InData.Curve;
			if(Curve && InData.ValidCurveRanges)
			{
				if((Curve->GetNumKeys() > 1) && InData.ElapsedTime)
				{
					if(((*InData.ElapsedTime) * InData.Modifier) >= InData.CurveTimeInterval.Size())
					{
						OutData.Updated = true;
						OutData.Value = InData.Target;
						OutData.TargetReached = true;
						return;
					}
				}
			}
		}
		default:
		{
			if(FMath::IsNearlyZero(FMath::Abs(InData.Target - InData.Current)) || !InData.InitialInterval.Contains(InData.Current))
			{
				OutData.Updated = true;
				OutData.Value = InData.Target;
				OutData.TargetReached = true;
				return;
			}
		}
	}

	const double RemainingDelta = FMath::Abs(InData.Target - InData.Current);
	const double InitialDelta = (InData.Target - InData.Initial);
	const double CurrentDelta = (InData.Initial - InData.Current);

	const double Progress = FMath::Abs(CurrentDelta / InitialDelta);

	const int8 Sign = FMath::Sign(InitialDelta);

	switch(InData.InterpolationType)
	{
		case EDC_InterpolationType::None:
		{
			// modifier controlls progress speed (TimeMultiplier)
			double NewProgress = (InData.Modifier * DeltaTime);

			OutData.Value = InData.Current + (NewProgress * Sign);

			OutData.TargetReached = !InData.InitialInterval.Contains(OutData.Value);
			OutData.Value = FMath::Clamp(OutData.Value, InData.InitialInterval.Min, InData.InitialInterval.Max);
			break;
		}
		case EDC_InterpolationType::Lerp:
		{
			if(!InData.ElapsedTime)
			{
				return;
			}

			double CatchAll = 0;
			double& ElapsedTime = (InData.ElapsedTime) ? *InData.ElapsedTime : CatchAll;

			// modifier controlls progress speed (TimeMultiplier)
			ElapsedTime += DeltaTime;
			double Alpha = ElapsedTime * InData.Modifier;

			const FRichCurve* Curve = InData.Curve;
			if(Curve && InData.ValidCurveRanges)
			{
				const double CurveProgress = ElapsedTime * InData.Modifier;
				if(Curve->GetNumKeys() > 1)
				{
					if (Curve->GetLastKey().Value != 0)
					{
						Alpha = Curve->Eval(InData.CurveTimeInterval.Min + CurveProgress) / Curve->GetLastKey().Value;
					}

					if((InData.CurveTimeInterval.Min + CurveProgress) >= InData.CurveTimeInterval.Max)
					{
						Alpha = 1;
						OutData.TargetReached = true;
						ElapsedTime = 0;
					}
				}
				else if(!Curve->IsEmpty() && Curve->GetLastKey().Value != 0)
				{
					Alpha = FMath::Clamp(Curve->GetLastKey().Value, -1, 1);
					if(Alpha >= Curve->Eval(0))
					{
						Alpha = 1;
						OutData.TargetReached = true;
						ElapsedTime = 0;
					}
				}
			}
			else
			{
				Alpha = FMath::Clamp(Alpha, 0, 1);
				if(Alpha >= 1)
				{
					Alpha = 1;
					OutData.TargetReached = true;
					ElapsedTime = 0;
				}
			}

			const double NewProgress = FMath::Lerp(InData.Initial, InData.Target, Alpha);
			const double Result = NewProgress;

			OutData.Value = Result;

			break;
		}
		case EDC_InterpolationType::Rate:
		{
			// Modifier controlls distance covered per second.
			double ProgressRate = InData.Modifier;

			const FRichCurve* Curve = InData.Curve;
			if(Curve && InData.ValidCurveRanges)
			{
				if(Curve->GetNumKeys() > 1)
				{
					ProgressRate *= Curve->Eval(InData.CurveTimeInterval.Min + (Progress * InData.CurveTimeInterval.Size()));
				}
				else if(!Curve->IsEmpty())
				{
					ProgressRate *= Curve->Eval(0);
				}
			}

			const double NewProgress = InData.Current + ((ProgressRate * Sign) * DeltaTime);
			const double Result = NewProgress;

			OutData.Value = Result;

			break;
		}
		case EDC_InterpolationType::Duration:
		{
			// modifier controlls progress speed (TimeMultiplier)
			if(!InData.ElapsedTime)
			{
				return;
			}

			double CatchAll = 0;
			double& ElapsedTime = (InData.ElapsedTime) ? *InData.ElapsedTime : CatchAll;

			ElapsedTime += DeltaTime * InData.Modifier;

			double CurveNewValue = 0;

			const FRichCurve* Curve = InData.Curve;
			if(Curve && InData.ValidCurveRanges)
			{
				if(Curve->GetNumKeys() > 1)
				{
					CurveNewValue = Curve->Eval(InData.CurveTimeInterval.Min + (ElapsedTime / InData.CurveTimeInterval.Size()));
				}
				else if(!Curve->IsEmpty())
				{
					CurveNewValue = Curve->Eval(0);
				}
			}
			else
			{
				CurveNewValue = ElapsedTime / (InData.Modifier == 0 ? 1: InData.Modifier);

				if(CurveNewValue >= 1)
				{
					OutData.TargetReached = true;
				}
			}

			const double Result = FMath::Lerp(InData.Initial, InData.Target, CurveNewValue);
			OutData.Value = Result;
			OutData.TargetReached = (CurveNewValue >= 1);
			break;
		}
		default:
			return;
			break;
	}

	OutData.Updated = true;
}

#pragma endregion DC Interp Utils

//---------------------------------------------------------------------//
//                          DC Modifier Utils                          //
//---------------------------------------------------------------------//

#include "Engine/GameViewportClient.h"

#if WITH_EDITOR
#include "LevelEditorViewport.h"
#endif

FViewport* UDC_ModifierUtils::GetWorldViewport(const UWorld* InWorld)
{
	if(InWorld)
	{
		switch(InWorld->WorldType)
		{
			case EWorldType::Type::Game:
			case EWorldType::Type::PIE:
			case EWorldType::Type::GamePreview:
			{
				if(const UGameInstance* GameInstance = InWorld->GetGameInstance())
				{
					if(const UGameViewportClient* GameViewportClient = GameInstance->GetGameViewportClient())
					{
						return GameViewportClient->Viewport;
					}
				}

				return (GEngine && GEngine->GameViewport) ? GEngine->GameViewport->Viewport : nullptr;
			}
			break;
#if WITH_EDITOR
			case EWorldType::Type::Editor:
			case EWorldType::Type::EditorPreview:
			{
				for(const FLevelEditorViewportClient* ViewportClient : GEditor->GetLevelViewportClients())
				{
					if(ViewportClient && ViewportClient->Viewport && ViewportClient->GetWorld() == InWorld)
					{
						return ViewportClient->Viewport;
					}
				}
			}
			break;
#endif
			default:
				break;
		}
	}
	return nullptr;
}

double UDC_ModifierUtils::GetDesktopScaleForGameWindow()
{
	if(!GEngine || !GEngine->GameViewport) return 1.0;

	TSharedPtr<SWindow> Win = GEngine->GameViewport->GetWindow();
	if(!Win.IsValid()) return 1.0;

	const FVector2D pos = Win->GetPositionInScreen();
	const FVector2D size = Win->GetSizeInScreen();
	const FVector2D center = pos + size * 0.5;

	return FPlatformApplicationMisc::GetDPIScaleFactorAtPoint(center.X, center.Y);
}

//---------------------------------------------------------------------//
//                       DC Interpolation Utils                        //
//---------------------------------------------------------------------//

UENUM(meta=(Bitflags))
enum class ECurveStateFlag : uint8
{
	NONE			= 0,

	VALIDINTERVAL	= 1 << 0,
	FINITEINTERVAL	= 1 << 1,

	GREATERTHANMAX	= 1 << 2,
	LESSTHANMIN		= 1 << 3,
	NOTCONTAINED	= 1 << 4,
	OUTSIDEINTERVAL	= 1 << 5,

	VALID = VALIDINTERVAL|FINITEINTERVAL,
	REASON = GREATERTHANMAX|LESSTHANMIN|NOTCONTAINED|OUTSIDEINTERVAL,
};
ENUM_CLASS_FLAGS(ECurveStateFlag)

bool UDC_InterpUtils::CheckCurveRange(TInterval<double>& InInterval, const FRichCurve& InCurve, EDC_CurveRangeType InType)
{
	InInterval = TInterval<double>{1,-1};
	// No data = invalid range. Same "is invalid" return convention as ConditionalLog below.
	if (!InCurve.HasAnyData()) return true;
	float Min, Max = 0;

	
	switch (InType)
	{
	case EDC_CurveRangeType::Time:
		InCurve.GetTimeRange(Min, Max);
		InInterval = TInterval<double>{Min, Max};
		break;
	case EDC_CurveRangeType::Value:
		InCurve.GetValueRange(Min, Max);
		InInterval = TInterval<double>{Min, Max};
		break;
	default:
		break;
	}

	const TCHAR* Label = (InType == EDC_CurveRangeType::Time) ? TEXT("Time") : TEXT("Value");

	UE_LOG(LogDCUtils, Verbose, TEXT("Curve-%s-Range = (Min: %f, Max: %f)"), Label, InInterval.Min, InInterval.Max);

	return ConditionalLog(InInterval, Label);
}

bool UDC_InterpUtils::CheckIntervalValidity(const TInterval<double>& InInterval, double InMin, double InMax, double InCurrent)
{
	ECurveStateFlag bFlags = ECurveStateFlag::NONE;
	bFlags |= InInterval.IsValid()					? ECurveStateFlag::VALIDINTERVAL : ECurveStateFlag::NONE;
	bFlags |= FMath::IsFinite(InInterval.Size())	? ECurveStateFlag::FINITEINTERVAL : ECurveStateFlag::NONE;
	bFlags |= (InCurrent > InInterval.Max)			? ECurveStateFlag::GREATERTHANMAX : ECurveStateFlag::NONE;
	bFlags |= (InCurrent < InInterval.Min)			? ECurveStateFlag::LESSTHANMIN : ECurveStateFlag::NONE;
	bFlags |= !InInterval.Contains(InCurrent)		? ECurveStateFlag::NOTCONTAINED : ECurveStateFlag::NONE;
	bFlags |= (InCurrent >= InInterval.Min && InCurrent <= InInterval.Max) ? ECurveStateFlag::OUTSIDEINTERVAL : ECurveStateFlag::NONE;

	const FString LogMessage = FString::Printf(TEXT("InterpolationData may be invalid: %s%s%s"),
		*FString::Printf(TEXT("\n | Min(%f), Current(%f), Max(%f)."), InMin, InCurrent, InMax),
		*FString::Printf(TEXT("\n | Interval.Min == %f, Interval.Max == %f."), InInterval.Min, InInterval.Max),
		*FString::Printf(TEXT("\n | Interval.IsValid() == \"%s\", Interval.Size() == %f, Interval.Contains(Current) == \"%s\"."),
		(bFlags & ECurveStateFlag::VALIDINTERVAL) == ECurveStateFlag::VALIDINTERVAL ? TEXT("true") : TEXT("false"),
		InInterval.Size(),
		(bFlags & ECurveStateFlag::NOTCONTAINED) == ECurveStateFlag::NOTCONTAINED ? TEXT("false") : TEXT("true")));

	
	UE_CLOG((bFlags & ECurveStateFlag::REASON) != ECurveStateFlag::NONE, LogDCUtils, Warning, TEXT("%s"), *LogMessage);

	const FString IntervalRangeMessage = FString::Printf(TEXT("%s%s%s%s%s"),
		(bFlags & ECurveStateFlag::REASON) == ECurveStateFlag::REASON ?
		TEXT("Interval Range Message:") : TEXT("IntervalRangeMessage: NoMessage."),
		(bFlags & ECurveStateFlag::GREATERTHANMAX) == ECurveStateFlag::GREATERTHANMAX ?
		*FString::Printf(TEXT("\n | Current surpassed Interval-Max: Current %f, Max %f."), InCurrent, InInterval.Max) : TEXT("GreaterThanMax"),
		(bFlags & ECurveStateFlag::LESSTHANMIN) == ECurveStateFlag::LESSTHANMIN ?
		*FString::Printf(TEXT("\n | Current subceeded Interval-Min: Current %f, Min %f."), InCurrent, InInterval.Min) : TEXT("LessThanMin"),
		(bFlags & ECurveStateFlag::NOTCONTAINED) == ECurveStateFlag::NOTCONTAINED ?
		*FString::Printf(TEXT("\n | Current not contained by Interval: Current %f."), InCurrent) : TEXT("NotContained"),
		(bFlags & ECurveStateFlag::OUTSIDEINTERVAL) == ECurveStateFlag::OUTSIDEINTERVAL ?
		*FString::Printf(TEXT("\n | ((Current > Max) || (Current < Min))\n | ((%f > %f) || (%f < %f))."),
			InCurrent, InInterval.Max, InCurrent, InInterval.Min) : TEXT("OutsideInterval"));

	UE_CLOG((bFlags & ECurveStateFlag::REASON) != ECurveStateFlag::NONE, LogDCUtils, Warning, TEXT("%s"), *IntervalRangeMessage);

	return (bFlags & ECurveStateFlag::VALID) != ECurveStateFlag::NONE;
}

// NOTE: returns true when the interval is NOT fully valid ("is invalid") - SetCurve negates the result
// into ValidCurveRanges. Keep the return convention and the call-site negation in sync.
bool UDC_InterpUtils::ConditionalLog(const TInterval<double>& InInterval, const TCHAR* InLabel)
{
	ECurveStateFlag bFlags = ECurveStateFlag::NONE;
	bFlags |= InInterval.IsValid()					? ECurveStateFlag::VALIDINTERVAL : ECurveStateFlag::NONE;
	bFlags |= FMath::IsFinite(InInterval.Size())	? ECurveStateFlag::FINITEINTERVAL : ECurveStateFlag::NONE;

	const FString LogMessage = FString::Printf(TEXT("Provided Curve %s-Range: \"%s\". %s Curve %s-Range: \"%s\".%s"),
		InLabel,
		(bFlags & ECurveStateFlag::VALIDINTERVAL) == ECurveStateFlag::VALIDINTERVAL ? TEXT("Valid") : TEXT("Invalid"),
		(bFlags & ECurveStateFlag::VALIDINTERVAL) == ECurveStateFlag::VALIDINTERVAL ? TEXT("") : *FString::Printf(TEXT(" Min(%f) > Max(%f)."), InInterval.Min, InInterval.Max),
		InLabel,
		(bFlags & ECurveStateFlag::FINITEINTERVAL) == ECurveStateFlag::FINITEINTERVAL ? TEXT("Finite") : TEXT("NAN/INF"),
		(bFlags & ECurveStateFlag::FINITEINTERVAL) == ECurveStateFlag::FINITEINTERVAL ? TEXT("") : *FString::Printf(TEXT(" Range: %f."), InInterval.Size()));

	UE_CLOG((bFlags & ECurveStateFlag::VALID) != ECurveStateFlag::VALID, LogDCUtils, Warning, TEXT("%s"), *LogMessage);
	
	return (bFlags & ECurveStateFlag::VALID) != ECurveStateFlag::VALID;
}
