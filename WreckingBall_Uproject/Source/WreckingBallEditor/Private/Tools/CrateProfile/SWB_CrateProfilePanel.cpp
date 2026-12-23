// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/CrateProfile/SWB_CrateProfilePanel.h"

#include "Editor.h"
#include "Engine/Blueprint.h"
#include "PropertyCustomizationHelpers.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBCrateProfilePanel"

SWB_CrateProfilePanel::~SWB_CrateProfilePanel()
{
	FCoreUObjectDelegates::OnObjectPropertyChanged.Remove(PropertyChangedHandle);
}

void SWB_CrateProfilePanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	Target = UWB_CrateProfileLibrary::GetSelectedCrateTarget();

	auto OpenAsset = [](UObject* Asset)
	{
		if (Asset && GEditor)
		{
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Asset);
		}
		return FReply::Handled();
	};

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Inner volume of a crate model, shared by its Blueprints: floor corners (green) and rim corners (yellow); the fill stays in the hull of the eight corners. Select a crate Blueprint, a placed crate or a profile, then Use Selection. Move the corners with the handles of the Crate Profile component in the crate Blueprint viewport. Colors, sizes and tolerances: Project Settings > Editor > WB Tools > Crate Profile.");
	Layout.Actions =
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("UseSelection", "Use Selection"), TAttribute<bool>(true),
				FOnClicked::CreateLambda([this]()
				{
					Target = UWB_CrateProfileLibrary::GetSelectedCrateTarget();
					Refresh();
					return FReply::Handled();
				}), false, TOptional<FLinearColor>(),
				LOCTEXT("UseSelectionTip", "Shows the crate selected in the level, else the crate Blueprint or profile selected in the Content Browser."))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("Create", "Create Profile"),
				TAttribute<bool>::CreateLambda([this]() { return GetCrate() && !State.ComponentName.IsEmpty() && !GetProfile(); }),
				FOnClicked::CreateLambda([this]()
				{
					UWB_CrateProfileLibrary::CreateCrateProfile(Target.Get(), FString(), nullptr);
					Refresh();
					return FReply::Handled();
				}), false, TOptional<FLinearColor>(),
				LOCTEXT("CreateTip", "Creates DA_CrateProfile_<model> in the crate profile folder, from the bounds of the crate meshes, and assigns it. Then move the handles onto the inner faces. To share an existing profile, pick it in Profile instead. Creating the asset cannot be undone (the assignment can)."))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("Validate", "Validate"), TAttribute<bool>::CreateLambda([this]() { return GetProfile() != nullptr; }),
				FOnClicked::CreateLambda([this]()
				{
					UWB_CrateProfileLibrary::ValidateCrateProfile(Target.Get());
					Refresh();
					return FReply::Handled();
				}), false, TOptional<FLinearColor>(), LOCTEXT("ValidateTip", "Checks the profile and reports the correction to make."))
		]
		+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
		[
			S.MakeButton(LOCTEXT("OpenBlueprint", "Open Blueprint"), TAttribute<bool>::CreateLambda([this]() { return GetCrate() != nullptr; }),
				FOnClicked::CreateLambda([this, OpenAsset]() { return OpenAsset(GetCrate()); }), false, TOptional<FLinearColor>(),
				LOCTEXT("OpenBlueprintTip", "Opens the crate Blueprint: select the Crate Profile component to see its handles."))
		]
		+ SHorizontalBox::Slot().AutoWidth()
		[
			S.MakeButton(LOCTEXT("OpenProfile", "Open Profile"), TAttribute<bool>::CreateLambda([this]() { return GetProfile() != nullptr; }),
				FOnClicked::CreateLambda([this, OpenAsset]() { return OpenAsset(GetProfile()); }), false, TOptional<FLinearColor>(),
				LOCTEXT("OpenProfileTip", "Opens the profile asset to type the corner coordinates, the wall margin and the maximum fill height."))
		];

	Layout.Content =
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			S.MakeStatusLine(
				TAttribute<FText>::CreateLambda([this]() { return FText::FromString(State.Result.Summary); }),
				TAttribute<EWB_ToolsStatus>::CreateLambda([this]() { return State.Result.Status; }))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			SNew(SHorizontalBox)
			.Visibility_Lambda([this]() { return GetCrate() && !State.ComponentName.IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(STextBlock).Font(S.BodyFont()).Text(LOCTEXT("Profile", "Profile"))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UWB_CrateProfile::StaticClass())
				.ObjectPath_Lambda([this]() { return State.Profile.ToString(); })
				.OnObjectChanged_Lambda([this](const FAssetData& Asset)
				{
					UWB_CrateProfileLibrary::AssignCrateProfile(GetCrate(), Cast<UWB_CrateProfile>(Asset.GetAsset()));
					Refresh();
				})
				.DisplayThumbnail(false)
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			S.MakeCard(SAssignNew(Details, SVerticalBox), FMargin(Step * 3.f))
		];

	ConstructToolPanel(WBToolIds::CrateProfile, Layout);
	PropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &SWB_CrateProfilePanel::OnObjectPropertyChanged);
}

void SWB_CrateProfilePanel::Refresh()
{
	State = UWB_CrateProfileLibrary::GetCrateProfileState(Target.Get());
	RebuildDetails();
}

void SWB_CrateProfilePanel::OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent&)
{
	// Handles, Details panel, undo: the panel never shows stale corners.
	if (Object && (Object == GetProfile() || Object == GetCrate()))
	{
		RequestRefresh();
	}
}

UBlueprint* SWB_CrateProfilePanel::GetCrate() const
{
	return Cast<UBlueprint>(State.Blueprint.ResolveObject());
}

UWB_CrateProfile* SWB_CrateProfilePanel::GetProfile() const
{
	return Cast<UWB_CrateProfile>(State.Profile.ResolveObject());
}

void SWB_CrateProfilePanel::RebuildDetails()
{
	if (!Details.IsValid())
	{
		return;
	}
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	Details->ClearChildren();

	auto AddLine = [this, &S, Step](const FText& Label, const FString& Value, const FText& ToolTip = FText::GetEmpty())
	{
		Details->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.3f)
			[
				SNew(STextBlock).Font(S.BodyFont()).Text(Label).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().FillWidth(0.7f)
			[
				SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(Value)).ToolTipText(ToolTip)
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary))
			]
		];
	};
	auto AddTitle = [this, &S, Step](const FText& Title)
	{
		Details->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, Step)[S.MakeToolSectionTitle(Title)];
	};
	auto Corner = [](const FVector& Point) { return FString::Printf(TEXT("%8.2f  %8.2f  %8.2f"), Point.X, Point.Y, Point.Z); };

	AddTitle(LOCTEXT("Crate", "Crate"));
	AddLine(LOCTEXT("Blueprint", "Blueprint"), State.Blueprint.IsNull() ? TEXT("-") : State.Blueprint.GetAssetName(), FText::FromString(State.Blueprint.ToString()));
	AddLine(LOCTEXT("Component", "Component"), State.ComponentName.IsEmpty() ? TEXT("-") : State.ComponentName);
	if (State.Profile.IsNull())
	{
		return;
	}

	AddTitle(LOCTEXT("ProfileTitle", "Profile"));
	AddLine(LOCTEXT("Asset", "Asset"), State.Profile.GetAssetName(), FText::FromString(State.Profile.ToString()));
	AddLine(LOCTEXT("Revision", "Revision"), FString::FromInt(State.Revision));
	AddLine(LOCTEXT("WallMargin", "Wall margin"), FString::Printf(TEXT("%.2f cm"), State.WallMargin));
	AddLine(LOCTEXT("MaxFillHeight", "Max fill height"), FString::Printf(TEXT("%.2f cm"), State.MaxFillHeight));

	AddTitle(LOCTEXT("Corners", "Corners (X  Y  Z, cm, frame of the component)"));
	for (int32 I = 0; I < State.FloorCorners.Num(); ++I)
	{
		AddLine(FText::Format(LOCTEXT("Floor", "Floor {0}"), I + 1), Corner(State.FloorCorners[I]));
	}
	for (int32 I = 0; I < State.RimCorners.Num(); ++I)
	{
		AddLine(FText::Format(LOCTEXT("Rim", "Rim {0}"), I + 1), Corner(State.RimCorners[I]));
	}

	AddTitle(LOCTEXT("SharedBy", "Shared by (saved Blueprints)"));
	if (State.SharedBy.IsEmpty())
	{
		Details->AddSlot().AutoHeight()[S.MakeSecondaryText(LOCTEXT("NoBlueprint", "No saved Blueprint uses this profile yet."))];
	}
	for (const FSoftObjectPath& Blueprint : State.SharedBy)
	{
		Details->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			S.MakeClickable(SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(Blueprint.GetAssetName()))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary)),
				FOnClicked::CreateLambda([Blueprint]() { FWB_ToolsEditorUtils::SelectObject(Blueprint); return FReply::Handled(); }),
				LOCTEXT("SharedTip", "Shows the Blueprint in the Content Browser."))
		];
	}
}

#undef LOCTEXT_NAMESPACE
