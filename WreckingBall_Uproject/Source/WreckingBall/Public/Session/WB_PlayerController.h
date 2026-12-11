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

	bool bEntryWalking = false;
	FVector EntryWalkAnchor = FVector::ZeroVector;
	double EntryWalkEndTime = 0.0;
};
