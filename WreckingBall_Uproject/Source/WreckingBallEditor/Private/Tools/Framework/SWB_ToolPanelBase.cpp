// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/Framework/SWB_ToolPanelBase.h"

#include "Editor.h"
#include "Tools/Framework/SWB_ToolToastArea.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "Tools/WB_ToolsStyle.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScrollBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

#define LOCTEXT_NAMESPACE "WBToolPanelBase"

TMap<FName, TWeakPtr<SWB_ToolPanelBase>>& SWB_ToolPanelBase::OpenPanels()
{
	static TMap<FName, TWeakPtr<SWB_ToolPanelBase>> Panels;
	return Panels;
}

SWB_ToolPanelBase::~SWB_ToolPanelBase()
{
	UnbindContextEvents();
	// Only this panel's entry: a newer panel of the same tool may already be registered.
	if (const TWeakPtr<SWB_ToolPanelBase>* Found = OpenPanels().Find(ToolId))
	{
		if (!Found->IsValid() || Found->Pin().Get() == this)
		{
			OpenPanels().Remove(ToolId);
		}
	}
}

TSharedPtr<SWB_ToolPanelBase> SWB_ToolPanelBase::FindOpenPanel(FName InToolId)
{
	const TWeakPtr<SWB_ToolPanelBase>* Found = OpenPanels().Find(InToolId);
	return Found ? Found->Pin() : nullptr;
}

void SWB_ToolPanelBase::ConstructToolPanel(FName InToolId, const FWB_ToolPanelLayout& Layout)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	S.Reload();
	const float Step = S.Step();

	ToolId = InToolId;
	const FWB_ToolDescriptor* Descriptor = FWB_ToolRegistry::Find(ToolId);
	ToolLabel = Descriptor ? Descriptor->Label : FText::FromName(ToolId);
	Context = Descriptor ? Descriptor->Context : EWB_ToolContext::None;
	OpenPanels().Add(ToolId, SharedThis(this));

	const UWB_ToolsStyleProfile* Profile = S.GetProfile();
	const bool bLeft = Profile->bToastsOnLeft;
	const TSharedRef<SWidget> Content = Layout.Content.IsValid() ? Layout.Content.ToSharedRef() : SNullWidget::NullWidget;

	TSharedRef<SVerticalBox> Root = SNew(SVerticalBox);
	if (Layout.bShowHeader)
	{
		Root->AddSlot().AutoHeight()[Layout.Header.IsValid() ? Layout.Header.ToSharedRef() : MakeHeader(Layout)];
	}
	if (!Layout.Description.IsEmpty())
	{
		Root->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[S.MakeSecondaryText(Layout.Description)];
	}
	if (Layout.Actions.IsValid() || Layout.bShowRefresh)
	{
		TSharedRef<SHorizontalBox> Bar = SNew(SHorizontalBox);
		if (Layout.Actions.IsValid())
		{
			Bar->AddSlot().FillWidth(1.f).VAlign(VAlign_Center)[Layout.Actions.ToSharedRef()];
		}
		else
		{
			Bar->AddSlot().FillWidth(1.f)[SNullWidget::NullWidget];
		}
		if (Layout.bShowRefresh)
		{
			Bar->AddSlot().AutoWidth().VAlign(VAlign_Center).Padding(Step * 2.f, 0.f, 0.f, 0.f)
			[
				S.MakeButton(LOCTEXT("Refresh", "Refresh"), true,
					FOnClicked::CreateLambda([this]() { Refresh(); return FReply::Handled(); }), false,
					TOptional<FLinearColor>(), LOCTEXT("RefreshTip", "Reads the real state again (map, assets, Play In Editor)."))
			];
		}
		Root->AddSlot().AutoHeight().Padding(0.f, 0.f, 0.f, Step * 3.f)[Bar];
	}

	// Content, the standard state in its place while the context is missing, and the toasts over its bottom corner.
	Root->AddSlot().FillHeight(1.f)
	[
		SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([this]() { return GetBlockedText().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed; })
			[
				Content
			]
		]
		+ SOverlay::Slot()
		[
			SNew(SBox).Visibility_Lambda([this]() { return GetBlockedText().IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible; })
			[
				S.MakeEmptyMessage(TAttribute<FText>::CreateLambda([this]() { return GetBlockedText(); }))
			]
		]
		+ SOverlay::Slot()
		.HAlign(bLeft ? HAlign_Left : HAlign_Right)
		.VAlign(VAlign_Bottom)
		.Padding(Profile->ToastMargin)
		[
			SAssignNew(ToastArea, SWB_ToolToastArea)
		]
	];

	if (Layout.bShowStatus)
	{
		Root->AddSlot().AutoHeight().Padding(0.f, Step * 2.f, 0.f, 0.f)[Layout.Status.IsValid() ? Layout.Status.ToSharedRef() : MakeStatusZone()];
	}

	ChildSlot
	[
		S.MakePanel(Root)
	];

	BindContextEvents();
	Refresh();
}

TSharedRef<SWidget> SWB_ToolPanelBase::MakeHeader(const FWB_ToolPanelLayout& Layout)
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			S.MakeToolSectionTitle(ToolLabel)
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(S.Step() * 2.f, 0.f, 0.f, 0.f)
		[
			SNew(STextBlock)
			.Font(S.MonoFont(/*bSmall=*/true))
			.ColorAndOpacity(S.Color(&UWB_ToolsStyleProfile::TextSecondary))
			.Text_Lambda([this]() { return GetContextText(); })
		];
}

TSharedRef<SWidget> SWB_ToolPanelBase::MakeStatusZone()
{
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	return SNew(SBox)
		.MaxDesiredHeight(S.Step() * 40.f)
		.Visibility_Lambda([this]() { return LastResult.Summary.IsEmpty() && LastResult.Messages.Num() == 0 ? EVisibility::Collapsed : EVisibility::Visible; })
		[
			SNew(SScrollBox)
			+ SScrollBox::Slot()
			[
				SAssignNew(StatusBox, SVerticalBox)
			]
		];
}

void SWB_ToolPanelBase::RebuildStatusZone()
{
	if (!StatusBox.IsValid())
	{
		return;
	}
	FWB_ToolsStyle& S = FWB_ToolsStyle::Get();
	const float Step = S.Step();
	StatusBox->ClearChildren();
	if (!LastResult.Summary.IsEmpty())
	{
		StatusBox->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)[S.MakeStatusLine(FText::FromString(LastResult.Summary), LastResult.Status)];
	}
	for (const FWB_ToolMessage& Message : LastResult.Messages)
	{
		const TSharedRef<SWidget> Line = S.MakeStatusLine(FText::FromString(Message.Text), Message.Status);
		if (Message.Object.IsValid())
		{
			const FSoftObjectPath Object = Message.Object;
			StatusBox->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)
			[
				S.MakeClickable(Line,
					FOnClicked::CreateLambda([Object]() { FWB_ToolsEditorUtils::SelectObject(Object); return FReply::Handled(); }),
					FText::Format(LOCTEXT("SelectTip", "Click to select {0}."), FText::FromString(Object.ToString())))
			];
		}
		else
		{
			StatusBox->AddSlot().AutoHeight().Padding(0.f, Step * 0.5f)[Line];
		}
	}
}

void SWB_ToolPanelBase::ShowResult(const FWB_ToolResult& Result, bool bToast)
{
	LastResult = Result;
	RebuildStatusZone();
	if (bToast && ToastArea.IsValid())
	{
		const FString Text = !Result.Summary.IsEmpty() ? Result.Summary : (Result.Messages.Num() > 0 ? Result.Messages[0].Text : FString());
		ToastArea->AddToast(Result.Status, FText::FromString(Text));
	}
}

void SWB_ToolPanelBase::ClearResult()
{
	LastResult = FWB_ToolResult();
	RebuildStatusZone();
	if (ToastArea.IsValid())
	{
		ToastArea->ClearToasts();
	}
}

FText SWB_ToolPanelBase::GetBlockedText() const
{
	if (bLoading)
	{
		return LOCTEXT("Loading", "Loading...");
	}
	if (EnumHasAnyFlags(Context, EWB_ToolContext::OpenMap) && !FWB_ToolsEditorUtils::IsMapOpen())
	{
		return LOCTEXT("NoMap", "No map open: open a saved map to use this tool.");
	}
	if (EnumHasAnyFlags(Context, EWB_ToolContext::PIE) && !FWB_ToolsEditorUtils::IsPIERunning())
	{
		return LOCTEXT("NoPIE", "Start Play In Editor (PIE) to see the bots.");
	}
	return FText::GetEmpty();
}

FText SWB_ToolPanelBase::GetContextText() const
{
	TArray<FString> Parts;
	if (EnumHasAnyFlags(Context, EWB_ToolContext::OpenMap))
	{
		Parts.Add(TEXT("Map: ") + FWB_ToolsEditorUtils::GetOpenMapName());
	}
	if (EnumHasAnyFlags(Context, EWB_ToolContext::PIE))
	{
		Parts.Add(FWB_ToolsEditorUtils::IsPIERunning() ? TEXT("PIE running") : TEXT("PIE off"));
	}
	return FText::FromString(FString::Join(Parts, TEXT("  |  ")));
}

void SWB_ToolPanelBase::RequestRefresh()
{
	if (!bRefreshPending)
	{
		bRefreshPending = true;
		RegisterActiveTimer(0.f, FWidgetActiveTimerDelegate::CreateSP(this, &SWB_ToolPanelBase::DoDeferredRefresh));
	}
}

EActiveTimerReturnType SWB_ToolPanelBase::DoDeferredRefresh(double InCurrentTime, float InDeltaTime)
{
	bRefreshPending = false;
	Refresh();
	return EActiveTimerReturnType::Stop;
}

void SWB_ToolPanelBase::BindContextEvents()
{
	if (EnumHasAnyFlags(Context, EWB_ToolContext::OpenMap))
	{
		FEditorDelegates::MapChange.AddSP(this, &SWB_ToolPanelBase::OnMapChange);
	}
	// Map tools refresh after Play too (the editor world comes back); PIE tools at start and end.
	if (Context != EWB_ToolContext::None)
	{
		FEditorDelegates::PostPIEStarted.AddSP(this, &SWB_ToolPanelBase::OnPIEEvent);
		FEditorDelegates::EndPIE.AddSP(this, &SWB_ToolPanelBase::OnPIEEvent);
	}
}

void SWB_ToolPanelBase::UnbindContextEvents()
{
	FEditorDelegates::MapChange.RemoveAll(this);
	FEditorDelegates::PostPIEStarted.RemoveAll(this);
	FEditorDelegates::EndPIE.RemoveAll(this);
}

void SWB_ToolPanelBase::OnMapChange(uint32 Flags)
{
	RequestRefresh();
}

void SWB_ToolPanelBase::OnPIEEvent(bool bIsSimulating)
{
	RequestRefresh();
}

#undef LOCTEXT_NAMESPACE
