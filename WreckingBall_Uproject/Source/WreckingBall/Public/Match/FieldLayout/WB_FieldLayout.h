#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Match/FieldLayout/WB_FieldLayoutTypes.h"

#include "WB_FieldLayout.generated.h"

class ACharacter;
class UArrowComponent;
class UPrimitiveComponent;
class USplineComponent;
class UWB_FieldLayoutPreviewComponent;
class UWB_FieldLayoutProfile;
class UWB_TeamGoalComponent;
class UWB_TeamZoneComponent;
struct FHitResult;

/** A character entered or left a zone box. NewZone is read for the team of Character; ZoneTeamIndex is the team of the box (-1: neutral space). */
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FourParams(FWB_OnCharacterZoneChanged, ACharacter*, Character, EWB_FieldZone, NewZone, EWB_FieldZone, PreviousZone, int32, ZoneTeamIndex);

/**
 * Tactical layout of a map (devis field-layout), one per map: BP_FieldLayout, in the Gameplay sub-level (01_Gameplay/04_PlayArea).
 * - Bands: two boundary splines cut the field lengthwise into Upper / Center / Lower. Upper is the side the actor arrow points to
 *   (the top of the screen: the actor forward follows the camera yaw).
 * - Zones: two boxes (UWB_TeamZoneComponent, the defensive zones read by the Goalkeeper). Each box takes the team of the goal inside it
 *   (or nearest to it). The space between the boxes is neutral, and still part of the field.
 * - The outer edges of the Upper and Lower bands are the sides of the two boxes (joined in a straight line across the neutral space).
 * Every query is flat (heights are ignored) and nothing ticks. Settings: Profile (DA_FieldLayout_Default).
 */
UCLASS(Blueprintable)
class WRECKINGBALL_API AWB_FieldLayout : public AActor
{
	GENERATED_BODY()

public:
	AWB_FieldLayout();

	// ---- Components ----

	/** Root of the layout. Its forward axis (the arrow) points to the Upper band. Put it on the floor of the field. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<USceneComponent> Root;

	/** Shows which side is Upper (top of the screen). Editor only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<UArrowComponent> UpperArrow;

	/** Boundary between the Upper and Center bands. Goes from one end of the field to the other; each point can be curved or linear. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<USplineComponent> UpperBoundary;

	/** Boundary between the Center and Lower bands. Stays below UpperBoundary, at least MinBandWidth away. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<USplineComponent> LowerBoundary;

	/** Zone box of one half of the field. Its team is the team of the goal inside it (or nearest). Overlap only, characters only. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<UWB_TeamZoneComponent> ZoneSideA;

	/** Zone box of the other half of the field. See ZoneSideA. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<UWB_TeamZoneComponent> ZoneSideB;

	/** Draws the bands, the margins and the zones in the editor (and in game with WB.FieldLayout.Debug 1). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<UWB_FieldLayoutPreviewComponent> Preview;

	// ---- Settings ----

	/** Tuning of the layout (margins, widths, preview colors): DA_FieldLayout_Default. Empty: every query returns None / Neutral and logs a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	TObjectPtr<UWB_FieldLayoutProfile> Profile;

	/** Shows the preview in the editor viewport. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "FieldLayout")
	bool bShowPreview = true;

	// ---- Events ----

	/** A character entered or left a zone box (overlap, no tick). In the neutral space the bots keep their previous mode: this only reports transitions. */
	UPROPERTY(BlueprintAssignable, Category = "FieldLayout")
	FWB_OnCharacterZoneChanged OnCharacterZoneChanged;

	// ---- Game API ----

	/** The field layout of the world (one per map). None when the map has none. */
	UFUNCTION(BlueprintPure, Category = "FieldLayout", meta = (WorldContext = "WorldContextObject"))
	static AWB_FieldLayout* GetFieldLayout(const UObject* WorldContextObject);

	/**
	 * Band at Location. Within BandThresholdMargin of a boundary, PreviousBand is kept if it is one of the two bands of that boundary
	 * (hysteresis). Pass None the first time. None when the layout has no profile.
	 */
	UFUNCTION(BlueprintPure, Category = "FieldLayout")
	EWB_FieldBand GetBandAt(FVector Location, EWB_FieldBand PreviousBand = EWB_FieldBand::None) const;

	/** Flat distance in cm from Location to the nearest boundary spline, positive on its Upper side, negative below. bNearestIsUpper: which boundary. */
	UFUNCTION(BlueprintPure, Category = "FieldLayout")
	float GetDistanceToBoundary(FVector Location, bool& bNearestIsUpper) const;

	/**
	 * Point in the middle of Band (across the field), level with AlongLocation along the field (for the placements of the bots).
	 * Upper and Lower use the outer edge of the field (sides of the zone boxes). Keeps the height of AlongLocation.
	 */
	UFUNCTION(BlueprintPure, Category = "FieldLayout")
	FVector GetBandCenterPoint(EWB_FieldBand Band, FVector AlongLocation) const;

	/** Zone at Location for TeamIndex: the box of its own goal is Allied, the other box Enemy, anywhere else Neutral. Neutral for team -1. */
	UFUNCTION(BlueprintPure, Category = "FieldLayout")
	EWB_FieldZone GetZoneAt(FVector Location, int32 TeamIndex) const;

	/** The zone box of TeamIndex (its defensive zone). None when no box has that team. */
	UFUNCTION(BlueprintPure, Category = "FieldLayout")
	UWB_TeamZoneComponent* GetTeamZone(int32 TeamIndex) const;

	/** Rebuilds the band cache, gives each box the team of its goal and redraws the preview. Called on construction and BeginPlay; call it after editing the splines from a tool. */
	UFUNCTION(BlueprintCallable, Category = "FieldLayout")
	void RefreshLayout();

	// ---- Validation ----

	/** Runs every check of the layout (devis field-layout, lot 4). Also run by Map Check and WB Tools > Level > Field Layout. */
	UFUNCTION(BlueprintCallable, Category = "FieldLayout")
	void CollectIssues(TArray<FWB_FieldLayoutIssue>& OutIssues) const;

	/** Checks the layout and shows the problems in the Map Check log (click a line to select the actor at fault). */
	UFUNCTION(CallInEditor, Category = "FieldLayout")
	void Validate();

	// ---- Field frame (C++ helpers, used by the preview and the editor tools) ----

	/** Flat unit vector toward the Upper band (the actor forward). */
	FVector GetUpperDirection() const;

	/** Flat unit vector along the field (the actor right). */
	FVector GetAlongDirection() const;

	/** Field coordinates of a world location: X = along the field, Y = toward Upper, from the actor location. */
	FVector2D ToField(const FVector& WorldLocation) const;

	/** World location of field coordinates (see ToField), at height Z. */
	FVector FromField(const FVector2D& FieldLocation, double Z) const;

	/** Height (field Y) of a boundary at Along. false when the boundary has fewer than 2 points. */
	bool GetBoundaryAt(bool bUpper, double Along, double& OutY) const;

	/** Outer edges (field Y) of the field at Along: the sides of the zone boxes, joined across the neutral space. false without boxes. */
	bool GetFieldEdgesAt(double Along, double& OutUpperEdge, double& OutLowerEdge) const;

	/** Along range (field X) covered by the two zone boxes. false without boxes. */
	bool GetFieldAlongRange(double& OutMin, double& OutMax) const;

	/** Along (min, max) and across (min, max) ranges of a zone box in field coordinates. */
	void GetZoneFieldRect(const UWB_TeamZoneComponent* Zone, FVector2D& OutAlongRange, FVector2D& OutAcrossRange) const;

	/** Sampled boundary (field coordinates, sorted along the field as authored). */
	const TArray<FVector2D>& GetBoundaryPoints(bool bUpper) const { return bUpper ? UpperPoints : LowerPoints; }

	/** Goal resolved for a zone box (the goal inside it, or the nearest). */
	UWB_TeamGoalComponent* GetZoneGoal(const UWB_TeamZoneComponent* Zone) const;

	/** True while the in-game debug (WB.FieldLayout.Debug) is on. */
	static bool IsDebugEnabled();

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void PostInitializeComponents() override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void PostRegisterAllComponents() override;
	virtual void PostUnregisterAllComponents() override;
#if WITH_EDITOR
	virtual void CheckForErrors() override;
#endif

private:
	UFUNCTION()
	void HandleZoneOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	UFUNCTION()
	void HandleZoneEndOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex);

	/** Recomputes which box OtherActor stands in and broadcasts OnCharacterZoneChanged when it changed. */
	void UpdateCharacterZone(AActor* OtherActor);

	/** Zone of a box for a team. */
	EWB_FieldZone GetZoneOfBox(const UWB_TeamZoneComponent* Zone, int32 TeamIndex) const;

	void RebuildBoundary(const USplineComponent* Spline, TArray<FVector2D>& OutPoints) const;
	void ResolveZoneTeams();
	bool HasProfile(const TCHAR* Caller) const;
	void ApplyDebugState();
	void DrawDebugTick();

	/** Called when WB.FieldLayout.Debug changes: applies it to every layout. */
	static void OnDebugChanged();

	TArray<FVector2D> UpperPoints;
	TArray<FVector2D> LowerPoints;

	TWeakObjectPtr<UWB_TeamGoalComponent> GoalSideA;
	TWeakObjectPtr<UWB_TeamGoalComponent> GoalSideB;

	/** Box each character stands in: 0 = ZoneSideA, 1 = ZoneSideB, -1 = neutral. */
	TMap<TWeakObjectPtr<ACharacter>, int32> CharacterBoxes;

	/** Band of each character for the in-game debug (hysteresis). */
	TMap<TWeakObjectPtr<ACharacter>, EWB_FieldBand> DebugBands;

	FTimerHandle DebugTimer;
	mutable bool bWarnedNoProfile = false;

	/** Layouts of every world (filtered by world on query). */
	static TArray<TWeakObjectPtr<AWB_FieldLayout>> Registry;

	friend struct FWB_FieldLayoutDebug;
};
