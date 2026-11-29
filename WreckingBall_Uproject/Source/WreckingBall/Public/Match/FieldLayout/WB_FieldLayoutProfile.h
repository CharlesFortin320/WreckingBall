#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "Match/FieldLayout/WB_FieldLayoutTypes.h"

#include "WB_FieldLayoutProfile.generated.h"

/**
 * Tuning of the field layout (devis field-layout), the same for every map (DA_FieldLayout_Default, set on BP_FieldLayout).
 * The geometry of a map (boundary splines, zone boxes) lives on its BP_FieldLayout; everything else lives here.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Match"))
class WRECKINGBALL_API UWB_FieldLayoutProfile : public UPrimaryDataAsset
{
	GENERATED_BODY()

public:
	// ---- Bands ----

	/**
	 * Hysteresis of the bands, in cm on each side of a boundary spline. A character within this distance of a boundary keeps its
	 * previous band (GetBandAt with PreviousBand): it only changes band once it is clearly across.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Bands", meta = (ClampMin = "0", Units = "Centimeters"))
	float BandThresholdMargin = 100.f;

	/** Validation: every band must be at least this wide (cm) everywhere along the field. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Bands", meta = (ClampMin = "0", Units = "Centimeters"))
	float MinBandWidth = 300.f;

	// ---- Generation (WB Tools > Level > Field Layout) ----

	/** Default layout: width of the neutral space between the two zone boxes, as a ratio of the distance between the goals (0.2 = 20%). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Generation", meta = (ClampMin = "0", ClampMax = "0.9"))
	float DefaultNeutralWidthRatio = 0.2f;

	/** Default layout: height in cm of the zone boxes. They must cover the characters (they report entries and exits by overlap). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Generation", meta = (ClampMin = "10", Units = "Centimeters"))
	float DefaultZoneHeight = 600.f;

	// ---- Preview (editor, and the debug WB.FieldLayout.Debug in game) ----

	/** Height in cm above the field layout actor at which the band ribbons are drawn. Put the actor on the floor. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview", meta = (Units = "Centimeters"))
	float PreviewHeight = 5.f;

	/** Color of the Upper band ribbon (alpha = opacity). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor UpperBandColor = FLinearColor(1.f, 0.8f, 0.1f, 0.25f);

	/** Color of the Center band ribbon (alpha = opacity). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor CenterBandColor = FLinearColor(0.2f, 1.f, 0.3f, 0.25f);

	/** Color of the Lower band ribbon (alpha = opacity). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor LowerBandColor = FLinearColor(0.7f, 0.3f, 1.f, 0.25f);

	/** Color of the threshold margin strip drawn along each boundary spline (BandThresholdMargin on each side). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor MarginColor = FLinearColor(1.f, 1.f, 1.f, 0.2f);

	/** Color of the neutral space between the two zone boxes. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor NeutralColor = FLinearColor(0.5f, 0.5f, 0.5f, 0.3f);

	/** Opacity of the zone fill. The zone color is the RingColor of the team of its goal (DA_TeamDefinitions). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview", meta = (ClampMin = "0", ClampMax = "1"))
	float ZoneFillOpacity = 0.15f;

	/** Thickness of the outlines (zone boxes, boundary splines) in the preview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview", meta = (ClampMin = "0"))
	float PreviewLineThickness = 6.f;

	/** Color of the band and zone names in the preview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FLinearColor LabelColor = FLinearColor::White;

	/** Name shown on the Upper band (preview and debug). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString UpperBandLabel = TEXT("Haut");

	/** Name shown on the Center band (preview and debug). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString CenterBandLabel = TEXT("Centre");

	/** Name shown on the Lower band (preview and debug). */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString LowerBandLabel = TEXT("Bas");

	/** Names shown for the zones in the debug above the characters: allied, enemy, neutral. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString AlliedZoneLabel = TEXT("Alliee");

	/** See AlliedZoneLabel. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString EnemyZoneLabel = TEXT("Ennemie");

	/** See AlliedZoneLabel. Also shown in the middle of the neutral space in the preview. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview")
	FString NeutralZoneLabel = TEXT("Neutre");

	/** Debug in game (WB.FieldLayout.Debug): height in cm above a character of its band / zone text. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout|Preview", meta = (Units = "Centimeters"))
	float DebugTextHeight = 140.f;

	/** Returns the label of Band (empty for None). */
	FString GetBandLabel(EWB_FieldBand Band) const;

	/** Returns the label of Zone. */
	FString GetZoneLabel(EWB_FieldZone Zone) const;
};
