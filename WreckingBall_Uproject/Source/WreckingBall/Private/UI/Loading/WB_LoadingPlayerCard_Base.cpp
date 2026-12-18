#include "UI/Loading/WB_LoadingPlayerCard_Base.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Session/WB_SessionTags.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Loading/WB_LoadingScreenData.h"
#include "UI/Motion/WB_MotionPlayer.h"

namespace WB_LoadingCard
{
	/** Shows or collapses Widget (null is ignored). */
	void SetShown(UWidget* Widget, bool bShown)
	{
		if (Widget)
		{
			Widget->SetVisibility(bShown ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
		}
	}
}

void UWB_LoadingPlayerCard_Base::SetEntry(const FWB_LoadingPlayerEntry& Entry)
{
	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!Data)
	{
		return;
	}

	const bool bSamePlayer = CurrentEntry.PlayerId == Entry.PlayerId && CurrentEntry.bIsBot == Entry.bIsBot && CurrentEntry.TeamIndex >= 0;
	const bool bBecameReady = bSamePlayer
		&& !CurrentEntry.LoadState.MatchesTagExact(WBTags::Loading_State_Ready)
		&& Entry.LoadState.MatchesTagExact(WBTags::Loading_State_Ready);

	if (Avatar)
	{
		Avatar->SetBrushColor(Entry.Color);
	}
	if (AvatarLabel)
	{
		AvatarLabel->SetText(Entry.Label);
	}
	if (NameText)
	{
		FSlateFontInfo Font = NameText->GetFont();
		Font.SkewAmount = Entry.bIsBot ? Data->BotNameSkew : 0.f;
		NameText->SetFont(Font);
		if (Entry.bIsBot)
		{
			NameText->SetColorAndOpacity(FSlateColor(Data->BotNameColor));
		}
		else
		{
			NameText->SetColorAndOpacity(HumanNameColor);
		}
		NameText->SetText(UWB_UILibrary::TruncateDisplayName(Entry.DisplayName, FText::GetEmpty(), Font, NameMaxWidth));
	}

	ApplyState(Entry);
	CurrentEntry = Entry;

	if (bBecameReady)
	{
		PlayReadyPopAnim();
	}
}

void UWB_LoadingPlayerCard_Base::ApplyState(const FWB_LoadingPlayerEntry& Entry)
{
	using namespace WB_LoadingCard;
	const UWB_LoadingScreenData* Data = GetLoadingData();
	const FGameplayTag& State = Entry.LoadState;

	const bool bReady = State.MatchesTagExact(WBTags::Loading_State_Ready);
	const bool bLoading = State.MatchesTagExact(WBTags::Loading_State_Loading);
	const bool bDropped = State.MatchesTagExact(WBTags::Loading_State_Dropped);
	const bool bConnecting = !bReady && !bLoading && !bDropped; // Connecting, or no state yet.
	const bool bKnownPercent = bLoading && Entry.LoadPercent >= 0;

	SetShown(ReadyBadge, bReady);
	SetShown(LoadBar, bKnownPercent);
	SetShown(PercentText, bKnownPercent);
	SetShown(StateSpinner, bConnecting || (bLoading && !bKnownPercent));
	SetShown(StateText, bReady || bConnecting || bDropped);

	if (bKnownPercent)
	{
		const float Alpha = FMath::Clamp(Entry.LoadPercent, 0, 100) / 100.f;
		if (LoadBar)
		{
			LoadBar->SetPercent(Alpha);
		}
		if (PercentText)
		{
			FNumberFormattingOptions Options;
			Options.MaximumFractionalDigits = 0;
			PercentText->SetText(FText::AsPercent(Alpha, &Options));
		}
	}

	if (StateText && Data)
	{
		if (bReady)
		{
			StateText->SetText(ReadyText);
			StateText->SetColorAndOpacity(FSlateColor(Data->ReadyColor));
		}
		else if (bDropped)
		{
			StateText->SetText(DroppedText);
			StateText->SetColorAndOpacity(FSlateColor(Data->DroppedColor));
		}
		else if (bConnecting)
		{
			StateText->SetText(ConnectingText);
			StateText->SetColorAndOpacity(FSlateColor(Data->ConnectingColor));
		}
	}
}

void UWB_LoadingPlayerCard_Base::PlayReadyPopAnim()
{
	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!CardBody || !Data || Data->ReadyPopDuration <= 0.f)
	{
		return;
	}

	FWB_UITween Tween;
	Tween.Duration = Data->ReadyPopDuration;
	Tween.Ease = EWB_UIEase::EaseOut;
	const FVector2D From(Data->ReadyPopScale, Data->ReadyPopScale);
	UWB_MotionPlayer::PlayWidgetTween(CardBody, EWB_WidgetTweenProperty::Scale, From, FVector2D(1.0, 1.0), Tween);
}

void UWB_LoadingPlayerCard_Base::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	if (NameText)
	{
		HumanNameColor = NameText->GetColorAndOpacity();
	}
}

void UWB_LoadingPlayerCard_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateSpinner(StateSpinner);
}
