#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WB_StationPrompt_Base.generated.h"

/**
 * Prompt bubble of a hub station (WBP_StationPrompt3D, devis main-menu-hub section 4.3), shown by UWB_StationPromptComponent.
 * The component calls SetPromptState; the child Blueprint plays the pop and the float in OnPromptStateChanged.
 * Hidden: collapsed at once. Shown but not available: the station is taken on this machine (greyed look, in the Blueprint).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_StationPrompt_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Sets the state of the prompt: collapsed when hidden, visible otherwise, then OnPromptStateChanged when something changed. */
	UFUNCTION(BlueprintCallable, Category = "UI|Station Prompt")
	void SetPromptState(bool bShown, bool bAvailable);

	/** True while a local player stands in reach of the station. */
	UFUNCTION(BlueprintPure, Category = "UI|Station Prompt")
	bool IsPromptShown() const { return bPromptShown; }

	/** False when the station is taken on this machine (greyed prompt). */
	UFUNCTION(BlueprintPure, Category = "UI|Station Prompt")
	bool IsPromptAvailable() const { return bPromptAvailable; }

protected:
	/**
	 * Called when the prompt appears, disappears or changes availability.
	 * @param bShown True: it just appeared or is still shown (play the pop when bWasShown is false).
	 * @param bAvailable False: greyed (station taken on this machine).
	 * @param bWasShown State before the change, to play the pop only on appearance.
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "UI|Station Prompt")
	void OnPromptStateChanged(bool bShown, bool bAvailable, bool bWasShown);

	virtual void NativeConstruct() override;

private:
	bool bPromptShown = false;
	bool bPromptAvailable = true;
};
