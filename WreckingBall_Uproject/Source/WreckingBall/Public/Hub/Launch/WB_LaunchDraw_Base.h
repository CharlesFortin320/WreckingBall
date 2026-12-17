#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WB_LaunchDraw_Base.generated.h"

class UWB_LaunchFlowComponent;

/**
 * Draw of the map of a match (devis main-menu-hub lot L, HM-27): finds which picture the frame is on, and when it stops on the winner.
 * The server already knows the winner: every machine computes the same jumps from the server clock, nothing more is sent.
 * The child Blueprint (WBP_Launch_Draw) shows the pictures, in the order of Players of the launch state, and moves the frame.
 * Length: UWB_LaunchRulesData (DA_LaunchRules). Slowdown and number of jumps: UWB_UIMotion (DA_UIMotion_Hub), Launch|Draw.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LaunchDraw_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Starts following the draw of the launch. Call it when the Draw step begins, after the pictures are set. */
	UFUNCTION(BlueprintCallable, Category = "Launch|Draw")
	void StartDraw();

	/** Stops following the draw. The frame stays where it is. */
	UFUNCTION(BlueprintCallable, Category = "Launch|Draw")
	void StopDraw();

	/** Picture the frame is on now: index in Players of the launch state. -1 before the draw. */
	UFUNCTION(BlueprintPure, Category = "Launch|Draw")
	int32 GetFrameIndex() const { return FrameIndex; }

protected:
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

	/** The frame jumps on the picture EntryIndex (index in Players of the launch state). */
	UFUNCTION(BlueprintImplementableEvent, Category = "Launch|Draw")
	void OnDrawFrameMoved(int32 EntryIndex);

	/** The frame stopped: WinnerIndex won the draw, the other pictures lost. Sent once per draw, after the last OnDrawFrameMoved. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Launch|Draw")
	void OnDrawWinnerShown(int32 WinnerIndex);

	/** Number of dots (0 to 3) to show after the title while the frame jumps. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Launch|Draw")
	void OnDrawDotsChanged(int32 DotCount);

private:
	/** Reads the draw of Flow at the current server time and sends the events that changed. */
	void Refresh(const UWB_LaunchFlowComponent& Flow);

	int32 FrameIndex = INDEX_NONE;
	int32 ShownDots = INDEX_NONE;
	bool bFollowing = false;
};
