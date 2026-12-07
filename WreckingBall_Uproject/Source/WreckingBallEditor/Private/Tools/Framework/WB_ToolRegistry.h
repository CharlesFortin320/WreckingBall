// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Textures/SlateIcon.h"
#include "Widgets/SWidget.h"

/**
 * What a WB Tools panel follows (combinable): the base panel refreshes it when this changes, and shows the standard state while it is missing.
 * New context: add a value, its event in SWB_ToolPanelBase::BindContextEvents and its state text in SWB_ToolPanelBase::GetBlockedText.
 */
enum class EWB_ToolContext : uint8
{
	/** Nothing to follow (Collections, Debug Keys, Create Level). */
	None = 0,
	/** The map open in the editor: refresh when it changes, "no map open" state, map name in the header. */
	OpenMap = 1 << 0,
	/** Play In Editor: refresh when it starts and ends, "start Play" state while it is not running. */
	PIE = 1 << 1
};
ENUM_CLASS_FLAGS(EWB_ToolContext)

/** One WB Tools tool: its menu entry, its tab and its panel. */
struct FWB_ToolDescriptor
{
	/** Id of the tool (WBToolIds): tab id, registry key, name given to Report. */
	FName Id;
	/** Section of the WB Tools menu: Level, Content, Animation, Gym, Debug, or a new name (added after the others). */
	FName Section;
	FText Label;
	FText ToolTip;
	FSlateIcon Icon;
	EWB_ToolContext Context = EWB_ToolContext::None;
	/** Builds the panel: any widget. A standard panel derives from SWB_ToolPanelBase. */
	TFunction<TSharedRef<SWidget>()> MakePanel;
	/**
	 * Escape hatch: true when the panel does not derive from SWB_ToolPanelBase. It must still use FWB_ToolsStyle only, give its results as
	 * FWB_ToolResult and send them through FWB_ToolsEditorUtils::Report.
	 */
	bool bCustomPanel = false;
};

/**
 * The single list of the built-in WB Tools (devis systematisation-wb-tools, 1.1). The menu, the tabs and the toasts read it.
 * Add a tool = one line in WB_ToolRegistry.cpp (plus the include of its panel). The extra entries of DA_WBToolsMenu stay apart.
 */
class FWB_ToolRegistry
{
public:
	/** Every tool, in menu order. */
	static const TArray<FWB_ToolDescriptor>& GetTools();

	/** The tool of an id, null when unknown. */
	static const FWB_ToolDescriptor* Find(FName Id);

	/** Sections of the menu, in the order of their first tool. */
	static TArray<FName> GetSections();

	/** Opens (or brings to front) the tab of a tool. */
	static void OpenTool(FName Id);
};
