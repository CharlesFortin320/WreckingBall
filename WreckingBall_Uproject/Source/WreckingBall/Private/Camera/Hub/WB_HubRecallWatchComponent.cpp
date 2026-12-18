#include "Camera/Hub/WB_HubRecallWatchComponent.h"

#include "Blueprint/UserWidget.h"
#include "Camera/Hub/WB_HubCameraFramingComponent.h"
#include "Camera/Hub/WB_HubCameraProfile.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Hub/WB_HubGameState.h"
#include "Kismet/GameplayStatics.h"
#include "Session/WB_PlayerRequestComponent.h"
#include "Session/WB_PlayerState.h"
#include "Session/WB_SessionTags.h"
#include "Sound/SoundBase.h"
#include "UI/Kit/WB_UILibrary.h"
#include "UI/Motion/WB_UIMotion.h"
#include "UI/Recall/WB_HubRecallBadges_Base.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBHubRecallWatch, Log, All);

namespace
{
	/** Seconds between two requests for the same player (technical cadence). */
	constexpr float RecallRequestInterval = 0.2f;

	/** Under the menus and the launch screens, above the game (technical value). */
	constexpr int32 RecallBadgeZOrder = -1;
}

UWB_HubRecallWatchComponent::UWB_HubRecallWatchComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UWB_HubRecallWatchComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Badges)
	{
		Badges->RemoveFromParent();
		Badges = nullptr;
	}
	Super::EndPlay(EndPlayReason);
}

float UWB_HubRecallWatchComponent::GetAwayTime(const AWB_PlayerState* PlayerState) const
{
	const FRecallState* State = States.Find(const_cast<AWB_PlayerState*>(PlayerState));
	return State ? State->AwayTime : 0.f;
}

bool UWB_HubRecallWatchComponent::EnsureBadges(const UWB_HubCameraProfile& Profile)
{
	if (Badges)
	{
		return true;
	}
	APlayerController* PlayerOne = GetWorld()->GetGameInstance()->GetFirstLocalPlayerController(GetWorld());
	if (Profile.RecallBadgesClass && PlayerOne)
	{
		Badges = CreateWidget<UWB_HubRecallBadges_Base>(PlayerOne, Profile.RecallBadgesClass);
	}
	if (!Badges)
	{
		if (!WarnedSettings.Contains(TEXT("RecallBadgesClass")))
		{
			WarnedSettings.Add(TEXT("RecallBadgesClass"));
			UE_LOG(LogWBHubRecallWatch, Warning, TEXT("%s: no RecallBadgesClass (WBP_HubRecallBadges expected): the players come back without a badge."), *Profile.GetName());
		}
		return false;
	}
	Badges->AddToViewport(RecallBadgeZOrder);
	return true;
}

bool UWB_HubRecallWatchComponent::IsStationUsed() const
{
	for (const ULocalPlayer* LocalPlayer : GetWorld()->GetGameInstance()->GetLocalPlayers())
	{
		const APlayerController* Controller = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		if (Controller && AWB_HubStation_Base::FindStationOf(this, Controller->PlayerState))
		{
			return true;
		}
	}
	return false;
}

void UWB_HubRecallWatchComponent::PlayRecallSound(USoundBase* Sound, const TCHAR* Setting)
{
	if (Sound)
	{
		UGameplayStatics::PlaySound2D(this, Sound);
	}
	else if (!WarnedSettings.Contains(Setting))
	{
		WarnedSettings.Add(Setting);
		UE_LOG(LogWBHubRecallWatch, Warning, TEXT("DA_HubCameraProfile: %s is empty, the player comes back without this sound."), Setting);
	}
}

void UWB_HubRecallWatchComponent::UpdateRecalls(const UWB_HubCameraProfile& Profile, float DeltaSeconds)
{
	const UWorld* World = GetWorld();
	const UGameInstance* GameInstance = World ? World->GetGameInstance() : nullptr;
	const AWB_HubGameState* HubState = World ? World->GetGameState<AWB_HubGameState>() : nullptr;
	if (!GameInstance || !HubState || !Framing)
	{
		return;
	}
	const bool bPaused = Framing->IsPaused();
	const bool bMayRecall = Framing->IsRunning() && HubState->GetHubPhase() == WBTags::Hub_Phase_Free && !IsStationUsed();

	TArray<AWB_PlayerState*> Present;
	const ULocalPlayer* PlayerOne = GameInstance->GetFirstGamePlayer();
	const TArray<ULocalPlayer*> LocalPlayers = GameInstance->GetLocalPlayers();
	for (const ULocalPlayer* LocalPlayer : LocalPlayers)
	{
		const APlayerController* Controller = LocalPlayer && LocalPlayer != PlayerOne ? LocalPlayer->GetPlayerController(World) : nullptr;
		AWB_PlayerState* PlayerState = Controller ? Controller->GetPlayerState<AWB_PlayerState>() : nullptr;
		if (!PlayerState)
		{
			continue;
		}
		Present.Add(PlayerState);
		FRecallState& State = States.FindOrAdd(PlayerState);
		State.RequestCooldown = FMath::Max(State.RequestCooldown - DeltaSeconds, 0.f);

		const FGameplayTag Presence = PlayerState->GetHubPresence();
		if (Presence == WBTags::Hub_Presence_Recalled)
		{
			UpdateSlide(Profile, Controller, PlayerState, State, bPaused, DeltaSeconds);
		}
		else if (State.bSliding)
		{
			State = FRecallState();
			if (Presence == WBTags::Hub_Presence_Present)
			{
				PlayRecallSound(Profile.RecallEndSound, TEXT("RecallEndSound"));
			}
			if (Badges)
			{
				Badges->FadeBadge(PlayerState);
			}
		}
		else
		{
			UpdateAway(Profile, Controller, PlayerState, State, bMayRecall, bPaused, DeltaSeconds);
		}
	}

	// Players gone: their badge fades where it is, without the arrival sound.
	for (auto It = States.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || !Present.Contains(It.Key().Get()))
		{
			It.RemoveCurrent();
		}
	}
	if (Badges)
	{
		Badges->FadeMissing(Present);
	}
}

void UWB_HubRecallWatchComponent::UpdateAway(const UWB_HubCameraProfile& Profile, const APlayerController* Controller, AWB_PlayerState* PlayerState, FRecallState& State, bool bMayRecall, bool bPaused, float DeltaSeconds)
{
	const APawn* Pawn = Controller->GetPawn();
	const bool bAway = bMayRecall && Pawn && PlayerState->GetHubPresence() == WBTags::Hub_Presence_Present && !Framing->IsPawnFramed(Pawn);
	if (!bAway)
	{
		State.AwayTime = 0.f;
		State.bHasBadgePosition = false;
		if (Badges)
		{
			Badges->HideBadge(PlayerState);
		}
		return;
	}

	bool bOffscreen = false;
	State.bHasBadgePosition = EnsureBadges(Profile)
		&& Badges->ProjectToImage(Pawn->GetActorLocation(), Profile.RecallBadgeSize, Profile.RecallBadgeEdgeMargin, State.BadgePosition, bOffscreen);
	if (State.bHasBadgePosition && bOffscreen)
	{
		Badges->ShowBadge(PlayerState, State.BadgePosition, Profile.RecallBadgeSize);
	}
	else if (Badges)
	{
		Badges->HideBadge(PlayerState);
	}
	if (bPaused)
	{
		return;
	}
	State.AwayTime += DeltaSeconds;
	if (State.AwayTime >= Profile.RecallDelay && State.RequestCooldown <= 0.f)
	{
		State.RequestCooldown = RecallRequestInterval;
		if (UWB_PlayerRequestComponent* Requests = Controller->FindComponentByClass<UWB_PlayerRequestComponent>())
		{
			Requests->RequestHubRecall(Framing->GetGroupCenter());
		}
	}
}

void UWB_HubRecallWatchComponent::UpdateSlide(const UWB_HubCameraProfile& Profile, const APlayerController* Controller, AWB_PlayerState* PlayerState, FRecallState& State, bool bPaused, float DeltaSeconds)
{
	const UWB_UIMotion* Motion = UWB_UILibrary::GetUIMotion();
	const FVector Target = PlayerState->GetHubRecallPoint();
	const bool bHasBadges = EnsureBadges(Profile);
	bool bOffscreen = false;
	if (!State.bSliding)
	{
		if (!State.bHasBadgePosition && bHasBadges && Controller->GetPawn())
		{
			State.bHasBadgePosition = Badges->ProjectToImage(Controller->GetPawn()->GetActorLocation(), Profile.RecallBadgeSize, Profile.RecallBadgeEdgeMargin, State.BadgePosition, bOffscreen);
		}
		State.bSliding = true;
		State.SlideTime = 0.f;
		State.SlideStart = State.BadgePosition;
		State.Target = Target;
		PlayRecallSound(Profile.RecallStartSound, TEXT("RecallStartSound"));
	}
	else if (!Target.Equals(State.Target, 1.f))
	{
		// Another arrival point (taken, or left behind by the group): the badge goes there from where it is.
		State.Target = Target;
		State.SlideStart = State.BadgePosition;
		State.SlideTime = 0.f;
	}

	if (!bPaused)
	{
		State.SlideTime += DeltaSeconds;
	}
	const float Alpha = Motion ? FMath::Clamp(State.SlideTime / FMath::Max(Motion->RecallSlide.Duration, KINDA_SMALL_NUMBER), 0.f, 1.f) : 1.f;

	// Curve to the real arrival point: it follows the ground when the camera moves.
	FVector2D End;
	if (bHasBadges && Badges->ProjectToImage(State.Target, Profile.RecallBadgeSize, Profile.RecallBadgeEdgeMargin, End, bOffscreen))
	{
		const FVector2D Way = End - State.SlideStart;
		FVector2D Side(-Way.Y, Way.X);
		Side *= Side.Y > 0.0 ? -1.0 : 1.0; // Bends toward the top of the screen.
		// The middle of the curve is half way to its control point.
		const FVector2D Control = (State.SlideStart + End) * 0.5 + Side * (Motion ? Motion->RecallPathBend * 2.0 : 0.0);
		const double T = Motion ? Motion->RecallSlide.Evaluate(Alpha) : 1.0;
		State.BadgePosition = State.SlideStart * FMath::Square(1.0 - T) + Control * (2.0 * (1.0 - T) * T) + End * (T * T);
		Badges->ShowBadge(PlayerState, State.BadgePosition, Profile.RecallBadgeSize);
	}
	if (bPaused || State.RequestCooldown > 0.f)
	{
		return;
	}
	UWB_PlayerRequestComponent* Requests = Controller->FindComponentByClass<UWB_PlayerRequestComponent>();
	if (!Requests)
	{
		return;
	}
	if (Framing->IsRunning() && !Framing->FitsWithGroup(State.Target))
	{
		State.RequestCooldown = RecallRequestInterval;
		Requests->RequestHubRecall(Framing->GetGroupCenter());
	}
	else if (Alpha >= 1.f)
	{
		State.RequestCooldown = RecallRequestInterval;
		Requests->RequestFinishHubRecall();
	}
}

void UWB_HubRecallWatchComponent::StopRecalls()
{
	for (const TPair<TWeakObjectPtr<AWB_PlayerState>, FRecallState>& Pair : States)
	{
		const AWB_PlayerState* PlayerState = Pair.Key.Get();
		const APlayerController* Controller = PlayerState && PlayerState->GetHubPresence() == WBTags::Hub_Presence_Recalled ? PlayerState->GetPlayerController() : nullptr;
		if (UWB_PlayerRequestComponent* Requests = Controller ? Controller->FindComponentByClass<UWB_PlayerRequestComponent>() : nullptr)
		{
			Requests->RequestFinishHubRecall();
		}
	}
	States.Reset();
	if (Badges)
	{
		Badges->FadeMissing({});
	}
}
