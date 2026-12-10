#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_ProfileSubsystem.generated.h"

class UWB_BallType;
class UWB_ProfileSaveGame;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnLocalProfileChanged, int32, LocalIndex);

/**
 * Local save of this machine (hub foundations, lot 3): look and starting ball of each local player.
 * Loaded when the game starts (created from DefaultPlayerLook when missing), written on every change and when the game closes.
 * LocalIndex is the P1-P4 place of UWB_LocalPlayersSubsystem minus one (0 = P1).
 * The machine's own save is the source of a player's look: its PlayerController sends it to the server (UWB_PlayerRequestComponent).
 * Console: WB.Profile.*.
 */
UCLASS()
class WRECKINGBALL_API UWB_ProfileSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	/** Fires when the look or the ball of a local player changes in the save. */
	UPROPERTY(BlueprintAssignable, Category = "Profile")
	FWB_OnLocalProfileChanged OnLocalProfileChanged;

	/** Saved look of the local player at LocalIndex (0 = P1). */
	UFUNCTION(BlueprintPure, Category = "Profile")
	FWB_PlayerLook GetLocalPlayerLook(int32 LocalIndex) const;

	/** Saves the look of the local player at LocalIndex (0 = P1). Written to disk at once. */
	UFUNCTION(BlueprintCallable, Category = "Profile")
	void SetLocalPlayerLook(int32 LocalIndex, const FWB_PlayerLook& Look);

	/** Saved starting ball of the local player at LocalIndex (0 = P1). Null = no choice. */
	UFUNCTION(BlueprintPure, Category = "Profile")
	UWB_BallType* GetLocalPlayerBall(int32 LocalIndex) const;

	/** Saves the starting ball of the local player at LocalIndex (0 = P1). Null clears the choice. Written to disk at once. */
	UFUNCTION(BlueprintCallable, Category = "Profile")
	void SetLocalPlayerBall(int32 LocalIndex, UWB_BallType* Ball);

	/** Deletes the save and starts again from DefaultPlayerLook (WB.Profile.Reset). */
	UFUNCTION(BlueprintCallable, Category = "Profile")
	void ResetProfile();

	/** Writes the save to the log (WB.Profile.Dump). */
	void LogProfile() const;

private:
	void LoadOrCreate();
	void FillMissingEntries() const;
	void WriteToDisk() const;
	bool IsValidIndex(int32 LocalIndex) const;

	UPROPERTY(Transient)
	TObjectPtr<UWB_ProfileSaveGame> SaveGame;
};
