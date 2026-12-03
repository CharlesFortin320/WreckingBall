// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "AI/Debug/WB_AIDebugTypes.h"
#include "Kismet/BlueprintFunctionLibrary.h"

#include "WB_AIInspectorLibrary.generated.h"

class AController;
class UWB_AIDebugSubsystem;
class UWorld;

/** A goalkeeper shown read-only in the bot list of the AI Inspector (it is out of the field AI). */
USTRUCT(BlueprintType)
struct WRECKINGBALLEDITOR_API FWB_AIInspectorGoalkeeper
{
	GENERATED_BODY()

	/** Goalkeeper character. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	TObjectPtr<APawn> Pawn = nullptr;

	/** Team (0 red, 1 blue). */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	int32 TeamIndex = -1;

	/** True when a human plays it. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "WB Tools|AI Inspector")
	bool bHuman = false;
};

/**
 * WB Tools > Debug > AI Inspector (devis outils de debug de l'IA): reads the field AI of the Play In Editor world through the runtime API of the
 * devis IA champ (UWB_AIDebugSubsystem). Nothing is computed here. Shared by the Slate panel and the MCP tools.
 */
UCLASS()
class WRECKINGBALLEDITOR_API UWB_AIInspectorLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** World of the running Play In Editor (the first PIE client). None outside PIE. */
	static UWorld* GetPIEWorld();

	/** Debug subsystem of the PIE world. None outside PIE. */
	static UWB_AIDebugSubsystem* GetPIEDebug();

	/** Field bots of the PIE world, team then place order, with their card. Empty outside PIE. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static TArray<FWB_AIBotCard> GetAIBots();

	/** Goalkeepers of the PIE world (read-only in the bot list). */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static TArray<FWB_AIInspectorGoalkeeper> GetGoalkeepers();

	/** Field bot of the PIE world named BotName (display name without spaces, e.g. RedLeft, or its actor name). None when not found. */
	static AController* FindBot(const FString& BotName);

	/** Decision snapshot of a bot of the PIE world (priority ladder, active chain, conditions). Empty when not found. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static FWB_AIDecisionSnapshot GetAIBotSnapshot(const FString& BotName);

	/** Decision log of a bot of the PIE world, as Markdown. Empty when not found. */
	UFUNCTION(BlueprintCallable, Category = "WB Tools|AI Inspector")
	static FString GetAIBotLog(const FString& BotName);

	/** Short text of the session for the toolbar: map, format, play time. */
	static FString GetSessionText();
};

/** Bridge of the AI Inspector panel to the delegates of UWB_AIDebugSubsystem (dynamic delegates need a UObject). */
UCLASS(Transient)
class WRECKINGBALLEDITOR_API UWB_AIInspectorListener : public UObject
{
	GENERATED_BODY()

public:
	/** Called on every change the panel shows (decision, log, pause, switch, bot list). */
	TFunction<void()> OnChanged;

	/** Binds to Debug (unbinds the previous one). */
	void Bind(UWB_AIDebugSubsystem* Debug);

	/** Unbinds from the current subsystem. */
	void Unbind();

	/** Subsystem currently bound. */
	UWB_AIDebugSubsystem* GetBound() const { return Bound.Get(); }

private:
	TWeakObjectPtr<UWB_AIDebugSubsystem> Bound;

	UFUNCTION()
	void HandleDecision(AController* Bot);

	UFUNCTION()
	void HandleLog(AController* Bot, const FWB_AILogEntry& Entry);

	UFUNCTION()
	void HandlePause(AController* Bot, bool bPaused);

	UFUNCTION()
	void HandleGate(FGameplayTag Tag);

	UFUNCTION()
	void HandleBots();
};
