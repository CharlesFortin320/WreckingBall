#include "UI/StationPrompt/WB_StationPrompt_Base.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_StationPrompt_Base)

void UWB_StationPrompt_Base::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(bPromptShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
}

void UWB_StationPrompt_Base::SetPromptState(bool bShown, bool bAvailable)
{
	if (bShown == bPromptShown && bAvailable == bPromptAvailable)
	{
		return;
	}
	const bool bWasShown = bPromptShown;
	bPromptShown = bShown;
	bPromptAvailable = bAvailable;
	SetVisibility(bShown ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	OnPromptStateChanged(bShown, bAvailable, bWasShown);
}
