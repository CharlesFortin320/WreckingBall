#pragma once

#include "CoreMinimal.h"
#include "UI/Loading/WB_LoadingScreenTypes.h"
#include "UI/Loading/WB_LoadingWidget_Base.h"
#include "WB_LoadingTeamColumn_Base.generated.h"

class UPanelWidget;
class UTextBlock;
class UWB_LoadingPlayerCard_Base;

/**
 * One team on the loading screen (WBP_LoadingTeamColumn, devis loading-screen section 2): team name and its player cards, humans first,
 * then bots. The cards are created once in CardList and reused. When the screen appears, the cards slide in from their side of the
 * screen, one after the other (DA_LoadingScreen_Default: CardSlideDistance, CardSlideTween, CardSlideStagger), in real time.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingTeamColumn_Base : public UWB_LoadingWidget_Base
{
	GENERATED_BODY()

public:
	/**
	 * Shows a team and its cards.
	 * @param Team Team to show (name and colors from DA_TeamDefinitions).
	 * @param NewCards Cards of the team, in display order (UWB_LoadingScreenSubsystem::GetTeamCards).
	 */
	UFUNCTION(BlueprintCallable, Category = "Loading|Team")
	void SetTeam(const FWB_LoadingTeamEntry& Team, const TArray<FWB_LoadingPlayerEntry>& NewCards);

	/** Slides the cards in from the column side, one after the other. */
	UFUNCTION(BlueprintCallable, Category = "Loading|Team")
	void PlayEnterAnim();

protected:
	/** Card widget created for each player (WBP_LoadingPlayerCard). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Team")
	TSubclassOf<UWB_LoadingPlayerCard_Base> CardClass;

	/** True for the column on the left of the screen: its cards slide in from the left. False: from the right. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Team")
	bool bLeftSide = true;

	/** Team name, in the team label color (name it TeamNameText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Team", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TeamNameText;

	/** Panel that holds the cards, e.g. a Vertical Box (name it CardList). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Team", meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> CardList;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Card at Index in CardList, created when missing. */
	UWB_LoadingPlayerCard_Base* GetOrCreateCard(int32 Index);

	/** Places every card on the slide at time Elapsed (seconds since PlayEnterAnim). True when every card has arrived. */
	bool ApplySlide(float Elapsed);

	UPROPERTY(Transient)
	TArray<TObjectPtr<UWB_LoadingPlayerCard_Base>> Cards;

	/** Real time when the slide started; negative when no slide runs. */
	double SlideStartTime = -1.0;
};
