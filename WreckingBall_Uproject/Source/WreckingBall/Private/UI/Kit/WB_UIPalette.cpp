#include "UI/Kit/WB_UIPalette.h"
#include "UI/Motion/WB_UIMotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_UIPalette)

bool UWB_UIPalette::FindColor(FGameplayTag Tag, FLinearColor& OutColor) const
{
	if (const FLinearColor* Found = Colors.Find(Tag))
	{
		OutColor = *Found;
		return true;
	}
	// Magenta makes a missing token visible on screen instead of hiding it.
	OutColor = FLinearColor(1.f, 0.f, 1.f, 1.f);
	return false;
}

bool UWB_UIPalette::FindSurface(FGameplayTag Tag, FWB_UISurface& OutSurface) const
{
	if (const FWB_UISurface* Found = Surfaces.Find(Tag))
	{
		OutSurface = *Found;
		return true;
	}
	OutSurface = FWB_UISurface();
	return false;
}
