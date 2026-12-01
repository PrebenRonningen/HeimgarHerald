// Copyright Meteor Games. All Rights Reserved.

#include "DataAssets/DC_PlayerCameraManagerData.h"

#include "Data/DC_GameplayTags.h"

UDC_PlayerCameraManagerData::UDC_PlayerCameraManagerData(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	CameraManagerGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Data_DataAsset_CameraManagerData);
}
