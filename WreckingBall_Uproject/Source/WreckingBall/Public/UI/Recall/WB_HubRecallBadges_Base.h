#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "WB_HubRecallBadges_Base.generated.h"

class AWB_PlayerState;
class UCanvasPanel;
class UWB_MotionPlayer;

/** Badge of one player in UWB_HubRecallBadges_Base. */
USTRUCT()
struct FWB_HubRecallBadge
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> Widget;

	/** Fade-out in progress. */
	UPROPERTY(Transient)
	TObjectPtr<UWB_MotionPlayer> Fade;

	FVector2D Position = FVector2D::ZeroVector;
	bool bShown = false;
};

/**
 * Badges (P1 to P4) of the players the hub camera left out (devis hub-3-camera, step C3). Child: WBP_HubRecallBadges, a full-screen widget with a
 * CanvasPanel named BadgeCanvas. Created and driven by UWB_HubRecallWatchComponent; it decides nothing by itself.
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_HubRecallBadges_Base : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Widget of one badge (WBP_PlayerBadge). Required: empty, no badge shows and a warning is logged. */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Recall")
	TSubclassOf<UUserWidget> BadgeClass;

	/**
	 * Position of World in the image, in UI units, kept Margin + half of Size inside its edges (toward World from the center of the image).
	 * bOutOffscreen: World is out of that area. False when nothing is drawn yet.
	 */
	bool ProjectToImage(const FVector& World, float Size, float Margin, FVector2D& OutPosition, bool& bOutOffscreen) const;

	/** Shows the badge of PlayerState centered at Position (UI units). */
	void ShowBadge(AWB_PlayerState* PlayerState, const FVector2D& Position, float Size);

	/** Hides the badge of PlayerState at once. A fade in progress goes on. */
	void HideBadge(const AWB_PlayerState* PlayerState);

	/** Fades the badge of PlayerState out where it is (RecallBadgeFade of UWB_UIMotion). */
	void FadeBadge(const AWB_PlayerState* PlayerState);

	/** Fades the badges of the players who are not in Present (gone). */
	void FadeMissing(const TArray<AWB_PlayerState*>& Present);

	/** Center of the badge of PlayerState on screen, in UI units, e.g. for a trail that follows it. False when its badge is not shown. */
	UFUNCTION(BlueprintPure, Category = "Recall", meta = (ReturnDisplayName = "Shown"))
	bool GetBadgePosition(AWB_PlayerState* PlayerState, FVector2D& Position) const;

protected:
	/** The badge of PlayerState is about to show: give it its number and color here. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Recall")
	void OnBadgeShown(UUserWidget* Badge, AWB_PlayerState* PlayerState);

	virtual void NativeConstruct() override;

	/** Full-screen canvas that receives the badges. */
	UPROPERTY(BlueprintReadOnly, Category = "Recall", meta = (BindWidget))
	TObjectPtr<UCanvasPanel> BadgeCanvas;

private:
	void FadeOut(FWB_HubRecallBadge& Badge);

	UPROPERTY(Transient)
	TMap<TObjectPtr<AWB_PlayerState>, FWB_HubRecallBadge> Badges;
};
