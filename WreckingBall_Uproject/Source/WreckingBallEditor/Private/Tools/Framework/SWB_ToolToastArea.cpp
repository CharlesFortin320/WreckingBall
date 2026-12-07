// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Framework/SWB_ToolToastArea.h"

#include "Framework/Application/SlateApplication.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"

#define LOCTEXT_NAMESPACE "WBToolToastArea"

void SWB_ToolToastArea::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		SAssignNew(Stack, SVerticalBox)
	];
}

void SWB_ToolToastArea::AddToast(EWB_ToolsStatus Status, const FText& Text)
{
	if (Text.IsEmpty())
	{
		return;
	}
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const UWB_ToolsStyleProfile* Profile = S.GetProfile();
	const double Now = FSlateApplication::Get().GetCurrentTime();

	TSharedPtr<FToast> Toast = MakeShared<FToast>();
	Toast->bSticky = Status == EWB_ToolsStatus::Error;
	Toast->ExpireTime = Now + Profile->ToastExpireSeconds;

	const TWeakPtr<FToast> WeakToast = Toast;
	const FText ToolTip = Toast->bSticky ? LOCTEXT("CloseErrorTip", "Click to close. The error stays in the status zone below.") : LOCTEXT("CloseTip", "Click to close.");
	Toast->Widget = SNew(SBox)
		.WidthOverride(Profile->ToastWidth)
		[
			S.MakeClickable(
				S.MakeCard(S.MakeStatusLine(Text, Status), FMargin(S.Step() * 3.f, S.Step() * 2.f)),
				FOnClicked::CreateLambda([this, WeakToast]()
				{
					RemoveToast(WeakToast.Pin());
					return FReply::Handled();
				}),
				ToolTip)
		];

	Toasts.Add(Toast);
	while (Toasts.Num() > FMath::Max(1, Profile->MaxToasts))
	{
		Toasts.RemoveAt(0);
	}
	RebuildStack();

	if (!bTimerActive)
	{
		bTimerActive = true;
		RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWB_ToolToastArea::UpdateToasts));
	}
}

void SWB_ToolToastArea::ClearToasts()
{
	Toasts.Reset();
	RebuildStack();
}

EActiveTimerReturnType SWB_ToolToastArea::UpdateToasts(double InCurrentTime, float InDeltaTime)
{
	const UWB_ToolsStyleProfile* Profile = FWB_ToolsStyle::Get().GetProfile();
	const double Fade = FMath::Max(0.f, Profile->ToastFadeSeconds);
	bool bRemoved = false;
	for (int32 Index = Toasts.Num() - 1; Index >= 0; --Index)
	{
		FToast& Toast = *Toasts[Index];
		if (Toast.bSticky)
		{
			continue;
		}
		const double Left = Toast.ExpireTime + Fade - InCurrentTime;
		if (Left <= 0.0)
		{
			Toasts.RemoveAt(Index);
			bRemoved = true;
		}
		else if (InCurrentTime > Toast.ExpireTime && Fade > 0.0)
		{
			Toast.Widget->SetRenderOpacity(static_cast<float>(Left / Fade));
		}
	}
	if (bRemoved)
	{
		RebuildStack();
	}
	// Sticky toasts need no timer: they leave on click.
	const bool bKeep = Toasts.ContainsByPredicate([](const TSharedPtr<FToast>& Toast) { return !Toast->bSticky; });
	bTimerActive = bKeep;
	return bKeep ? EActiveTimerReturnType::Continue : EActiveTimerReturnType::Stop;
}

void SWB_ToolToastArea::RemoveToast(const TSharedPtr<FToast>& Toast)
{
	if (Toast.IsValid())
	{
		Toasts.Remove(Toast);
		RebuildStack();
	}
}

void SWB_ToolToastArea::RebuildStack()
{
	const float Step = FWB_ToolsStyle::Get().Step();
	Stack->ClearChildren();
	for (const TSharedPtr<FToast>& Toast : Toasts)
	{
		Stack->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)[Toast->Widget.ToSharedRef()];
	}
}

#undef LOCTEXT_NAMESPACE
