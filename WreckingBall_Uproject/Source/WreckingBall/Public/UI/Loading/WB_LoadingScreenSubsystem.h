#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "UI/Loading/WB_LoadingScreenTypes.h"
#include "WB_LoadingScreenSubsystem.generated.h"

class SWidget;
class UUserWidget;
class UWB_LoadingScreenData;
class UWB_MapInfo;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnLoadingScreenEvent);

/**
 * Loading screen of this machine (devis loading-screen, section 3): shown while the session travels between the hub and a match.
 *
 * - The widget (DA_LoadingScreen_Default LoadingWidgetClass) is created once, owned by the game instance, and put on the game viewport
 *   above everything: it survives the seamless travel and the transition map.
 * - While it shows, every local player of this machine is blocked (Input.Block.Loading), also on the new map; the inputs come back at the end of the fade out.
 * - It keeps the roster (map, teams, cards) during the travel; the widget reads it and refreshes on OnRosterChanged (no binding, no Tick).
 * - Hide waits for MinDisplayTime, then fades out. Fades run in real time (pause and slomo have no effect).
 *
 * Settings: DA_LoadingScreen_Default (Project Settings > Game > Wrecking Ball UI). Console: WB.Loading.Show, WB.Loading.Hide, WB.Loading.Fake.
 */
UCLASS()
class WRECKINGBALL_API UWB_LoadingScreenSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Deinitialize() override;

	/** Loading screen subsystem of the game instance of WorldContextObject. None outside a game. */
	UFUNCTION(BlueprintPure, Category = "Loading", meta = (WorldContext = "WorldContextObject"))
	static UWB_LoadingScreenSubsystem* GetLoadingScreenSubsystem(const UObject* WorldContextObject);

	// ---- Show and hide ----

	/** Shows the loading screen (fade in) and blocks the local players. Does nothing when it already shows; a pending hide is cancelled. Refused, with a warning, without DA_LoadingScreen_Default or its widget. */
	UFUNCTION(BlueprintCallable, Category = "Loading")
	void ShowLoadingScreen();

	/** Hides the loading screen: waits for MinDisplayTime since it appeared, fades out, then gives the inputs back and fires OnLoadingScreenHidden. */
	UFUNCTION(BlueprintCallable, Category = "Loading")
	void HideLoadingScreen();

	/** True from ShowLoadingScreen until the end of the fade out. */
	UFUNCTION(BlueprintPure, Category = "Loading")
	bool IsLoadingScreenShown() const { return bShown; }

	/** The loading widget (created at the first show). None before. */
	UFUNCTION(BlueprintPure, Category = "Loading")
	UUserWidget* GetLoadingWidget() const { return LoadingWidget; }

	/** Fires when the screen starts to appear. */
	UPROPERTY(BlueprintAssignable, Category = "Loading")
	FWB_OnLoadingScreenEvent OnLoadingScreenShown;

	/** Fires at the end of the fade out, once the inputs are back. */
	UPROPERTY(BlueprintAssignable, Category = "Loading")
	FWB_OnLoadingScreenEvent OnLoadingScreenHidden;

	// ---- Roster ----

	/** Replaces the roster shown by the screen and fires OnRosterChanged. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Roster")
	void SetRoster(const FWB_LoadingRoster& NewRoster);

	/** Roster shown by the screen. */
	UFUNCTION(BlueprintPure, Category = "Loading|Roster")
	const FWB_LoadingRoster& GetRoster() const { return Roster; }

	/** Changes the load state and percentage of the card of PlayerId, then fires OnRosterChanged. False when no card has this PlayerId. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Roster", meta = (AutoCreateRefTerm = "LoadState"))
	bool SetPlayerLoadState(int32 PlayerId, const FGameplayTag& LoadState, int32 LoadPercent = -1);

	/** Cards of TeamIndex in screen order: humans first (by PlayerId), then bots. */
	UFUNCTION(BlueprintPure, Category = "Loading|Roster")
	TArray<FWB_LoadingPlayerEntry> GetTeamCards(int32 TeamIndex) const;

	/** Look of TeamIndex in the roster. False, and an empty entry, when the roster has no such team. */
	UFUNCTION(BlueprintPure, Category = "Loading|Roster", meta = (ReturnDisplayName = "Found"))
	bool GetTeam(int32 TeamIndex, FWB_LoadingTeamEntry& OutTeam) const;

	/**
	 * Builds a roster from the PlayerStates of the current world: the humans with a team, then bot cards up to MaxPlayersPerTeam (session rules).
	 * TeamColors: launch colors of the two teams (indices in ChoosableTeams); empty = the colors of the current world (UWB_TeamLibrary::GetTeamDefinition).
	 * Every human starts in the Connecting state (Ready for the local players of this machine when bLocalPlayersReady), bots are Ready.
	 */
	UFUNCTION(BlueprintCallable, Category = "Loading|Roster")
	FWB_LoadingRoster BuildRosterFromSession(const UWB_MapInfo* MapInfo, const TArray<int32>& TeamColors, bool bLocalPlayersReady = false) const;

	/** Fires when the roster or a card changes. */
	UPROPERTY(BlueprintAssignable, Category = "Loading|Roster")
	FWB_OnLoadingScreenEvent OnRosterChanged;

	// ---- Debug ----

	/** Debug (WB.Loading.Fake): fake roster of NumHumans humans (NumLocal of them on this machine) on the first map of the launch rules, every card state used, then shows the screen. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Debug")
	void ShowFakeRoster(int32 NumHumans, int32 NumLocal);

private:
	/** Creates the widget once and puts it on the game viewport. False without settings or widget class. */
	bool EnsureWidget(const UWB_LoadingScreenData* Data);

	/** Adds or removes Input.Block.Loading on every local player of this machine. */
	void SetLocalPlayersBlocked(bool bBlocked) const;

	/** Starts a fade of the widget opacity towards TargetOpacity in Duration seconds (real time). */
	void StartFade(float TargetOpacity, float Duration);

	/** Fade step (core ticker, real time). False when the fade is over. */
	bool TickFade(float DeltaTime);

	/** Starts the fade out (after MinDisplayTime). */
	void BeginFadeOut();

	/** End of the fade out: widget collapsed, inputs back, OnLoadingScreenHidden. */
	void FinishHide();

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingWidget;

	/** Slate widget added to the viewport (kept to remove it). */
	TSharedPtr<SWidget> ViewportContent;

	UPROPERTY(Transient)
	FWB_LoadingRoster Roster;

	bool bShown = false;
	bool bHiding = false;
	double ShownTime = 0.0;
	float FadeFrom = 0.f;
	float FadeTo = 0.f;
	float FadeDuration = 0.f;
	float FadeElapsed = 0.f;
	FTSTicker::FDelegateHandle FadeHandle;
	FTSTicker::FDelegateHandle HideDelayHandle;
};
