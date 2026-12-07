// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/LevelCreator/SWB_LevelCreatorPanel.h"

#include "Misc/PackageName.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBLevelCreatorPanel"

void SWB_LevelCreatorPanel::Construct(const FArguments& InArgs)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	S.Reload();
	const float Step = S.Step();

	auto Label = [&S, Step](const FText& Text)
	{
		return SNew(SBox).WidthOverride(Step * 22.f).VAlign(VAlign_Center)[SNew(STextBlock).Text(Text).Font(S.BodyFont())];
	};

	ChildSlot
	[
		S.MakePanel(
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)
			[
				S.MakeSecondaryText(LOCTEXT("Help", "Creates a level from the template (Lv_Template): the persistent level and its Layout, Gameplay and Light sub-levels, ready for a match. 3 digits = official level, 3 letters = gym (gym mode on)."))
			]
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
				// Valid: green disc and the packages that will be created. Invalid: red ring and the reason.
				S.MakeStatusLine(
					TAttribute<FText>::CreateLambda([this]()
					{
						if (Code.IsEmpty() && Name.IsEmpty())
						{
							return FText::GetEmpty();
						}
						if (!Check.bValid)
						{
							return FText::FromString(Check.Error);
						}
						TArray<FString> Lines;
						Lines.Add(FString::Printf(TEXT("Will create %s%s"), *Check.MapPackage, Check.bGym ? TEXT("  (gym, gym mode on)") : TEXT("")));
						for (const FString& Sub : Check.SubLevelPackages)
						{
							Lines.Add(TEXT("  + ") + FPackageName::GetShortName(Sub));
						}
						return FText::FromString(FString::Join(Lines, TEXT("\n")));
					}),
					TAttribute<EWB_ToolsStatus>::CreateLambda([this]()
					{
						return Code.IsEmpty() && Name.IsEmpty() ? EWB_ToolsStatus::Neutral : (Check.bValid ? EWB_ToolsStatus::Success : EWB_ToolsStatus::Error);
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
			]
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, Step * 2.f)
			[
				SAssignNew(ResultText, STextBlock).AutoWrapText(true).Font(S.BodyFont())
			])
	];
}

void SWB_LevelCreatorPanel::Recheck()
{
	Check = UWB_LevelCreatorLibrary::CheckNewLevel(Code, Name);
}

FReply SWB_LevelCreatorPanel::OnCreate()
{
	ResultText->SetText(FText::FromString(UWB_LevelCreatorLibrary::CreateLevel(Code, Name, /*bPromptSave=*/true)));
	Recheck();
	return FReply::Handled();
}

#undef LOCTEXT_NAMESPACE
