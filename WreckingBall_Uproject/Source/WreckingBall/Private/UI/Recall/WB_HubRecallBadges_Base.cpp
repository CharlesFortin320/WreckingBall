#include "UI/Recall/WB_HubRecallBadges_Base.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Session/WB_PlayerState.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Motion/WB_MotionPlayer.h"
#include "UI/Offscreen/WB_OffscreenIndicatorWidget_Base.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHubRecallBadges, Log, All);

void UWB_HubRecallBadges_Base::NativeConstruct()
{
	Super::NativeConstruct();
	SetVisibility(ESlateVisibility::HitTestInvisible);
	if (!BadgeClass || !BadgeCanvas)
	{
		UE_LOG(LogWBHubRecallBadges, Warning, TEXT("%s: needs a BadgeClass (WBP_PlayerBadge) and a BadgeCanvas. No badge."), *GetName());
	}
}

bool UWB_HubRecallBadges_Base::ProjectToImage(const FVector& World, float Size, float Margin, FVector2D& OutPosition, bool& bOutOffscreen) const
{
	APlayerController* ViewController = GetOwningPlayer();
	const float ViewportScale = FMath::Max(UWidgetLayoutLibrary::GetViewportScale(this), KINDA_SMALL_NUMBER);
	FVector2D AreaMin;
	FVector2D AreaMax;
	if (!ViewController || !UWB_OffscreenIndicatorWidget_Base::GetImageArea(ViewController, ViewportScale, AreaMin, AreaMax))
	{
		return false;
	}
	FVector2D Screen;
	const bool bInFront = UGameplayStatics::ProjectWorldToScreen(ViewController, World, Screen, false);
	Screen /= ViewportScale;

	const FVector2D Center = (AreaMin + AreaMax) * 0.5;
	const FVector2D Half = FVector2D::Max((AreaMax - AreaMin) * 0.5 - FVector2D(Margin + Size * 0.5f), FVector2D::ZeroVector);
	FVector2D Way = (Screen - Center) * (bInFront ? 1.0 : -1.0);
	if (!bInFront && Way.IsNearlyZero())
	{
		Way = FVector2D(0.0, 1.0);
	}
	// Share of the way to the point that stays inside the area.
	const double ShareX = FMath::Abs(Way.X) > KINDA_SMALL_NUMBER ? Half.X / FMath::Abs(Way.X) : TNumericLimits<double>::Max();
	const double ShareY = FMath::Abs(Way.Y) > KINDA_SMALL_NUMBER ? Half.Y / FMath::Abs(Way.Y) : TNumericLimits<double>::Max();
	const double Share = FMath::Min(ShareX, ShareY);
	bOutOffscreen = !bInFront || Share < 1.0;
	OutPosition = Center + Way * (bInFront ? FMath::Min(Share, 1.0) : Share);
	return true;
}

void UWB_HubRecallBadges_Base::ShowBadge(AWB_PlayerState* PlayerState, const FVector2D& Position, float Size)
{
	if (!PlayerState || !BadgeClass || !BadgeCanvas)
	{
		return;
	}
	FWB_HubRecallBadge& Badge = Badges.FindOrAdd(PlayerState);
	if (!Badge.Widget)
	{
		Badge.Widget = CreateWidget<UUserWidget>(this, BadgeClass);
		if (!Badge.Widget)
		{
			return;
		}
		if (UCanvasPanelSlot* CanvasSlot = BadgeCanvas->AddChildToCanvas(Badge.Widget))
		{
			CanvasSlot->SetAlignment(FVector2D(0.5f, 0.5f));
		}
	}
	if (!Badge.bShown)
	{
		if (Badge.Fade)
		{
			Badge.Fade->Stop();
			Badge.Fade = nullptr;
		}
		Badge.Widget->SetRenderOpacity(1.f);
		Badge.Widget->SetVisibility(ESlateVisibility::HitTestInvisible);
		Badge.bShown = true;
		// Each time: the number or the color of the player may have changed since the last one.
		OnBadgeShown(Badge.Widget, PlayerState);
	}
	Badge.Position = Position;
	if (UCanvasPanelSlot* CanvasSlot = Cast<UCanvasPanelSlot>(Badge.Widget->Slot))
	{
		CanvasSlot->SetSize(FVector2D(Size));
		CanvasSlot->SetPosition(Position);
	}
}

void UWB_HubRecallBadges_Base::HideBadge(const AWB_PlayerState* PlayerState)
{
	FWB_HubRecallBadge* Badge = Badges.Find(const_cast<AWB_PlayerState*>(PlayerState));
	if (Badge && Badge->bShown)
	{
		Badge->bShown = false;
		Badge->Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UWB_HubRecallBadges_Base::FadeOut(FWB_HubRecallBadge& Badge)
{
	if (!Badge.bShown)
	{
		return;
	}
	Badge.bShown = false;
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	Badge.Fade = Motion ? UWB_MotionPlayer::PlayWidgetTween(Badge.Widget, EWB_WidgetTweenProperty::Opacity, FVector2D(1.0, 1.0), FVector2D::ZeroVector, Motion->RecallBadgeFade) : nullptr;
	if (!Badge.Fade)
	{
		Badge.Widget->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UWB_HubRecallBadges_Base::FadeBadge(const AWB_PlayerState* PlayerState)
{
	if (FWB_HubRecallBadge* Badge = Badges.Find(const_cast<AWB_PlayerState*>(PlayerState)))
	{
		FadeOut(*Badge);
	}
}

void UWB_HubRecallBadges_Base::FadeMissing(const TArray<AWB_PlayerState*>& Present)
{
	for (auto& Pair : Badges)
	{
		if (!Present.Contains(Pair.Key.Get()))
		{
			FadeOut(Pair.Value);
		}
	}
}

bool UWB_HubRecallBadges_Base::GetBadgePosition(AWB_PlayerState* PlayerState, FVector2D& Position) const
{
	const FWB_HubRecallBadge* Badge = Badges.Find(PlayerState);
	Position = Badge ? Badge->Position : FVector2D::ZeroVector;
	return Badge && Badge->bShown;
}
