#pragma once

#include "CoreMinimal.h"
#include "UI/Loading/WB_LoadingScreenTypes.h"
#include "UI/Loading/WB_LoadingWidget_Base.h"
#include "WB_LoadingField_Base.generated.h"

class UBorder;
class UImage;
class UMaterialInstanceDynamic;
class UTextBlock;

/**
 * Generic field of the loading screen (WBP_LoadingField, devis loading-screen sections 2 and 4.3): blueprint background, grid and field
 * lines drawn by the material M_UI_LoadingField, a goal net on each side in the color of the team that defends it, and a label
 * under each net ("Blue goal"). The lines draw themselves when the screen appears (DA FieldDrawDuration, ease-out, real time).
 * Material parameters: BackgroundColor, GridColor, LineColor, LeftNetColor, RightNetColor, DrawProgress (0 to 1).
 */
UCLASS(Abstract, Blueprintable)
class WRECKINGBALL_API UWB_LoadingField_Base : public UWB_LoadingWidget_Base
{
	GENERATED_BODY()

public:
	/**
	 * Colors the nets and writes the goal labels.
	 * @param LeftTeam Team whose goal is on the left of the field.
	 * @param RightTeam Team whose goal is on the right of the field.
	 */
	UFUNCTION(BlueprintCallable, Category = "Loading|Field")
	void SetTeams(const FWB_LoadingTeamEntry& LeftTeam, const FWB_LoadingTeamEntry& RightTeam);

	/** Draws the field lines from nothing (DA FieldDrawDuration). */
	UFUNCTION(BlueprintCallable, Category = "Loading|Field")
	void PlayDrawAnim();

protected:
	/** Label under a net; {Team} is the team name (ST_UI_Loading, Loading.Goal). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Loading|Field")
	FText GoalFormat;

	/** Image with M_UI_LoadingField (name it FieldImage). Its dynamic material is created once. */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Field", meta = (BindWidgetOptional))
	TObjectPtr<UImage> FieldImage;

	/** Chip under the left net, filled with the team color (name it LeftGoalChip). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Field", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> LeftGoalChip;

	/** Text of the left goal label (name it LeftGoalText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Field", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> LeftGoalText;

	/** Chip under the right net, filled with the team color (name it RightGoalChip). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Field", meta = (BindWidgetOptional))
	TObjectPtr<UBorder> RightGoalChip;

	/** Text of the right goal label (name it RightGoalText). */
	UPROPERTY(BlueprintReadOnly, Category = "Loading|Field", meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RightGoalText;

	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;

private:
	/** Dynamic material of FieldImage, created at the first use, with the colors of the Data Asset. */
	UMaterialInstanceDynamic* GetFieldMaterial();

	/** Writes one goal label. */
	void ApplyGoalLabel(UBorder* Chip, UTextBlock* Text, const FWB_LoadingTeamEntry& Team) const;

	UPROPERTY(Transient)
	TObjectPtr<UMaterialInstanceDynamic> FieldMaterial;

	/** Real time when the draw started; negative when no draw runs. */
	double DrawStartTime = -1.0;
};
