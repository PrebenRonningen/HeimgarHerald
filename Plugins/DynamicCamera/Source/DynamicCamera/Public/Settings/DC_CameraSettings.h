// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "DC_CameraSettings.generated.h"

UCLASS(BlueprintType, config=Game, defaultconfig, meta=(DisplayName="C-Beams Camera"))
class DYNAMICCAMERA_API UDC_CameraSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:

	UDC_CameraSettings();
};
