// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "StateTreeTaskBase.h"
#include "StateTreeConditionBase.h"

#include "FPT_ShooterStateTreeUtility.generated.h"

class AFPT_ShooterNPC;
class AAIController;
class AFPT_ShooterAIController;

/**
 *  Instance data struct for the FStateTreeLineOfSightToTargetCondition condition
 */
USTRUCT()
struct FFPT_StateTreeLineOfSightToTargetConditionInstanceData
{
	GENERATED_BODY()
	
	/** Targeting character */
	UPROPERTY(EditAnywhere, Category = "Context")
	TObjectPtr<AFPT_ShooterNPC> Character;

	/** Target to check line of sight for */
	UPROPERTY(EditAnywhere, Category = "Condition")
	TObjectPtr<AActor> Target;

	/** Max allowed line of sight cone angle, in degrees */
	UPROPERTY(EditAnywhere, Category = "Condition")
	float LineOfSightConeAngle = 35.0f;

	/** Number of vertical line of sight checks to run to try and get around low obstacles */
	UPROPERTY(EditAnywhere, Category = "Condition")
	int32 NumberOfVerticalLineOfSightChecks = 5;

	/** If true, the condition passes if the character has line of sight */
	UPROPERTY(EditAnywhere, Category = "Condition")
	bool bMustHaveLineOfSight = true;
};

/**
 *  StateTree condition to check if the character is grounded
 */
USTRUCT(DisplayName = "Has Line of Sight to Target", Category="Shooter")
struct FFPT_StateTreeLineOfSightToTargetCondition : public FStateTreeConditionCommonBase
{
	GENERATED_BODY()

	/** Set the instance data type */
	using FInstanceDataType = FFPT_StateTreeLineOfSightToTargetConditionInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Default constructor */
	FFPT_StateTreeLineOfSightToTargetCondition() = default;
	
	/** Tests the StateTree condition */
	virtual bool TestCondition(FStateTreeExecutionContext& Context) const override;

#if WITH_EDITOR
	/** Provides the description string */
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif

};

////////////////////////////////////////////////////////////////////

/**
 *  Instance data struct for the Face Towards Actor StateTree task
 */
USTRUCT()
struct FFPT_StateTreeFaceActorInstanceData
{
	GENERATED_BODY()

	/** AI Controller that will determine the focused actor */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> Controller;

	/** Actor that will be faced towards */
	UPROPERTY(EditAnywhere, Category = Input)
	TObjectPtr<AActor> ActorToFaceTowards;
};

/**
 *  StateTree task to face an AI-Controlled Pawn towards an Actor
 */
USTRUCT(meta=(DisplayName="Face Towards Actor", Category="Shooter"))
struct FFPT_StateTreeFaceActorTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** Constructor */
	FFPT_StateTreeFaceActorTask()
	{
		// disable tick
		bShouldCallTick = false;

		// skip state change events if this is sustained
		bShouldStateChangeOnReselect = false;
	}

	/* Ensure we're using the correct instance data struct */
	using FInstanceDataType = FFPT_StateTreeFaceActorInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Runs when the owning state is entered */
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Runs when the owning state is ended */
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // WITH_EDITOR
};

////////////////////////////////////////////////////////////////////

/**
 *  Instance data struct for the Face Towards Location StateTree task
 */
USTRUCT()
struct FFPT_StateTreeFaceLocationInstanceData
{
	GENERATED_BODY()

	/** AI Controller that will determine the focused location */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AAIController> Controller;

	/** Location that will be faced towards */
	UPROPERTY(EditAnywhere, Category = Parameter)
	FVector FaceLocation = FVector::ZeroVector;
};

/**
 *  StateTree task to face an AI-Controlled Pawn towards a world location
 */
USTRUCT(meta=(DisplayName="Face Towards Location", Category="Shooter"))
struct FFPT_StateTreeFaceLocationTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** Constructor */
	FFPT_StateTreeFaceLocationTask()
	{
		// disable tick
		bShouldCallTick = false;

		// skip state change events if this is sustained
		bShouldStateChangeOnReselect = false;
	}

	/* Ensure we're using the correct instance data struct */
	using FInstanceDataType = FFPT_StateTreeFaceLocationInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Runs when the owning state is entered */
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Runs when the owning state is ended */
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // WITH_EDITOR
};

////////////////////////////////////////////////////////////////////

/**
 *  Instance data struct for the Set Random Float StateTree task
 */
USTRUCT()
struct FFPT_StateTreeSetRandomFloatData
{
	GENERATED_BODY()

	/** Minimum random value */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float MinValue = 0.0f;

	/** Maximum random value */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float MaxValue = 0.0f;

	/** Output calculated value */
	UPROPERTY(EditAnywhere, Category = Output)
	float OutValue = 0.0f;
};

/**
 *  StateTree task to calculate a random float value within the specified range
 */
USTRUCT(meta=(DisplayName="Set Random Float", Category="Shooter"))
struct FFPT_StateTreeSetRandomFloatTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** Constructor */
	FFPT_StateTreeSetRandomFloatTask()
	{
		// disable tick
		bShouldCallTick = false;

		// skip state change events if this is sustained
		bShouldStateChangeOnReselect = false;
	}

	/* Ensure we're using the correct instance data struct */
	using FInstanceDataType = FFPT_StateTreeSetRandomFloatData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Runs when the owning state is entered */
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // WITH_EDITOR
};

////////////////////////////////////////////////////////////////////

/**
 *  Instance data struct for the Shoot At Target StateTree task
 */
USTRUCT()
struct FFPT_StateTreeShootAtTargetInstanceData
{
	GENERATED_BODY()

	/** NPC that will do the shooting */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AFPT_ShooterNPC> Character;

	/** Target to shoot at */
	UPROPERTY(EditAnywhere, Category = Input)
	TObjectPtr<AActor> Target;
};

/**
 *  StateTree task to have an NPC shoot at an actor
 */
USTRUCT(meta=(DisplayName="Shoot at Target", Category="Shooter"))
struct FFPT_StateTreeShootAtTargetTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** Constructor */
	FFPT_StateTreeShootAtTargetTask()
	{
		// disable tick
		bShouldCallTick = false;

		// skip state change events if this is sustained
		bShouldStateChangeOnReselect = false;
	}

	/* Ensure we're using the correct instance data struct */
	using FInstanceDataType = FFPT_StateTreeShootAtTargetInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Runs when the owning state is entered */
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Runs when the owning state is ended */
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // WITH_EDITOR
};

////////////////////////////////////////////////////////////////////

/**
 *  Instance data struct for the Sense Enemies StateTree task
 */
USTRUCT()
struct FFPT_StateTreeSenseEnemiesInstanceData
{
	GENERATED_BODY()

	/** Sensing AI Controller */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AFPT_ShooterAIController> Controller;

	/** Sensing NPC */
	UPROPERTY(EditAnywhere, Category = Context)
	TObjectPtr<AFPT_ShooterNPC> Character;

	/** Sensed actor to target */
	UPROPERTY(EditAnywhere, Category = Output)
	TObjectPtr<AActor> TargetActor;

	/** Sensed location to investigate */
	UPROPERTY(EditAnywhere, Category = Output)
	FVector InvestigateLocation = FVector::ZeroVector;

	/** Tag required on sensed actors */
	UPROPERTY(EditAnywhere, Category = Parameter)
	FName SenseTag = FName("Player");

	/** StateTree delegate to broadcast when the AI should move to investigate something suspicious */
	UPROPERTY(EditAnywhere)
	FStateTreeDelegateDispatcher OnInvestigateLocationDelegate;

	/** StateTree delegate to broadcast when the AI has detected an enemy and should attack it */
	UPROPERTY(EditAnywhere)
	FStateTreeDelegateDispatcher OnSeeEnemyDelegate;

	/** StateTree delegate to broadcast when the AI has lost track of its target */
	UPROPERTY(EditAnywhere)
	FStateTreeDelegateDispatcher OnForgetEnemyDelegate;

	/** Line of sight cone half angle to consider a full sense */
	UPROPERTY(EditAnywhere, Category = Parameter)
	float DirectLineOfSightCone = 85.0f;

	/** Strength of the last processed stimulus */
	UPROPERTY(EditAnywhere)
	float LastStimulusStrength = 0.0f;

	UPROPERTY(EditAnywhere)
	float LastStimulusTime = 0.0f;
};

/**
 *  StateTree task to have an NPC process AI Perceptions and sense nearby enemies
 */
USTRUCT(meta=(DisplayName="Sense Enemies", Category="Shooter"))
struct FFPT_StateTreeSenseEnemiesTask : public FStateTreeTaskCommonBase
{
	GENERATED_BODY()

	/** Constructor */
	FFPT_StateTreeSenseEnemiesTask()
	{
		// disable tick
		bShouldCallTick = false;

		// skip state change events if this is sustained
		bShouldStateChangeOnReselect = false;
	}

	/* Ensure we're using the correct instance data struct */
	using FInstanceDataType = FFPT_StateTreeSenseEnemiesInstanceData;
	virtual const UStruct* GetInstanceDataType() const override { return FInstanceDataType::StaticStruct(); }

	/** Runs when the owning state is entered */
	virtual EStateTreeRunStatus EnterState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

	/** Runs when the owning state is ended */
	virtual void ExitState(FStateTreeExecutionContext& Context, const FStateTreeTransitionResult& Transition) const override;

#if WITH_EDITOR
	virtual FText GetDescription(const FGuid& ID, FStateTreeDataView InstanceDataView, const IStateTreeBindingLookup& BindingLookup, EStateTreeNodeFormatting Formatting = EStateTreeNodeFormatting::Text) const override;
#endif // WITH_EDITOR
};

////////////////////////////////////////////////////////////////////
