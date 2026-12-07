// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "ScopedTransaction.h"
#include "Tools/Framework/WB_ToolResult.h"

class UWorld;

/** Common log of the WB Tools: every line starts with the name of the tool. */
WRECKINGBALLEDITOR_API DECLARE_LOG_CATEGORY_EXTERN(LogWBTools, Log, All);

/**
 * Where FWB_ToolsEditorUtils::Report sends a result. Combinable. New channel: add a value here and its case in Report, or listen to
 * FWB_ToolsEditorUtils::OnReport (it receives every report with its channels).
 */
enum class EWB_ToolChannels : uint8
{
	None = 0,
	/** Output Log, category LogWBTools. */
	Log = 1 << 0,
	/** Toast in the panel of the tool when it is open, else the editor toast (bottom-right). */
	Toast = 1 << 1,
	/** Map Check (Message Log), one page per tool. */
	MapCheck = 1 << 2,

	Default = Log | Toast
};
ENUM_CLASS_FLAGS(EWB_ToolChannels)

/** Every report: tool id, result, channels asked. For a new channel that lives outside the WB Tools. */
DECLARE_MULTICAST_DELEGATE_ThreeParams(FWB_OnToolReport, FName /*ToolId*/, const FWB_ToolResult& /*Result*/, EWB_ToolChannels /*Channels*/);

/**
 * Services shared by the WB Tools Libraries (devis systematisation-wb-tools, 1.4): the editor world, the report of a result
 * (log, toast, Map Check) and the label of a tool. Each service can be used alone.
 */
class WRECKINGBALLEDITOR_API FWB_ToolsEditorUtils
{
public:
	/**
	 * The world open in the editor, or null with the reason added to Result as an error.
	 * @param ChangeWhat What the tool changes, for the message (e.g. "the field layout of the map").
	 * @param bAllowDuringPIE False: refused during Play In Editor (the map must not change while playing).
	 */
	static UWorld* GetEditorWorld(FWB_ToolResult& Result, const FString& ChangeWhat = TEXT("the map"), bool bAllowDuringPIE = false);

	/** True when a saved map is open in the editor (not an Untitled map). */
	static bool IsMapOpen();

	/** Short name of the map open in the editor (Untitled when not saved). */
	static FString GetOpenMapName();

	/** True during Play In Editor. */
	static bool IsPIERunning();

	/** Sends a result to the channels asked; the toast goes to the panel of ToolId when it is open. */
	static void Report(FName ToolId, const FWB_ToolResult& Result, EWB_ToolChannels Channels = EWB_ToolChannels::Default);

	/** Broadcast at each Report, after the built-in channels. */
	static FWB_OnToolReport& OnReport();

	/** Label of a tool (menu text), or its id when the tool is not in the registry. */
	static FText GetToolLabel(FName ToolId);

	/** Selects an actor of the open map, or shows an asset in the Content Browser (click on a message). */
	static void SelectObject(const FSoftObjectPath& Object);
};

/** Undo step of a WB Tools action, named "WB Tools: <tool> - <action>" (Ctrl+Z). Every write to a map or an asset goes through one. */
class WRECKINGBALLEDITOR_API FScopedToolTransaction : public FScopedTransaction
{
public:
	FScopedToolTransaction(FName ToolId, const FText& Action);
};
