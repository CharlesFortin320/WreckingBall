// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

// Includes and small helpers shared by the files of the AI Inspector panel (one file per zone, devis systematisation-wb-tools 2).

#include "Tools/WB_ToolsStyleProfile.h"
#include "AI/Debug/WB_AIDebugSubsystem.h"
#include "AI/Debug/WB_AIDebugTags.h"
#include "Debug/WB_DebugTextSubsystem.h"
#include "Editor.h"
#include "Kismet2/DebuggerCommands.h"
#include "Styling/StyleColors.h"
#include "Widgets/Images/SImage.h"
#include "Styling/AppStyle.h"
#include "AI/Team/WB_TeamCoordinatorComponent.h"
#include "Ball/WB_BallPossessionSubsystem.h"
#include "Debug/WB_GameSpeedLibrary.h"
#include "Widgets/Input/SSlider.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "HAL/PlatformApplicationMisc.h"
#include "Match/WB_TeamDefinitionData.h"
#include "Match/WB_TeamLibrary.h"
#include "Styling/CoreStyle.h"
#include "Tools/AIInspector/WB_AIInspectorLibrary.h"
#include "Tools/WB_ToolsStyle.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "AI/Debug/WB_AIDebugPreset.h"
#include "GameplayTagsManager.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/Layout/SWrapBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SNullWidget.h"
#include "Widgets/Views/STableRow.h"

namespace
{
	/** Sends the result of a panel action to the log of the WB Tools and returns its summary (the line under the Tests page). */
	inline FString ReportAction(const FWB_ToolResult& Result)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::AIInspector, Result, EWB_ToolChannels::Log);
		return Result.Summary;
	}

	inline FText Txt(const FString& Text)
	{
		return FText::FromString(Text);
	}

	inline const TCHAR* KindLabel(EWB_AILogKind Kind)
	{
		switch (Kind)
		{
		case EWB_AILogKind::Role:  return TEXT("role");
		case EWB_AILogKind::Draw:  return TEXT("draw");
		case EWB_AILogKind::Debug: return TEXT("debug");
		default:                   return TEXT("branch");
		}
	}

	inline const TCHAR* TriggerLabel(EWB_AIEvalTrigger Trigger)
	{
		switch (Trigger)
		{
		case EWB_AIEvalTrigger::Event:      return TEXT("event");
		case EWB_AIEvalTrigger::LightTimer: return TEXT("light timer");
		case EWB_AIEvalTrigger::SlowTimer:  return TEXT("slow timer");
		case EWB_AIEvalTrigger::Debug:      return TEXT("debug");
		default:                            return TEXT("-");
		}
	}

	inline const TCHAR* ModeLabel(EWB_AIGateMode Mode)
	{
		switch (Mode)
		{
		case EWB_AIGateMode::Off:    return TEXT("Off");
		case EWB_AIGateMode::Forced: return TEXT("Forced");
		default:                     return TEXT("Auto");
		}
	}

	inline FString BandLabel(EWB_FieldBand Band)
	{
		switch (Band)
		{
		case EWB_FieldBand::Upper:  return TEXT("Upper");
		case EWB_FieldBand::Center: return TEXT("Center");
		case EWB_FieldBand::Lower:  return TEXT("Lower");
		default:                    return TEXT("-");
		}
	}

	inline FString ZoneLabel(EWB_FieldZone Zone)
	{
		switch (Zone)
		{
		case EWB_FieldZone::Allied: return TEXT("allied zone");
		case EWB_FieldZone::Enemy:  return TEXT("enemy zone");
		default:                    return TEXT("neutral");
		}
	}

	inline FString FormatClock(double Seconds)
	{
		const int32 Minutes = FMath::FloorToInt(Seconds / 60.0);
		return FString::Printf(TEXT("%02d:%04.1f"), Minutes, Seconds - Minutes * 60.0);
	}

	inline FString TeamName(int32 TeamIndex)
	{
		FWB_TeamDefinition Definition;
		const FString Name = UWB_TeamLibrary::GetTeamDefinition(UWB_AIInspectorLibrary::GetPIEDebug(), TeamIndex, Definition) && !Definition.DisplayName.IsEmpty()
			? Definition.DisplayName.ToString() : FString::Printf(TEXT("Team"));
		return FString::Printf(TEXT("%s (%d)"), *Name, TeamIndex);
	}

	inline FLinearColor TeamColor(int32 TeamIndex)
	{
		FWB_TeamDefinition Definition;
		UWB_TeamLibrary::GetTeamDefinition(UWB_AIInspectorLibrary::GetPIEDebug(), TeamIndex, Definition);
		return Definition.LabelColor;
	}

	/** What a 3D layer draws, and when it has something to draw (tooltip of the layers menu). */
	inline FString LayerTooltip(EWB_AIDebugLayer Layer)
	{
		switch (Layer)
		{
		case EWB_AIDebugLayer::FieldLayout:      return TEXT("Bands and team zones of the Field Layout (always there).");
		case EWB_AIDebugLayer::GoalGrid:         return TEXT("Grid of the enemy goal: green open, red covered. Drawn when the bot measures the goal coverage (near the enemy goal with the ball).");
		case EWB_AIDebugLayer::ShotLines:        return TEXT("Shot lines toward the goal: green clear, red blocked. Drawn when the carrier measures its shots.");
		case EWB_AIDebugLayer::WallFan:          return TEXT("Fan of traces ahead of the carrier (WallAheadRatio): blue clear, orange wall. Above the shot lines. Carrier only.");
		case EWB_AIDebugLayer::PathVsWall:       return TEXT("Path against the walls (PathVsWall): light blue clear, yellow wall. Drawn when the bot checks a wall on its path.");
		case EWB_AIDebugLayer::PassLine:         return TEXT("Line to the pass target: cyan clear, red blocked. Drawn when the carrier evaluates a pass.");
		case EWB_AIDebugLayer::MarkTarget:       return TEXT("Purple arrow above the heads to the chased enemy, and a ring under it. Only with a chase target (an enemy in its band).");
		case EWB_AIDebugLayer::UnbreakableWalls: return TEXT("Boxes of the walls the team knows unbreakable.");
		case EWB_AIDebugLayer::Tokens:           return TEXT("A yellow post on each holder of a destruction token of the team.");
		case EWB_AIDebugLayer::Destination:      return TEXT("The rest of the path the bot follows, and a ring with a post where it goes.");
		case EWB_AIDebugLayer::Perception:       return TEXT("Facing arrow, sight cone, and a line to each character or ball the bot sees (a point for an object).");
		default:                                 return FString();
		}
	}

	/** Why a layer that is on has nothing to draw for a bot (card of the bot). */
	inline FString LayerNoData(EWB_AIDebugLayer Layer, bool bGoalkeeper)
	{
		switch (Layer)
		{
		case EWB_AIDebugLayer::GoalGrid:
		case EWB_AIDebugLayer::ShotLines:
		case EWB_AIDebugLayer::WallFan:
		case EWB_AIDebugLayer::PathVsWall:
		case EWB_AIDebugLayer::PassLine:
			if (bGoalkeeper)
			{
				return TEXT("the goalkeeper brain does not take this measure");
			}
			break;
		default:
			break;
		}
		switch (Layer)
		{
		case EWB_AIDebugLayer::GoalGrid:         return TEXT("goal coverage not measured yet (near the enemy goal with the ball)");
		case EWB_AIDebugLayer::ShotLines:        return TEXT("shot lines not measured yet (carrier in shooting range)");
		case EWB_AIDebugLayer::WallFan:          return TEXT("only the carrier measures the walls ahead");
		case EWB_AIDebugLayer::PathVsWall:       return TEXT("no wall checked on its path yet");
		case EWB_AIDebugLayer::PassLine:         return TEXT("no pass evaluated yet (carrier looking for a teammate)");
		case EWB_AIDebugLayer::MarkTarget:       return TEXT("no chase target (no enemy in its band)");
		case EWB_AIDebugLayer::UnbreakableWalls: return TEXT("the team knows no unbreakable wall");
		case EWB_AIDebugLayer::Tokens:           return TEXT("no destruction token held in its team");
		case EWB_AIDebugLayer::Destination:      return TEXT("no path followed right now");
		default:                                 return TEXT("nothing to draw");
		}
	}

	/** What writes on an overhead channel and where its source is turned on. */
	inline FString OverheadTooltip(const FString& Channel)
	{
		if (Channel == TEXT("AILabel"))    return TEXT("Name and active branch of the bots. Source: AI Inspector > Labels (Focus or All).");
		if (Channel == TEXT("Role"))       return TEXT("Band and task of each field member. Source: bDrawRoleDebug in the Soccer AI Profile.");
		if (Channel == TEXT("Band"))       return TEXT("Band of each character. Source: console WB.FieldLayout.Debug 1, or the FieldLayout 3D layer.");
		if (Channel == TEXT("Brain"))      return TEXT("Intent of the soccer AI brain. Source: bDrawDebug in the Soccer AI Profile.");
		if (Channel == TEXT("Goalkeeper")) return TEXT("Goalkeeper task and candidate scores. Source: bDrawGoalkeeperDebug in the Soccer AI Profile.");
		if (Channel == TEXT("State"))      return TEXT("Gameplay state of the character. Source: bDebugShowState on its Player State Component.");
		return Channel;
	}
}
