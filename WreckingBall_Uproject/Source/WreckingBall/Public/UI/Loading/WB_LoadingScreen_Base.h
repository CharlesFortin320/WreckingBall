#pragma once

#include "CoreMinimal.h"
#include "UI/Loading/WB_LoadingWidget_Base.h"
#include "WB_LoadingScreen_Base.generated.h"

class UTextBlock;
class UWB_LoadingField_Base;
class UWB_LoadingScreenSubsystem;
class UWB_LoadingTeamColumn_Base;
class UWB_LoadingTipBar_Base;

/**
 * Loading screen shown between the hub and a match (WBP_LoadingScreen, devis loading-screen section 2). Not a CommonUI layer: the
 * loading subsystem puts it on the game viewport, above everything, and keeps it through the travel.
 * Reads the roster of UWB_LoadingScreenSubsystem and refreshes on OnRosterChanged (no binding, no Blueprint Tick). The team set in
 * DA_LoadingScreen_Default (LeftTeam) goes on the left with its goal net, the other on the right. When the screen appears, the cards
 * slide in, the field lines draw themselves and the tips start.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingScreen_Base : public UWB_LoadingWidget_Base
{
	GENERATED_BODY()

public:
	/** Reads the roster of the loading subsystem again and shows it. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Screen")
	void RefreshFromRoster();

	/** Plays the entry animations: cards slide in, field lines draw, tips start. Called each time the screen appears. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Screen")
	void PlayEnterAnim();

protected:
	/** Name of the next map (name it MapNameText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Screen", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> MapNameText;

	/** Column of the team on the left (name it LeftColumn, WBP_LoadingTeamColumn with Left Side checked). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Screen", meta = (BindWidgetOptional))
	TObjectPtr<UWB_LoadingTeamColumn_Base> LeftColumn;

	/** Column of the team on the right (name it RightColumn, WBP_LoadingTeamColumn with Left Side unchecked). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Screen", meta = (BindWidgetOptional))
	TObjectPtr<UWB_LoadingTeamColumn_Base> RightColumn;

	/** Generic field with the two goal nets (name it Field, WBP_LoadingField). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Screen", meta = (BindWidgetOptional))
	TObjectPtr<UWB_LoadingField_Base> Field;

	/** Bottom band with the tips and the spinner (name it TipBar, WBP_LoadingTipBar). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Screen", meta = (BindWidgetOptional))
	TObjectPtr<UWB_LoadingTipBar_Base> TipBar;

	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UWB_LoadingScreenSubsystem* GetLoadingSubsystem() const;

	UFUNCTION()
	void HandleRosterChanged();

	UFUNCTION()
	void HandleScreenShown();
};
