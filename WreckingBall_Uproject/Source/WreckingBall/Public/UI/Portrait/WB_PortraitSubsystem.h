#pragma once

#include "CoreMinimal.h"
#include "Containers/Ticker.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "UI/Image/WB_ImageCacheSubsystem.h"
#include "UI/Portrait/WB_PortraitStudio_Base.h"
#include "WB_PortraitSubsystem.generated.h"

class APlayerState;
class AWB_GameState_Base;
class AWB_PlayerState;
class UTexture;
class UWB_PortraitStudioProfile;
struct FWB_PlayerLook;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FWB_OnPortraitReady, APlayerState*, Player, bool, bFacingRight, UTexture*, Portrait);

/**
 * Player portraits of this machine (devis ui-match, lot 5c): 3D busts made by a private studio (AWB_PortraitStudio_Base) from the look
 * and the team of a player, kept in the image cache (UWB_ImageCacheSubsystem) under his id. Nothing goes through the network: the look is
 * already replicated by the PlayerState, each machine makes its own images.
 *
 * - RequestPlayerPortrait returns the current portrait at once when the cache has it; otherwise it queues a capture and returns the old
 *   image (or none). OnPortraitReady fires when the new image is ready (twice for a new portrait: again after RecaptureDelay, once the
 *   textures have streamed in).
 * - A requested player is watched: a change of his look, his team or the team colors makes his portrait again. An online player who
 *   changed his look elsewhere gets a new portrait at the next encounter (the hash of his look differs).
 * - One capture at a time, spread over frames, never every frame.
 *
 * Settings: DA_PortraitStudio_Default (Project Settings > Game > Wrecking Ball UI > Portrait Studio). Missing: no portrait, with a warning.
 */
UCLASS()
class WRECKINGBALL_API UWB_PortraitSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Portrait subsystem of the game instance of WorldContextObject. None outside a game. */
	UFUNCTION(BlueprintPure, Category = "UI|Portrait", meta = (WorldContext = "WorldContextObject"))
	static UWB_PortraitSubsystem* GetPortraitSubsystem(const UObject* WorldContextObject);

	/**
	 * Portrait of Player, facing the right of the screen (bFacingRight) or the left. Returns the current image when the cache has it;
	 * otherwise queues a capture (OnPortraitReady fires later) and returns the previous image of the player, or None.
	 * The player is watched from now on: a new look or team makes his portrait again.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Portrait")
	UTexture* RequestPlayerPortrait(APlayerState* Player, bool bFacingRight);

	/** Key of the portrait of Player in the image cache. Empty key without a player or a portrait studio. */
	UFUNCTION(BlueprintPure, Category = "UI|Portrait")
	FWB_ImageKey GetPortraitKey(const APlayerState* Player, bool bFacingRight) const;

	/** Makes every watched portrait again (after a change of the studio, for testing). */
	UFUNCTION(BlueprintCallable, Category = "UI|Portrait")
	void RefreshAllPortraits();

	/** Fires when a portrait image is ready (new or made again). */
	UPROPERTY(BlueprintAssignable, Category = "UI|Portrait")
	FWB_OnPortraitReady OnPortraitReady;

private:
	struct FPortraitJob
	{
		TWeakObjectPtr<APlayerState> Player;
		bool bFacingRight = true;
		/** Second capture of the same portrait (textures streamed in). */
		bool bRecapture = false;
		/** Platform seconds before which the job waits. */
		double NotBefore = 0.0;
	};

	struct FWatchedPortrait
	{
		TWeakObjectPtr<APlayerState> Player;
		bool bFacingRight = true;
	};

	/** Studio settings, with a warning the first time they are missing. */
	const UWB_PortraitStudioProfile* GetProfile() const;

	/** What the studio must show for Player, and the hash of it. False without settings or mesh. */
	bool BuildSubject(const APlayerState* Player, bool bFacingRight, FWB_PortraitSubject& OutSubject, int32& OutHash) const;

	/** Queues a capture of the portrait unless the same one is queued already. */
	void QueueJob(APlayerState* Player, bool bFacingRight, bool bRecapture, double Delay);

	/** Watches Player (look, team) and the team colors of his world. */
	void Watch(APlayerState* Player, bool bFacingRight);

	/** Queues a capture for each watched portrait whose content changed. */
	void RefreshWatched();

	UFUNCTION()
	void HandleLookChanged(const FWB_PlayerLook& NewLook);

	UFUNCTION()
	void HandleTeamChanged(int32 NewTeamIndex);

	UFUNCTION()
	void HandleTeamColorsChanged();

	/** Studio of the world of Player, spawned when needed. */
	AWB_PortraitStudio_Base* GetStudio(UWorld* World);

	/** Runs the queue: dress the subject on one frame, capture a few frames later. */
	bool Tick(float DeltaTime);

	FTSTicker::FDelegateHandle TickHandle;
	TArray<FPortraitJob> Queue;
	TArray<FWatchedPortrait> Watched;
	TSet<TWeakObjectPtr<AWB_PlayerState>> BoundPlayers;
	TWeakObjectPtr<AWB_GameState_Base> BoundGameState;

	/** Job being captured, and frames since its subject was dressed (-1: none). */
	FPortraitJob CurrentJob;
	int32 CurrentFrames = -1;
	int32 CurrentHash = 0;

	/** Studio of the current world (weak: it goes away with its world at each travel). */
	TWeakObjectPtr<AWB_PortraitStudio_Base> Studio;
};
