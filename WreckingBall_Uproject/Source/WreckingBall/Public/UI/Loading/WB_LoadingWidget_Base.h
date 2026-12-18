#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WB_LoadingWidget_Base.generated.h"

class UImage;
class UMaterialInstanceDynamic;
class UWB_LoadingScreenData;

/**
 * Common parent of the loading screen widgets (devis loading-screen, section 4.3): reads DA_LoadingScreen_Default and turns the
 * spinners. Every animation of the loading screen runs in real time (Slate time of the widget tick): pause and slomo have no effect.
 * The widgets only read (the loading subsystem, its roster); they never write (rule R1).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingWidget_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Loading screen settings (DA_LoadingScreen_Default). None, with a warning in the log, when the project setting is empty. */
	UFUNCTION(BlueprintPure, Category = "Loading")
	const UWB_LoadingScreenData* GetLoadingData() const;

protected:
	/** Scalar parameter of a spinner material (MI_UI_Spinner) that receives the turn, 0 to 1 (pushed by the widget, never the Time node). */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Loading|Spinner")
	FName SpinnerTurnParameter = TEXT("AnimTime");

	/** Turns Spinner (an image with a spinner material) by the real time elapsed. Does nothing when Spinner is null or hidden. */
	void UpdateSpinner(UImage* Spinner);

	/** Seconds of real time, for the spinners and the animations. */
	static double GetRealTime();

private:
	/** Dynamic material of each spinner image, created once. */
	UPROPERTY(Transient)
	TMap<TObjectPtr<UImage>, TObjectPtr<UMaterialInstanceDynamic>> SpinnerMaterials;
};
