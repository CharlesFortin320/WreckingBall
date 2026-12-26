#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Containers/Ticker.h"
#include "UI/Loading/WB_LoadingScreenTypes.h"
#include "WB_LoadingScreenSubsystem.generated.h"

class SWidget;
class UPrimitiveComponent;
class UUserWidget;
class UWB_LoadingScreenData;
class UWB_MapInfo;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnLoadingScreenEvent);

/** Which loading screen a session travel shows. */
UENUM(BlueprintType)
enum class EWB_LoadingScreenKind : uint8
{
	/** Full screen of the way to a match: plan of the map, team cards, tips (LoadingWidgetClass). */
	Match UMETA(DisplayName = "Match"),
	/** Simple screen of the way back to the hub (ReturnToHubWidgetClass). */
	ReturnToHub UMETA(DisplayName = "Return To Hub")
};

/** Where this machine stands in the preparation of its first complete image of the map it just reached. */
UENUM(BlueprintType)
enum class EWB_ImageReadiness : uint8
{
	/** The map is not there yet, or its render pipelines (PSO) still compile. */
	Waiting UMETA(DisplayName = "Waiting"),
	/** The map is there and nothing is left to compile: the first image is complete. */
	Ready UMETA(DisplayName = "Ready"),
	/** ImageReadyMaxWaitTime ran out: the loading is stalled until RetryStalledLoading (or the session goes back to the hub). */
	Stalled UMETA(DisplayName = "Stalled")
};

/**
 * Loading screen of this machine (devis loading-screen, section 3): shown while the session travels between the hub and a match.
 *
 * - The widget (DA_LoadingScreen_Default LoadingWidgetClass) is created once, owned by the game instance, and put on the game viewport
 *   above everything: it survives the seamless travel and the transition map.
 * - While it shows, every local player of this machine is blocked (Input.Block.Loading), also on the new map; the inputs come back at the end of the fade out.
 * - It keeps the roster (map, teams, cards) during the travel; the widget reads it and refreshes on OnRosterChanged (no binding, no Tick).
 * - Hide waits for MinDisplayTime, then fades out. Fades run in real time (pause and slomo have no effect).
 * - Session travel (devis chargement A5b): AWB_GameMode_Base shows it on every machine before the travel (ShowForSessionTravel). Once on the
 *   new map, this machine is "image ready" when no visible component of the map still waits for its render pipelines (PSO): with
 *   r.PSOPrecache.ProxyCreationStrategy=1 such a component is not drawn yet (the grass popping in under the countdown). One check per machine,
 *   whatever the number of local players; the screen then hides by itself as soon as the server also says that every player is loaded.
 *
 * Settings: DA_LoadingScreen_Default (Project Settings > Game > Wrecking Ball UI). Console: WB.Loading.Show, WB.Loading.Hide, WB.Loading.Fake, WB.Loading.Retry.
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

	/**
	 * Shows the loading screen of Kind (fade in) and blocks the local players. Does nothing when it already shows; a pending hide is cancelled.
	 * Refused, with a warning, without DA_LoadingScreen_Default or the widget class of Kind.
	 */
	UFUNCTION(BlueprintCallable, Category = "Loading")
	void ShowLoadingScreen(EWB_LoadingScreenKind Kind = EWB_LoadingScreenKind::Match);

	/**
	 * Session travel (AWB_GameMode_Base, on the server and through AWB_PlayerController::ClientPrepareSessionTravel on each client), before the
	 * travel starts: builds the roster of the current session for MapPackage (map info of the launch rules when it has one; TeamColors as in
	 * BuildRosterFromSession), shows the screen of Kind, and hides it by itself on the new map once this machine is image ready and the server
	 * says every player is loaded.
	 */
	void ShowForSessionTravel(FName MapPackage, const TArray<int32>& TeamColors, EWB_LoadingScreenKind Kind);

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

	/** Kind of the screen that shows (or showed last). */
	UFUNCTION(BlueprintPure, Category = "Loading")
	EWB_LoadingScreenKind GetLoadingScreenKind() const { return ShownKind; }

	// ---- First complete image (A5b) ----

	/**
	 * Image readiness of World on this machine, checked once per frame whatever the caller (AWB_PlayerController::PlayerTick while its
	 * player is loading): Waiting until World has begun play outside a seamless travel and no visible component of World still compiles its
	 * PSOs for a few frames in a row (those components get the highest precache priority meanwhile), then Ready; Stalled after ImageReadyMaxWaitTime.
	 * A new world starts a new check.
	 */
	EWB_ImageReadiness UpdateImageReadiness(UWorld* World);

	/** Image readiness of the last world checked on this machine. */
	UFUNCTION(BlueprintPure, Category = "Loading|Image")
	EWB_ImageReadiness GetImageReadiness() const { return ImageReadiness; }

	/** True while the loading of this machine is stalled (the loading widget shows StalledMessage and the choices). */
	UFUNCTION(BlueprintPure, Category = "Loading|Image")
	bool IsLoadingStalled() const { return ImageReadiness == EWB_ImageReadiness::Stalled; }

	/** Stalled loading: waits again for the first complete image, for ImageReadyMaxWaitTime. Does nothing otherwise. Console: WB.Loading.Retry. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Image")
	void RetryStalledLoading();

	/** Fires when the loading of this machine becomes stalled. */
	UPROPERTY(BlueprintAssignable, Category = "Loading|Image")
	FWB_OnLoadingScreenEvent OnLoadingStalled;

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
	/** Creates the widget of Kind once (kept for the next shows) and makes it the current one. False without settings or widget class. */
	bool EnsureWidget(const UWB_LoadingScreenData* Data, EWB_LoadingScreenKind Kind);

	/** While a session travel screen shows (core ticker, real time): hides it once this machine is image ready and the server says every player is loaded. */
	bool TickTravelHide(float DeltaTime);

	/** Lists the visible components of World whose PSOs still compile, and boosts them to the highest precache priority. Returns their number. */
	int32 ScanPendingPrimitives(const UWorld* World);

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

	/** Current widget (the one of ShownKind). */
	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> LoadingWidget;

	/** Widgets already created, one per kind. */
	UPROPERTY(Transient)
	TMap<EWB_LoadingScreenKind, TObjectPtr<UUserWidget>> KindWidgets;

	/** Slate widget added to the viewport (kept to remove it). */
	TSharedPtr<SWidget> ViewportContent;

	EWB_LoadingScreenKind ShownKind = EWB_LoadingScreenKind::Match;

	/** World this machine was in when the session travel screen appeared: the hide waits for another world. */
	TWeakObjectPtr<UWorld> TravelStartWorld;
	FTSTicker::FDelegateHandle TravelHideHandle;

	// Image readiness of ReadinessWorld.
	TWeakObjectPtr<UWorld> ReadinessWorld;
	EWB_ImageReadiness ImageReadiness = EWB_ImageReadiness::Waiting;
	double ReadinessStartTime = 0.0;
	uint64 ReadinessLastFrame = 0;
	int32 ReadinessFramesSeen = 0;
	int32 ReadinessQuietFrames = 0;

	/** Visible components of ReadinessWorld whose PSOs were still compiling at the last check (empty before the first scan). */
	TArray<TWeakObjectPtr<UPrimitiveComponent>> PendingPrimitives;
	bool bPrimitivesScanned = false;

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
