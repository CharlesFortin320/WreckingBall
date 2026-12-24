// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/CrateProfile/SWB_CrateProfilePanel.h"

#include "Editor.h"
#include "Engine/Blueprint.h"
#include "PropertyCustomizationHelpers.h"
#include "Subsystems/AssetEditorSubsystem.h"
#include "Tools/CrateFill/WB_CrateFillComponent.h"
#include "Tools/CrateFill/WB_CrateFillComposition.h"
#include "Tools/CrateFill/WB_CrateFillGroupComponent.h"
#include "Tools/CrateFill/WB_CrateFillRecipe.h"
#include "Tools/CrateFill/WB_CrateFillSettings.h"
#include "Tools/CrateProfile/WB_CrateProfile.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsSettings.h"
#include "Tools/WB_ToolsStyle.h"
#include "UObject/UObjectGlobals.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBox.h"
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
	FillSettings = GetDefault<UWB_ToolsDeveloperSettings>()->CrateFillDefaultSettings.LoadSynchronous();

	auto OpenAsset = [](UObject* Asset)
	{
		if (Asset && GEditor)
		{
			GEditor->GetEditorSubsystem<UAssetEditorSubsystem>()->OpenEditorForAsset(Asset);
		}
		return FReply::Handled();
	};

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Inner volume of a crate model, shared by its Blueprints: floor corners (green) and rim corners (yellow); the fill stays in the hull of the eight corners. Select a crate Blueprint, a placed crate or a profile, then Use Selection. Move the corners with the handles of the Crate Profile component in the crate Blueprint viewport. Colors, sizes and tolerances: Project Settings > Editor > WB Tools > Crate Profile. Generator: pick a recipe and crate fill settings, then Generate to preview a fill on the crate (never saved). Composition: save the preview as a named composition, then assign it to the crate Blueprint, a placed crate, or one crate of a group (BP_GRP_*); Clear Override gives the inherited composition back.");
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
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			S.MakeCard(SAssignNew(Details, SVerticalBox), FMargin(Step * 3.f))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			MakeGenerator()
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			MakeComposition()
		];

	ConstructToolPanel(WBToolIds::CrateProfile, Layout);
	PropertyChangedHandle = FCoreUObjectDelegates::OnObjectPropertyChanged.AddSP(this, &SWB_CrateProfilePanel::OnObjectPropertyChanged);
}

void SWB_CrateProfilePanel::Refresh()
{
	State = UWB_CrateProfileLibrary::GetCrateProfileState(Target.Get());
	RebuildDetails();
	FillReport = UWB_CrateFillLibrary::GetCrateFillPreview(Target.Get());
	RebuildFillDetails();
	Assignments = UWB_CrateFillLibrary::GetCrateFillAssignments(Target.Get());
	const bool bKnown = Assignments.Crates.ContainsByPredicate([this](const FWB_CrateFillAssignment& Row) { return Row.Crate == SelectedCrate; });
	if (!bKnown)
	{
		SelectedCrate = Assignments.Crates.IsEmpty() ? NAME_None : Assignments.Crates[0].Crate;
	}
	RebuildCompositionDetails();
}

void SWB_CrateProfilePanel::OnObjectPropertyChanged(UObject* Object, FPropertyChangedEvent&)
{
	// Handles, Details panel, undo: the panel never shows stale corners.
	if (Object && (Object == GetProfile() || Object == GetCrate() || Object == Recipe.Get() || Object == FillSettings.Get()
		|| Object == Composition.Get() || Object == Assignments.Target.ResolveObject()
		|| Object->IsA<UWB_CrateFillComponent>() || Object->IsA<UWB_CrateFillGroupComponent>()))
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

	// Typed values go to the shared profile through the library (undoable, every crate of the model follows).
	TWeakObjectPtr<UWB_CrateProfile> WeakProfile = GetProfile();
	auto AddEditLine = [this, &S, Step](const FText& Label, TSharedRef<SWidget> Fields, const FText& ToolTip)
	{
		Details->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox).ToolTipText(ToolTip)
			+ SHorizontalBox::Slot().FillWidth(0.3f).VAlign(VAlign_Center)
			[
				SNew(STextBlock).Font(S.BodyFont()).Text(Label).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().FillWidth(0.7f)[Fields]
		];
	};
	const float Margin = State.WallMargin;
	const float Height = State.MaxFillHeight;
	AddEditLine(LOCTEXT("WallMargin", "Wall margin (cm)"),
		S.MakeNumberField(Margin, [WeakProfile, Height](float Value) { UWB_CrateProfileLibrary::SetCrateProfileSettings(WeakProfile.Get(), Value, Height); }),
		LOCTEXT("WallMarginTip", "Clearance kept from the walls by the fill. Type a value, then Enter (undoable)."));
	AddEditLine(LOCTEXT("MaxFillHeight", "Max fill height (cm)"),
		S.MakeNumberField(Height, [WeakProfile, Margin](float Value) { UWB_CrateProfileLibrary::SetCrateProfileSettings(WeakProfile.Get(), Margin, Value); }),
		LOCTEXT("MaxFillHeightTip", "Highest point of the fill above the floor; above the rim it forms a mound. Type a value, then Enter (undoable)."));

	AddTitle(LOCTEXT("Corners", "Corners (X  Y  Z, cm, frame of the component)"));
	for (const bool bRim : {false, true})
	{
		const TArray<FVector>& Points = bRim ? State.RimCorners : State.FloorCorners;
		for (int32 I = 0; I < Points.Num(); ++I)
		{
			TSharedRef<SHorizontalBox> Fields = SNew(SHorizontalBox);
			for (int32 Axis = 0; Axis < 3; ++Axis)
			{
				const FVector Point = Points[I];
				Fields->AddSlot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
				[
					S.MakeNumberField(Point[Axis], [WeakProfile, bRim, I, Axis, Point](float Value)
					{
						FVector Moved = Point;
						Moved[Axis] = Value;
						UWB_CrateProfileLibrary::SetCrateProfileCorner(WeakProfile.Get(), bRim, I + 1, Moved);
					}, Axis)
				];
			}
			AddEditLine(FText::Format(bRim ? LOCTEXT("Rim", "Rim {0}") : LOCTEXT("Floor", "Floor {0}"), I + 1), Fields,
				LOCTEXT("CornerTip", "Corner of the shared profile, in the frame of the Crate Profile component. Type a value, then Enter (undoable); the handles in the Blueprint viewport move it too."));
		}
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

TSharedRef<SWidget> SWB_CrateProfilePanel::MakeGenerator()
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	auto CanGenerate = [this]() { return !State.Blueprint.IsNull() && !State.ComponentName.IsEmpty() && Recipe.IsValid() && FillSettings.IsValid(); };
	auto Label = [&S](const FText& Text)
	{
		return SNew(SBox).WidthOverride(S.Step() * 20.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(S.BodyFont()).Text(Text).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
	};

	return S.MakeCard(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			S.MakeToolSectionTitle(LOCTEXT("Generator", "Generator"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Recipe", "Recipe"))]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UWB_CrateFillRecipe::StaticClass())
				.ObjectPath_Lambda([this]() { return Recipe.IsValid() ? Recipe->GetPathName() : FString(); })
				.OnObjectChanged_Lambda([this](const FAssetData& Asset)
				{
					Recipe = Cast<UWB_CrateFillRecipe>(Asset.GetAsset());
					if (Recipe.IsValid())
					{
						Seed = Recipe->Seed;
					}
				})
				.DisplayThumbnail(false)
				.ToolTipText(LOCTEXT("RecipeTip", "Crate fill recipe (DA_CrateFillRecipe_*): products and weights, orientation, seed, bed and free layer."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Settings", "Crate settings"))]
			+ SHorizontalBox::Slot().FillWidth(1.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UWB_CrateFillSettings::StaticClass())
				.ObjectPath_Lambda([this]() { return FillSettings.IsValid() ? FillSettings->GetPathName() : FString(); })
				.OnObjectChanged_Lambda([this](const FAssetData& Asset) { FillSettings = Cast<UWB_CrateFillSettings>(Asset.GetAsset()); })
				.DisplayThumbnail(false)
				.ToolTipText(LOCTEXT("SettingsTip", "Crate fill settings (DA_CrateFillSettings_*): the cap of free objects of the crate. The default comes from Project Settings > Editor > WB Tools > Crate Fill."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Seed", "Seed"))]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(0.f, 0.f, Step * 2.f, 0.f)
			[
				SNew(SBox).WidthOverride(Step * 24.f)
				[
					SNew(SNumericEntryBox<int32>)
					.Value_Lambda([this]() { return TOptional<int32>(Seed); })
					.OnValueCommitted_Lambda([this](int32 NewValue, ETextCommit::Type) { Seed = NewValue; })
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
			[
				S.MakeButton(LOCTEXT("NewSeed", "New Seed"), TAttribute<bool>::CreateLambda(CanGenerate),
					FOnClicked::CreateLambda([this]()
					{
						Seed = FMath::Rand();
						Generate();
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(), LOCTEXT("NewSeedTip", "Draws a new seed and generates the preview with it."))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				S.MakeButton(LOCTEXT("KeepSeed", "Keep Seed"),
					TAttribute<bool>::CreateLambda([this]() { return Recipe.IsValid() && Recipe->Seed != Seed; }),
					FOnClicked::CreateLambda([this]()
					{
						UWB_CrateFillLibrary::SetCrateFillRecipeSeed(Recipe.Get(), Seed);
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(), LOCTEXT("KeepSeedTip", "Writes this seed into the recipe (undoable). Save the recipe after."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			SNew(SCheckBox)
			.Style(&S.CheckBoxStyle())
			.IsChecked_Lambda([this]() { return bShowBedCollision ? ECheckBoxState::Checked : ECheckBoxState::Unchecked; })
			.OnCheckStateChanged_Lambda([this](ECheckBoxState NewState) { bShowBedCollision = NewState == ECheckBoxState::Checked; })
			.ToolTipText(LOCTEXT("ShowCollisionTip", "Draws the outline of the bed collision: the crate volume cut at the bed height."))
			[
				SNew(STextBlock).Font(S.BodyFont()).Text(LOCTEXT("ShowCollision", "Show bed collision"))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 2.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
			[
				S.MakeButton(LOCTEXT("Generate", "Generate"), TAttribute<bool>::CreateLambda(CanGenerate),
					FOnClicked::CreateLambda([this]() { Generate(); return FReply::Handled(); }), false, TOptional<FLinearColor>(),
					LOCTEXT("GenerateTip", "Generates the fill with this seed and shows it on the crate: in the Blueprint viewport (it opens), or on the placed crate. Preview only: nothing is saved, no asset changes."))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				S.MakeButton(LOCTEXT("Clear", "Clear Preview"), TAttribute<bool>::CreateLambda([this]() { return !FillReport.Crate.IsNull(); }),
					FOnClicked::CreateLambda([this]()
					{
						UWB_CrateFillLibrary::ClearCrateFillPreview(Target.Get());
						Refresh();
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(), LOCTEXT("ClearTip", "Removes the preview from the crate."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SAssignNew(FillDetails, SVerticalBox)
		],
		FMargin(Step * 3.f));
}

void SWB_CrateProfilePanel::Generate()
{
	UWB_CrateFillLibrary::GenerateCrateFillPreview(Target.Get(), Recipe.Get(), FillSettings.Get(), Seed, bShowBedCollision);
	FillReport = UWB_CrateFillLibrary::GetCrateFillPreview(Target.Get());
	RebuildFillDetails();
}

void SWB_CrateProfilePanel::RebuildFillDetails()
{
	if (!FillDetails.IsValid())
	{
		return;
	}
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	FillDetails->ClearChildren();
	FillDetails->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
	[
		S.MakeStatusLine(FText::FromString(FillReport.Result.Summary), FillReport.Result.Status)
	];
	if (FillReport.Crate.IsNull())
	{
		return;
	}
	auto AddLine = [this, &S, Step](const FText& Label, const FString& Value)
	{
		FillDetails->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().FillWidth(0.3f)
			[
				SNew(STextBlock).Font(S.BodyFont()).Text(Label).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			]
			+ SHorizontalBox::Slot().FillWidth(0.7f)
			[
				SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(Value)).AutoWrapText(true)
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary))
			]
		];
	};
	AddLine(LOCTEXT("FillSeed", "Seed"), FString::FromInt(FillReport.Seed));
	AddLine(LOCTEXT("FillBed", "Bed"), FString::Printf(TEXT("%d instances, %.1f cm high, %d left out"), FillReport.BedInstances, FillReport.BedHeight, FillReport.BedLeftOut));
	AddLine(LOCTEXT("FillFree", "Free layer"), FString::Printf(TEXT("%d placed / %d aimed (asked %d, cap of the settings)"),
		FillReport.FreePlaced, FillReport.FreeTarget, FillReport.FreeRequested));
	AddLine(LOCTEXT("FillRefused", "Refused tries"), FillReport.RefusalCauses.IsEmpty() ? TEXT("-") : FString::Join(FillReport.RefusalCauses, TEXT("\n")));
}

TSharedRef<SWidget> SWB_CrateProfilePanel::MakeComposition()
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	auto Label = [&S](const FText& Text)
	{
		return SNew(SBox).WidthOverride(S.Step() * 20.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock).Font(S.BodyFont()).Text(Text).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
	};
	auto HasPreview = [this]() { return !FillReport.Crate.IsNull() && !FillReport.Result.HasErrors(); };
	auto SelectedRow = [this]() -> const FWB_CrateFillAssignment*
	{
		return Assignments.Crates.FindByPredicate([this](const FWB_CrateFillAssignment& Row) { return Row.Crate == SelectedCrate; });
	};
	auto TakeResult = [this](const FWB_CrateFillAssignmentState& Result)
	{
		if (UWB_CrateFillComposition* Saved = Cast<UWB_CrateFillComposition>(Result.Composition.TryLoad()))
		{
			Composition = Saved;
		}
		Refresh();
	};

	return S.MakeCard(
		SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			S.MakeToolSectionTitle(LOCTEXT("CompositionTitle", "Composition"))
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("NewName", "New name"))]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Step, 0.f)
			[
				SNew(SEditableTextBox)
				.Style(&S.TextBoxStyle())
				.Font(S.MonoFont())
				.Text_Lambda([this]() { return FText::FromString(CompositionName); })
				.OnTextChanged_Lambda([this](const FText& Text) { CompositionName = Text.ToString(); })
				.HintText(LOCTEXT("NewNameHint", "Pear_A"))
				.ToolTipText(LOCTEXT("NewNameTip", "Name of the new variant: DA_CrateFillComposition_ is added in front when missing."))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				S.MakeButton(LOCTEXT("SaveNew", "Save As New"),
					TAttribute<bool>::CreateLambda([this, HasPreview]() { return HasPreview() && !CompositionName.TrimStartAndEnd().IsEmpty(); }),
					FOnClicked::CreateLambda([this, TakeResult]()
					{
						TakeResult(UWB_CrateFillLibrary::SaveCrateFillComposition(Target.Get(), CompositionName));
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(),
					LOCTEXT("SaveNewTip", "Saves the preview shown on the crate (bed, bed collision, exact poses of the free layer) as a new composition in the composition folder, and writes it to disk. Refused when the name is taken. Creating the asset cannot be undone."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("CompositionAsset", "Composition"))]
			+ SHorizontalBox::Slot().FillWidth(1.f).Padding(0.f, 0.f, Step, 0.f)
			[
				SNew(SObjectPropertyEntryBox)
				.AllowedClass(UWB_CrateFillComposition::StaticClass())
				.ObjectPath_Lambda([this]() { return Composition.IsValid() ? Composition->GetPathName() : FString(); })
				.OnObjectChanged_Lambda([this](const FAssetData& Asset) { Composition = Cast<UWB_CrateFillComposition>(Asset.GetAsset()); })
				.DisplayThumbnail(false)
				.ToolTipText(LOCTEXT("CompositionAssetTip", "Saved composition (DA_CrateFillComposition_*) to assign, overwrite or regenerate. Empty: Assign shows no fill."))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
			[
				S.MakeButton(LOCTEXT("Overwrite", "Overwrite"),
					TAttribute<bool>::CreateLambda([this, HasPreview]() { return HasPreview() && Composition.IsValid(); }),
					FOnClicked::CreateLambda([this, TakeResult]()
					{
						TakeResult(UWB_CrateFillLibrary::OverwriteCrateFillComposition(Target.Get(), Composition.Get()));
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(),
					LOCTEXT("OverwriteTip", "Replaces the chosen composition by the preview shown on the crate (undoable, then written to disk). Every crate that shows it follows: to try a variant, Save As New instead."))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				S.MakeButton(LOCTEXT("Regenerate", "Regenerate"),
					TAttribute<bool>::CreateLambda([this]() { return Composition.IsValid() && !State.ComponentName.IsEmpty(); }),
					FOnClicked::CreateLambda([this]() { Regenerate(); return FReply::Handled(); }), false, TOptional<FLinearColor>(),
					LOCTEXT("RegenerateTip", "Takes the recipe, crate settings and seed of the composition, and generates them on the crate. Use it after the profile or a product changed, then Overwrite."))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step, 0.f, Step)
		[
			SAssignNew(CompositionDetails, SVerticalBox)
		]
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().Padding(0.f, 0.f, Step, 0.f)
			[
				S.MakeButton(LOCTEXT("Assign", "Assign"),
					TAttribute<bool>::CreateLambda([this, SelectedRow]() { return SelectedRow() != nullptr; }),
					FOnClicked::CreateLambda([this, TakeResult]()
					{
						TakeResult(UWB_CrateFillLibrary::AssignCrateFillComposition(Target.Get(), SelectedCrate, Composition.Get()));
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(),
					LOCTEXT("AssignTip", "Gives the chosen composition to the crate chosen above: default of the crate Blueprint, override of a placed crate, override of one crate of a group Blueprint, or level override of one crate of a placed group (undoable). Adds the Crate Fill component when missing. An incompatible composition is refused."))
			]
			+ SHorizontalBox::Slot().AutoWidth()
			[
				S.MakeButton(LOCTEXT("ClearOverride", "Clear Override"),
					TAttribute<bool>::CreateLambda([this, SelectedRow]() { const FWB_CrateFillAssignment* Row = SelectedRow(); return Row && Row->bOverride; }),
					FOnClicked::CreateLambda([this, TakeResult]()
					{
						TakeResult(UWB_CrateFillLibrary::ClearCrateFillOverride(Target.Get(), SelectedCrate));
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(),
					LOCTEXT("ClearOverrideTip", "Removes the override of the crate chosen above: it shows the inherited composition again (undoable). The other crates do not change."))
			]
			+ SHorizontalBox::Slot().AutoWidth().Padding(Step, 0.f, 0.f, 0.f)
			[
				S.MakeButton(LOCTEXT("Validate", "Validate"),
					TAttribute<bool>::CreateLambda([this]() { return !Assignments.Crates.IsEmpty(); }),
					FOnClicked::CreateLambda([this, TakeResult]()
					{
						TakeResult(UWB_CrateFillLibrary::ValidateCrateFill(Target.Get()));
						return FReply::Handled();
					}), false, TOptional<FLinearColor>(),
					LOCTEXT("ValidateTip", "Reports every crate of the target: full, partial or failed fill, bed and free layer counts, refusal causes, crate fill settings and tilt in this pose. Changes nothing."))
			]
		],
		FMargin(Step * 3.f));
}

void SWB_CrateProfilePanel::Regenerate()
{
	if (const UWB_CrateFillComposition* Source = Composition.Get())
	{
		if (UWB_CrateFillRecipe* SourceRecipe = Source->Recipe.LoadSynchronous())
		{
			Recipe = SourceRecipe;
		}
		if (UWB_CrateFillSettings* SourceSettings = Source->Settings.LoadSynchronous())
		{
			FillSettings = SourceSettings;
		}
		Seed = Source->Seed;
	}
	Generate();
}

void SWB_CrateProfilePanel::RebuildCompositionDetails()
{
	if (!CompositionDetails.IsValid())
	{
		return;
	}
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	CompositionDetails->ClearChildren();
	CompositionDetails->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step)
	[
		S.MakeStatusLine(FText::FromString(Assignments.Result.Summary), Assignments.Result.Status)
	];
	for (const FWB_CrateFillAssignment& Row : Assignments.Crates)
	{
		const FName Crate = Row.Crate;
		const FString Name = Crate.IsNone() ? Row.CrateBlueprint.GetAssetName() : Crate.ToString();
		const FString Shown = Row.Composition.IsNull() ? FString(TEXT("no fill")) : Row.Composition.GetAssetName();
		TSharedRef<SVerticalBox> Line = SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().FillWidth(0.25f)
				[
					SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(Name)).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
				+ SHorizontalBox::Slot().FillWidth(0.5f)
				[
					SNew(STextBlock).Font(S.MonoFont()).Text(FText::FromString(Shown)).ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextPrimary))
				]
				+ SHorizontalBox::Slot().FillWidth(0.25f)
				[
					SNew(STextBlock).Font(S.BodyFont()).Text(FText::FromString(Row.bOverride ? Row.Source + TEXT(" (override)") : Row.Source))
					.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
				]
			];
		if (!Row.Composition.IsNull())
		{
			const FString Free = Row.FreeTarget >= 0 ? FString::Printf(TEXT("%d / %d"), Row.FreePlaced, Row.FreeTarget) : FString::FromInt(Row.FreePlaced);
			Line->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
			[
				SNew(STextBlock).Font(S.BodyFont())
				.Text(FText::FromString(FString::Printf(TEXT("%s: bed %d, free layer %s, tilt %.0f deg"), *Row.Outcome, Row.BedInstances, *Free,
					Row.TiltAngle)))
				.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			];
		}
		if (!Row.Diagnostic.IsEmpty())
		{
			Line->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
			[
				S.MakeStatusLine(FText::FromString(Row.Diagnostic), EWB_ToolsStatus::Warning)
			];
		}
		for (const FString& Warning : Row.Warnings)
		{
			Line->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f, 0.f, 0.f)
			[
				S.MakeStatusLine(FText::FromString(Warning), EWB_ToolsStatus::Warning)
			];
		}
		CompositionDetails->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 0.5f)
		[
			S.MakeActiveFrame(
				S.MakeClickable(Line, FOnClicked::CreateLambda([this, Crate]()
				{
					SelectedCrate = Crate;
					return FReply::Handled();
				}), LOCTEXT("CrateRowTip", "Chooses this crate for Assign and Clear Override.")),
				TAttribute<bool>::CreateLambda([this, Crate]() { return SelectedCrate == Crate; }))
		];
	}
}

#undef LOCTEXT_NAMESPACE
