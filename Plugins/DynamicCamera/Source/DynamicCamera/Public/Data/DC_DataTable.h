// Copyright Meteor Games. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#include "Engine/DataTable.h"
#include "DC_DataTable.generated.h"

USTRUCT(BlueprintType, Blueprintable)
struct DYNAMICCAMERA_API FDC_ModifierTableRow : public FTableRowBase
{
	GENERATED_BODY()

};

USTRUCT(BlueprintType, meta = (DisplayName = "DC Modifier Stack Table Row", Category = "Dynamic Camera"))
struct DYNAMICCAMERA_API FDC_ModifierStackTableRow : public FTableRowBase
{
	GENERATED_BODY()

};
