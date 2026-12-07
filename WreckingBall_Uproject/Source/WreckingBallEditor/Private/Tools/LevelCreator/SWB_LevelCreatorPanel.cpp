// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/LevelCreator/SWB_LevelCreatorPanel.h"

#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBLevelCreatorPanel"

void SWB_LevelCreatorPanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();

	auto Label = [&S, Step](const FText& Text)
	{
		return SNew(SBox).WidthOverride(Step * 22.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(Text).Font(S.BodyFont())];
	};

	FWB_ToolPanelLayout Layout;
	Layout.Description = LOCTEXT("Help", "Creates a level from the template (Lv_Template): the persistent level and its Layout, Gameplay and Light sub-levels, ready for a match. 3 digits = official level, 3 letters = gym (gym mode on).");
	// Nothing to read again: the check runs at each key stroke.
	Layout.bShowRefresh = false;
	Layout.Content =
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Code", "Code"))]
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox).WidthOverride(Step * 20.f)
					[
						SNew(SEditableTextBox)
						.Style(&S.TextBoxStyle())
						.Font(S.MonoFont())
						.HintText(LOCTEXT("CodeHint", "200 or ABC"))
						.ToolTipText(LOCTEXT("CodeTip", "Exactly 3 digits (official level) or 3 letters (gym). Not both."))
						.Text_Lambda([this]() { return FText::FromString(Code); })
						.OnVerifyTextChanged_Lambda([](const FText& Text, FText& OutError)
						{
							// Never more than 3 characters in the box.
							if (Text.ToString().Len() > 3)
							{
								OutError = LOCTEXT("TooLong", "3 characters at most");
								return false;
							}
							return true;
						})
						.OnTextChanged_Lambda([this](const FText& Text) { Code = Text.ToString().Left(3); Recheck(); })
					]
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()[Label(LOCTEXT("Name", "Name"))]
				+ SHorizontalBox::Slot().FillWidth(1.f)
				[
					SNew(SEditableTextBox)
					.Style(&S.TextBoxStyle())
					.Font(S.MonoFont())
					.HintText(LOCTEXT("NameHint", "e.g. Bungalow or SoccerField"))
					.ToolTipText(LOCTEXT("NameTip", "Letters and digits, starting with a letter, no spaces."))
					.Text_Lambda([this]() { return FText::FromString(Name); })
					.OnTextChanged_Lambda([this](const FText& Text) { Name = Text.ToString(); Recheck(); })
				]
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 3.f)
			[
				// Live check. Valid: green disc and the packages that will be created. Invalid: red ring and the reason.
				S.MakeStatusLine(
					TAttribute<FText>::CreateLambda([this]()
					{
						if (Code.IsEmpty() && Name.IsEmpty())
						{
							return FText::GetEmpty();
						}
						const FString Details = Check.Result.JoinMessages();
						return FText::FromString(Details.IsEmpty() ? Check.Result.Summary : Check.Result.Summary + TEXT("\n") + Details);
					}),
					TAttribute<EWB_ToolsStatus>::CreateLambda([this]()
					{
						return Code.IsEmpty() && Name.IsEmpty() ? EWB_ToolsStatus::Neutral : Check.Result.Status;
					}))
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					S.MakeButton(LOCTEXT("Create", "Create Level"),
						TAttribute<bool>::CreateLambda([this]() { return Check.bValid; }),
						FOnClicked::CreateSP(this, &SWB_LevelCreatorPanel::OnCreate))
				]
			];

	ConstructToolPanel(WBToolIds::CreateLevel, Layout);
}

void SWB_LevelCreatorPanel::Recheck()
{
	Check = UWB_LevelCreatorLibrary::CheckNewLevel(Code, Name);
}

FReply SWB_LevelCreatorPanel::OnCreate()
{
	// The result goes to the status zone and the toast through Report (inside CreateLevel).
	UWB_LevelCreatorLibrary::CreateLevel(Code, Name, /*bPromptSave=*/true);
	Recheck();
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
