#include "UI/Loading/WB_LoadingTipBar_Base.h"

#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "UI/Loading/WB_LoadingScreenData.h"

void UWB_LoadingTipBar_Base::StartTips()
{
	ShowNextTip();
	TipStartTime = GetRealTime();
	if (TipText)
	{
		TipText->SetRenderOpacity(0.f);
	}
}

void UWB_LoadingTipBar_Base::ShowNextTip()
{
	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!Data || Data->Tips.IsEmpty())
	{
		if (TipText)
		{
			TipText->SetText(FText::GetEmpty());
		}
		return;
	}

	const int32 Count = Data->Tips.Num();
	int32 Next = FMath::RandRange(0, Count - 1);
	if (Count > 1 && Next == TipIndex)
	{
		Next = (Next + FMath::RandRange(1, Count - 1)) % Count;
	}
	TipIndex = Next;

	if (TipText)
	{
		TipText->SetText(Data->Tips[TipIndex]);
	}
}

void UWB_LoadingTipBar_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateSpinner(Spinner);

	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (TipStartTime < 0.0 || !Data || !TipText)
	{
		return;
	}

	const float Duration = FMath::Max(Data->TipDuration, KINDA_SMALL_NUMBER);
	const float Fade = FMath::Clamp(Data->TipFadeDuration, 0.f, Duration * 0.5f);
	float Elapsed = static_cast<float>(GetRealTime() - TipStartTime);

	if (Elapsed >= Duration)
	{
		ShowNextTip();
		TipStartTime = GetRealTime();
		Elapsed = 0.f;
	}

	// Fade in at the start of a tip, fade out at its end.
	float Opacity = 1.f;
	if (Fade > 0.f)
	{
		Opacity = FMath::Min(FMath::Clamp(Elapsed / Fade, 0.f, 1.f), FMath::Clamp((Duration - Elapsed) / Fade, 0.f, 1.f));
	}
	TipText->SetRenderOpacity(Opacity);
}
