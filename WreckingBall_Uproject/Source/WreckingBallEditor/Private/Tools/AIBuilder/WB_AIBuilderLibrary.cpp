// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/AIBuilder/WB_AIBuilderLibrary.h"

#include "AI/FieldPlayer/BT/BTDecorator_WBCondition.h"
#include "AI/FieldPlayer/BT/BTDecorator_WBDebugGate.h"
#include "AI/FieldPlayer/BT/WB_FieldBTNodes.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "BehaviorTree/BehaviorTree.h"
#include "BehaviorTree/BlackboardData.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Bool.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Enum.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Float.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Int.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Object.h"
#include "BehaviorTree/Blackboard/BlackboardKeyType_Vector.h"
#include "BehaviorTree/Composites/BTComposite_Selector.h"
#include "BehaviorTree/Composites/BTComposite_Sequence.h"
#include "BehaviorTree/Tasks/BTTask_RunBehavior.h"
#include "BehaviorTreeGraph.h"
#include "BehaviorTreeGraphNode_Composite.h"
#include "BehaviorTreeGraphNode_Decorator.h"
#include "BehaviorTreeGraphNode_Root.h"
#include "BehaviorTreeGraphNode_Service.h"
#include "BehaviorTreeGraphNode_SubtreeTask.h"
#include "BehaviorTreeGraphNode_Task.h"
#include "Dom/JsonObject.h"
#include "EdGraphSchema_BehaviorTree.h"
#include "Editor.h"
#include "FileHelpers.h"
#include "GameFramework/Actor.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Misc/FileHelper.h"
#include "Misc/PackageName.h"
#include "Misc/Paths.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/WB_ToolsSettings.h"
#include "UObject/Package.h"

#include "Tools/Framework/WB_ToolsEditorUtils.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_AIBuilderLibrary)

namespace
{
	/** Name given to Report (the AI Builder has no panel, so no WBToolIds entry). */
	const FName AIBuilderToolId(TEXT("AI Builder"));
}

namespace WBAIBuilder
{
	/** Graph layout steps (editor display only). */
	constexpr int32 ColumnWidth = 360;
	constexpr int32 RowHeight = 420;

	struct FContext
	{
		UBehaviorTree* Tree = nullptr;
		UBehaviorTreeGraph* Graph = nullptr;
		FString Folder;
		FWB_AIBuildReport* Report = nullptr;
		int32 NextColumn = 0;
		bool bFailed = false;

		void Error(const FString& Message)
		{
			bFailed = true;
			Report->Result.AddError(Message);
		}
	};

	UClass* FindNodeClass(const FString& Name)
	{
		return FindFirstObject<UClass>(*Name, EFindFirstObjectOptions::ExactClass);
	}

	/** Name shown on the node in the Behavior Tree editor (UBTNode::NodeName). */
	void SetNodeName(UObject* Instance, const FString& Name)
	{
		if (FStrProperty* Property = Instance ? FindFProperty<FStrProperty>(Instance->GetClass(), TEXT("NodeName")) : nullptr)
		{
			Property->SetPropertyValue_InContainer(Instance, Name);
		}
	}

	template <typename TAsset>
	TAsset* LoadOrCreateAsset(const FString& Folder, const FString& Name, bool& bOutCreated)
	{
		const FString PackageName = Folder / Name;
		const FString ObjectPath = PackageName + TEXT(".") + Name;
		bOutCreated = false;
		if (FPackageName::DoesPackageExist(PackageName))
		{
			if (TAsset* Existing = LoadObject<TAsset>(nullptr, *ObjectPath))
			{
				return Existing;
			}
			return nullptr;
		}
		UPackage* Package = CreatePackage(*PackageName);
		TAsset* Asset = NewObject<TAsset>(Package, *Name, RF_Public | RF_Standalone | RF_Transactional);
		FAssetRegistryModule::AssetCreated(Asset);
		bOutCreated = true;
		return Asset;
	}

	bool SetProperty(UObject* Instance, const FString& Name, const FString& Value, FContext& Context)
	{
		FProperty* Property = Instance ? Instance->GetClass()->FindPropertyByName(*Name) : nullptr;
		if (!Property)
		{
			Context.Error(FString::Printf(TEXT("%s has no property %s."), *GetNameSafe(Instance ? Instance->GetClass() : nullptr), *Name));
			return false;
		}
		if (!Property->ImportText_InContainer(*Value, Instance, Instance, PPF_None))
		{
			Context.Error(FString::Printf(TEXT("%s.%s: value %s refused."), *Instance->GetClass()->GetName(), *Name, *Value));
			return false;
		}
		return true;
	}

	UBehaviorTreeGraphNode* SpawnNode(FContext& Context, UClass* GraphNodeClass, UClass* InstanceClass, int32 Depth)
	{
		UBehaviorTreeGraphNode* Node = NewObject<UBehaviorTreeGraphNode>(Context.Graph, GraphNodeClass);
		Node->ClassData = FGraphNodeClassData(InstanceClass, FString());
		Context.Graph->AddNode(Node, false, false);
		Node->CreateNewGuid();
		Node->PostPlacedNewNode();
		Node->AllocateDefaultPins();
		Node->NodePosX = Context.NextColumn * ColumnWidth;
		Node->NodePosY = Depth * RowHeight;
		++Context.Report->NodeCount;
		return Node;
	}

	UBehaviorTreeGraphNode* AddSubNode(FContext& Context, UBehaviorTreeGraphNode* Parent, UClass* GraphNodeClass, UClass* InstanceClass)
	{
		UBehaviorTreeGraphNode* SubNode = NewObject<UBehaviorTreeGraphNode>(Context.Graph, GraphNodeClass);
		SubNode->ClassData = FGraphNodeClassData(InstanceClass, FString());
		Parent->AddSubNode(SubNode, Context.Graph);
		++Context.Report->NodeCount;
		return SubNode;
	}

	/** Adds the WB Debug Gate and the WB Conditions of a node of the description. */
	void AddDecorators(FContext& Context, UBehaviorTreeGraphNode* Node, const TSharedPtr<FJsonObject>& Json, bool bParentIsSequence)
	{
		const TArray<TSharedPtr<FJsonValue>>* Gate = nullptr;
		if (Json->TryGetArrayField(TEXT("gate"), Gate) && Gate->Num() == 2)
		{
			UBehaviorTreeGraphNode* GateNode = AddSubNode(Context, Node, UBehaviorTreeGraphNode_Decorator::StaticClass(), UBTDecorator_WBDebugGate::StaticClass());
			UBTDecorator_WBDebugGate* Instance = Cast<UBTDecorator_WBDebugGate>(GateNode->NodeInstance);
			const FString Tag = (*Gate)[0]->AsString();
			Instance->BranchTag = FGameplayTag::RequestGameplayTag(FName(*Tag), false);
			Instance->BranchLabel = (*Gate)[1]->AsString();
			SetNodeName(Instance, FString::Printf(TEXT("Gate: %s"), *Instance->BranchLabel));
			if (!Instance->BranchTag.IsValid())
			{
				Context.Error(FString::Printf(TEXT("Unknown tag %s (Config/Tags/AIDebugTags.ini)."), *Tag));
			}
		}
		const TArray<TSharedPtr<FJsonValue>>* Conditions = nullptr;
		if (!Json->TryGetArrayField(TEXT("conds"), Conditions))
		{
			return;
		}
		for (const TSharedPtr<FJsonValue>& Value : *Conditions)
		{
			const TSharedPtr<FJsonObject> Condition = Value->AsObject();
			UBehaviorTreeGraphNode* ConditionNode = AddSubNode(Context, Node, UBehaviorTreeGraphNode_Decorator::StaticClass(), UBTDecorator_WBCondition::StaticClass());
			UBTDecorator_WBCondition* Instance = Cast<UBTDecorator_WBCondition>(ConditionNode->NodeInstance);
			const FString Key = Condition->GetStringField(TEXT("key"));
			SetProperty(Instance, TEXT("BlackboardKey"), FString::Printf(TEXT("(SelectedKeyName=\"%s\")"), *Key), Context);
			SetProperty(Instance, TEXT("Operation"), Condition->GetStringField(TEXT("op")), Context);
			FString Text;
			if (Condition->TryGetStringField(TEXT("enum"), Text))
			{
				Instance->EnumValue = FName(*Text);
			}
			if (Condition->TryGetStringField(TEXT("profile"), Text))
			{
				Instance->ProfileValue = FName(*Text);
			}
			double Number = 0.0;
			if (Condition->TryGetNumberField(TEXT("float"), Number))
			{
				Instance->FloatValue = static_cast<float>(Number);
			}
			if (Condition->TryGetNumberField(TEXT("int"), Number))
			{
				Instance->IntValue = static_cast<int32>(Number);
			}
			bool bRequired = false;
			Condition->TryGetBoolField(TEXT("req"), bRequired);
			Instance->bExecutionRequirement = bRequired;
			// Under a Selector a condition aborts itself and the lower branches; under a Sequence only itself.
			SetProperty(Instance, TEXT("FlowAbortMode"), bParentIsSequence ? TEXT("Self") : TEXT("Both"), Context);
			SetNodeName(Instance, FString::Printf(TEXT("%s %s"), *Key, *Condition->GetStringField(TEXT("op"))));
		}
	}

	UBehaviorTreeGraphNode* BuildNode(FContext& Context, const TSharedPtr<FJsonObject>& Json, int32 Depth, bool bParentIsSequence);

	void BuildChildren(FContext& Context, UBehaviorTreeGraphNode* Parent, const TSharedPtr<FJsonObject>& Json, int32 Depth, bool bIsSequence)
	{
		const TArray<TSharedPtr<FJsonValue>>* Children = nullptr;
		if (!Json->TryGetArrayField(TEXT("children"), Children) || Children->IsEmpty())
		{
			Context.Error(FString::Printf(TEXT("Composite %s has no child."), *Json->GetStringField(TEXT("name"))));
			return;
		}
		for (const TSharedPtr<FJsonValue>& Child : *Children)
		{
			UBehaviorTreeGraphNode* ChildNode = BuildNode(Context, Child->AsObject(), Depth + 1, bIsSequence);
			if (ChildNode)
			{
				Parent->GetOutputPin()->MakeLinkTo(ChildNode->GetInputPin());
			}
		}
	}

	UBehaviorTreeGraphNode* BuildNode(FContext& Context, const TSharedPtr<FJsonObject>& Json, int32 Depth, bool bParentIsSequence)
	{
		FString Type = TEXT("Task");
		Json->TryGetStringField(TEXT("type"), Type);
		const TArray<TSharedPtr<FJsonValue>>* Todo = nullptr;
		const bool bPlaceholder = Json->TryGetArrayField(TEXT("todo"), Todo) && Todo->Num() == 2;
		UBehaviorTreeGraphNode* Node = nullptr;

		if (Type == TEXT("Selector") || Type == TEXT("Sequence"))
		{
			const bool bSequence = Type == TEXT("Sequence");
			// The composite sits above the middle of its children: its column is taken after them.
			const int32 FirstColumn = Context.NextColumn;
			Node = SpawnNode(Context, UBehaviorTreeGraphNode_Composite::StaticClass(),
				bSequence ? UBTComposite_Sequence::StaticClass() : UBTComposite_Selector::StaticClass(), Depth);
			FString Name;
			if (Json->TryGetStringField(TEXT("name"), Name))
			{
				SetNodeName(Node->NodeInstance, FString::Printf(TEXT("%s %s"), *Type, *Name));
			}
			AddDecorators(Context, Node, Json, bParentIsSequence);
			const TArray<TSharedPtr<FJsonValue>>* Services = nullptr;
			if (Json->TryGetArrayField(TEXT("services"), Services))
			{
				for (const TSharedPtr<FJsonValue>& Service : *Services)
				{
					UClass* ServiceClass = FindNodeClass(Service->AsString());
					if (!ServiceClass)
					{
						Context.Error(FString::Printf(TEXT("Unknown service class %s."), *Service->AsString()));
						continue;
					}
					AddSubNode(Context, Node, UBehaviorTreeGraphNode_Service::StaticClass(), ServiceClass);
				}
			}
			BuildChildren(Context, Node, Json, Depth, bSequence);
			Node->NodePosX = (FirstColumn + FMath::Max(FirstColumn, Context.NextColumn - 1)) * ColumnWidth / 2;
			return Node;
		}

		if (Type == TEXT("RunBehavior"))
		{
			Node = SpawnNode(Context, UBehaviorTreeGraphNode_SubtreeTask::StaticClass(), UBTTask_RunBehavior::StaticClass(), Depth);
			const FString Subtree = Json->GetStringField(TEXT("subtree"));
			const FString Path = FString::Printf(TEXT("%s/%s.%s"), *Context.Folder, *Subtree, *Subtree);
			SetProperty(Node->NodeInstance, TEXT("BehaviorAsset"), Path, Context);
			SetNodeName(Node->NodeInstance, FString::Printf(TEXT("Run %s"), *Subtree));
		}
		else if (bPlaceholder)
		{
			Node = SpawnNode(Context, UBehaviorTreeGraphNode_Task::StaticClass(), UBTTask_WBPlaceholder::StaticClass(), Depth);
			UBTTask_WBPlaceholder* Instance = Cast<UBTTask_WBPlaceholder>(Node->NodeInstance);
			Instance->TaskLabel = (*Todo)[0]->AsString();
			Instance->PlannedLot = (*Todo)[1]->AsString();
			SetNodeName(Instance, FString::Printf(TEXT("TODO %s: %s"), *Instance->PlannedLot, *Instance->TaskLabel));
		}
		else
		{
			FString ClassName;
			UClass* TaskClass = Json->TryGetStringField(TEXT("class"), ClassName) ? FindNodeClass(ClassName) : nullptr;
			if (!TaskClass)
			{
				Context.Error(FString::Printf(TEXT("Unknown task class %s."), *ClassName));
				return nullptr;
			}
			Node = SpawnNode(Context, UBehaviorTreeGraphNode_Task::StaticClass(), TaskClass, Depth);
			const TSharedPtr<FJsonObject>* Props = nullptr;
			if (Json->TryGetObjectField(TEXT("props"), Props))
			{
				for (const TPair<FString, TSharedPtr<FJsonValue>>& Prop : (*Props)->Values)
				{
					SetProperty(Node->NodeInstance, Prop.Key, Prop.Value->AsString(), Context);
				}
			}
			if (const UBTTask_WBBase* Task = Cast<UBTTask_WBBase>(Node->NodeInstance); Task && !Task->TaskLabel.IsEmpty())
			{
				SetNodeName(Node->NodeInstance, Task->TaskLabel);
			}
		}
		AddDecorators(Context, Node, Json, bParentIsSequence);
		++Context.NextColumn;
		return Node;
	}

	bool BuildBlackboard(UBlackboardData* Blackboard, const TSharedPtr<FJsonObject>& Json, FWB_AIBuildReport& Report)
	{
		Blackboard->Modify();
		Blackboard->Keys.Reset();
		const TArray<TSharedPtr<FJsonValue>>* Keys = nullptr;
		if (!Json->TryGetArrayField(TEXT("keys"), Keys))
		{
			Report.Result.AddError(TEXT("the blackboard has no keys."));
			return false;
		}
		bool bOk = true;
		for (const TSharedPtr<FJsonValue>& Value : *Keys)
		{
			const TSharedPtr<FJsonObject> Key = Value->AsObject();
			FBlackboardEntry Entry;
			Entry.EntryName = FName(*Key->GetStringField(TEXT("name")));
#if WITH_EDITORONLY_DATA
			Entry.EntryDescription = Key->GetStringField(TEXT("description"));
#endif
			const FString Type = Key->GetStringField(TEXT("type"));
			if (Type == TEXT("Bool"))
			{
				Entry.KeyType = NewObject<UBlackboardKeyType_Bool>(Blackboard);
			}
			else if (Type == TEXT("Float"))
			{
				Entry.KeyType = NewObject<UBlackboardKeyType_Float>(Blackboard);
			}
			else if (Type == TEXT("Int"))
			{
				Entry.KeyType = NewObject<UBlackboardKeyType_Int>(Blackboard);
			}
			else if (Type == TEXT("Vector"))
			{
				Entry.KeyType = NewObject<UBlackboardKeyType_Vector>(Blackboard);
			}
			else if (Type == TEXT("Object"))
			{
				UBlackboardKeyType_Object* ObjectType = NewObject<UBlackboardKeyType_Object>(Blackboard);
				ObjectType->BaseClass = AActor::StaticClass();
				Entry.KeyType = ObjectType;
			}
			else if (Type == TEXT("Enum"))
			{
				const FString EnumPath = Key->GetStringField(TEXT("enum"));
				UEnum* Enum = FindObject<UEnum>(nullptr, *EnumPath);
				if (!Enum)
				{
					Report.Result.AddError(FString::Printf(TEXT("enum %s not found (key %s)."), *EnumPath, *Entry.EntryName.ToString()));
					bOk = false;
					continue;
				}
				UBlackboardKeyType_Enum* EnumType = NewObject<UBlackboardKeyType_Enum>(Blackboard);
				EnumType->EnumType = Enum;
				EnumType->EnumName = Enum->GetName();
				EnumType->bIsEnumNameValid = true;
				Entry.KeyType = EnumType;
			}
			else
			{
				Report.Result.AddError(FString::Printf(TEXT("unknown key type %s (key %s)."), *Type, *Entry.EntryName.ToString()));
				bOk = false;
				continue;
			}
			Blackboard->Keys.Add(Entry);
		}
		Blackboard->PostEditChange();
		Blackboard->MarkPackageDirty();
		return bOk;
	}
}

FWB_AIBuildReport UWB_AIBuilderLibrary::BuildFieldPlayerAI()
{
	using namespace WBAIBuilder;
	FWB_AIBuildReport Report;
	// The summary says what was built; Report sends it to the log of the WB Tools and, when an error stays, to a toast.
	auto Finish = [&Report]() -> FWB_AIBuildReport
	{
		const bool bErrors = Report.Result.Count(EWB_ToolsStatus::Error) > 0;
		Report.Result.Status = bErrors ? EWB_ToolsStatus::Error : EWB_ToolsStatus::Success;
		Report.Result.Summary = FString::Printf(TEXT("%s: %d asset(s), %d graph node(s)."), bErrors ? TEXT("Not built or built with errors") : TEXT("Built"),
			Report.Assets.Num(), Report.NodeCount);
		FWB_ToolsEditorUtils::Report(AIBuilderToolId, Report.Result);
		return Report;
	};
	const UWB_ToolsDeveloperSettings* Settings = GetDefault<UWB_ToolsDeveloperSettings>();
	const FString Folder = Settings->FieldPlayerAIFolder.Path;
	const FString DescriptionPath = FPaths::ConvertRelativePathToFull(FPaths::ProjectDir() / Settings->FieldPlayerAIDescription.FilePath);
	if (Folder.IsEmpty() || Settings->FieldPlayerAIDescription.FilePath.IsEmpty())
	{
		Report.Result.AddError(TEXT("Project Settings > Editor > WB Tools > AI Builder is not set (description and folder)."));
		return Finish();
	}
	FString Text;
	TSharedPtr<FJsonObject> Root;
	if (!FFileHelper::LoadFileToString(Text, *DescriptionPath) || !FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text), Root) || !Root.IsValid())
	{
		Report.Result.AddError(FString::Printf(TEXT("cannot read the description %s (missing file or invalid JSON)."), *DescriptionPath));
		return Finish();
	}

	UAssetEditorSubsystem* AssetEditors = GEditor ? GEditor->GetEditorSubsystem<UAssetEditorSubsystem>() : nullptr;
	TArray<UPackage*> Packages;
	bool bOk = true;

	// ---- Blackboard ----
	const TSharedPtr<FJsonObject> BlackboardJson = Root->GetObjectField(TEXT("blackboard"));
	const FString BlackboardName = BlackboardJson->GetStringField(TEXT("asset"));
	bool bCreated = false;
	UBlackboardData* Blackboard = LoadOrCreateAsset<UBlackboardData>(Folder, BlackboardName, bCreated);
	if (!Blackboard)
	{
		Report.Result.AddError(FString::Printf(TEXT("%s/%s exists but is not a Blackboard."), *Folder, *BlackboardName));
		return Finish();
	}
	if (AssetEditors)
	{
		AssetEditors->CloseAllEditorsForAsset(Blackboard);
	}
	bOk &= BuildBlackboard(Blackboard, BlackboardJson, Report);
	Packages.Add(Blackboard->GetPackage());
	Report.Assets.Add(Blackboard->GetPathName());

	// ---- Trees, in the order of the description (sub-trees first) ----
	for (const TSharedPtr<FJsonValue>& TreeValue : Root->GetArrayField(TEXT("trees")))
	{
		const TSharedPtr<FJsonObject> TreeJson = TreeValue->AsObject();
		const FString TreeName = TreeJson->GetStringField(TEXT("asset"));
		UBehaviorTree* Tree = LoadOrCreateAsset<UBehaviorTree>(Folder, TreeName, bCreated);
		if (!Tree)
		{
			Report.Result.AddError(FString::Printf(TEXT("%s/%s exists but is not a Behavior Tree."), *Folder, *TreeName));
			bOk = false;
			continue;
		}
		if (AssetEditors)
		{
			AssetEditors->CloseAllEditorsForAsset(Tree);
		}
		Tree->Modify();
		Tree->BlackboardAsset = Blackboard;

		// A new graph each time: the tree is rebuilt from the description, never edited by hand. The old runtime nodes go first:
		// OnCreated (SpawnMissingNodes) would copy them into the new graph and link them to its root.
		Tree->RootNode = nullptr;
		Tree->RootDecorators.Reset();
		Tree->RootDecoratorOps.Reset();
		if (Tree->BTGraph)
		{
			Tree->BTGraph->Rename(nullptr, GetTransientPackage(), REN_DontCreateRedirectors | REN_NonTransactional);
		}
		UBehaviorTreeGraph* Graph = CastChecked<UBehaviorTreeGraph>(FBlueprintEditorUtils::CreateNewGraph(Tree, TEXT("Behavior Tree"),
			UBehaviorTreeGraph::StaticClass(), UEdGraphSchema_BehaviorTree::StaticClass()));
		Tree->BTGraph = Graph;
		Graph->GetSchema()->CreateDefaultNodesForGraph(*Graph);
		Graph->OnCreated();

		UBehaviorTreeGraphNode_Root* RootNode = nullptr;
		for (UEdGraphNode* Node : Graph->Nodes)
		{
			RootNode = RootNode ? RootNode : Cast<UBehaviorTreeGraphNode_Root>(Node);
		}
		if (!RootNode)
		{
			Report.Result.AddError(FString::Printf(TEXT("%s: no root node in the new graph."), *TreeName));
			bOk = false;
			continue;
		}
		RootNode->BlackboardAsset = Blackboard;

		FContext Context;
		Context.Tree = Tree;
		Context.Graph = Graph;
		Context.Folder = Folder;
		Context.Report = &Report;
		UBehaviorTreeGraphNode* First = BuildNode(Context, TreeJson->GetObjectField(TEXT("root")), 1, false);
		if (First)
		{
			RootNode->GetOutputPin()->MakeLinkTo(First->GetInputPin());
			RootNode->NodePosX = First->NodePosX;
		}
		Graph->UpdateBlackboardChange();
		Graph->UpdateAsset();
		if (!Tree->RootNode && First)
		{
			Graph->CreateBTFromGraph(First);
		}
		if (!Tree->RootNode)
		{
			Context.Error(FString::Printf(TEXT("%s: the runtime tree was not built from the graph."), *TreeName));
		}
		Graph->NotifyGraphChanged();
		Tree->MarkPackageDirty();
		bOk &= !Context.bFailed && First != nullptr;
		Packages.Add(Tree->GetPackage());
		Report.Assets.Add(Tree->GetPathName());
	}

	const bool bSaved = UEditorLoadingAndSavingUtils::SavePackages(Packages, false);
	if (!bSaved)
	{
		Report.Result.AddError(TEXT("the assets could not all be saved."));
	}
	if (!bOk && Report.Result.Count(EWB_ToolsStatus::Error) == 0)
	{
		Report.Result.AddError(TEXT("a tree could not be built (see the messages above)."));
	}
	return Finish();
}
