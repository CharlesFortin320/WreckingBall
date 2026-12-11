#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "GameplayTagContainer.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_PlayerRequestComponent.generated.h"

class AWB_PlayerState;
class APlayerController;
class AWB_HubStation_Base;
class UWB_BallType;

/**
 * Requests of a player to the server (network rule: every choice is a Request<Action> -> the server checks it -> the PlayerState).
 * Goes on the PlayerController (BP_TP_SoccerPlayerController). On the machine of a local player, it sends at arrival its P1-P4 number,
 * and the look and starting ball of its local save (UWB_ProfileSubsystem), then again each time the save changes.
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_PlayerRequestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_PlayerRequestComponent();

	/** Asks the server to set the look of this player. Applied at once on the server or the host. */
	UFUNCTION(BlueprintCallable, Category = "Requests")
	void RequestSetLook(const FWB_PlayerLook& Look);

	/** Asks the server to set the starting ball of this player (null = no choice). */
	UFUNCTION(BlueprintCallable, Category = "Requests")
	void RequestSetBall(UWB_BallType* Ball);

	/** Asks the server to set the P1-P4 number shown for this player on its machine (1 to 4). */
	UFUNCTION(BlueprintCallable, Category = "Requests")
	void RequestSetLocalDisplayIndex(int32 DisplayIndex);

	/** Asks the server to enter Station (hub). Refused when out of reach, already in a station, or the station is full for this machine. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestEnterStation(AWB_HubStation_Base* Station);

	/** Asks the server to leave the station this player uses. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestLeaveStation();

	/** Sends Action to the station this player uses (stations without a menu). */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestStationAction(FGameplayTag Action);

	/** Sends the P1-P4 number, look and ball of the local save. Called at arrival; call it again after a manual change of the PlayerState. */
	UFUNCTION(BlueprintCallable, Category = "Requests")
	void SendLocalProfile();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(Server, Reliable)
	void ServerSetLook(const FWB_PlayerLook& Look);

	UFUNCTION(Server, Reliable)
	void ServerSetBall(UWB_BallType* Ball);

	UFUNCTION(Server, Reliable)
	void ServerSetLocalDisplayIndex(int32 DisplayIndex);

	UFUNCTION(Server, Reliable)
	void ServerEnterStation(AWB_HubStation_Base* Station);

	UFUNCTION(Server, Reliable)
	void ServerLeaveStation();

	UFUNCTION(Server, Reliable)
	void ServerStationAction(FGameplayTag Action);

private:
	UFUNCTION()
	void HandleLocalProfileChanged(int32 LocalIndex);

	/** Zero-based P1-P4 place of the owning local player, INDEX_NONE when not a local player. */
	int32 GetLocalIndex() const;

	APlayerController* GetPlayerController() const;
	AWB_PlayerState* GetServerPlayerState(const TCHAR* Request) const;
};
