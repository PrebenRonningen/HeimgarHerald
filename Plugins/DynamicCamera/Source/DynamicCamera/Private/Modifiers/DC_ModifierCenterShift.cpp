// Copyright Meteor Games. All Rights Reserved.

#include "Modifiers/DC_ModifierCenterShift.h"
#include "UnrealClient.h"
#include "Data/DC_GameplayTags.h"
#include "Utilities/DC_BlueprintFunctionLibrary.h"

UDC_ModifierCenterShift::UDC_ModifierCenterShift(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	ModifierGameplayTags.Reset();
	ModifierGameplayTags.AddTagFast(DynamicCamera::DynamicCamera_Modifier_CenterShift);

	FViewport::ViewportResizedEvent.AddUObject(this, &ThisClass::OnViewportResize);
}

bool UDC_ModifierCenterShift::ModifyCamera(float DeltaTime, FMinimalViewInfo& InOutPOV)
{
	InOutPOV.OffCenterProjectionOffset = Settings.OffCenterProjectionOffset;

	return Super::ModifyCamera(DeltaTime, InOutPOV);
}

#if WITH_EDITOR
void UDC_ModifierCenterShift::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	CalculateResolutionInfo();
	Super::PostEditChangeProperty(PropertyChangedEvent);
}
#endif

void UDC_ModifierCenterShift::SetScreenCenterShift(const FVector2D& InScreenCenterShift)
{
	Settings.OffCenterProjectionOffset = InScreenCenterShift;
}

FVector2D UDC_ModifierCenterShift::GetScreenCenterShift() const
{
	return Settings.OffCenterProjectionOffset;
}

void UDC_ModifierCenterShift::OnViewportResize(FViewport* InViewport, uint32 InValue)
{
	CalculateResolutionInfo();
}

void UDC_ModifierCenterShift::CalculateResolutionInfo()
{
	const FViewport* Viewport = UDC_ModifierUtils::GetWorldViewport(GetWorld());

	if(!Viewport)
	{
		return;
	}

	FDisplayMetrics DisplayMetrics{};
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);

	Settings.WindowResolutionPixels.X = DisplayMetrics.PrimaryDisplayWidth;
	Settings.WindowResolutionPixels.Y = DisplayMetrics.PrimaryDisplayHeight;

	const TSharedPtr<FGlobalTabmanager>& GlobalTabmanager = FGlobalTabmanager::Get();
	if(const SWindow* RootWindow = GlobalTabmanager->GetRootWindow().Get())
	{
		Settings.WindowResolutionPixels = RootWindow->GetClientSizeInScreen().IntPoint();
	}

	Settings.ViewportResolutionPixels = Viewport->GetSizeXY();

	Settings.AspectRatio = Settings.ViewportResolutionPixels.Y ? Settings.ViewportResolutionPixels.X / static_cast<double>(Settings.ViewportResolutionPixels.Y) : 0;

	Settings.CenterShift = FVector2D(Settings.ViewportResolutionPixels) * Settings.OffCenterProjectionOffset;
}
