// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "UObject/UObjectGlobals.h"

// General
UENUM(BlueprintType, meta = (DisplayName = "DC Interpolation Type", Category = "Dynamic Camera"))
enum class EDC_InterpolationType : uint8
{
	None		UMETA(DisplayName = "None"),
	Lerp		UMETA(DisplayName = "Lerp"),
	Rate		UMETA(DisplayName = "Rate"),
	Duration	UMETA(DisplayName = "Duration"),
	Velocity	UMETA(DisplayName = "Velocity"),
	Distance	UMETA(DisplayName = "Distance"),

	Count		UMETA(Hidden),
};
ENUM_RANGE_BY_COUNT(EDC_InterpolationType, EDC_InterpolationType::Count);

/**
 * @brief EDC_ValidationNodePins designated to be used in Blueprint nodes as named execution pins.
 * Utilized in UFUNCTIONS woith meta tag ExpandEnumAsExecs
 *
 * @details UFUNCTION(BlueprintCallable, meta = (ExpandEnumAsExecs = "NamedExecPins"))
 * void Foo(EDC_ValidationNodePins& NamedExecPins);
 *
 * @see ExpandBoolAsExecs
 * @see UDC_ControllerComponent
 *
 */
UENUM()
enum class EDC_ValidationNodePins : uint8
{
	Valid		UMETA(DisplayName = "Is Valid"),
	NotValid	UMETA(DisplayName = "Is Not Valid"),
};

/**
 * @brief Defines how the position and rotation are sourced from a Target.
 *
 * This enum represents mutually exclusive modes controlling how a camera modifier obtains its reference transform (position and rotation).
 *
 * Each mode specifies a distinct method for deriving the base position and rotation:
 *
 * **Manual Override (None):** Overrides both position and rotation manually.\n
 * **View Target Transform:** Uses the ViewTarget's world position and rotation.\n
 * **View Target Eye-Height:** Uses the ViewTarget's eye viewpoint (e.g., Actor or Pawn eye height). Target must be an AActor or subclass.\n
 * **Socket Transform:** Uses a named socket on the ViewTarget as the source of both position and rotation.\n
 * **Local Position:** A position relative to ViewTarget's position.\n
 * **Absolut Position:** A position in world space.\n
 *
 * @note This enum is not a bitmask; only one mode should be selected at a time.
 *
 * @see UDC_ModifierRoot
 * @see FDC_ModifierRootSettings
 * @see ENUM_RANGE_BY_COUNT(EDC_TargetSource, EDC_TargetSource::Count)
 */
UENUM(BlueprintType, meta = (DisplayName = "DC Target Source Mode", Category = "Dynamic Camera"))
enum class EDC_TargetSource : uint8
{
	/** Use the ViewTarget's Location and Rotation. */
	ViewTarget		UMETA(DisplayName = "View Target Transform"),
	/** Use ViewTarget's Eye ViewPoint (e.g., Actor/Pawn Eye Height). Target expected as AActor Class/Subclass. */
	EyeHeight		UMETA(DisplayName = "View Target Eye-Height"),
	/** Use a named socket on the ViewTarget as the location and rotation source target. */
	Socket			UMETA(DisplayName = "Socket Transform"),

	/** Position is relative to ViewTarget's position. */
	Local			UMETA(DisplayName = "Local Position"),
	/** Position in world space. */
	Absolute		UMETA(DisplayName = "Absolute Position"),

	/** Overrides both location and rotation manually. */
	None			UMETA(DisplayName = "Manual Override"),

	Count			UMETA(Hidden),
};
ENUM_RANGE_BY_COUNT(EDC_TargetSource, EDC_TargetSource::Count);

// Adaptive Framing
UENUM(BlueprintType, meta = (DisplayName = "DC Frame Target Priority", Category = "Dynamic Camera"))
enum class EDC_FrameTargetPriority : uint8
{
	None		UMETA(DisplayName = "None"),

	Low			UMETA(DisplayName = "Low"),
	Medium		UMETA(DisplayName = "Medium"),
	Heigh		UMETA(DisplayName = "Heigh"),
	Critical	UMETA(DisplayName = "Critical"),

	Count		UMETA(Hidden)
};
ENUM_RANGE_BY_COUNT(EDC_FrameTargetPriority, EDC_FrameTargetPriority::Count);
