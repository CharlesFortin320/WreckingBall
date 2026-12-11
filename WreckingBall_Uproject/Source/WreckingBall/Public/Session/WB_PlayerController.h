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

protected:
	virtual void Destroyed() override;
};
