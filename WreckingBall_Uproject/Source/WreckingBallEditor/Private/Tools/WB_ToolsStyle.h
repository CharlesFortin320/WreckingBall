// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/WB_ToolsStyleProfile.h"
#include "Tools/Framework/WB_ToolResult.h"
#include "Fonts/SlateFontInfo.h"
#include "Input/Reply.h"
#include "Layout/Margin.h"
#include "Styling/SlateTypes.h"
#include "UObject/StrongObjectPtr.h"
#include "Widgets/SWidget.h"
#include "Widgets/Views/SHeaderRow.h"

class STextBlock;
struct FSlateBrush;

/**
 * Common look of the WB Tools panels (devis harmonisation-wb-tools). Every color, font and size comes from the WB Tools Style data asset
 * (UWB_ToolsStyleProfile, Project Settings > Editor > WB Tools > Style), never from the code. One instance for the editor session: it keeps the
 * profile, its fonts, the brushes and the styles of the native widgets built from them, so a panel only asks for pieces.
 * Each panel calls Reload() when it is built: a change of the data asset shows when the panel is opened again.
 */
class FWB_ToolsStyle
{
public:
	/** The style of the session (loaded on first use). */
	static FWB_ToolsStyle& Get();
	/** Releases the profile and its fonts (module shutdown). */
	static void Shutdown();

	/** Reads the WB Tools Style setting again and rebuilds the styles of the native widgets from its values. */
	void Reload();

	/** True when the WB Tools Style setting is empty or broken: the class values of the profile are used (a panel may say so). */
	bool IsProfileMissing() const { return bProfileMissing; }

	/** The profile read (never null after Reload): for the values other than colors and floats (toast corner, counts). */
	const UWB_ToolsStyleProfile* GetProfile() const { return Profile.Get(); }

	// ---- Values ----
	FLinearColor Color(FLinearColor UWB_ToolsStyleProfile::* Member) const;
	float Value(float UWB_ToolsStyleProfile::* Member) const;
	/** Smallest step of the spacing grid (paddings are multiples of it). */
	float Step() const;
	/** Font of the charter, Inter (bMono false) or JetBrains Mono, at a mockup size in pixels. */
	FSlateFontInfo Font(bool bMono, float PixelSize, FName Typeface = TEXT("Regular")) const;
	/** Body text (BodySize, Inter). */
	FSlateFontInfo BodyFont(FName Typeface = TEXT("Regular")) const;
	/** Small text (SmallSize, Inter): explanations, counts, column headers. */
	FSlateFontInfo SmallFont(FName Typeface = TEXT("Regular")) const;
	/** Values, asset names, keys and WB.* commands (JetBrains Mono): BodySize, or SmallSize when bSmall. */
	FSlateFontInfo MonoFont(bool bSmall = false, FName Typeface = TEXT("Regular")) const;
	/** Color of a state: Neutral secondary text, Success green, Warning amber, Error red, Active violet. */
	FLinearColor StatusColor(EWB_ToolsStatus Status) const;

	// ---- Brushes (cached for the session: they outlive the widgets) ----
	const FSlateBrush* Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline = FLinearColor::Transparent, float OutlineWidth = 0.f);
	/** Shape of a state at Size pixels: Active, Success and Neutral discs, Warning square, Error ring. */
	const FSlateBrush* StatusShape(EWB_ToolsStatus Status, float Size);
	/** Flat image of one color at a fixed size (a stroke, a stripe). */
	const FSlateBrush* Solid(const FLinearColor& Fill, const FVector2D& Size);

	// ---- Pieces ----
	/** Whole panel: background of the charter around Content, with the outer margin. */
	TSharedRef<SWidget> MakePanel(TSharedRef<SWidget> Content);
	/** Card: surface, border and rounded corners. */
	TSharedRef<SWidget> MakeCard(TSharedRef<SWidget> Content, const FMargin& Padding = FMargin(0.f));
	/** Section title: capitals, spaced, secondary color. */
	TSharedRef<SWidget> MakeSectionTitle(const FText& Title);
	/** Section title of the WB Tools panels other than the AI Inspector: look of ToolSectionTitle (WB Tools Headers of the style). */
	TSharedRef<SWidget> MakeToolSectionTitle(const FText& Title);
	/**
	 * Group header inside a list (first column of a header row): look of GroupHeader, on its band, Count after the title in the count color.
	 * The other columns of the same row use MakeGroupHeaderCell, so the band runs along the whole row.
	 */
	TSharedRef<SWidget> MakeGroupHeader(const FText& Title, const FText& Count = FText::GetEmpty());
	/** Other column of a group header row: the same band and margins, around Content (nothing by default). */
	TSharedRef<SWidget> MakeGroupHeaderCell(TSharedPtr<SWidget> Content = nullptr);
	/** Label of a list column header (small, secondary color). */
	TSharedRef<SWidget> MakeHeaderLabel(const FText& Label);
	/** Column of a list header (SHeaderRow with ListHeaderStyle()): label of the charter, FillWidth share of the width. */
	SHeaderRow::FColumn::FArguments MakeColumn(const FName& ColumnId, const FText& Label, float FillWidth);
	/** Padding of a list cell, the same in every WB Tools list. */
	FMargin CellPadding() const;
	/**
	 * Button of the charter: raised surface, outline in the active color when hovered, dark active fill when pressed.
	 * bChosen: filled with the active color (chosen mode). TextColor: color of the label when the button is not chosen.
	 */
	TSharedRef<SWidget> MakeButton(const FText& Label, TAttribute<bool> bEnabled, FOnClicked OnClicked, bool bChosen = false,
		TOptional<FLinearColor> TextColor = TOptional<FLinearColor>(), const FText& ToolTip = FText::GetEmpty());
	/** Small flat button with an editor icon (find in the Content Browser, open the asset). */
	TSharedRef<SWidget> MakeIconButton(const FSlateBrush* Icon, FOnClicked OnClicked, const FText& ToolTip);
	/** Makes any piece clickable (a toast, a message that selects its object): no border, no hover look of its own, hand cursor. */
	TSharedRef<SWidget> MakeClickable(TSharedRef<SWidget> Content, FOnClicked OnClicked, const FText& ToolTip = FText::GetEmpty());
	/** Text in the color of its state, with the shape of the state in front (hidden when Neutral). */
	TSharedRef<SWidget> MakeStatusLine(TAttribute<FText> Text, TAttribute<EWB_ToolsStatus> Status, bool bWrap = true);
	/**
	 * Same look for a text block the panel fills later with SetText (warnings, summaries): body font, color of Status,
	 * shape of the state in front while the text is not empty (hidden when Neutral).
	 */
	TSharedRef<SWidget> MakeStatusBlock(TSharedRef<STextBlock> Text, TAttribute<EWB_ToolsStatus> Status);
	/** Message of an empty list, or of a tool that has nothing to show yet (secondary text, centered). */
	TSharedRef<SWidget> MakeEmptyMessage(TAttribute<FText> Text);
	/**
	 * Number field committed with Enter, in the mono font. Axis 0, 1 or 2 puts the editor's X, Y or Z color band in front of it (the colors
	 * of the Transform fields of the Details panel); INDEX_NONE gives a plain field.
	 */
	TSharedRef<SWidget> MakeNumberField(float Value, TFunction<void(float)> OnCommit, int32 Axis = INDEX_NONE, float Width = 0.f);
	/** Secondary text (explanations, paths, counts). */
	TSharedRef<STextBlock> MakeSecondaryText(TAttribute<FText> Text, bool bWrap = true);
	/** Content on the active background with the left stripe of the active color when bActive (selected gym, open map). */
	TSharedRef<SWidget> MakeActiveFrame(TSharedRef<SWidget> Content, TAttribute<bool> bActive);

	// ---- Styles of the native widgets (pass them to SListView rows, SHeaderRow, SCheckBox, SEditableTextBox, SSearchBox) ----
	const FTableRowStyle& ListRowStyle() const { return RowStyle; }
	const FHeaderRowStyle& ListHeaderStyle() const { return HeaderStyle; }
	const FCheckBoxStyle& CheckBoxStyle() const { return CheckStyle; }
	const FEditableTextBoxStyle& TextBoxStyle() const { return TextStyle; }
	const FSearchBoxStyle& SearchBoxStyle() const { return SearchStyle; }

private:
	FWB_ToolsStyle() = default;
	void BuildWidgetStyles();
	/** Header settings of the profile (class values when the profile is missing). */
	const FWB_ToolsHeaderStyle& HeaderSettings(bool bGroup) const;
	/** Font of a header level. */
	FSlateFontInfo HeaderFont(const FWB_ToolsHeaderStyle& Header) const;
	/** Band and margins of a group header cell around Content. */
	TSharedRef<SWidget> MakeGroupBand(TSharedRef<SWidget> Content);

	/** The profile read (the class default object when the setting is missing). */
	TStrongObjectPtr<UWB_ToolsStyleProfile> Profile;
	/** Fonts kept loaded while the panels use them. */
	TStrongObjectPtr<UObject> TextFontObject;
	TStrongObjectPtr<UObject> MonoFontObject;
	bool bProfileMissing = false;

	TMap<FString, TSharedPtr<FSlateBrush>> Brushes;
	FTableRowStyle RowStyle;
	FHeaderRowStyle HeaderStyle;
	FCheckBoxStyle CheckStyle;
	FEditableTextBoxStyle TextStyle;
	FSearchBoxStyle SearchStyle;

	static TUniquePtr<FWB_ToolsStyle> Instance;
};
