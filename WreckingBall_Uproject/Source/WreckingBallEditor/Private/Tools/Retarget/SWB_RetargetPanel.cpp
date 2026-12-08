// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Retarget/SWB_RetargetPanel.h"

#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequenceBase.h"
#include "Animation/BlendSpace.h"
#include "AnimationRuntime.h"
#include "AssetRegistry/AssetRegistryModule.h"
#include "ContentBrowserModule.h"
#include "Editor.h"
#include "Engine/SkeletalMesh.h"
#include "IContentBrowserSingleton.h"
#include "Misc/MessageDialog.h"
#include "Misc/PackageName.h"
#include "PropertyCustomizationHelpers.h"
#include "Tools/Retarget/WB_RetargetProfile.h"
#include "Tools/Retarget/WB_RetargetToolset.h"
#include "Retargeter/IKRetargeter.h"
#include "Rig/IKRigDefinition.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SComboBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Views/STableRow.h"

#define LOCTEXT_NAMESPACE "WBRetargetPanel"

namespace WBRetargetPanel
{
	template <typename T>
	TArray<T*> LoadAll()
	{
		TArray<FAssetData> Assets;
		FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get().GetAssetsByClass(T::StaticClass()->GetClassPathName(), Assets);
		TArray<T*> Result;
		for (const FAssetData& Asset : Assets)
		{
			if (T* Object = Cast<T>(Asset.GetAsset()))
			{
				Result.Add(Object);
			}
		}
		return Result;
	}

	FString PathOf(const UObject* Object)
	{
		return Object ? Object->GetPathName() : FString();
	}

	/** "SKM_Soccer_Boy_A" -> "Soccer_Boy_A", "IK_Soccer" -> "Soccer". */
	FString ShortName(const UObject* Object)
	{
		FString Name = Object ? Object->GetName() : FString();
		for (const TCHAR* Prefix : { TEXT("SKM_"), TEXT("SK_"), TEXT("IK_") })
		{
			Name.RemoveFromStart(Prefix);
		}
		return Name;
	}

	/** Label in front of a field: fixed width (a multiple of the grid step), body font of the kit. */
	TSharedRef<SWidget> Label(const FText& Text)
	{
		FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
		return SNew(SBox).WidthOverride(S.Step() * 33.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(Text).Font(S.BodyFont())];
	}

	/** Kit button shown only while bVisible is true. */
	TSharedRef<SWidget> ShownButton(const FText& Text, const FText& Tip, TAttribute<bool> bEnabled, FOnClicked OnClicked, TAttribute<EVisibility> Visibility)
	{
		return SNew(SBox).Visibility(Visibility)[FWB_ToolsStyle::Get().MakeButton(Text, bEnabled, OnClicked, false, TOptional<FLinearColor>(), Tip)];
	}

	/** Kit text box bound to a string of the panel. */
	TSharedRef<SWidget> TextField(FString& Value, const FText& Hint)
	{
		FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
		return SNew(SEditableTextBox)
			.Style(&S.TextBoxStyle())
			.Font(S.MonoFont())
			.Text_Lambda([&Value]() { return FText::FromString(Value); })
			.HintText(Hint)
			.OnTextChanged_Lambda([&Value](const FText& Text) { Value = Text.ToString(); });
	}

	/** Kit check box with a body text label. */
	TSharedRef<SWidget> CheckField(bool& Value, TAttribute<FText> Text, TAttribute<bool> bEnabled = true)
	{
		FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
		return SNew(SCheckBox)
			.Style(&S.CheckBoxStyle())
			.IsEnabled(bEnabled)
			.IsChecked_Lambda([&Value]() { return Value ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([&Value](ECheckBoxState State) { Value = State == ECheckBoxState::Checked; })
			[
				SNew(STextBlock).Text(Text).Font(S.BodyFont()).AutoWrapText(true)
			];
	}

	/** Height of a bone in the reference pose, compared to the mesh: a retarget root on the ground breaks the pelvis height ratio. */
	float BoneHeightRatio(const USkeletalMesh* Mesh, FName Bone)
	{
		if (!Mesh || Bone.IsNone())
		{
			return 1.0f;
		}
		const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
		const int32 Index = RefSkeleton.FindBoneIndex(Bone);
		const float MeshHeight = Mesh->GetImportedBounds().BoxExtent.Z * 2.0f;
		if (Index == INDEX_NONE || MeshHeight <= KINDA_SMALL_NUMBER)
		{
			return 1.0f;
		}
		return FAnimationRuntime::GetComponentSpaceTransformRefPose(RefSkeleton, Index).GetLocation().Z / MeshHeight;
	}
}

void SWB_RetargetPanel::Construct(const FArguments& InArgs)
{
	using namespace WBRetargetPanel;
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();

	auto MeshPicker = [this](bool bSource)
	{
		return SNew(SObjectPropertyEntryBox)
			.AllowedClass(USkeletalMesh::StaticClass())
			.ObjectPath_Lambda([this, bSource]() { return PathOf((bSource ? SourceMesh : TargetMesh).Get()); })
			.OnObjectChanged_Lambda([this, bSource](const FAssetData& Asset) { SetMesh(bSource, Cast<USkeletalMesh>(Asset.GetAsset())); })
			.DisplayThumbnail(false);
	};
	auto RigRow = [this, &S](bool bSource)
	{
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("IKRig", "  IK Rig"))]
			+ SHorizontalBox::Slot().FillWidth(1.0f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(S.MonoFont()).Text_Lambda([this, bSource]() { return RigStatus(bSource); })
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				ShownButton(LOCTEXT("CreateRig", "Create automatically"),
					LOCTEXT("CreateRigTip", "Creates the IK Rig next to the mesh (Retarget folder) and generates its chains. Check them in step 2."), true,
					FOnClicked::CreateSP(this, &SWB_RetargetPanel::CreateRig, bSource),
					TAttribute<EVisibility>::CreateLambda([this, bSource]() { return (bSource ? SourceMesh : TargetMesh).IsValid() && !(bSource ? SourceRig : TargetRig).IsValid() ? EVisibility::Visible : EVisibility::Collapsed; }))
			];
	};
	auto RootRow = [this, &S](bool bSource)
	{
		return SNew(SBox)
			.Visibility_Lambda([this, bSource]() { return RootWarning(bSource).IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
			[
				S.MakeStatusLine(TAttribute<FText>::CreateLambda([this, bSource]() { return RootWarning(bSource); }), EWB_ToolsStatus::Warning)
			];
	};
	auto Section = [&S, Step](const FText& Title)
	{
		return SNew(SBox).Padding(0.f, Step * 4.f, 0.f, Step * 1.5f)[S.MakeToolSectionTitle(Title)];
	};
	auto Gap = [Step](float Steps) { return FMargin(0.f, Step * Steps, 0.f, 0.f); };

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Copies animations from one character to another in 4 steps: the characters and their IK Rigs, the mapping of the chains, the animations, then the run and the touch-ups of the target profile. Never apply a profile twice to the same animations: the rotations add up.");
	Layout.Content =
		SNew(SScrollBox)
		+ SScrollBox::Slot()
		[
			SNew(SVerticalBox)
			// ---------------------------------------------------------------- 1 Characters
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 1.5f)[S.MakeToolSectionTitle(LOCTEXT("Step1", "1  Characters"))]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Source", "Source (copy from)"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[MeshPicker(true)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))[RigRow(true)]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(4.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Target", "Target (copy to)"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[MeshPicker(false)]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))[RigRow(false)]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(4.f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Retargeter", "Retargeter"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(SObjectPropertyEntryBox)
					.AllowedClass(UIKRetargeter::StaticClass())
					.ObjectPath_Lambda([this]() { return PathOf(Retargeter.Get()); })
					.OnObjectChanged_Lambda([this](const FAssetData& Asset) { Retargeter = Cast<UIKRetargeter>(Asset.GetAsset()); RebuildMapping(); })
					.DisplayThumbnail(false)
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
				[
					ShownButton(LOCTEXT("CreateRetargeter", "Create"),
						LOCTEXT("CreateRetargeterTip", "Creates a retargeter between the two IK Rigs (RTG_<Source>_To_<Target>)."), true,
						FOnClicked::CreateSP(this, &SWB_RetargetPanel::CreateRetargeter),
						TAttribute<EVisibility>::CreateLambda([this]() { return SourceRig.IsValid() && TargetRig.IsValid() && !Retargeter.IsValid() ? EVisibility::Visible : EVisibility::Collapsed; }))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("OpenEditor", "Open editor"), TAttribute<bool>::CreateLambda([this]() { return Retargeter.IsValid(); }),
						FOnClicked::CreateLambda([this]()
						{
							if (GEditor && Retargeter.IsValid())
							{
								GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Retargeter.Get());
							}
							return FReply::Handled();
						}), false, TOptional<FLinearColor>(),
						LOCTEXT("OpenEditorTip", "Opens the Unreal retargeter editor: visual preview of the two characters and every advanced setting."))
				]
			]
			// ---------------------------------------------------------------- 2 Mapping
			+ SVerticalBox::Slot().AutoHeight()[Section(LOCTEXT("Step2", "2  Mapping (target <- source)"))]
			+ SVerticalBox::Slot().AutoHeight()[RootRow(true)]
			+ SVerticalBox::Slot().AutoHeight()[RootRow(false)]
			+ SVerticalBox::Slot().AutoHeight()[SAssignNew(MappingBox, SVerticalBox)]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(1.5f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Pose", "Target pose"))]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					S.MakeButton(LOCTEXT("AutoAlign", "Align automatically"), TAttribute<bool>::CreateLambda([this]() { return Retargeter.IsValid(); }),
						FOnClicked::CreateLambda([this]()
						{
							UWB_RetargetToolset::AutoAlignRetargetPose(Retargeter.Get(), ERetargetSourceOrTarget::Target, ERetargetAutoAlignMethod::ChainToChain, {});
							FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, FWB_ToolResult::Make(EWB_ToolsStatus::Success, TEXT("Target retarget pose aligned on the source (chain to chain). Check it with Open editor.")));
							return FReply::Handled();
						}), false, TOptional<FLinearColor>(),
						LOCTEXT("AutoAlignTip", "Aligns the target retarget pose on the source (chain to chain). Use it when one character is in T-pose and the other in A-pose. Check with Open editor."))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("ResetPose", "Reset"), TAttribute<bool>::CreateLambda([this]() { return Retargeter.IsValid(); }),
						FOnClicked::CreateLambda([this]()
						{
							UWB_RetargetToolset::ResetRetargetPose(Retargeter.Get(), ERetargetSourceOrTarget::Target, {});
							FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, FWB_ToolResult::Make(EWB_ToolsStatus::Success, TEXT("Target retarget pose reset to the reference pose of the mesh.")));
							return FReply::Handled();
						}), false, TOptional<FLinearColor>(),
						LOCTEXT("ResetPoseTip", "Puts the target retarget pose back to the reference pose of the mesh."))
				]
			]
			// ---------------------------------------------------------------- 3 Animations
			+ SVerticalBox::Slot().AutoHeight()[Section(LOCTEXT("Step3", "3  Animations"))]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					S.MakeButton(LOCTEXT("AddSelected", "Add the Content Browser selection"), true,
						FOnClicked::CreateSP(this, &SWB_RetargetPanel::AddSelectedAnimations), false, TOptional<FLinearColor>(),
						LOCTEXT("AddSelectedTip", "Adds the Anim Sequences, Montages, Blend Spaces and Animation Blueprints selected in the Content Browser."))
				]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("Clear", "Clear"), true,
						FOnClicked::CreateLambda([this]() { Anims.Reset(); AnimList->RequestListRefresh(); return FReply::Handled(); }), false, TOptional<FLinearColor>(),
						LOCTEXT("ClearTip", "Empties the list of animations to retarget."))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().MaxHeight(Step * 55.f).Padding(0.f, Step)
			[
				SAssignNew(AnimList, SListView<TSharedPtr<FWB_RetargetAnimItem>>)
				.ListItemsSource(&Anims)
				.OnGenerateRow(this, &SWB_RetargetPanel::OnGenerateAnimRow)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Rename", "Rename"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[TextField(Search, LOCTEXT("Search", "text to replace (e.g. SoccerPlayer)"))]
				+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(Step * 1.5f, 0.f)[SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(TEXT("->")))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[TextField(Replace, LOCTEXT("Replace", "new text (e.g. SoccerCharacter)"))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("PrefixSuffix", "Prefix / suffix"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[TextField(Prefix, LOCTEXT("Prefix", "prefix (optional)"))]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step * 1.5f, 0.f)[SNullWidget::NullWidget]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[TextField(Suffix, LOCTEXT("Suffix", "suffix (optional)"))]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Output", "Output folder"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)[TextField(OutputFolder, LOCTEXT("OutputHint", "/Game/Art/Character/<Character>/Animation"))]
				+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
				[
					S.MakeButton(LOCTEXT("UseCBFolder", "Use Content Browser folder"), true,
						FOnClicked::CreateLambda([this]()
						{
							OutputFolder = FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser")).Get().GetCurrentPath().GetInternalPathString();
							return FReply::Handled();
						}), false, TOptional<FLinearColor>(), LOCTEXT("UseCBFolderTip", "Takes the folder open in the Content Browser."))
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(1.f))
			[
				CheckField(bIncludeReferenced, LOCTEXT("IncludeRefs", "Also retarget the animations used by the Blend Spaces and Animation Blueprints"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))
			[
				CheckField(bOverwrite, LOCTEXT("Overwrite", "Overwrite existing assets"))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Gap(0.5f))
			[
				SNew(SBox)
				.Visibility_Lambda([this]() { return bOverwrite ? EVisibility::Visible : EVisibility::Collapsed; })
				[
					S.MakeStatusLine(LOCTEXT("OverwriteWarn", "Overwrite erases manual touch-ups: the profile of step 4 redoes them. An Animation Blueprint is never overwritten (a copy ending with 1 is made)."), EWB_ToolsStatus::Warning)
				]
			]
			// ---------------------------------------------------------------- 4 Run
			+ SVerticalBox::Slot().AutoHeight()[Section(LOCTEXT("Step4", "4  Run"))]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Profile", "Touch-up profile"))]
				+ SHorizontalBox::Slot().FillWidth(1.0f)
				[
					SNew(SObjectPropertyEntryBox)
					.AllowedClass(UWB_RetargetProfile::StaticClass())
					.ObjectPath_Lambda([this]() { return PathOf(Profile.Get()); })
					.OnObjectChanged_Lambda([this](const FAssetData& Asset) { Profile = Cast<UWB_RetargetProfile>(Asset.GetAsset()); })
					.DisplayThumbnail(false)
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(Step * 33.f, Step * 0.5f, 0.f, 0.f)
			[
				CheckField(bApplyProfile, TAttribute<FText>::CreateLambda([this]()
				{
					return Profile.IsValid()
						? FText::Format(LOCTEXT("ProfileApply", "Apply the profile after the retarget: {0} notify bone rename(s), {1} rotation fix(es)"), Profile->NotifyBoneRenames.Num(), Profile->RotationFixes.Num())
						: LOCTEXT("NoProfile", "No profile for this target: no touch-up (create a Retarget Profile Data Asset to add some)");
				}), TAttribute<bool>::CreateLambda([this]() { return Profile.IsValid(); }))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 2.f).HAlign(HAlign_Left)
			[
				S.MakeButton(LOCTEXT("Run", "Run the retarget"), TAttribute<bool>::CreateSP(this, &SWB_RetargetPanel::CanRun),
					FOnClicked::CreateSP(this, &SWB_RetargetPanel::Run), false, TOptional<FLinearColor>(),
					LOCTEXT("RunTip", "Retargets the checked animations into the output folder, then applies the touch-up profile when checked."))
			]
		];

	ConstructToolPanel(WBToolIds::Retarget, Layout);
}

void SWB_RetargetPanel::Refresh()
{
	if (MappingBox.IsValid())
	{
		DetectRigsAndRetargeter();
	}
}

// ======================================================================== Step 1

void SWB_RetargetPanel::SetMesh(bool bSource, USkeletalMesh* Mesh)
{
	(bSource ? SourceMesh : TargetMesh) = Mesh;
	if (!bSource)
	{
		Profile = UWB_RetargetProfile::FindForMesh(Mesh);
	}
	if (!bSource && Mesh && OutputFolder.IsEmpty())
	{
		// Default output: next to the target character.
		OutputFolder = FPackageName::GetLongPackagePath(Mesh->GetPackage()->GetName());
	}
	DetectRigsAndRetargeter();
}

void SWB_RetargetPanel::DetectRigsAndRetargeter()
{
	using namespace WBRetargetPanel;

	SourceRig = nullptr;
	TargetRig = nullptr;
	for (UIKRigDefinition* Rig : LoadAll<UIKRigDefinition>())
	{
		if (SourceMesh.IsValid() && !SourceRig.IsValid() && Rig->GetPreviewMesh() == SourceMesh.Get())
		{
			SourceRig = Rig;
		}
		if (TargetMesh.IsValid() && !TargetRig.IsValid() && Rig->GetPreviewMesh() == TargetMesh.Get())
		{
			TargetRig = Rig;
		}
	}
	Retargeter = nullptr;
	if (SourceRig.IsValid() && TargetRig.IsValid())
	{
		for (UIKRetargeter* Candidate : LoadAll<UIKRetargeter>())
		{
			if (Candidate->GetIKRig(ERetargetSourceOrTarget::Source) == SourceRig.Get() && Candidate->GetIKRig(ERetargetSourceOrTarget::Target) == TargetRig.Get())
			{
				Retargeter = Candidate;
				break;
			}
		}
	}
	RebuildMapping();
}

FReply SWB_RetargetPanel::CreateRig(bool bSource)
{
	using namespace WBRetargetPanel;

	USkeletalMesh* Mesh = (bSource ? SourceMesh : TargetMesh).Get();
	if (!Mesh)
	{
		return FReply::Handled();
	}
	const FString Folder = FPackageName::GetLongPackagePath(Mesh->GetPackage()->GetName()) / TEXT("Retarget");
	UIKRigDefinition* Rig = UWB_RetargetToolset::CreateIKRig(Folder, TEXT("IK_") + ShortName(Mesh), Mesh);
	if (Rig)
	{
		UWB_RetargetToolset::AutoGenerateRetargetChains(Rig);
		FWB_ToolResult Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success,
			FString::Printf(TEXT("%s created in %s (not saved yet). Check its retarget root and chains in step 2."), *Rig->GetName(), *Folder));
		Result.AddInfo(Rig->GetPathName(), FSoftObjectPath(Rig));
		FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, Result);
	}
	else
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("The IK Rig could not be created: see the Output Log.")));
	}
	DetectRigsAndRetargeter();
	return FReply::Handled();
}

FReply SWB_RetargetPanel::CreateRetargeter()
{
	using namespace WBRetargetPanel;

	if (!SourceRig.IsValid() || !TargetRig.IsValid())
	{
		return FReply::Handled();
	}
	const FString Folder = FPackageName::GetLongPackagePath(TargetRig->GetPackage()->GetName());
	const FString Name = FString::Printf(TEXT("RTG_%s_To_%s"), *ShortName(SourceRig.Get()), *ShortName(TargetRig.Get()));
	Retargeter = UWB_RetargetToolset::CreateRetargeter(Folder, Name, SourceRig.Get(), TargetRig.Get());
	if (Retargeter.IsValid())
	{
		FWB_ToolResult Result = FWB_ToolResult::Make(EWB_ToolsStatus::Success,
			FString::Printf(TEXT("%s created in %s (not saved yet). Check the mapping and the pose in step 2."), *Name, *Folder));
		Result.AddInfo(Retargeter->GetPathName(), FSoftObjectPath(Retargeter.Get()));
		FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, Result);
	}
	else
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("The retargeter could not be created: see the Output Log.")));
	}
	RebuildMapping();
	return FReply::Handled();
}

FText SWB_RetargetPanel::RigStatus(bool bSource) const
{
	const UIKRigDefinition* Rig = (bSource ? SourceRig : TargetRig).Get();
	if (!(bSource ? SourceMesh : TargetMesh).IsValid())
	{
		return LOCTEXT("PickMesh", "pick a skeletal mesh");
	}
	return Rig ? FText::Format(LOCTEXT("RigFound", "{0}  (found)"), FText::FromString(Rig->GetName())) : LOCTEXT("NoRig", "none for this mesh");
}

FText SWB_RetargetPanel::RootWarning(bool bSource) const
{
	UIKRigDefinition* Rig = (bSource ? SourceRig : TargetRig).Get();
	const USkeletalMesh* Mesh = (bSource ? SourceMesh : TargetMesh).Get();
	if (!Rig || !Mesh)
	{
		return FText::GetEmpty();
	}
	const FName Root = Rig->GetPelvis();
	if (Root.IsNone())
	{
		return FText::Format(LOCTEXT("NoRoot", "{0}: no retarget root. Pick the pelvis bone below."), FText::FromString(Rig->GetName()));
	}
	if (WBRetargetPanel::BoneHeightRatio(Mesh, Root) < 0.25f)
	{
		return FText::Format(LOCTEXT("LowRoot", "{0}: the retarget root {1} is near the ground. Pick the bone at hip height (pelvis), or the character height ratio will be wrong."), FText::FromString(Rig->GetName()), FText::FromName(Root));
	}
	return FText::GetEmpty();
}

// ======================================================================== Step 2

void SWB_RetargetPanel::RebuildMapping()
{
	using namespace WBRetargetPanel;

	MappingBox->ClearChildren();

	// Retarget roots of both rigs: a combo of the mesh bones.
	for (const bool bSource : { true, false })
	{
		UIKRigDefinition* Rig = (bSource ? SourceRig : TargetRig).Get();
		const USkeletalMesh* Mesh = (bSource ? SourceMesh : TargetMesh).Get();
		if (!Rig || !Mesh)
		{
			continue;
		}
		TSharedRef<TArray<TSharedPtr<FName>>> Bones = MakeShared<TArray<TSharedPtr<FName>>>();
		const FReferenceSkeleton& RefSkeleton = Mesh->GetRefSkeleton();
		for (int32 Index = 0; Index < RefSkeleton.GetNum(); ++Index)
		{
			Bones->Add(MakeShared<FName>(RefSkeleton.GetBoneName(Index)));
		}
		TWeakObjectPtr<UIKRigDefinition> WeakRig = Rig;
		MappingBox->AddSlot().AutoHeight().Padding(0.0f, 1.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(bSource ? LOCTEXT("SourceRoot", "Source pelvis") : LOCTEXT("TargetRoot", "Target pelvis"))]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SComboBox<TSharedPtr<FName>>)
				.OptionsSource(&Bones.Get())
				.ToolTipText(LOCTEXT("RootTip", "Retarget root: the pelvis bone, at hip height. Its motion moves the whole body."))
				.OnGenerateWidget_Lambda([Bones](TSharedPtr<FName> Bone) { return SNew(STextBlock).Text(FText::FromName(*Bone)); })
				.OnSelectionChanged_Lambda([WeakRig](TSharedPtr<FName> Bone, ESelectInfo::Type Type)
				{
					if (Bone && WeakRig.IsValid() && Type != ESelectInfo::Direct)
					{
						UWB_RetargetToolset::SetRetargetRoot(WeakRig.Get(), *Bone);
					}
				})
				[
					SNew(STextBlock).Text_Lambda([WeakRig]() { return WeakRig.IsValid() ? FText::FromName(WeakRig->GetPelvis()) : FText::GetEmpty(); })
				]
			]
		];
	}

	UIKRetargeter* Current = Retargeter.Get();
	if (!Current || !SourceRig.IsValid())
	{
		MappingBox->AddSlot().AutoHeight()
		[
			FWB_ToolsStyle::Get().MakeSecondaryText(LOCTEXT("NoMapping", "Pick the two characters and a retargeter to see the chain mapping."))
		];
		return;
	}

	// Chain mapping: one row per target chain, a combo of the source chains.
	TSharedRef<TArray<TSharedPtr<FName>>> SourceChains = MakeShared<TArray<TSharedPtr<FName>>>();
	SourceChains->Add(MakeShared<FName>(NAME_None));
	for (const FWB_RetargetChainInfo& Chain : UWB_RetargetToolset::GetRetargetDefinition(SourceRig.Get()).Chains)
	{
		SourceChains->Add(MakeShared<FName>(Chain.ChainName));
	}
	TWeakObjectPtr<UIKRetargeter> WeakRetargeter = Current;
	for (const FWB_RetargetChainPair& Pair : UWB_RetargetToolset::GetChainMapping(Current))
	{
		const FName TargetChain = Pair.TargetChain;
		TSharedRef<FName> Selected = MakeShared<FName>(Pair.SourceChain);
		MappingBox->AddSlot().AutoHeight().Padding(0.0f, 1.0f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(FText::FromName(TargetChain))]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.0f, 0.0f, 6.0f, 0.0f)[SNew(STextBlock).Font(FWB_ToolsStyle::Get().MonoFont()).Text(FText::FromString(TEXT("<-")))]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SComboBox<TSharedPtr<FName>>)
				.OptionsSource(&SourceChains.Get())
				.OnGenerateWidget_Lambda([SourceChains](TSharedPtr<FName> Chain) { return SNew(STextBlock).Text(Chain->IsNone() ? LOCTEXT("NotAnimated", "(not animated)") : FText::FromName(*Chain)); })
				.OnSelectionChanged_Lambda([WeakRetargeter, TargetChain, Selected](TSharedPtr<FName> Chain, ESelectInfo::Type Type)
				{
					if (Chain && WeakRetargeter.IsValid() && Type != ESelectInfo::Direct)
					{
						UWB_RetargetToolset::SetChainMapping(WeakRetargeter.Get(), TargetChain, *Chain);
						*Selected = *Chain;
					}
				})
				[
					SNew(STextBlock).Text_Lambda([Selected]() { return Selected->IsNone() ? LOCTEXT("NotAnimatedShort", "(not animated)") : FText::FromName(*Selected); })
				]
			]
		];
	}
}

// ======================================================================== Step 3

FReply SWB_RetargetPanel::AddSelectedAnimations()
{
	TArray<FAssetData> Selected;
	FModuleManager::LoadModuleChecked<FContentBrowserModule>(TEXT("ContentBrowser")).Get().GetSelectedAssets(Selected);
	int32 Added = 0;
	for (const FAssetData& Asset : Selected)
	{
		UObject* Object = Asset.GetAsset();
		const bool bAnim = Object && (Object->IsA<UAnimSequenceBase>() || Object->IsA<UBlendSpace>() || Object->IsA<UAnimBlueprint>());
		const bool bKnown = Anims.ContainsByPredicate([Object](const TSharedPtr<FWB_RetargetAnimItem>& Item) { return Item->Asset.Get() == Object; });
		if (bAnim && !bKnown)
		{
			TSharedPtr<FWB_RetargetAnimItem> Item = MakeShared<FWB_RetargetAnimItem>();
			Item->Asset = Object;
			Anims.Add(Item);
			++Added;
		}
	}
	AnimList->RequestListRefresh();
	FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, FWB_ToolResult::Make(Added > 0 ? EWB_ToolsStatus::Success : EWB_ToolsStatus::Warning,
		FString::Printf(TEXT("%d animation asset(s) added (%d selected in the Content Browser)."), Added, Selected.Num())), EWB_ToolChannels::Toast);
	return FReply::Handled();
}

TSharedRef<ITableRow> SWB_RetargetPanel::OnGenerateAnimRow(TSharedPtr<FWB_RetargetAnimItem> Item, const TSharedRef<STableViewBase>& OwnerTable)
{
	const UObject* Asset = Item->Asset.Get();
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	return SNew(STableRow<TSharedPtr<FWB_RetargetAnimItem>>, OwnerTable)
		.Style(&S.ListRowStyle())
		.Padding(S.CellPadding())
		[
			SNew(SCheckBox)
			.Style(&S.CheckBoxStyle())
			.IsChecked_Lambda([Item]() { return Item->bChecked ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([Item](ECheckBoxState State) { Item->bChecked = State == ECheckBoxState::Checked; })
			[
				SNew(STextBlock)
				.Font(S.MonoFont(true))
				.Text(FText::FromString(Asset ? FString::Printf(TEXT("%s   (%s)"), *Asset->GetName(), *Asset->GetClass()->GetName()) : TEXT("(deleted)")))
				.ToolTipText(FText::FromString(Asset ? Asset->GetPathName() : FString()))
			]
		];
}

// ======================================================================== Step 4

bool SWB_RetargetPanel::CanRun() const
{
	const bool bAnyChecked = Anims.ContainsByPredicate([](const TSharedPtr<FWB_RetargetAnimItem>& Item) { return Item->bChecked && Item->Asset.IsValid(); });
	return Retargeter.IsValid() && bAnyChecked && FPackageName::IsValidPath(OutputFolder);
}

FReply SWB_RetargetPanel::Run()
{
	TArray<UObject*> Assets;
	for (const TSharedPtr<FWB_RetargetAnimItem>& Item : Anims)
	{
		if (Item->bChecked && Item->Asset.IsValid())
		{
			Assets.Add(Item->Asset.Get());
		}
	}
	if (bOverwrite && FMessageDialog::Open(EAppMsgType::YesNo, LOCTEXT("ConfirmOverwrite", "Overwrite the existing retargeted assets? Their manual touch-ups are erased; the touch-up profile redoes the ones it knows.")) != EAppReturnType::Yes)
	{
		return FReply::Handled();
	}

	const TArray<UObject*> Created = UWB_RetargetToolset::RetargetAnimations(Retargeter.Get(), Assets, OutputFolder, Search, Replace, Prefix, Suffix, bIncludeReferenced, bOverwrite);

	FWB_ToolResult Result;
	if (Created.Num() == 0)
	{
		Result = FWB_ToolResult::Make(EWB_ToolsStatus::Error, TEXT("Nothing was created: see the Output Log."));
		FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, Result);
		return FReply::Handled();
	}
	Result.Summary = FString::Printf(TEXT("Retarget done: %d asset(s) created in %s (not saved yet: File > Save All)."), Created.Num(), *OutputFolder);
	if (Profile.IsValid() && bApplyProfile)
	{
		TArray<FString> Log;
		const int32 Changes = Profile->ApplyFixes(Created, Log);
		Result.AddInfo(FString::Printf(TEXT("Profile %s: %d touch-up(s)."), *Profile->GetName(), Changes), FSoftObjectPath(Profile.Get()));
		for (const FString& Line : Log)
		{
			Result.AddInfo(TEXT("  ") + Line);
		}
	}
	for (const UObject* Asset : Created)
	{
		if (Asset && Asset->IsA<UAnimBlueprint>() && bOverwrite)
		{
			Result.AddWarning(FString::Printf(TEXT("Check %s: an Animation Blueprint is never overwritten, delete the old one if this is a copy."), *Asset->GetName()), FSoftObjectPath(Asset));
		}
		else if (Asset)
		{
			Result.AddInfo(Asset->GetName(), FSoftObjectPath(Asset));
		}
	}
	if (Result.Status == EWB_ToolsStatus::Neutral)
	{
		Result.Status = EWB_ToolsStatus::Success;
	}
	FWB_ToolsEditorUtils::Report(WBToolIds::Retarget, Result);
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
