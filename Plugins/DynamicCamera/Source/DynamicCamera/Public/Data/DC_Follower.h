// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Math/UnrealMathUtility.h"
#include "Misc/TVariantMeta.h"
#include "Templates/IsFloatingPoint.h"


namespace DC_Internal
{
	template <typename T>
	struct TCustomLerp
	{
		/** True only for types with a dedicated specialization below. */
		static constexpr bool Value = false;

		static T Lerp(const T& A, const T& B, double Alpha)
		{
			return FMath::Lerp(A, B, Alpha);
		}
	};

	template <>
	struct TCustomLerp<int32>
	{
		static constexpr bool Value = true;

		static int32 Lerp(const int32& A, const int32& B, double Alpha)
		{
			return FMath::RoundToInt(FMath::Lerp(static_cast<double>(A), static_cast<double>(B), Alpha));
		}
	};

	template <>
	struct TCustomLerp<FRotator>
	{
		static constexpr bool Value = true;

		static FRotator Lerp(const FRotator& A, const FRotator& B, double Alpha)
		{
			const FRotator Delta = (B - A).GetNormalized();
			return A + Alpha * Delta;
		}
	};

	template <>
	struct TCustomLerp<FQuat>
	{
		static constexpr bool Value = true;

		static FQuat Lerp(const FQuat& A, const FQuat& B, double Alpha)
		{
			return FQuat::Slerp(A, B, Alpha);
		}
	};
}

template <typename T>
struct TLerpPolicy
{
	static T Interpolate(const T& A, const T& B, double Alpha)
	{
		return DC_Internal::TCustomLerp<T>::Lerp(A, B, Alpha);
	}
};

template <typename T>
struct TDC_Follower
{
	T Target{};

	T Current{};

	T Initial{};

	double Alpha = 0.0;

	void Interpolate(double InAlpha)
	{
		Alpha = InAlpha;
		Current = TLerpPolicy<T>::Interpolate(Initial, Target, Alpha);
	}

	// ToDo: Make Tolerance part of DCFollower struct
	void InterpolateToTarget(double DeltaTime, double Duration, double Tolerance = KINDA_SMALL_NUMBER)
	{
		if (HasReachedTarget(Tolerance))
		{
			Current = Target;
			Alpha = 1.0;
			return;
		}
		
		if (Duration <= 0.0)
		{
			Current = Target;
			Alpha = 1.0;
			return;
		}

		const double StepAlpha = 1.0 - FMath::Exp(-DeltaTime / Duration);
		Current = TLerpPolicy<T>::Interpolate(Current, Target, StepAlpha);
	}

	void SetTarget(const T& NewTarget)
	{
		Target = NewTarget;
	}

	void Return()
	{
		Target = Initial;
	}

	void Reverse()
	{
		Swap(Initial, Target);
	}

	void Reset(const T& NewInitial, const T& NewTarget)
	{
		Initial = NewInitial;
		Target = NewTarget;
		Alpha = 0.0;
		Current = Initial;
	}

	// ToDo: Make Tolerance part of DCFollower struct
	bool HasReachedTarget(double Tolerance = KINDA_SMALL_NUMBER) const
	{
		if constexpr (TIsFloatingPoint<T>::Value)
		{
			return FMath::IsNearlyEqual(Current, Target, Tolerance);
		}
		else if constexpr (std::is_same_v<T, int32>) // TIsSame was deprecated in favour of std::is_same
		{
			return Current == Target;
		}
		else
		{
			return Current.Equals(Target, Tolerance);
		}
	}
};

using FDC_FollowerInt = TDC_Follower<int32>;
using FDC_FollowerFloat = TDC_Follower<float>;
using FDC_FollowerDouble = TDC_Follower<double>;
using FDC_FollowerVector = TDC_Follower<FVector>;
using FDC_FollowerRotator = TDC_Follower<FRotator>;
using FDC_FollowerQuat = TDC_Follower<FQuat>;
