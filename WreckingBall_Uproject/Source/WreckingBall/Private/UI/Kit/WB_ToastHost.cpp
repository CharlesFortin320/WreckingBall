#include "UI/Kit/WB_ToastHost.h"

#include "Components/Image.h"
#include "Components/PanelWidget.h"
#include "Components/TextBlock.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Motion/WB_MotionPlayer.h"
#include "UI/Motion/WB_UIMotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_ToastHost)

DEFINE_LOG_CATEGORY_STATIC(LogWBToast, Log, All);

void UWB_Toast::SetupToast(const FText& Message, FLinearColor Color)
{
	if (MessageText)
	{
		MessageText->SetText(Message);
	}
	if (ColorChip)
	{
		ColorChip->SetColorAndOpacity(Color);
	}
	OnToastSetup(Message, Color);
}

void UWB_ToastHost::PushToast(const FText& Message, FLinearColor Color)
{
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	if (!Motion || !ToastClass || !ToastList)
	{
		UE_LOG(LogWBToast, Warning, TEXT("%s: toast \"%s\" not shown (missing DA_UIMotion_Hub in Project Settings, ToastClass or ToastList)."),
			*GetName(), *Message.ToString());
		return;
	}
	if (Active.Num() >= Motion->ToastMaxVisible)
	{
		FWB_PendingToast& Waiting = Pending.AddDefaulted_GetRef();
		Waiting.Message = Message;
		Waiting.Color = Color;
		return;
	}
	ShowToast(Message, Color);
}

void UWB_ToastHost::ClearToasts()
{
	for (const FWB_ActiveToast& Toast : Active)
	{
		if (Toast.Widget)
		{
			Toast.Widget->RemoveFromParent();
		}
	}
	Active.Reset();
	Pending.Reset();
}

void UWB_ToastHost::ShowToast(const FText& Message, FLinearColor Color)
{
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	UWB_Toast* Widget = CreateWidget<UWB_Toast>(this, ToastClass);
	if (!Widget || !Motion)
	{
		return;
	}
	Widget->SetupToast(Message, Color);
	ToastList->AddChild(Widget);

	FWB_ActiveToast& Toast = Active.AddDefaulted_GetRef();
	Toast.Widget = Widget;
	UWB_MotionPlayer::PlayWidgetTween(Widget, EWB_WidgetTweenProperty::Translation, FVector2D(0.0, -Motion->ToastDropDistance), FVector2D::ZeroVector,
		Motion->ToastEnter);
}

void UWB_ToastHost::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	if (Active.Num() == 0)
	{
		return;
	}
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	if (!Motion)
	{
		return;
	}

	// Slate delta: real time, keeps running while the game is paused.
	const float ExitStart = Motion->ToastEnter.Duration + Motion->ToastLifetime;
	const float End = ExitStart + Motion->ToastExit.Duration;
	for (int32 Index = Active.Num() - 1; Index >= 0; --Index)
	{
		FWB_ActiveToast& Toast = Active[Index];
		Toast.Age += InDeltaTime;
		if (!Toast.Widget)
		{
			Active.RemoveAt(Index);
			continue;
		}
		if (!Toast.bLeaving && Toast.Age >= ExitStart)
		{
			Toast.bLeaving = true;
			UWB_MotionPlayer::PlayWidgetTween(Toast.Widget, EWB_WidgetTweenProperty::Translation, FVector2D::ZeroVector,
				FVector2D(0.0, -Motion->ToastDropDistance), Motion->ToastExit);
			UWB_MotionPlayer::PlayWidgetTween(Toast.Widget, EWB_WidgetTweenProperty::Opacity, FVector2D(1.0, 0.0), FVector2D::ZeroVector,
				Motion->ToastExit);
		}
		if (Toast.Age >= End)
		{
			Toast.Widget->RemoveFromParent();
			Active.RemoveAt(Index);
		}
	}

	// Free places go to the waiting toasts, oldest first.
	while (Pending.Num() > 0 && Active.Num() < Motion->ToastMaxVisible)
	{
		const FWB_PendingToast Next = Pending[0];
		Pending.RemoveAt(0);
		ShowToast(Next.Message, Next.Color);
	}
}
