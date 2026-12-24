#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WB_NiagaraUILibrary.generated.h"

class UNiagaraComponent;
class UWidget;

/**
 * Blueprint access to the effect of a "Niagara UI Widget" (Epic's NiagaraUIRenderer plugin, devis backlog Niagara VFX, step N0).
 * The plugin keeps its Niagara component protected, so a Blueprint cannot set user parameters (position, team colors, seed) on it.
 * These functions hand the component over; every Niagara setter of the component then works as usual.
 * The widget creates its component when it is built on screen: call these after Construct, not in the designer.
 */
UCLASS()
class WRECKINGBALL_API UWB_NiagaraUILibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/**
	 * Niagara component that simulates and draws the effect of a Niagara UI Widget.
	 * None (with a warning in the log) when the widget is not a Niagara UI Widget, has no system, or is not built on screen yet.
	 * Use it to set user parameters (Set Niagara Variable...), pause it or read its age.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Niagara", meta = (DisplayName = "Get Niagara UI Component"))
	static UNiagaraComponent* GetNiagaraUIComponent(UWidget* NiagaraUIWidget);

	/**
	 * Restarts the effect of a Niagara UI Widget from the start with a random seed offset.
	 * With a system whose emitters are Deterministic, the same seed gives the same burst on every machine (seed of the goal event).
	 * Returns false (with a warning in the log) when the widget has no component yet.
	 */
	UFUNCTION(BlueprintCallable, Category = "UI|Niagara")
	static bool RestartNiagaraUIEffect(UWidget* NiagaraUIWidget, int32 Seed);
};
