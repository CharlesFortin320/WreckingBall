// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Tools/Framework/WB_ToolResult.h"
#include "WB_UIKitLibrary.generated.h"

class UFontFace;

/** One value of an asset that the UI palette changes (or would change). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_UIKitChange
{
	GENERATED_BODY()

	/** Changed asset: a text style, a button style or a material instance. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Palette")
	FSoftObjectPath Asset;

	/** What changes, e.g. "Font", "NormalBase", "FillColor". */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Palette")
	FString What;
};

/** Result of the UI Palette tool: the common result and the list of changed values. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_UIKitReport
{
	GENERATED_BODY()

	/** Common result: status, one-line summary, messages (click selects the asset). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Palette")
	FWB_ToolResult Result;

	/** Values that differ from the palette (preview) or that were written (apply). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|UI Palette")
	TArray<FWB_UIKitChange> Changes;
};

/** One typeface of a composite font: its name (Regular, SemiBold, ExtraBold) and its Font Face. */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_UIFontTypeface
{
	GENERATED_BODY()

	/** Typeface name used by the text styles, e.g. Regular. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WB Tools|UI Palette")
	FName Name;

	/** Font Face asset of this typeface, e.g. FF_Nunito_SemiBold. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "WB Tools|UI Palette")
	TObjectPtr<UFontFace> Face = nullptr;
};

/**
 * WB Tools > Content > UI Palette (devis main-menu-hub, lot S): copies the UI palette (Project Settings > Game > Wrecking Ball UI) into the
 * CommonUI text styles (TS_*), the button styles (BS_Toy_*) and the material instances of the kit surfaces. Changing a color = changing
 * DA_UIPalette, then Apply. Also creates the composite fonts of the game UI (Python cannot fill their typefaces).
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_UIKitLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Lists the values of the styles and material instances that differ from the UI palette. Changes nothing. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Palette")
	static FWB_UIKitReport PreviewUIPalette();

	/** Writes the UI palette into the text styles, button styles and material instances, then saves the changed assets. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Palette")
	static FWB_UIKitReport ApplyUIPalette();

	/**
	 * Creates a composite Font asset (Runtime cache) whose default typeface lists the given Font Faces, e.g. Font_UI_Body with Regular,
	 * SemiBold and ExtraBold. Never overwrites an existing asset. Saves the new asset.
	 * @param AssetPath Full asset path, e.g. /Game/Art/UI/Fonts/Font_UI_Body.
	 * @param Typefaces One entry per typeface, in the order shown by the font editor.
	 */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|UI Palette")
	static FWB_ToolResult CreateCompositeFont(const FString& AssetPath, const TArray<FWB_UIFontTypeface>& Typefaces);
};
