#pragma once

#include "CoreMinimal.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "WB_BallSelectionSubsystem.generated.h"

class UWB_BallType;

/**
 * Ball chosen by each player slot in the menu (WBP_BallSelection), kept by the game instance from the menu to the match
 * (devis nettoyage-doublons, lot B). The match ball is drawn among these choices with equal chances (PickMatchBallType).
 * Replaces the slot ball functions of GI_Core. All functions are static with a world context, for the Blueprints.
 */
UCLASS()
class WRECKINGBALL_API UWB_BallSelectionSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	/** Stores the ball chosen by SlotIndex (replaces its previous choice). */
	UFUNCTION(BlueprintCallable, Category = "Ball|Selection", meta = (WorldContext = "WorldContextObject"))
	static void StoreSlotBallType(const UObject* WorldContextObject, int32 SlotIndex, UWB_BallType* BallType);

	/** Forgets the ball chosen by SlotIndex (the slot is left or released). */
	UFUNCTION(BlueprintCallable, Category = "Ball|Selection", meta = (WorldContext = "WorldContextObject"))
	static void ClearSlotBallType(const UObject* WorldContextObject, int32 SlotIndex);

	/** Ball chosen by SlotIndex. None when the slot has not chosen. */
	UFUNCTION(BlueprintPure, Category = "Ball|Selection", meta = (WorldContext = "WorldContextObject"))
	static UWB_BallType* GetBallTypeOfSlot(const UObject* WorldContextObject, int32 SlotIndex);

	/** Forgets the choices of every slot. */
	UFUNCTION(BlueprintCallable, Category = "Ball|Selection", meta = (WorldContext = "WorldContextObject"))
	static void ResetSlotBallTypes(const UObject* WorldContextObject);

	/**
	 * Legacy (D2, removed at H10): one of the balls chosen by the old menu slots, with equal chances. None when no slot has chosen.
	 * Called only by AWB_GameMode_Base::PickMatchBallType, the one place that decides the match ball: use that one.
	 */
	UFUNCTION(BlueprintCallable, Category = "Ball|Selection", meta = (WorldContext = "WorldContextObject"))
	static UWB_BallType* PickMatchBallType(const UObject* WorldContextObject);

	/** The subsystem of the game instance of WorldContextObject. None without a game instance. */
	static UWB_BallSelectionSubsystem* Get(const UObject* WorldContextObject);

private:
	/** Ball chosen by each slot (index = slot). None: no choice. */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UWB_BallType>> SlotBallTypes;
};
