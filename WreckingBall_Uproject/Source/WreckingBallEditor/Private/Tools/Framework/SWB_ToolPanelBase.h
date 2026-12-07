// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Framework/WB_ToolRegistry.h"
#include "Tools/Framework/WB_ToolResult.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;
class SWB_ToolToastArea;

/**
 * Zones of the standard template of a WB Tools panel. Each zone is filled by the panel, left empty, or replaced.
 *   Header      tool name + context reminder ("Map: Lv_000_Soccerfield")          Header: replaces it; bShowHeader false: none
 *   Description one line under the header (what the tool does)
 *   Actions     the panel's buttons, then the standard Refresh button            bShowRefresh false: no Refresh
 *   Content     the panel's own content (replaced by the standard state while the context is missing)
 *   Toasts      over the bottom of the content
 *   Status      last result (summary + messages, click selects the object)      Status: replaces it; bShowStatus false: none
 */
struct FWB_ToolPanelLayout
{
	TSharedPtr<SWidget> Header;
	bool bShowHeader = true;
	FText Description;
	TSharedPtr<SWidget> Actions;
	bool bShowRefresh = true;
	TSharedPtr<SWidget> Content;
	TSharedPtr<SWidget> Status;
	bool bShowStatus = true;
};

/**
 * Minimal base of a standard WB Tools panel (devis systematisation-wb-tools, 1.2). A panel derives from it, calls ConstructToolPanel in its
 * Construct with its own content, and overrides Refresh. The base provides: the template (header, actions, content, toasts, status), the context
 * events of its registry entry (map open, PIE) that call Refresh, the standard states (no map, PIE not running, loading), the Refresh button,
 * the toasts and the reload of the style. Specialized bases (list + preview + apply, PIE tools) derive from it when a second tool needs one.
 */
class SWB_ToolPanelBase : public SCompoundWidget
{
public:
	virtual ~SWB_ToolPanelBase() override;

	/** Panel of a tool while its tab is open (null when closed): FWB_ToolsEditorUtils::Report sends the toasts there. */
	static TSharedPtr<SWB_ToolPanelBase> FindOpenPanel(FName ToolId);

	/** Shows a result in the status zone and, when bToast, as a toast. Errors stay in the status zone until the next result. */
	void ShowResult(const FWB_ToolResult& Result, bool bToast = true);

	/** Clears the status zone and the toasts. */
	void ClearResult();

	FName GetToolId() const { return ToolId; }

	/** Reads the real state again (map, assets, PIE): called at construction, on context events and by the Refresh button. */
	virtual void Refresh() {}

protected:
	/** Builds the template around the panel's zones; reloads the style and binds the context events of the tool's registry entry. */
	void ConstructToolPanel(FName InToolId, const FWB_ToolPanelLayout& Layout);

	/** Text of the standard state that replaces the content (empty: the content shows). Override to add a state of the panel. */
	virtual FText GetBlockedText() const;

	/** Shows the standard "Loading..." state over the content. */
	void SetLoading(bool bInLoading) { bLoading = bInLoading; }

	/** Refresh at the next tick (several events in a row give one refresh). */
	void RequestRefresh();

	/** Context reminder of the header ("Map: Lv_000_Soccerfield", "PIE: running"). */
	FText GetContextText() const;

	EWB_ToolContext GetContext() const { return Context; }

private:
	TSharedRef<SWidget> MakeHeader(const FWB_ToolPanelLayout& Layout);
	TSharedRef<SWidget> MakeStatusZone();
	void RebuildStatusZone();
	void BindContextEvents();
	void UnbindContextEvents();
	void OnMapChange(uint32 Flags);
	void OnPIEEvent(bool bIsSimulating);
	EActiveTimerReturnType DoDeferredRefresh(double InCurrentTime, float InDeltaTime);

	FName ToolId;
	FText ToolLabel;
	EWB_ToolContext Context = EWB_ToolContext::None;
	bool bLoading = false;
	bool bRefreshPending = false;

	FWB_ToolResult LastResult;
	TSharedPtr<SVerticalBox> StatusBox;
	TSharedPtr<SWB_ToolToastArea> ToastArea;

	static TMap<FName, TWeakPtr<SWB_ToolPanelBase>>& OpenPanels();
};
