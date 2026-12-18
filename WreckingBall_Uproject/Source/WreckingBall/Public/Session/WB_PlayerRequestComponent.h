#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Engine/NetSerialization.h"
#include "GameplayTagContainer.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_PlayerRequestComponent.generated.h"

class AWB_PlayerState;
class APlayerController;
class AWB_HubStation_Base;
class UWB_LaunchFlowComponent;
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

	/** Proposes a match to everyone in the hub (Launch station, A). This player counts as accepted. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestProposeMatch();

	/** Vote step of the launch: accepts (A) or refuses (B) the proposed match. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestLaunchVote(bool bAccept);

	/** Teams step of the launch: one place left (-1) or right (1). */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestMoveTeam(int32 Direction);

	/** Teams step of the launch: previous (-1, LB) or next (1, RB) color of this player's team. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestCycleTeamColor(int32 Direction);

	/** Maps step of the launch: previous (-1) or next (1) map of this player's carousel. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestCycleMap(int32 Direction);

	/** Teams and Maps steps of the launch: ready or map locked (A), or changes its mind (B). */
	UFUNCTION(BlueprintCallable, Category = "Requests|Station")
	void RequestSetLaunchReady(bool bReady);

	/** Hub: asks the server to send this player back near Center (left out of the image too long). Asked again on the way: another arrival point near Center. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Hub")
	void RequestHubRecall(FVector Center);

	/** Hub: the badge of this player reached its arrival point: asks the server to make the character appear there. */
	UFUNCTION(BlueprintCallable, Category = "Requests|Hub")
	void RequestFinishHubRecall();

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

	UFUNCTION(Server, Reliable)
	void ServerProposeMatch();

	UFUNCTION(Server, Reliable)
	void ServerLaunchVote(bool bAccept);

	UFUNCTION(Server, Reliable)
	void ServerMoveTeam(int32 Direction);

	UFUNCTION(Server, Reliable)
	void ServerCycleTeamColor(int32 Direction);

	UFUNCTION(Server, Reliable)
	void ServerCycleMap(int32 Direction);

	UFUNCTION(Server, Reliable)
	void ServerSetLaunchReady(bool bReady);

	UFUNCTION(Server, Reliable)
	void ServerHubRecall(FVector_NetQuantize Center);

	UFUNCTION(Server, Reliable)
	void ServerFinishHubRecall();

	/** Server: the match launch of the hub, for Request. None, with a warning, outside the hub. */
	UWB_LaunchFlowComponent* GetServerLaunchFlow(const TCHAR* Request) const;

private:
	UFUNCTION()
	void HandleLocalProfileChanged(int32 LocalIndex);

	/** Zero-based P1-P4 place of the owning local player, INDEX_NONE when not a local player. */
	int32 GetLocalIndex() const;

	APlayerController* GetPlayerController() const;
	AWB_PlayerState* GetServerPlayerState(const TCHAR* Request) const;
};
