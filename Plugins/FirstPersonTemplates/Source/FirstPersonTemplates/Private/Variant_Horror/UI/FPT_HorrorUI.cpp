// Copyright Epic Games, Inc. All Rights Reserved.


#include "Variant_Horror/UI/FPT_HorrorUI.h"
#include "Variant_Horror/FPT_HorrorCharacter.h"

void UFPT_HorrorUI::SetupCharacter(AFPT_HorrorCharacter* HorrorCharacter)
{
	HorrorCharacter->OnSprintMeterUpdated.AddDynamic(this, &UFPT_HorrorUI::OnSprintMeterUpdated);
	HorrorCharacter->OnSprintStateChanged.AddDynamic(this, &UFPT_HorrorUI::OnSprintStateChanged);
}

void UFPT_HorrorUI::OnSprintMeterUpdated(float Percent)
{
	// call the BP handler
	BP_SprintMeterUpdated(Percent);
}

void UFPT_HorrorUI::OnSprintStateChanged(bool bSprinting)
{
	// call the BP handler
	BP_SprintStateChanged(bSprinting);
}
