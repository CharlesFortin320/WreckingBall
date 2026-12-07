// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Framework/WB_ToolsEditorUtils.h"

#include "Editor.h"
#include "Engine/Selection.h"
#include "Engine/World.h"
#include "Framework/Notifications/NotificationManager.h"
#include "GameFramework/Actor.h"
#include "Logging/MessageLog.h"
#include "Misc/PackageName.h"
#include "Misc/UObjectToken.h"
#include "Tools/Framework/SWB_ToolPanelBase.h"
#include "Tools/Framework/WB_ToolRegistry.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Notifications/SNotificationList.h"

DEFINE_LOG_CATEGORY(LogWBTools);

#define LOCTEXT_NAMESPACE "WBToolsEditorUtils"

UWorld* FWB_ToolsEditorUtils::GetEditorWorld(FWB_ToolResult& Result, const FString& ChangeWhat, bool bAllowDuringPIE)
{
	if (!GEditor)
	{
		Result.AddError(TEXT("No editor: the WB Tools run in the editor only."));
		return nullptr;
	}
	if (!bAllowDuringPIE && GEditor->PlayWorld)
	{
		Result.AddError(FString::Printf(TEXT("Stop Play In Editor to change %s."), *ChangeWhat));
		return nullptr;
	}
	UWorld* World = GEditor->GetEditorWorldContext().World();
	if (!World)
	{
		Result.AddError(TEXT("No map open in the editor."));
	}
	return World;
}

bool FWB_ToolsEditorUtils::IsMapOpen()
{
	const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	return World && !FPackageName::IsTempPackage(World->GetOutermost()->GetName());
}

FString FWB_ToolsEditorUtils::GetOpenMapName()
{
	const UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	if (!World)
	{
		return TEXT("none");
	}
	return IsMapOpen() ? FPackageName::GetShortName(World->GetOutermost()->GetName()) : TEXT("Untitled");
}

bool FWB_ToolsEditorUtils::IsPIERunning()
{
	return GEditor && GEditor->PlayWorld;
}

FWB_OnToolReport& FWB_ToolsEditorUtils::OnReport()
{
	static FWB_OnToolReport Delegate;
	return Delegate;
}

FText FWB_ToolsEditorUtils::GetToolLabel(FName ToolId)
{
	const FWB_ToolDescriptor* Descriptor = FWB_ToolRegistry::Find(ToolId);
	return Descriptor ? Descriptor->Label : FText::FromName(ToolId);
}

namespace WBToolsEditorUtils
{
	void LogLine(EWB_ToolsStatus Status, const FString& Tool, const FString& Text)
	{
		switch (Status)
		{
		case EWB_ToolsStatus::Error:
			UE_LOG(LogWBTools, Error, TEXT("[%s] %s"), *Tool, *Text);
			break;
		case EWB_ToolsStatus::Warning:
			UE_LOG(LogWBTools, Warning, TEXT("[%s] %s"), *Tool, *Text);
			break;
		default:
			UE_LOG(LogWBTools, Display, TEXT("[%s] %s"), *Tool, *Text);
			break;
		}
	}

	/** Editor toast (bottom-right of the editor), when the panel of the tool is closed. */
	void EditorToast(const FText& Tool, const FWB_ToolResult& Result, const FString& Text)
	{
		const UWB_ToolsStyleProfile* Profile = FWB_ToolsStyle::Get().GetProfile();
		FNotificationInfo Info(FText::FromString(Text));
		Info.SubText = FText::Format(LOCTEXT("ToastSubText", "WB Tools: {0}"), Tool);
		Info.ExpireDuration = Profile->EditorToastSeconds * (Result.Status == EWB_ToolsStatus::Error ? 2.f : 1.f);
		Info.bUseSuccessFailIcons = Result.Status == EWB_ToolsStatus::Success || Result.Status == EWB_ToolsStatus::Error;
		if (TSharedPtr<SNotificationItem> Item = FSlateNotificationManager::Get().AddNotification(Info))
		{
			if (Result.Status == EWB_ToolsStatus::Success)
			{
				Item->SetCompletionState(SNotificationItem::CS_Success);
			}
			else if (Result.Status == EWB_ToolsStatus::Error)
			{
				Item->SetCompletionState(SNotificationItem::CS_Fail);
			}
		}
	}
}

void FWB_ToolsEditorUtils::Report(FName ToolId, const FWB_ToolResult& Result, EWB_ToolChannels Channels)
{
	using namespace WBToolsEditorUtils;
	const FText ToolText = GetToolLabel(ToolId);
	const FString Tool = ToolText.ToString();

	if (EnumHasAnyFlags(Channels, EWB_ToolChannels::Log))
	{
		if (!Result.Summary.IsEmpty())
		{
			LogLine(Result.Status, Tool, Result.Summary);
		}
		for (const FWB_ToolMessage& Message : Result.Messages)
		{
			LogLine(Message.Status, Tool, TEXT("  ") + Message.Text);
		}
	}

	if (EnumHasAnyFlags(Channels, EWB_ToolChannels::Toast))
	{
		if (TSharedPtr<SWB_ToolPanelBase> Panel = SWB_ToolPanelBase::FindOpenPanel(ToolId))
		{
			Panel->ShowResult(Result, /*bToast=*/true);
		}
		else
		{
			const FString Text = !Result.Summary.IsEmpty() ? Result.Summary : (Result.Messages.Num() > 0 ? Result.Messages[0].Text : FString());
			if (!Text.IsEmpty())
			{
				EditorToast(ToolText, Result, Text);
			}
		}
	}

	if (EnumHasAnyFlags(Channels, EWB_ToolChannels::MapCheck))
	{
		FMessageLog MapCheck(TEXT("MapCheck"));
		MapCheck.NewPage(ToolText);
		for (const FWB_ToolMessage& Message : Result.Messages)
		{
			TSharedRef<FTokenizedMessage> Line = Message.Status == EWB_ToolsStatus::Error ? MapCheck.Error()
				: (Message.Status == EWB_ToolsStatus::Warning ? MapCheck.Warning() : MapCheck.Info());
			if (UObject* Object = Message.Object.ResolveObject())
			{
				Line->AddToken(FUObjectToken::Create(Object));
			}
			Line->AddToken(FTextToken::Create(FText::FromString(Message.Text)));
		}
	}

	OnReport().Broadcast(ToolId, Result, Channels);
}

void FWB_ToolsEditorUtils::SelectObject(const FSoftObjectPath& Object)
{
	if (!GEditor || !Object.IsValid())
	{
		return;
	}
	// An actor of the open map is never loaded from disk: resolve only. An asset may be loaded to show it.
	UObject* Resolved = Object.ResolveObject();
	if (AActor* Actor = Cast<AActor>(Resolved))
	{
		GEditor->SelectNone(/*bNoteSelectionChange=*/false, /*bDeselectBSPSurfs=*/true);
		GEditor->SelectActor(Actor, /*bInSelected=*/true, /*bNotify=*/true);
		GEditor->MoveViewportCamerasToActor(*Actor, /*bActiveViewportOnly=*/false);
		return;
	}
	if (!Resolved && !Object.GetSubPathString().IsEmpty())
	{
		return;
	}
	if (UObject* Asset = Resolved ? Resolved : Object.TryLoad())
	{
		TArray<UObject*> Assets{ Asset };
		GEditor->SyncBrowserToObjects(Assets);
	}
}

FScopedToolTransaction::FScopedToolTransaction(FName ToolId, const FText& Action)
	: FScopedTransaction(FText::Format(LOCTEXT("Transaction", "WB Tools: {0} - {1}"), FWB_ToolsEditorUtils::GetToolLabel(ToolId), Action))
{
}

#undef LOCTEXT_NAMESPACE
