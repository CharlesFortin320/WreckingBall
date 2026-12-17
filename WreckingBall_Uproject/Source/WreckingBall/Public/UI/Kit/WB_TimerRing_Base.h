#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "WB_TimerRing_Base.generated.h"

class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;
class UWidget;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnTimerRingSecond, int32, SecondsLeft);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnTimerRingFinished);

/**
 * Countdown ring of the hub (WBP_TimerRing, devis main-menu-hub section 4.1): a ring that empties and the seconds left, read from the
 * end time of the GameState (server time, so every machine shows the same count). Near the end the ring turns to WarnColorTag and
 * pulses once per second (timings in DA_UIMotion_Hub). Needs an image named Ring (material with a Progress and a Color parameter),
 * a text block named SecondsText and a widget named RingSize, the one that pulses. All three are optional: a widget without a ring
 * (the 3-2-1 of WBP_ReadyCountdown) only listens to OnTimerSecond and OnTimerFinished.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_TimerRing_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/**
	 * Starts the countdown.
	 * @param EndServerTime Server time (GameState Get Server World Time Seconds) at which the count reaches zero.
	 * @param TotalSeconds Length of the full count: the ring is full at EndServerTime - TotalSeconds and empty at EndServerTime.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Timer")
	void StartTimer(float EndServerTime, float TotalSeconds);

	/** Stops the countdown where it is, without OnTimerFinished. */
	UFUNCTION(BlueprintCallable, Category = "UI|Timer")
	void StopTimer();

	/** True while the countdown runs. */
	UFUNCTION(BlueprintPure, Category = "UI|Timer")
	bool IsTimerRunning() const { return bRunning; }

	/** Seconds left before the end (0 when stopped or done). */
	UFUNCTION(BlueprintPure, Category = "UI|Timer")
	float GetSecondsLeft() const;

	/** Called each time the shown second changes (e.g. for a tick sound), with the new value. */
	UPROPERTY(BlueprintAssignable, Category = "UI|Timer")
	FWB_OnTimerRingSecond OnTimerSecond;

	/** Called once when the count reaches zero. */
	UPROPERTY(BlueprintAssignable, Category = "UI|Timer")
	FWB_OnTimerRingFinished OnTimerFinished;

protected:
	/** Color of the ring while there is time (UI palette, UI.Color.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Timer", meta = (Categories = "UI.Color"))
	FGameplayTag NormalColorTag;

	/** Color of the ring once TimerPulseThreshold seconds or less are left (UI palette, UI.Color.*). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Timer", meta = (Categories = "UI.Color"))
	FGameplayTag WarnColorTag;

	/** Scalar parameter of the Ring material that receives the part of the time left (1 = full, 0 = empty). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Timer")
	FName ProgressParameter = TEXT("Progress");

	/** Vector parameter of the Ring material that receives the ring color. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "UI|Timer")
	FName ColorParameter = TEXT("Color");

	/** Image of the ring (name an image Ring). Its material gets a dynamic instance at construction. */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Timer", meta = (BindWidgetOptional))
	TObjectPtr<UImage> Ring;

	/** Text of the seconds left (name a text block SecondsText). */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Timer", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SecondsText;

	/** Widget that pulses near the end (name it RingSize, e.g. the Size Box around the ring; set its pivot to 0.5, 0.5). */
	UPROPERTY(BlueprintReadOnly, Category = "UI|Timer", meta = (BindWidgetOptional))
	TObjectPtr<UWidget> RingSize;

	virtual void NativeConstruct() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Server time now (GameState), or world time without a GameState. */
	double GetNow() const;

	/** Shows Left seconds: ring progress, number, color and pulse. */
	void Refresh(float Left, bool bForce);

	/** Sets the ring color from Tag (no change when the palette has no such color). */
	void ApplyColor(const FGameplayTag& Tag);

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> RingMaterial;

	double EndTime = 0.0;
	float Total = 0.f;
	int32 ShownSeconds = -1;
	bool bRunning = false;
	bool bWarning = false;
};
