#pragma once

#include "CoreMinimal.h"
#include "Session/WB_GameMode_Base.h"
#include "WB_HubGameMode.generated.h"

class AActor;
class APlayerStart;
class AWB_HubEntryPoint;
class UAnimSequenceBase;
class UWB_HubRecallComponent;

/** The camera move started by BeginWelcomeExit is over: the view is on the hub camera. */
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_HubWelcomeViewArrivedSignature);
class AWB_HubGameState;
class AWB_PlayerState;

/**
 * GameMode of the hub, the house (devis fondations-hub): base of BP_HubGameMode. Uses AWB_HubGameState.
 * - P1 of the host appears in the house (PlayerStart).
 * - Any other player (local or network client) appears at the AWB_HubEntryPoint: Hub.Presence.Entering (its inputs are blocked on its machine),
 *   "Ding dong!" on every machine, then after EntryAnnounceDelay a forced Dash toward the arrival anchor; after EntryDashDuration, a walk
 *   to the anchor on the player's machine (AWB_PlayerController::ClientWalkToEntryAnchor); on arrival (or after EntryWalkMaxDuration),
 *   Hub.Presence.Present.
 * - A leaving player (local or network): Hub.Presence.Leaving, its character fades out over LeaveFadeDuration, then is destroyed. No bot.
 * - Back from a match (seamless travel, D5): every travelled player appears in the house (PlayerStarts), present at once, no door, no "Ding dong!".
 * - Welcome (option bStartWithWelcome, devis main-menu-hub lots A and A2): at game start the hub is in Hub.Phase.Welcome. P1's character
 *   appears at the PlayerStart tagged WelcomePlayerStartTag, its inputs off, holding WelcomePoseAnimation, seen by the AWB_HubWelcomeCamera.
 *   Start pressed: BeginWelcomeExit (exit pose, camera hold then rise); OnWelcomeViewArrived: the UI shows the logo; the logo over: EndWelcome gives P1 the control. Never after a match.
 * Timings: DA_SessionRules_Default.
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_HubGameMode : public AWB_GameMode_Base
{
	GENERATED_BODY()

public:
	AWB_HubGameMode();

	/** The GameState of the hub. None when the GameState Class is not an AWB_HubGameState. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	AWB_HubGameState* GetHubGameState() const;

	/** The front door of this map (first AWB_HubEntryPoint found). None, with a warning, when the map has none. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	AWB_HubEntryPoint* GetEntryPoint() const;

	/** Return of the players left out to the center of the house (devis hub-3-camera). */
	UWB_HubRecallComponent* GetRecall() const { return Recall; }

	/** True for P1 of the host (the first local player of the server machine): it appears in the house, not at the door. */
	UFUNCTION(BlueprintPure, Category = "Hub")
	bool IsHostPlayerOne(const AController* Player) const;

	/**
	 * Starts the game on the welcome screen (Hub.Phase.Welcome): P1 gets no character and sees the AWB_HubWelcomeCamera until EndWelcome.
	 * Off by default. Never used back from a match (seamless travel), nor with WB.Hub.SkipWelcome 1.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome")
	bool bStartWithWelcome = false;

	/**
	 * Pose P1's character holds in a loop during the welcome screen (AS_Welcome_Prone_Loop), played on the DefaultSlot of its Anim Blueprint
	 * until EndWelcome. Empty: no pose (warning in the log).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome")
	TObjectPtr<UAnimSequenceBase> WelcomePoseAnimation;

	/**
	 * Pose P1's character takes in a loop when Start is pressed (BeginWelcomeExit), held while the camera waits and rises (AS_Welcome_Idea_Loop).
	 * Empty: P1 keeps WelcomePoseAnimation (warning in the log).
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome")
	TObjectPtr<UAnimSequenceBase> WelcomeExitPoseAnimation;

	/** Seconds of the blend from the welcome pose to the exit pose, and from the exit pose back to the usual animations at EndWelcome. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome", meta = (ClampMin = "0", Units = "Seconds"))
	float WelcomePoseBlendTime = 0.25f;

	/**
	 * Progress in time (0 to 1) of the camera rise after Start at which OnWelcomeViewArrived fires and the logo shows: 0.75 = when 25% of the
	 * move is left, 1 = once the camera has arrived. The start delay (camera hold) does not count.
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome", meta = (ClampMin = "0", ClampMax = "1"))
	float WelcomeLogoTransitionProgress = 1.f;

	/** PlayerStart Tag of the spot where P1's character lies during the welcome screen. Without such a PlayerStart: the usual one, with a warning. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Hub|Welcome")
	FName WelcomePlayerStartTag = TEXT("Welcome");

	/** True while the hub shows the welcome screen (Hub.Phase.Welcome). */
	UFUNCTION(BlueprintPure, Category = "Hub|Welcome")
	bool IsInWelcome() const;

	/**
	 * Server only. Start pressed on the welcome screen (called by the welcome UI): the view of P1 moves smoothly from the
	 * welcome camera to the hub camera (Camera|Transition settings of the hub camera's profile, start delay included); P1 takes
	 * WelcomeExitPoseAnimation and keeps it until EndWelcome.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub|Welcome")
	void BeginWelcomeExit();

	/** Fired once after BeginWelcomeExit, when the camera rise of the held players reaches WelcomeLogoTransitionProgress: the welcome UI shows the logo. */
	UPROPERTY(BlueprintAssignable, Category = "Hub|Welcome")
	FWB_HubWelcomeViewArrivedSignature OnWelcomeViewArrived;

	/** True once OnWelcomeViewArrived fired (the camera rise reached WelcomeLogoTransitionProgress). */
	UFUNCTION(BlueprintPure, Category = "Hub|Welcome")
	bool HasWelcomeViewArrived() const { return bWelcomeViewArrived; }

	/**
	 * Server only. Ends the welcome screen (called by the welcome UI after the logo): Hub.Phase.Free, P1's character leaves its pose and
	 * gets its inputs back, once the camera move started by BeginWelcomeExit is over. Without BeginWelcomeExit before, the view cuts to the hub camera.
	 */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Hub|Welcome")
	void EndWelcome();

	/** Called (server) when the entry walk of Player is over, on arrival at the anchor: Player gets the control (Hub.Presence.Present). */
	void NotifyEntryWalkDone(AController* Player);

	virtual bool HandlePawnLeaving(AController* Exiting, APawn* LeavingPawn) override;

	/** A leaving player also leaves the hub station it used (AWB_HubStation_Base) and the running match launch. */
	virtual void Logout(AController* Exiting) override;

protected:
	virtual void InitGameState() override;
	virtual void PostSeamlessTravel() override;
	virtual void HandleStartingNewPlayer_Implementation(APlayerController* NewPlayer) override;
	virtual AActor* ChoosePlayerStart_Implementation(AController* Player) override;
	virtual void FinishRestartPlayer(AController* NewPlayer, const FRotator& StartRotation) override;
	virtual void HandleSeamlessTravelPlayer(AController*& C) override;

private:
	/** Return of the players left out to the center of the house. */
	UPROPERTY(VisibleAnywhere, Category = "Hub")
	TObjectPtr<UWB_HubRecallComponent> Recall;

	/** True while a player brought by the seamless travel (back from a match) is set up: it appears in the house (D5). */
	bool bRestartingTravelledPlayer = false;

	/** Players held in the welcome pose, inputs off, during the welcome screen (P1 of the host); released at EndWelcome. */
	TArray<TWeakObjectPtr<APlayerController>> WelcomeHeldPlayers;

	/** True once BeginWelcomeExit started the camera move of the held players. */
	bool bWelcomeExitStarted = false;

	/** Makes the AWB_HubWelcomeCamera the view of the held players (next frame, after their own camera set-up). */
	void ApplyWelcomeView();

	/** The PlayerStart tagged WelcomePlayerStartTag. None, with a warning, when the map has none. */
	APlayerStart* FindWelcomePlayerStart() const;

	/** Retries EndWelcome while a held player's camera is still moving. */
	FTimerHandle EndWelcomeRetryTimer;

	/** Watches the camera move started by BeginWelcomeExit, to fire OnWelcomeViewArrived when it is over. */
	FTimerHandle WelcomeViewWatchTimer;

	/** True once OnWelcomeViewArrived fired. */
	bool bWelcomeViewArrived = false;

	/** Fires OnWelcomeViewArrived once the camera rise of every held player reaches WelcomeLogoTransitionProgress. */
	void CheckWelcomeViewArrived();

	/** Player's character holds the welcome pose, its inputs off. */
	void HoldWelcomePlayer(APlayerController* Player) const;

	/** Plays Animation in a loop on the welcome pose slot of Player's character, blended in over BlendTime. */
	void PlayWelcomePose(APlayerController* Player, UAnimSequenceBase* Animation, float BlendTime) const;

	/** True while the camera of a held player is still holding or moving after BeginWelcomeExit. */
	bool IsWelcomeCameraMoving() const;

	/** Player's view goes to the hub camera: smooth move from From, or a hard cut when From is empty. */
	void MoveToHubView(APlayerController* Player, AActor* From) const;

	/** Gives Pawn the hub pass (DA_SessionRules HubPassProfile): any human as target, flat free pass, never a character switch. */
	void ApplyHubPassProfile(APawn* Pawn) const;

	/** Entry sequence of a player at the front door (server). */
	void StartEntry(AController* Player);
	void DoEntryDash(TWeakObjectPtr<AController> Player);
	void StartEntryWalk(TWeakObjectPtr<AController> Player);
	void FinishEntry(TWeakObjectPtr<AWB_PlayerState> PlayerState);
};
