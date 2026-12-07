// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Framework/WB_ToolResult.h"
#include "Widgets/SCompoundWidget.h"

class SVerticalBox;

/**
 * Toasts inside a WB Tools panel (devis systematisation-wb-tools, 1.4): a stack of cards of the kit in a corner of the panel.
 * Success, warning and information fade alone after ToastExpireSeconds; errors stay until clicked. Durations, corner, width and count come from
 * the WB Tools Style (Toasts). SWB_ToolPanelBase puts one above its status zone; any panel can use one alone.
 */
class SWB_ToolToastArea : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(SWB_ToolToastArea) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Shows a toast. Error: stays until clicked. Other states: fades after the expire time of the style. */
	void AddToast(EWB_ToolsStatus Status, const FText& Text);

	/** Removes every toast. */
	void ClearToasts();

private:
	struct FToast
	{
		TSharedPtr<SWidget> Widget;
		double ExpireTime = 0.0;
		bool bSticky = false;
	};

	EActiveTimerReturnType UpdateToasts(double InCurrentTime, float InDeltaTime);
	void RemoveToast(const TSharedPtr<FToast>& Toast);
	void RebuildStack();

	TArray<TSharedPtr<FToast>> Toasts;
	TSharedPtr<SVerticalBox> Stack;
	bool bTimerActive = false;
};
