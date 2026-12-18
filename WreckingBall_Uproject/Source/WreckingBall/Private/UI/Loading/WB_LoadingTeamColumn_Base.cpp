#include "UI/Loading/WB_LoadingTeamColumn_Base.h"

#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "UI/Loading/WB_LoadingPlayerCard_Base.h"
#include "UI/Loading/WB_LoadingScreenData.h"

void UWB_LoadingTeamColumn_Base::SetTeam(const FWB_LoadingTeamEntry& Team, const TArray<FWB_LoadingPlayerEntry>& NewCards)
{
	if (TeamNameText)
	{
		TeamNameText->SetJustification(bLeftSide ? ETextJustify::Left : ETextJustify::Right);
		TeamNameText->SetText(Team.Definition.DisplayName.ToUpper());
		TeamNameText->SetColorAndOpacity(FSlateColor(Team.Definition.LabelColor));
	}

	for (int32 Index = 0; Index < NewCards.Num(); ++Index)
	{
		if (UWB_LoadingPlayerCard_Base* Card = GetOrCreateCard(Index))
		{
			Card->SetEntry(NewCards[Index]);
			Card->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		}
	}

	// Cards left over from a bigger team stay for later, hidden.
	for (int32 Index = NewCards.Num(); Index < Cards.Num(); ++Index)
	{
		if (Cards[Index])
		{
			Cards[Index]->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

UWB_LoadingPlayerCard_Base* UWB_LoadingTeamColumn_Base::GetOrCreateCard(int32 Index)
{
	if (Cards.IsValidIndex(Index) && Cards[Index])
	{
		return Cards[Index];
	}
	if (!CardList || !CardClass)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: CardList or CardClass is missing, no player card."), *GetName());
		return nullptr;
	}

	UWB_LoadingPlayerCard_Base* Card = CreateWidget<UWB_LoadingPlayerCard_Base>(this, CardClass);
	if (!Card)
	{
		return nullptr;
	}
	CardList->AddChild(Card);
	if (Index >= Cards.Num())
	{
		Cards.SetNum(Index + 1);
	}
	Cards[Index] = Card;

	// A card added during the slide starts at its place on the slide.
	if (SlideStartTime >= 0.0)
	{
		ApplySlide(static_cast<float>(GetRealTime() - SlideStartTime));
	}
	return Card;
}

void UWB_LoadingTeamColumn_Base::PlayEnterAnim()
{
	SlideStartTime = GetRealTime();
	ApplySlide(0.f);
}

bool UWB_LoadingTeamColumn_Base::ApplySlide(float Elapsed)
{
	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!Data)
	{
		return true;
	}

	const float Side = bLeftSide ? -1.f : 1.f;
	const float Duration = FMath::Max(Data->CardSlideTween.Duration, KINDA_SMALL_NUMBER);
	bool bAllArrived = true;

	for (int32 Index = 0; Index < Cards.Num(); ++Index)
	{
		UWB_LoadingPlayerCard_Base* Card = Cards[Index];
		if (!Card)
		{
			continue;
		}
		const float Alpha = FMath::Clamp((Elapsed - Index * Data->CardSlideStagger) / Duration, 0.f, 1.f);
		const float Eased = Data->CardSlideTween.Evaluate(Alpha);
		Card->SetRenderTranslation(FVector2D(Side * Data->CardSlideDistance * (1.f - Eased), 0.f));
		Card->SetRenderOpacity(Alpha);
		bAllArrived &= Alpha >= 1.f;
	}
	return bAllArrived;
}

void UWB_LoadingTeamColumn_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (SlideStartTime >= 0.0 && ApplySlide(static_cast<float>(GetRealTime() - SlideStartTime)))
	{
		SlideStartTime = -1.0;
	}
}
