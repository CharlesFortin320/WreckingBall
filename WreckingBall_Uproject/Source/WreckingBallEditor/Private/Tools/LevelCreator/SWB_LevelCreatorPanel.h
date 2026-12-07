// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Tools/LevelCreator/WB_LevelCreatorLibrary.h"

/** WB Tools > Level > Create Level: a 3-character code and a name, a live check, and Create. */
class SWB_LevelCreatorPanel : public SWB_ToolPanelBase
{
public:
	SLATE_BEGIN_ARGS(SWB_LevelCreatorPanel) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	void Recheck();
	FReply OnCreate();

	FString Code;
	FString Name;
	FWB_NewLevelCheck Check;
};
