#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "WB_PlayerController.generated.h"

/**
 * Base PlayerController of the project (hub foundations, lot 4): parent of BP_TP_SoccerPlayerController.
 * When the player leaves (local player removed or network disconnection), it lets the GameMode keep the pawn for a departure
 * (AWB_GameMode_Base::HandlePawnLeaving: the hub fades it out). Without a GameMode that takes it, the engine behavior is unchanged.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_PlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	/**
	 * Switch / pass button pressed. In a match (UWB_TeamRosterComponent on the GameMode): the roster's SwitchOrPass (pass, or character switch).
	 * Without a roster (hub): leaves the station the player uses, else enters the station in reach (AWB_HubStation_Base), else a pass only,
	 * never a character switch (UWB_PlayerCommandComponent::PressPass). Returns true when something happened.
	 */
	UFUNCTION(BlueprintCallable, Category = "PlayerController|Pass")
	bool PressSwitchOrPass();

	/** Switch / pass button released: the roster's ReleaseSwitchOrPass in a match, UWB_PlayerCommandComponent::ReleasePass without a roster (hub). */
	UFUNCTION(BlueprintCallable, Category = "PlayerController|Pass")
	bool ReleaseSwitchOrPass();

	/**
	 * Hub entry (AWB_HubGameMode), on this player's machine: after the entry Dash, walks the pawn to AnchorLocation with its own movement
	 * input (the player's inputs stay blocked), then tells the server (ServerEntryWalkDone). Stops after DA_SessionRules EntryWalkMaxDuration.
	 */
	UFUNCTION(Client, Reliable)
	void ClientWalkToEntryAnchor(FVector_NetQuantize AnchorLocation);

	virtual void PlayerTick(float DeltaTime) override;

	// ---- Loading (devis loading-screen, lot 4) ----

	/**
	 * Sent by this player's machine during a session travel, every ProgressReportInterval when the map load percentage moved by at least
	 * ProgressReportStep (DA_LoadingScreen_Default). The server shows it on the player's card (AWB_PlayerState Loading.State.Loading).
	 */
	UFUNCTION(Server, Unreliable)
	void ServerReportLoadProgress(uint8 Percent);

	/**
	 * Sent once per map by this player's machine when the travel is over: the map is loaded, the GameState and the PlayerState are there.
	 * TravelId: trip of that map (AWB_GameState_Base::GetSessionTravelId). The server shows the card at 100 % and never drops this player.
	 */
	UFUNCTION(Server, Reliable)
	void ServerReportArrived(int32 TravelId);

	/**
	 * Sent once per map by this player's machine when its first image of the map is complete (UWB_LoadingScreenSubsystem::UpdateImageReadiness).
	 * TravelId: trip of that map; the server ignores a report of another trip. The server sets Ready.
	 */
	UFUNCTION(Server, Reliable)
	void ServerReportLoaded(int32 TravelId);

	/**
	 * Sent by the server to the player's machine just before a session travel: the machine shows its loading screen for MapPackage
	 * (TeamColors as in UWB_LoadingScreenSubsystem::BuildRosterFromSession; the simple screen when bReturnToHub).
	 */
	UFUNCTION(Client, Reliable)
	void ClientPrepareSessionTravel(FName MapPackage, const TArray<int32>& TeamColors, bool bReturnToHub);

protected:
	virtual void Destroyed() override;

private:
	/** End of the entry walk, sent by this player's machine: the hub GameMode gives the control. */
	UFUNCTION(Server, Reliable)
	void ServerEntryWalkDone();

	/** Moves the pawn one frame toward EntryWalkAnchor; ends the walk on arrival or timeout. */
	void TickEntryWalk();

	/** Ends the entry walk and reports it to the server. */
	void EndEntryWalk();

	/**
	 * On this player's machine, while its PlayerState is Connecting or Loading: sends the load percentage, ServerReportArrived on arrival,
	 * then ServerReportLoaded once the first image of the map is complete.
	 */
	void TickLoadReport(float DeltaTime);

	/** Map load percentage of the travel in progress (its destination map, else the map of the loading screen), read from the engine. -1: unknown. */
	int32 ReadMapLoadPercent() const;

	/** World in which ServerReportLoaded was sent (once per map). */
	TWeakObjectPtr<UWorld> LoadReportedWorld;

	/** World in which ServerReportArrived was sent (once per map). */
	TWeakObjectPtr<UWorld> ArrivalReportedWorld;

	/** Last percentage sent to the server (-1: none yet). */
	int32 LastReportedLoadPercent = -1;

	/** Time left before the next percentage check (real time). */
	float LoadReportCountdown = 0.f;

	bool bEntryWalking = false;
	FVector EntryWalkAnchor = FVector::ZeroVector;
	double EntryWalkEndTime = 0.0;
};
