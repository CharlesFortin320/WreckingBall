#include "UI/StationPrompt/WB_StationPromptComponent.h"

#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Hub/Station/WB_HubStationData.h"
#include "Hub/Station/WB_HubStation_Base.h"
#include "Session/WB_PlayerState.h"
#include "UI/StationPrompt/WB_StationPrompt_Base.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_StationPromptComponent)

UWB_StationPromptComponent::UWB_StationPromptComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	// Screen space: the bubble keeps its size and faces the shared camera.
	SetWidgetSpace(EWidgetSpace::Screen);
	SetDrawAtDesiredSize(true);
	SetGenerateOverlapEvents(false);
	SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void UWB_StationPromptComponent::BeginPlay()
{
	Super::BeginPlay();
	ApplyState(false, true, true);
}

void UWB_StationPromptComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	bool bNewShown = false;
	bool bNewAvailable = true;
	if (const AWB_HubStation_Base* Station = Cast<AWB_HubStation_Base>(GetOwner()))
	{
		ComputeState(Station, bNewShown, bNewAvailable);
	}
	ApplyState(bNewShown, bNewAvailable, false);
}

void UWB_StationPromptComponent::ComputeState(const AWB_HubStation_Base* Station, bool& bOutShown, bool& bOutAvailable) const
{
	bOutShown = false;
	bOutAvailable = true;
	const UGameInstance* GameInstance = GetWorld() ? GetWorld()->GetGameInstance() : nullptr;
	// Without StationData the station refuses every entry (and logs it): no prompt.
	if (!GameInstance || !Station->StationData)
	{
		return;
	}

	// Shown: a local player who is not in a station stands in the interaction zone of this one.
	for (const ULocalPlayer* LocalPlayer : GameInstance->GetLocalPlayers())
	{
		const APlayerController* PlayerController = LocalPlayer ? LocalPlayer->GetPlayerController(GetWorld()) : nullptr;
		const APawn* Pawn = PlayerController ? PlayerController->GetPawn() : nullptr;
		if (!Pawn || AWB_HubStation_Base::FindStationOf(this, PlayerController->PlayerState))
		{
			continue;
		}
		if (AWB_HubStation_Base::FindStationInReach(Pawn) == Station)
		{
			bOutShown = true;
			break;
		}
	}

	// Not available: this machine already fills its places in the station.
	int32 LocalUsers = 0;
	for (const FWB_HubStationUser& User : Station->GetUsers())
	{
		const APlayerController* Owner = User.PlayerState ? User.PlayerState->GetPlayerController() : nullptr;
		if (Owner && Owner->IsLocalController())
		{
			++LocalUsers;
		}
	}
	bOutAvailable = LocalUsers < Station->StationData->MaxUsersPerMachine;
}

void UWB_StationPromptComponent::ApplyState(bool bNewShown, bool bNewAvailable, bool bForce)
{
	if (!bForce && bNewShown == bShown && bNewAvailable == bAvailable)
	{
		return;
	}
	bShown = bNewShown;
	bAvailable = bNewAvailable;
	if (UWB_StationPrompt_Base* Prompt = Cast<UWB_StationPrompt_Base>(GetUserWidgetObject()))
	{
		Prompt->SetPromptState(bShown, bAvailable);
	}
	SetVisibility(bShown);
}
