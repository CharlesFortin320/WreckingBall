#pragma once

#include "CoreMinimal.h"

#include "WB_FieldLayoutTypes.generated.h"

/** Lengthwise band of the field (devis field-layout), fixed to the field: Upper is the side at the top of the screen. */
UENUM(BlueprintType)
enum class EWB_FieldBand : uint8
{
	/** No band: no previous band yet (first call of GetBandAt), or no usable field layout. */
	None UMETA(DisplayName = "None"),
	/** Band above UpperBoundary (top of the screen). */
	Upper UMETA(DisplayName = "Upper (Haut)"),
	/** Band between UpperBoundary and LowerBoundary. */
	Center UMETA(DisplayName = "Center (Centre)"),
	/** Band below LowerBoundary (bottom of the screen). */
	Lower UMETA(DisplayName = "Lower (Bas)")
};

/** Zone of the field as seen by one team (devis field-layout). */
UENUM(BlueprintType)
enum class EWB_FieldZone : uint8
{
	/** Between the two zone boxes (or outside them): a bot keeps its previous mode there. */
	Neutral UMETA(DisplayName = "Neutral"),
	/** The box of the team's own goal: its defensive zone. */
	Allied UMETA(DisplayName = "Allied (defensive)"),
	/** The box of the other team's goal: its offensive zone. */
	Enemy UMETA(DisplayName = "Enemy (offensive)")
};

/** One problem found by the field layout validation (Map Check, WB Tools > Level > Field Layout, MCP). */
USTRUCT(BlueprintType)
struct WRECKINGBALL_API FWB_FieldLayoutIssue
{
	GENERATED_BODY()

	/** True: an error (the layout is not usable as is). False: a warning. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FieldLayout")
	bool bIsError = false;

	/** What is wrong, in English. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FieldLayout")
	FString Message;

	/** Actor to select to fix the problem (the field layout, a goal, a spawn point...). */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "FieldLayout")
	TObjectPtr<AActor> Actor = nullptr;
};
