// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/SoftObjectPath.h"

#include "WB_ToolResult.generated.h"

/** State shown by the WB Tools (message, pill, toast): the shape tells it as much as the color. */
UENUM(BlueprintType)
enum class EWB_ToolsStatus : uint8
{
	/** Nothing to report: dim disc, secondary text. */
	Neutral,
	/** Done, valid: green disc. */
	Success,
	/** To check, or a setting that cuts something: amber square. */
	Warning,
	/** Must not stay like this: red ring. */
	Error,
	/** Selected, chosen mode, current item: violet disc. */
	Active
};

/** One message of a WB Tools result: its state, its text, and the object it is about (click to select). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_ToolMessage
{
	GENERATED_BODY()

	/** State of the message (Neutral: information). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	EWB_ToolsStatus Status = EWB_ToolsStatus::Neutral;

	/** The message, one line, in English. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	FString Text;

	/** Actor or asset the message is about (empty when none): the panel selects it on click. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	FSoftObjectPath Object;
};

/**
 * Common result of every WB Tools action (devis systematisation-wb-tools, 1.3): a state, a one-line summary read fast (by the lead or by Claude),
 * and the detailed messages. The report of a tool contains one and stays free to add its own fields. FWB_ToolsEditorUtils::Report sends it to
 * the log, the toast of the panel and Map Check.
 */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_ToolResult
{
	GENERATED_BODY()

	/** Overall state: the worst state of the messages (Error > Warning > Success > Neutral), unless set by the tool. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	EWB_ToolsStatus Status = EWB_ToolsStatus::Neutral;

	/** One line that says what happened. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	FString Summary;

	/** Detailed messages, in the order they came. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|Result")
	TArray<FWB_ToolMessage> Messages;

	/** A result made of a summary only. */
	static FWB_ToolResult Make(EWB_ToolsStatus InStatus, const FString& InSummary);

	/** Adds a message and raises Status when the message is worse. */
	void Add(EWB_ToolsStatus InStatus, const FString& Text, const FSoftObjectPath& Object = FSoftObjectPath());
	void AddInfo(const FString& Text, const FSoftObjectPath& Object = FSoftObjectPath()) { Add(EWB_ToolsStatus::Neutral, Text, Object); }
	void AddSuccess(const FString& Text, const FSoftObjectPath& Object = FSoftObjectPath()) { Add(EWB_ToolsStatus::Success, Text, Object); }
	void AddWarning(const FString& Text, const FSoftObjectPath& Object = FSoftObjectPath()) { Add(EWB_ToolsStatus::Warning, Text, Object); }
	void AddError(const FString& Text, const FSoftObjectPath& Object = FSoftObjectPath()) { Add(EWB_ToolsStatus::Error, Text, Object); }

	/** Adds every message of Other (and raises Status the same way). Summary is kept. */
	void Append(const FWB_ToolResult& Other);

	/** Number of messages in a state. */
	int32 Count(EWB_ToolsStatus InStatus) const;
	bool HasErrors() const { return Status == EWB_ToolsStatus::Error; }

	/** Texts of the messages (all, or only those of one state), one per line. */
	FString JoinMessages(TOptional<EWB_ToolsStatus> OnlyStatus = TOptional<EWB_ToolsStatus>()) const;

	/** Severity order of the states (Active and Neutral 0, Success 1, Warning 2, Error 3). */
	static int32 Severity(EWB_ToolsStatus InStatus);
};
