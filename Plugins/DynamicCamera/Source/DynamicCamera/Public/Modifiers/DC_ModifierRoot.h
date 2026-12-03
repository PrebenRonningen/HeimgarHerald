// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Data/DC_Enums.h"
#include "Misc/EnumClassFlags.h"
#include "Misc/EnumRange.h"
#include "UObject/WeakObjectPtrTemplates.h"

#include "DC_Modifier.h"
#include "DC_ModifierRoot.generated.h"

class USceneComponent;

/**
* @enum EDC_RotationAxesFlags
* @brief Bitmask flags representing individual rotation axes.
*
* This enum is used to selectively apply or evaluate Pitch, Yaw, and Roll components in various rotation - based systems such as camera control.
*
* Marked with `BitFlags` and `UseEnumValuesAsMaskValuesInEditor`, this enum can be exposed in both C++ and Blueprint using UPROPERTY bitmask metadata, allowing multi - axis selection through checkbox - style UI.
*
* @note Combine flags using bitwise operators or utility macros like EnumHasAnyFlags/AllFlags for checks.
* @note Use with `UPROPERTY(meta = (Bitmask, BitmaskEnum = "ERotationFlags"))` to expose as a bitmask in the editor.
*
* @see UDC_ModifierRoot
* @see FDC_ModifierRootSettings
* @see ENUM_CLASS_FLAGS(ERotationFlags)
* @see ENUM_RANGE_BY_COUNT(ERotationFlags, ERotationFlags::Count)
*/
UENUM(BlueprintType, meta = (DisplayName = "DC Rotation Flags", Category = "Dynamic Camera", BitFlags, UseEnumValuesAsMaskValuesInEditor = true))
enum class EDC_RotationAxesFlags : uint8
{
	None = 0x00 UMETA(Hidden),

	Roll = 0x01 UMETA(DisplayName = "Roll"),
	Pitch = 0x02 UMETA(DisplayName = "Pitch"),
	Yaw = 0x04 UMETA(DisplayName = "Yaw"),

	Count = 3 UMETA(Hidden),

	// (Roll | Pitch | Yaw) / 0x07 / 0b0111
	All = (Roll | Pitch | Yaw) UMETA(Hidden)
};
ENUM_CLASS_FLAGS(EDC_RotationAxesFlags);
ENUM_RANGE_BY_VALUES(EDC_RotationAxesFlags, EDC_RotationAxesFlags::Roll, EDC_RotationAxesFlags::Pitch, EDC_RotationAxesFlags::Yaw);

/**
 * @struct FDC_ModifierRootSettings DC_ModifierRoot.h "Modifiers/DC_ModifierRoot.h"
 * @brief Settings that define how the root camera modifier determines base location and rotation.
 *
 * This struct encapsulates all data required to configure the root dynamic camera modifier, including transform sourcing mode, control rotation use, axis filtering, and socket-based targeting.
 *
 * Used internally by UDC_ModifierRoot to initialize and update the base view transform before any subsequent modifier logic is applied.
 *
 * @see UDC_ModifierRoot
 * @see EDC_TargetSource
 * @see EDC_RotationAxesFlags
 */
USTRUCT(BlueprintType, meta = (DisplayName = "DC Root Modifier Settings", Category = "Dynamic Camera", ShowOnlyInnerProperties))
struct FDC_ModifierRootSettings
{
	GENERATED_BODY()

public:

	/**
	 * Determins how the base location and rotation are sourced from the ViewTarget.
	 *
	 * Determines the transform mode used by this modifier instance-whether to derive it from the ViewTarget, a specific socket, the eye viewpoint, or via local/world space offset.
	 * This value controls how the reference location and rotation are initialized before applying any additional offset or rotation logic.
	 *
	 * @see EDC_TargetSource
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	EDC_TargetSource TargetSource = EDC_TargetSource::ViewTarget;

	/** ControllerRotation is used - Exception : Not 'Always', Any TSubclassOf<APawn> may use ActorRotation if no controller was assigned. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera")
	bool bUseControlRotation = false;

	/**
	 * Bitmask to control which rotation axes (Pitch, Yaw, Roll) to apply from source to view rotation.
	 *
	 * Only the enabled axes in this mask will be applied from the source (e.g., ViewTarget rotation) to the resulting ViewRotation.
	 *
	 * @see EDC_RotationAxesFlags
	 */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (Bitmask, BitmaskEnum = "/Script/DynamicCamera.EDC_RotationAxesFlags"))
	int32 AppliedRotationAxesFlags = 0;

	/** Position in Local/World-Space Relative to Target. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "(TargetSource == EDC_TargetSource::Local || TargetSource == EDC_TargetSource::Absolute)", EditConditionHides))
	FVector Position = FVector::ZeroVector;

	/** Name of Socket on ViewTarget to use as Location and/or Rotation source. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (EditCondition = "TargetSource == EDC_TargetSource::Socket", EditConditionHides))
	FName SocketName = NAME_None;

	/**
	 * Gets the current rotation flags as a strongly typed enum.
	 *
	 * @return Rotation flags as an EDC_RotationAxesFlags bitmask.
	 */
	EDC_RotationAxesFlags GetRotationFlags() const
	{
		return static_cast<EDC_RotationAxesFlags>(AppliedRotationAxesFlags);
	}

	/**
	 * Returns true if a valid socket component is currently available and the specified socket exists.
	 *
	 * @return True if the cached socket component is valid and contains the target socket.
	 */
	inline bool HasValidSocket() const
	{
		if(CachedRawSocketComponent && CachedSocketName == SocketName)
		{
			return bSocketExist;
		}

		CachedSocketName = SocketName;
		bSocketExist = false;
		CachedRawSocketComponent = nullptr;

		return false;
	}

	/**
	 * Attempts to retrieve the cached socket component.
	 *
	 * @param[out] OutSocketComponent Reference to receive the component pointer.
	 * @return True if the component is valid and set; false otherwise.
	 */
	inline bool TryGetSocketComponent(const USceneComponent*& OutSocketComponent) const
	{
		OutSocketComponent = CachedRawSocketComponent;
		return CachedRawSocketComponent != nullptr;
	}

	/**
	 * Sets and validates the cached socket component. Caches lookup result internally.
	 *
	 * @param[in] InSocketComponent The socket component to cache.
	 * @returns True if the component was valid and contained the target socket.
	 */
	inline bool SetSocketComponent(const USceneComponent* InSocketComponent)
	{
		if(!InSocketComponent || SocketName.IsNone())
		{
			SocketComponent = nullptr;
			CachedRawSocketComponent = nullptr;
			bSocketExist = false;
			return false;
		}

		SocketComponent = InSocketComponent;
		CachedRawSocketComponent = InSocketComponent;
		CachedSocketName = SocketName;
		bSocketExist = InSocketComponent->DoesSocketExist(SocketName);
		return bSocketExist;
	}

private:

	/** Cached TWeakObjectPtr to the ViewTarget's socket component. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	TWeakObjectPtr<const USceneComponent> SocketComponent{};

	/** Cached raw pointer to the last socket component validated via SetSocketComponent. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	mutable const USceneComponent* CachedRawSocketComponent = nullptr;

	/** The socket name last used during validation. Used to detect when socket changes. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	mutable FName CachedSocketName = NAME_None;

	/** Cached result of DoesSocketExist() for the last-known component and socket name. */
	UPROPERTY(VisibleInstanceOnly, Category = "Dynamic Camera")
	mutable bool bSocketExist = false;

};

/**
 * @class UDC_ModifierRoot DC_ModifierRoot.h "Modifiers/DC_ModifierRoot.h"
 * @brief Root modifier for modifier stack. The Root Modifier, should always be the first modifier in any stack if the View-Target Transform is relevant.
 *
 * The root modifier defines the base location and rotation used by all subsequent modifiers in the stack.
 * This should almost always be the first modifier applied, as it establishes the initial reference frame.
 *
 * Exceptions may apply in custom stacks, but it's strongly recommended to begin with this modifier unless explicitly overridden.
 */
UCLASS(HideDropdown, meta = (DisplayName = "Root Modifier", Category = "Dynamic Camera"))
class DYNAMICCAMERA_API UDC_ModifierRoot : public UDC_Modifier
{
	GENERATED_BODY()
public:

	/** Constructor. */
	UDC_ModifierRoot(const FObjectInitializer& ObjectInitializer);

protected:

	virtual void ModifyCamera(float DeltaTime, FVector ViewLocation, FRotator ViewRotation, float FOV, FVector& NewViewLocation, FRotator& NewViewRotation, float& NewFOV) override;
	virtual void AddedToCamera(APlayerCameraManager* Camera) override;

private:

	/**
	 * Applies axis filtering and to input rotation.
	 * Only the enabled axes (Pitch, Yaw, Roll) of the input rotator is returned.
	 *
	 * @param[in] InRotation The source rotation to filter.
	 * @return Filtered rotation with only the enabled axes applied.
	 */
	FRotator ConstrainToRoationSettings(const FRotator& InRotation) const;

	/**
	 * Attempts to retrive the location and rotation of the assigned socket.
	 *
	 * This reads from the cached socket component, if valid, using the assigned socket name.
	 *
	 * @param[out] OutLocation Output socket location.
	 * @param[out] OutRotation Output socket rotation.
	 * @return True if the socket component was valid and the values were retrieved successfully.
	 */
	inline bool GetSocketLocationAndRotation(FVector& OutLocation, FRotator& OutRotation) const;

	/**
	 * Gathers all scene components on the actor (optionally including children) that contain a socket with the given name.
	 *
	 * @param[in] InViewTarget The actor to search.
	 * @param[in] InSocketName Name of the socket to look for.
	 * @param[in] bIncludeFromChildActors Whether to include components from child actors.
	 * @return Array of components containing the requested socket (may be empty).
	 */
	inline TArray<const USceneComponent*> GetSocketComponents(const AActor& InViewTarget, const FName& InSocketName, bool bIncludeFromChildActors = true) const;

	/**
	 * Attempts to resolve and cache the first valid socket component containing the specified socket.
	 *
	 * This is only called when a valid socket is not already cached.
	 *
	 * @param[in] InViewTarget The actor to search.
	 * @return True if a socket component was found and cached successfully.
	 */
	inline bool CacheSocketComponent(const AActor& InViewTarget);

	/**
	 * Ensures the modifier has a valid socket component cached if required.
	 *
	 * This only runs when TargetSource is set to Socket and a SocketName is assigned.
	 * It checks if the cached socket is valid; if not, it attempts to resolve and cache it.
	 *
	 * @param[in] InTarget The actor to search for a valid socket.
	 * @return True if a socket was successfully resolved and cached.
	 */
	inline bool CheckSocket(const AActor& InTarget);

protected:

	/** Root modifier settings, used to control base ViewTarget transform behavior. */
	UPROPERTY(EditInstanceOnly, BlueprintReadWrite, Category = "Dynamic Camera", meta = (ShowOnlyInnerProperties, DisplayAfter = "Tag Contatiner"))
	FDC_ModifierRootSettings Settings{};

};
