// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/SortLevel/WB_SortLevelLibrary.h"

#include "ActorEditorUtils.h"
#include "Components/ActorComponent.h"
#include "Editor.h"
#include "Editor/GroupActor.h"
#include "EditorLevelUtils.h"
#include "Engine/Level.h"
#include "Engine/LevelScriptActor.h"
#include "Engine/LevelStreaming.h"
#include "Engine/World.h"
#include "GameFramework/WorldSettings.h"
#include "InstancedFoliageActor.h"
#include "Misc/PackageName.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/SortLevel/WB_SortLevelRules.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/UObjectGlobals.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_SortLevelLibrary)

#define LOCTEXT_NAMESPACE "WBSortLevel"

namespace WBSortLevel
{
	/** One actor to change, with its target folder and level. */
	struct FPlan
	{
		AActor* Actor = nullptr;
		FName Folder;
		ULevel* DestLevel = nullptr;
		FWB_SortLevelMove Move;
	};

	FString LevelDisplayName(const ULevel* Level)
	{
		if (!Level)
		{
			return TEXT("?");
		}
		const FString Name = FPackageName::GetShortName(Level->GetOutermost()->GetName());
		return Level->IsPersistentLevel() ? FString::Printf(TEXT("%s (persistent)"), *Name) : Name;
	}

	/** Number of steps from Class up to Parent, INDEX_NONE when Class is not a child of Parent. */
	int32 ClassDistance(const UClass* Class, const UClass* Parent)
	{
		int32 Distance = 0;
		for (const UClass* Current = Class; Current; Current = Current->GetSuperClass(), ++Distance)
		{
			if (Current == Parent)
			{
				return Distance;
			}
		}
		return INDEX_NONE;
	}

	/** Rule of the closest parent class of Class, null when none matches. */
	const FWB_SortClassRule* FindRule(const UWB_SortLevelRules* Rules, const UClass* Class)
	{
		const FWB_SortClassRule* Best = nullptr;
		int32 BestDistance = MAX_int32;
		for (const FWB_SortClassRule& Rule : Rules->ClassRules)
		{
			const UClass* RuleClass = Rule.ActorClass.LoadSynchronous();
			if (!RuleClass || Rule.Folder.IsNone())
			{
				continue;
			}
			const int32 Distance = ClassDistance(Class, RuleClass);
			if (Distance != INDEX_NONE && Distance < BestDistance)
			{
				Best = &Rule;
				BestDistance = Distance;
			}
		}
		return Best;
	}

	bool IsIgnored(const UWB_SortLevelRules* Rules, const UClass* Class)
	{
		for (const TSoftClassPtr<AActor>& Ignored : Rules->IgnoredClasses)
		{
			const UClass* IgnoredClass = Ignored.LoadSynchronous();
			if (IgnoredClass && Class->IsChildOf(IgnoredClass))
			{
				return true;
			}
		}
		return false;
	}

	/** Actors that the Outliner shows and that the tool may move. */
	bool IsSortable(AActor* Actor)
	{
		return IsValid(Actor)
			&& !Actor->IsA<AWorldSettings>()
			&& !Actor->IsA<ALevelScriptActor>()
			&& !FActorEditorUtils::IsABuilderBrush(Actor)
			&& !Actor->IsChildActor()
			&& !Actor->HasAnyFlags(RF_Transient)
			&& Actor->IsListedInSceneOutliner();
	}

	FName RootOf(FName Folder)
	{
		FString Text = Folder.ToString();
		int32 Slash = INDEX_NONE;
		if (Text.FindChar(TEXT('/'), Slash))
		{
			Text.LeftInline(Slash);
		}
		return FName(*Text);
	}

	/** True when Current is Target or one of its sub-folders. */
	bool IsInFolder(FName Current, FName Target)
	{
		return Current == Target || Current.ToString().StartsWith(Target.ToString() + TEXT("/"));
	}

	/** Loaded sub-level whose name ends with Suffix. Null and a warning when none, first one and a warning when several. */
	ULevel* FindSubLevel(UWorld* World, const FString& Suffix, FWB_ToolResult& Result)
	{
		TArray<ULevel*> Found;
		for (ULevelStreaming* Streaming : World->GetStreamingLevels())
		{
			ULevel* Level = Streaming ? Streaming->GetLoadedLevel() : nullptr;
			if (Level && FPackageName::GetShortName(Streaming->GetWorldAssetPackageName()).EndsWith(Suffix, ESearchCase::IgnoreCase))
			{
				Found.Add(Level);
			}
		}
		if (Found.Num() > 1)
		{
			Result.AddWarning(FString::Printf(TEXT("Several loaded sub-levels end with '%s': %s is used."), *Suffix, *LevelDisplayName(Found[0])));
		}
		return Found.Num() > 0 ? Found[0] : nullptr;
	}

	void AddWarning(FWB_SortLevelMove& Move, const FString& Text)
	{
		Move.Warning = Move.Warning.IsEmpty() ? Text : Move.Warning + TEXT(" ") + Text;
	}

	/** Number of painted instances of a foliage actor (every foliage type). */
	int32 NumFoliageInstances(const AInstancedFoliageActor* Foliage)
	{
		int32 Num = 0;
		for (const TPair<UFoliageType*, TUniqueObj<FFoliageInfo>>& Pair : Foliage->GetFoliageInfos())
		{
			Num += Pair.Value->Instances.Num();
		}
		return Num;
	}
}

UWB_SortLevelRules* UWB_SortLevelLibrary::LoadRules()
{
	UWB_SortLevelRules* Rules = GetDefault<UWB_ToolsDeveloperSettings>()->SortLevelRules.LoadSynchronous();
	if (!Rules)
	{
		UE_LOG(LogWBTools, Warning, TEXT("[Sort Level] Sort Level rules are not set (Project Settings > Editor > WB Tools > Sort Level Rules): nothing is sorted."));
	}
	return Rules;
}

FName UWB_SortLevelLibrary::FindFolderForClass(const UWB_SortLevelRules* Rules, const UClass* ActorClass)
{
	if (!Rules || !ActorClass)
	{
		return NAME_None;
	}
	const FWB_SortClassRule* Rule = WBSortLevel::FindRule(Rules, ActorClass);
	return Rule ? Rule->Folder : NAME_None;
}

FWB_SortLevelReport UWB_SortLevelLibrary::PreviewSortLevel()
{
	return Run(false);
}

FWB_SortLevelReport UWB_SortLevelLibrary::ApplySortLevel()
{
	return Run(true);
}

FWB_SortLevelReport UWB_SortLevelLibrary::Run(bool bApply)
{
	using namespace WBSortLevel;

	FWB_SortLevelReport Report;
	auto Refuse = [&Report, bApply](const FString& Reason)
	{
		Report.Result.Summary = Reason;
		Report.Result.Status = EWB_ToolsStatus::Error;
		if (bApply)
		{
			FWB_ToolsEditorUtils::Report(WBToolIds::SortLevel, Report.Result);
		}
		return Report;
	};
	UWorld* World = FWB_ToolsEditorUtils::GetEditorWorld(Report.Result, TEXT("the map"));
	if (!World)
	{
		return Refuse(TEXT("The map cannot be sorted now."));
	}
	UWB_SortLevelRules* Rules = LoadRules();
	if (!Rules)
	{
		return Refuse(TEXT("Sort Level rules are not set in Project Settings > Editor > WB Tools: nothing is sorted."));
	}

	// ---------------------------------------------------------------- Map-wide checks
	const bool bPartitioned = World->IsPartitionedWorld();
	if (bPartitioned)
	{
		Report.Result.AddWarning(TEXT("World Partition map: only the Outliner folders are sorted, actors keep their level."));
	}
	for (ULevelStreaming* Streaming : World->GetStreamingLevels())
	{
		if (Streaming && !Streaming->GetLoadedLevel())
		{
			Report.Result.AddWarning(FString::Printf(TEXT("Sub-level %s is not loaded: its actors are not sorted. Load it and sort again."),
				*FPackageName::GetShortName(Streaming->GetWorldAssetPackageName())));
		}
	}

	TMap<FName, ULevel*> LevelOfRoot;
	if (!bPartitioned)
	{
		for (const FWB_SortLevelRule& LevelRule : Rules->LevelRules)
		{
			ULevel* Level = FindSubLevel(World, LevelRule.SubLevelSuffix, Report.Result);
			if (!Level)
			{
				Report.Result.AddWarning(FString::Printf(TEXT("No loaded sub-level ends with '%s': the actors of %s keep their level."),
					*LevelRule.SubLevelSuffix, *LevelRule.RootFolder.ToString()));
			}
			LevelOfRoot.Add(LevelRule.RootFolder, Level);
		}
	}

	// ---------------------------------------------------------------- Plan
	TArray<FPlan> Plans;
	TMap<AActor*, ULevel*> DestOf;
	bool bHasLevelSequence = false;

	for (ULevel* Level : World->GetLevels())
	{
		if (!Level)
		{
			continue;
		}
		for (AActor* Actor : Level->Actors)
		{
			if (!IsValid(Actor))
			{
				continue;
			}
			bHasLevelSequence |= Actor->GetClass()->GetName().Contains(TEXT("LevelSequenceActor"));

			if (const AGroupActor* Group = Cast<AGroupActor>(Actor))
			{
				Report.SkippedGroups.Add(FString::Printf(TEXT("Group %s (%d actors, %s)"), *Group->GetActorLabel(), Group->GroupActors.Num(), *LevelDisplayName(Level)));
				continue;
			}
			if (!IsSortable(Actor) || IsIgnored(Rules, Actor->GetClass()) || Actor->GroupActor)
			{
				continue;
			}
			if (const AActor* Parent = Actor->GetAttachParentActor())
			{
				Report.SkippedGroups.Add(FString::Printf(TEXT("%s (attached to %s)"), *Actor->GetActorLabel(), *Parent->GetActorLabel()));
				continue;
			}

			const FName CurrentFolder = Actor->GetFolderPath();
			FPlan Plan;
			Plan.Actor = Actor;
			Plan.DestLevel = Level;

			if (const FWB_SortClassRule* Rule = FindRule(Rules, Actor->GetClass()))
			{
				Plan.Folder = IsInFolder(CurrentFolder, Rule->Folder) ? CurrentFolder : Rule->Folder;
				if (Rule->bStayInPersistentLevel)
				{
					Plan.DestLevel = World->PersistentLevel;
				}
				else if (!bPartitioned)
				{
					const FName Root = RootOf(Rule->Folder);
					if (ULevel* const* Found = LevelOfRoot.Find(Root))
					{
						if (*Found)
						{
							Plan.DestLevel = *Found;
						}
						else
						{
							AddWarning(Plan.Move, TEXT("Its sub-level is missing: it keeps its level."));
						}
					}
					else
					{
						AddWarning(Plan.Move, FString::Printf(TEXT("No level rule for root folder %s: it keeps its level."), *Root.ToString()));
					}
				}
			}
			else
			{
				Plan.Move.bUnsorted = true;
				Plan.Folder = IsInFolder(CurrentFolder, Rules->UnsortedFolder) ? CurrentFolder : Rules->UnsortedFolder;
				AddWarning(Plan.Move, TEXT("No rule for this class: put it away by hand, or add a rule."));
			}
			if (bPartitioned)
			{
				Plan.DestLevel = Level;
			}
			// A foliage actor is one per level: its instances move to the foliage actor of the target level, not the actor itself.
			if (const AInstancedFoliageActor* Foliage = Cast<AInstancedFoliageActor>(Actor); Foliage && Plan.DestLevel != Level)
			{
				const int32 NumInstances = NumFoliageInstances(Foliage);
				if (NumInstances == 0)
				{
					continue;
				}
				AddWarning(Plan.Move, FString::Printf(TEXT("Foliage: its %d instance(s) move to the foliage actor of %s."), NumInstances, *LevelDisplayName(Plan.DestLevel)));
			}

			DestOf.Add(Actor, Plan.DestLevel);
			if (Plan.Folder == CurrentFolder && Plan.DestLevel == Level && !Plan.Move.bUnsorted)
			{
				++Report.NumAlreadySorted;
				continue;
			}

			Plan.Move.Actor = FSoftObjectPath(Actor);
			Plan.Move.ActorLabel = Actor->GetActorLabel();
			Plan.Move.ActorClass = Actor->GetClass()->GetName();
			Plan.Move.FromFolder = CurrentFolder.IsNone() ? FString() : CurrentFolder.ToString();
			Plan.Move.ToFolder = Plan.Folder.ToString();
			Plan.Move.FromLevel = LevelDisplayName(Level);
			Plan.Move.ToLevel = LevelDisplayName(Plan.DestLevel);
			Plans.Add(MoveTemp(Plan));
		}
	}

	if (bHasLevelSequence)
	{
		Report.Result.AddWarning(TEXT("This map has Level Sequences: check their bindings after moving actors to another level."));
	}

	// ---------------------------------------------------------------- References that a level move breaks
	TMap<AActor*, int32> PlanOfActor;
	for (int32 Index = 0; Index < Plans.Num(); ++Index)
	{
		if (Plans[Index].DestLevel != Plans[Index].Actor->GetLevel())
		{
			PlanOfActor.Add(Plans[Index].Actor, Index);
		}
	}
	if (PlanOfActor.Num() > 0)
	{
		for (ULevel* Level : World->GetLevels())
		{
			if (!Level)
			{
				continue;
			}
			for (AActor* Referencer : Level->Actors)
			{
				if (!IsValid(Referencer))
				{
					continue;
				}
				ULevel* const* ReferencerDestPtr = DestOf.Find(Referencer);
				ULevel* ReferencerDest = ReferencerDestPtr ? *ReferencerDestPtr : Referencer->GetLevel();

				TArray<UObject*> References;
				FReferenceFinder Finder(References, nullptr, /*bRequireDirectOuter=*/false, /*bShouldIgnoreArchetype=*/true, /*bSerializeRecursively=*/false, /*bShouldIgnoreTransient=*/true);
				Finder.FindReferences(Referencer);

				for (UObject* Object : References)
				{
					AActor* Target = Cast<AActor>(Object);
					if (!Target)
					{
						const UActorComponent* Component = Cast<UActorComponent>(Object);
						Target = Component ? Component->GetOwner() : nullptr;
					}
					if (!Target || Target == Referencer)
					{
						continue;
					}
					ULevel* const* TargetDestPtr = DestOf.Find(Target);
					ULevel* TargetDest = TargetDestPtr ? *TargetDestPtr : Target->GetLevel();
					if (TargetDest == ReferencerDest)
					{
						continue;
					}
					const FString ReferencerName = Referencer->IsA<ALevelScriptActor>() ? FString::Printf(TEXT("the Level Blueprint of %s"), *LevelDisplayName(Referencer->GetLevel())) : Referencer->GetActorLabel();
					if (const int32* TargetPlan = PlanOfActor.Find(Target))
					{
						AddWarning(Plans[*TargetPlan].Move, FString::Printf(TEXT("Referenced by %s: this reference will break."), *ReferencerName));
					}
					else if (const int32* ReferencerPlan = PlanOfActor.Find(Referencer))
					{
						AddWarning(Plans[*ReferencerPlan].Move, FString::Printf(TEXT("References %s, which stays in another level: this reference will break."), *Target->GetActorLabel()));
					}
				}
			}
		}
	}

	// ---------------------------------------------------------------- Apply
	if (bApply && Plans.Num() > 0)
	{
		const FScopedToolTransaction Transaction(WBToolIds::SortLevel, LOCTEXT("SortLevel", "Apply"));

		TMap<ULevel*, TArray<AActor*>> ActorsByDest;
		TArray<const FPlan*> FoliagePlans;
		for (const FPlan& Plan : Plans)
		{
			Plan.Actor->Modify();
			Plan.Actor->SetFolderPath(Plan.Folder);
			if (Plan.DestLevel != Plan.Actor->GetLevel())
			{
				if (Plan.Actor->IsA<AInstancedFoliageActor>())
				{
					FoliagePlans.Add(&Plan);
				}
				else
				{
					ActorsByDest.FindOrAdd(Plan.DestLevel).Add(Plan.Actor);
				}
			}
		}

		// Foliage first: the instances keep their base (landscape components) while it still exists.
		for (const FPlan* Plan : FoliagePlans)
		{
			AInstancedFoliageActor* Foliage = CastChecked<AInstancedFoliageActor>(Plan->Actor);
			Foliage->MoveAllInstancesToLevel(Plan->DestLevel);
			if (AInstancedFoliageActor* DestFoliage = AInstancedFoliageActor::GetInstancedFoliageActorForLevel(Plan->DestLevel, /*bCreateIfNone=*/false))
			{
				DestFoliage->Modify();
				DestFoliage->SetFolderPath(Plan->Folder);
			}
			const int32 NumLeft = NumFoliageInstances(Foliage);
			if (NumLeft == 0)
			{
				World->EditorDestroyActor(Foliage, /*bShouldModifyLevel=*/true);
			}
			else
			{
				Report.Result.AddWarning(FString::Printf(TEXT("%d foliage instance(s) could not be moved to %s."), NumLeft, *LevelDisplayName(Plan->DestLevel)));
			}
		}

		for (const TPair<ULevel*, TArray<AActor*>>& Pair : ActorsByDest)
		{
			TArray<AActor*> MovedActors;
			const int32 NumMoved = UEditorLevelUtils::MoveActorsToLevel(Pair.Value, Pair.Key, /*bWarnAboutReferences=*/false, /*bWarnAboutRenaming=*/false, /*bMoveAllOrFail=*/false, &MovedActors);
			if (NumMoved != Pair.Value.Num())
			{
				Report.Result.AddWarning(FString::Printf(TEXT("Only %d of %d actors could be moved to %s (is the sub-level locked or hidden?)."), NumMoved, Pair.Value.Num(), *LevelDisplayName(Pair.Key)));
			}
			// The move copies the actors: make sure the copies keep their sorted folder.
			for (AActor* Moved : MovedActors)
			{
				const FWB_SortClassRule* Rule = IsValid(Moved) ? FindRule(Rules, Moved->GetClass()) : nullptr;
				if (Rule && !IsInFolder(Moved->GetFolderPath(), Rule->Folder))
				{
					Moved->SetFolderPath(Rule->Folder);
				}
			}
		}
		Report.bApplied = true;
	}

	int32 NumUnsorted = 0;
	for (const FPlan& Plan : Plans)
	{
		Report.Moves.Add(Plan.Move);
		NumUnsorted += Plan.Move.bUnsorted ? 1 : 0;
		if (!Plan.Move.Warning.IsEmpty())
		{
			Report.Result.AddWarning(FString::Printf(TEXT("%s: %s"), *Plan.Move.ActorLabel, *Plan.Move.Warning), Plan.Move.Actor);
		}
		if (Report.bApplied && !Plan.Move.bUnsorted)
		{
			Report.Result.AddInfo(FString::Printf(TEXT("%s: %s | %s -> %s | %s"), *Plan.Move.ActorLabel,
				Plan.Move.FromFolder.IsEmpty() ? TEXT("(root)") : *Plan.Move.FromFolder, *Plan.Move.FromLevel, *Plan.Move.ToFolder, *Plan.Move.ToLevel));
		}
	}
	Report.Result.Summary = FString::Printf(TEXT("%s: %d actor(s) %s, %d unsorted, %d already in place, %d group(s) or attached actor(s) skipped."),
		Report.bApplied ? TEXT("Applied") : TEXT("Preview"), Plans.Num() - NumUnsorted, Report.bApplied ? TEXT("moved") : TEXT("to move"),
		NumUnsorted, Report.NumAlreadySorted, Report.SkippedGroups.Num());
	if (Report.Result.Status == EWB_ToolsStatus::Neutral)
	{
		Report.Result.Status = EWB_ToolsStatus::Success;
	}
	if (bApply)
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::SortLevel, Report.Result);
	}
	return Report;
}

#undef LOCTEXT_NAMESPACE
