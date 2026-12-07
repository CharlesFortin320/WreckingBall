// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Framework/WB_ToolResult.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_ToolResult)

FWB_ToolResult FWB_ToolResult::Make(EWB_ToolsStatus InStatus, const FString& InSummary)
{
	FWB_ToolResult Result;
	Result.Status = InStatus;
	Result.Summary = InSummary;
	return Result;
}

void FWB_ToolResult::Add(EWB_ToolsStatus InStatus, const FString& Text, const FSoftObjectPath& Object)
{
	FWB_ToolMessage& Message = Messages.AddDefaulted_GetRef();
	Message.Status = InStatus;
	Message.Text = Text;
	Message.Object = Object;
	if (Severity(InStatus) > Severity(Status))
	{
		Status = InStatus;
	}
}

void FWB_ToolResult::Append(const FWB_ToolResult& Other)
{
	for (const FWB_ToolMessage& Message : Other.Messages)
	{
		Add(Message.Status, Message.Text, Message.Object);
	}
	if (Severity(Other.Status) > Severity(Status))
	{
		Status = Other.Status;
	}
}

int32 FWB_ToolResult::Count(EWB_ToolsStatus InStatus) const
{
	int32 Total = 0;
	for (const FWB_ToolMessage& Message : Messages)
	{
		Total += Message.Status == InStatus ? 1 : 0;
	}
	return Total;
}

FString FWB_ToolResult::JoinMessages(TOptional<EWB_ToolsStatus> OnlyStatus) const
{
	TArray<FString> Lines;
	for (const FWB_ToolMessage& Message : Messages)
	{
		if (!OnlyStatus.IsSet() || Message.Status == OnlyStatus.GetValue())
		{
			Lines.Add(Message.Text);
		}
	}
	return FString::Join(Lines, TEXT("\n"));
}

int32 FWB_ToolResult::Severity(EWB_ToolsStatus InStatus)
{
	switch (InStatus)
	{
	case EWB_ToolsStatus::Success: return 1;
	case EWB_ToolsStatus::Warning: return 2;
	case EWB_ToolsStatus::Error: return 3;
	default: return 0;
	}
}
