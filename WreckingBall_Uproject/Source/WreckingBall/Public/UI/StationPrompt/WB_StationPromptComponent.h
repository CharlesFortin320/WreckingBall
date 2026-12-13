#pragma once

#include "CoreMinimal.h"
#include "Components/WidgetComponent.h"
#include "WB_StationPromptComponent.generated.h"

class AWB_HubStation_Base;

/**
 * 3D prompt of a hub station (devis main-menu-hub section 4.3): a Widget Component to add in BP_HubStation_Base, whose widget class is a
 * UWB_StationPrompt_Base child (WBP_StationPrompt3D). Each frame, on this machine only, it checks the local players:
 * - shown when a local player that does not use a station stands in the interaction zone of this station;
 * - not available (greyed) when this machine already has StationData->MaxUsersPerMachine users in it.
 * Owner must be an AWB_HubStation_Base; elsewhere the prompt stays hidden.
 */
UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_StationPromptComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UWB_StationPromptComponent();

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

	/** True while the prompt is shown on this machine. */
	UFUNCTION(BlueprintPure, Category = "UI|Station Prompt")
	bool IsPromptShown() const { return bShown; }

protected:
	virtual void BeginPlay() override;

private:
	/** Reads the local players and returns the state of the prompt. */
	void ComputeState(const AWB_HubStation_Base* Station, bool& bOutShown, bool& bOutAvailable) const;

	/** Sends the state to the widget (UWB_StationPrompt_Base) and shows or hides the component. */
	void ApplyState(bool bNewShown, bool bNewAvailable, bool bForce);

	bool bShown = false;
	bool bAvailable = true;
};
