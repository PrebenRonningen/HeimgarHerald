// Copyright Meteor Games. All Rights Reserved.

#include "DataAssets/DC_ModifierStackData.h"

#include "Modifiers/DC_Modifier.h"
#include "Data/DC_GameplayTags.h"

UDC_ModifierStackData::UDC_ModifierStackData(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierStackGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Data_DataAsset_ModifierStack);
}
