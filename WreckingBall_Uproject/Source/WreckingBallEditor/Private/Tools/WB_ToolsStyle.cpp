// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/WB_ToolsStyle.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Styling/AppStyle.h"
#include "Styling/CoreStyle.h"
#include "Tools/WB_ToolsSettings.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SNumericEntryBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Text/STextBlock.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBToolsStyle, Log, All);

TUniquePtr<FWB_ToolsStyle> FWB_ToolsStyle::Instance;

// ---- Session ----

FWB_ToolsStyle& FWB_ToolsStyle::Get()
{
	if (!Instance)
	{
		Instance.Reset(new FWB_ToolsStyle());
		Instance->Reload();
	}
	return *Instance;
}

void FWB_ToolsStyle::Shutdown()
{
	// Only the objects are released: the brushes and the widget styles stay valid for the widgets still alive.
	if (Instance)
	{
		Instance->Profile.Reset();
		Instance->TextFontObject.Reset();
		Instance->MonoFontObject.Reset();
	}
}

void FWB_ToolsStyle::Reload()
{
	UWB_ToolsStyleProfile* Loaded = GetDefault<UWB_ToolsDeveloperSettings>()->ToolsStyle.LoadSynchronous();
	bProfileMissing = Loaded == nullptr;
	if (!Loaded)
	{
		// No silent fallback: the log warns (and the AI Inspector says it in its toolbar); the class values are the charter of the design.
		UE_LOG(LogWBToolsStyle, Warning, TEXT("WB Tools: the WB Tools Style is not set (Project Settings > Editor > WB Tools > Style). The class values of the style are used."));
		Loaded = GetMutableDefault<UWB_ToolsStyleProfile>();
	}
	Profile.Reset(Loaded);
	TextFontObject.Reset(Loaded->TextFont.LoadSynchronous());
	MonoFontObject.Reset(Loaded->MonoFont.LoadSynchronous());
	BuildWidgetStyles();
}

// ---- Values ----

FLinearColor FWB_ToolsStyle::Color(FLinearColor UWB_ToolsStyleProfile::* Member) const
{
	return Profile.IsValid() ? Profile.Get()->*Member : FLinearColor::White;
}

float FWB_ToolsStyle::Value(float UWB_ToolsStyleProfile::* Member) const
{
	return Profile.IsValid() ? Profile.Get()->*Member : 0.f;
}

float FWB_ToolsStyle::Step() const
{
	return Value(&UWB_ToolsStyleProfile::SpacingStep);
}

FSlateFontInfo FWB_ToolsStyle::Font(bool bMono, float PixelSize, FName Typeface) const
{
	const int32 Size = FMath::Max(6, FMath::RoundToInt(PixelSize * Value(&UWB_ToolsStyleProfile::PixelToFontSize)));
	if (UObject* FontObject = bMono ? MonoFontObject.Get() : TextFontObject.Get())
	{
		return FSlateFontInfo(FontObject, Size, Typeface);
	}
	if (bMono)
	{
		return FCoreStyle::GetDefaultFontStyle(TEXT("Mono"), Size);
	}
	return FCoreStyle::GetDefaultFontStyle(Typeface == TEXT("Regular") || Typeface == TEXT("Medium") ? TEXT("Regular") : TEXT("Bold"), Size);
}

FSlateFontInfo FWB_ToolsStyle::BodyFont(FName Typeface) const
{
	return Font(false, Value(&UWB_ToolsStyleProfile::BodySize), Typeface);
}

FSlateFontInfo FWB_ToolsStyle::SmallFont(FName Typeface) const
{
	return Font(false, Value(&UWB_ToolsStyleProfile::SmallSize), Typeface);
}

FSlateFontInfo FWB_ToolsStyle::MonoFont(bool bSmall, FName Typeface) const
{
	return Font(true, Value(bSmall ? &UWB_ToolsStyleProfile::SmallSize : &UWB_ToolsStyleProfile::BodySize), Typeface);
}

FLinearColor FWB_ToolsStyle::StatusColor(EWB_ToolsStatus Status) const
{
	switch (Status)
	{
	case EWB_ToolsStatus::Success: return Color(&UWB_ToolsStyleProfile::ConditionTrue);
	case EWB_ToolsStatus::Warning: return Color(&UWB_ToolsStyleProfile::Cut);
	case EWB_ToolsStatus::Error:   return Color(&UWB_ToolsStyleProfile::Error);
	case EWB_ToolsStatus::Active:  return Color(&UWB_ToolsStyleProfile::Active);
	default:                       return Color(&UWB_ToolsStyleProfile::TextSecondary);
	}
}

// ---- Brushes ----

const FSlateBrush* FWB_ToolsStyle::Rounded(const FLinearColor& Fill, float Radius, const FLinearColor& Outline, float OutlineWidth)
{
	const FString Key = FString::Printf(TEXT("%s|%.1f|%s|%.1f"), *Fill.ToString(), Radius, *Outline.ToString(), OutlineWidth);
	if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(Key))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateRoundedBoxBrush>(Fill, Radius, Outline, OutlineWidth);
	Brushes.Add(Key, Brush);
	return Brush.Get();
}

const FSlateBrush* FWB_ToolsStyle::StatusShape(EWB_ToolsStatus Status, float Size)
{
	const float Radius = Size * 0.5f;
	const float Ring = Value(&UWB_ToolsStyleProfile::RingWidth);
	switch (Status)
	{
	case EWB_ToolsStatus::Warning:
		// Square with small corners: readable without the color.
		return Rounded(StatusColor(Status), Ring);
	case EWB_ToolsStatus::Error:
		return Rounded(FLinearColor::Transparent, Radius, StatusColor(Status), Ring);
	case EWB_ToolsStatus::Neutral:
		return Rounded(Color(&UWB_ToolsStyleProfile::NotEvaluated), Radius);
	default:
		return Rounded(StatusColor(Status), Radius);
	}
}

const FSlateBrush* FWB_ToolsStyle::Solid(const FLinearColor& Fill, const FVector2D& Size)
{
	const FString Key = FString::Printf(TEXT("Solid|%s|%s"), *Fill.ToString(), *Size.ToString());
	if (const TSharedPtr<FSlateBrush>* Found = Brushes.Find(Key))
	{
		return Found->Get();
	}
	TSharedPtr<FSlateBrush> Brush = MakeShared<FSlateBrush>();
	Brush->DrawAs = ESlateBrushDrawType::Image;
	Brush->ImageSize = Size;
	Brush->TintColor = Fill;
	Brushes.Add(Key, Brush);
	return Brush.Get();
}

// ---- Pieces ----

TSharedRef<SWidget> FWB_ToolsStyle::MakePanel(TSharedRef<SWidget> Content)
{
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Background), 0.f))
		.ForegroundColor(Color(&UWB_ToolsStyleProfile::TextPrimary))
		.Padding(Step() * 4.f)
		[
			Content
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeCard(TSharedRef<SWidget> Content, const FMargin& Padding)
{
	return SNew(SBorder)
		.BorderImage(Rounded(Color(&UWB_ToolsStyleProfile::Surface), Value(&UWB_ToolsStyleProfile::CardRadius), Color(&UWB_ToolsStyleProfile::Border), 1.f))
		.Padding(Padding)
		[
			Content
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeSectionTitle(const FText& Title)
{
	return SNew(STextBlock)
		.Text(FText::FromString(Title.ToString().ToUpper()))
		.Font(Font(false, Value(&UWB_ToolsStyleProfile::SectionSize), TEXT("SemiBold")))
		.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary));
}

const FWB_ToolsHeaderStyle& FWB_ToolsStyle::HeaderSettings(bool bGroup) const
{
	const UWB_ToolsStyleProfile* Source = Profile.IsValid() ? Profile.Get() : GetDefault<UWB_ToolsStyleProfile>();
	return bGroup ? Source->GroupHeader : Source->ToolSectionTitle;
}

FSlateFontInfo FWB_ToolsStyle::HeaderFont(const FWB_ToolsHeaderStyle& Header) const
{
	FSlateFontInfo Info = Font(Header.bMono, Header.Size, Header.Typeface);
	Info.LetterSpacing = Header.LetterSpacing;
	return Info;
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeToolSectionTitle(const FText& Title)
{
	const FWB_ToolsHeaderStyle& Header = HeaderSettings(false);
	return SNew(SBox)
		.Padding(FMargin(0.f, Header.MarginTop, 0.f, Header.MarginBottom))
		[
			SNew(SBorder)
			.BorderImage(Rounded(Header.BandColor, 0.f))
			.Padding(0.f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot().AutoWidth()
				[
					SNew(SBox)
					.WidthOverride(Header.AccentWidth)
					.Visibility(Header.AccentWidth > 0.f ? EVisibility::Visible : EVisibility::Collapsed)
					[
						SNew(SBorder).BorderImage(Rounded(Header.AccentColor, 0.f))
					]
				]
				+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(Header.PaddingH, Header.PaddingV, 0.f, Header.PaddingV))
				[
					SNew(STextBlock)
					.Text(Header.bUpperCase ? FText::FromString(Title.ToString().ToUpper()) : Title)
					.Font(HeaderFont(Header))
					.ColorAndOpacity(Header.TextColor)
				]
			]
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeGroupBand(TSharedRef<SWidget> Content)
{
	const FWB_ToolsHeaderStyle& Header = HeaderSettings(true);
	return SNew(SBox)
		.Padding(FMargin(0.f, Header.MarginTop, 0.f, Header.MarginBottom))
		[
			SNew(SBorder)
			.BorderImage(Rounded(Header.BandColor, 0.f))
			.Padding(0.f)
			[
				Content
			]
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeGroupHeader(const FText& Title, const FText& Count)
{
	const FWB_ToolsHeaderStyle& Header = HeaderSettings(true);
	const FSlateFontInfo HeaderFontInfo = HeaderFont(Header);
	return MakeGroupBand(
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth()
		[
			SNew(SBox)
			.WidthOverride(Header.AccentWidth)
			.Visibility(Header.AccentWidth > 0.f ? EVisibility::Visible : EVisibility::Collapsed)
			[
				SNew(SBorder).BorderImage(Rounded(Header.AccentColor, 0.f))
			]
		]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(FMargin(Header.PaddingH, Header.PaddingV, 0.f, Header.PaddingV))
		[
			SNew(STextBlock)
			.Text(Header.bUpperCase ? FText::FromString(Title.ToString().ToUpper()) : Title)
			.Font(HeaderFontInfo)
			.ColorAndOpacity(Header.TextColor)
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(FMargin(Step() * 2.f, Header.PaddingV, Header.PaddingH, Header.PaddingV))
		[
			SNew(STextBlock)
			.Visibility(Count.IsEmpty() ? EVisibility::Collapsed : EVisibility::Visible)
			.Text(Count)
			.Font(HeaderFontInfo)
			.ColorAndOpacity(Header.CountColor)
		]);
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeGroupHeaderCell(TSharedPtr<SWidget> Content)
{
	const FWB_ToolsHeaderStyle& Header = HeaderSettings(true);
	// Without content, a hidden line of the header font keeps the band as tall as the title of the row.
	const TSharedRef<SWidget> Inner = Content.IsValid()
		? Content.ToSharedRef()
		: StaticCastSharedRef<SWidget>(SNew(STextBlock).Text(FText::FromString(TEXT(" "))).Font(HeaderFont(Header)));
	return MakeGroupBand(
		SNew(SBox)
		.VAlign(VAlign_Center)
		.Padding(FMargin(Header.PaddingH, Header.PaddingV))
		[
			Inner
		]);
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeHeaderLabel(const FText& Label)
{
	return SNew(STextBlock)
		.Text(Label)
		.Font(SmallFont(TEXT("SemiBold")))
		.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary));
}

SHeaderRow::FColumn::FArguments FWB_ToolsStyle::MakeColumn(const FName& ColumnId, const FText& Label, float FillWidth)
{
	return SHeaderRow::Column(ColumnId)
		.DefaultLabel(Label)
		.FillWidth(FillWidth)
		.HeaderContentPadding(CellPadding())
		[
			MakeHeaderLabel(Label)
		];
}

FMargin FWB_ToolsStyle::CellPadding() const
{
	return FMargin(Step() * 2.f, Step());
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeButton(const FText& Label, TAttribute<bool> bEnabled, FOnClicked OnClicked, bool bChosen, TOptional<FLinearColor> TextColor,
	const FText& ToolTip)
{
	const float StepSize = Step();
	TSharedPtr<SButton> Button;
	// Filled once the button exists: the content is built before SAssignNew assigns Button, a direct capture would stay empty (no hover shown).
	const TSharedRef<TWeakPtr<SButton>> ButtonHolder = MakeShared<TWeakPtr<SButton>>();
	TSharedRef<SWidget> Result = SNew(SBox)
		.MinDesiredHeight(Value(&UWB_ToolsStyleProfile::MinClickHeight))
		.ToolTipText(ToolTip)
		[
			SAssignNew(Button, SButton)
			.IsEnabled(bEnabled)
			.ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.OnClicked(OnClicked)
			.ContentPadding(0.f)
			[
				SNew(SBorder)
				.BorderImage_Lambda([this, bChosen, ButtonHolder]()
				{
					// Hovered: lighter fill and an outline in the active color, so the pointer shows which button it is on. Pressed: dark active fill.
					const TSharedPtr<SButton> Pinned = ButtonHolder->Pin();
					const bool bLive = Pinned && Pinned->IsEnabled();
					const bool bPressed = bLive && Pinned->IsPressed();
					const bool bHovered = bLive && Pinned->IsHovered();
					const FLinearColor Fill = bPressed ? Color(&UWB_ToolsStyleProfile::ActiveBackground)
						: bChosen ? Color(&UWB_ToolsStyleProfile::Active)
						: (bHovered ? Color(&UWB_ToolsStyleProfile::ControlBorder) : Color(&UWB_ToolsStyleProfile::SurfaceRaised));
					return Rounded(Fill, Value(&UWB_ToolsStyleProfile::ControlRadius),
						(bHovered || bPressed) ? Color(&UWB_ToolsStyleProfile::Active) : Color(&UWB_ToolsStyleProfile::ControlBorder), bPressed ? 2.f : 1.f);
				})
				.Padding(StepSize * 3.f, StepSize * 1.5f)
				.VAlign(VAlign_Center)
				.HAlign(HAlign_Center)
				[
					SNew(STextBlock)
					.Text(Label)
					.Font(SmallFont(bChosen ? TEXT("SemiBold") : TEXT("Regular")))
					.ColorAndOpacity_Lambda([this, bChosen, TextColor, ButtonHolder]() -> FSlateColor
					{
						// On the dark pressed fill, a chosen button keeps a light text.
						const TSharedPtr<SButton> Pinned = ButtonHolder->Pin();
						const bool bLive = Pinned && Pinned->IsEnabled();
						const bool bPressed = bLive && Pinned->IsPressed();
						return (bChosen && !bPressed) ? Color(&UWB_ToolsStyleProfile::TextOnColor)
							: (Pinned && !Pinned->IsEnabled() ? Color(&UWB_ToolsStyleProfile::TextDim) : TextColor.Get(Color(&UWB_ToolsStyleProfile::TextPrimary)));
					})
				]
			]
		];
	*ButtonHolder = Button;
	return Result;
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeIconButton(const FSlateBrush* Icon, FOnClicked OnClicked, const FText& ToolTip)
{
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), TEXT("SimpleButton"))
		.ToolTipText(ToolTip)
		.ContentPadding(FMargin(Step() * 1.5f, Step() * 0.5f))
		.OnClicked(OnClicked)
		[
			SNew(SImage).Image(Icon).ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeClickable(TSharedRef<SWidget> Content, FOnClicked OnClicked, const FText& ToolTip)
{
	// No border and no padding: the content keeps its own look, the whole of it takes the click.
	return SNew(SButton)
		.ButtonStyle(FAppStyle::Get(), TEXT("NoBorder"))
		.ContentPadding(FMargin(0.f))
		.ToolTipText(ToolTip)
		.Cursor(EMouseCursor::Hand)
		.OnClicked(OnClicked)
		[
			Content
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeStatusLine(TAttribute<FText> Text, TAttribute<EWB_ToolsStatus> Status, bool bWrap)
{
	const float Size = Value(&UWB_ToolsStyleProfile::StateShapeSize);
	return SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, Step() * 0.5f, Step() * 2.f, 0.f)
		[
			SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			.Visibility_Lambda([Status]() { return Status.Get() == EWB_ToolsStatus::Neutral ? EVisibility::Collapsed : EVisibility::Visible; })
			[
				SNew(SBorder).BorderImage_Lambda([this, Status, Size]() { return StatusShape(Status.Get(), Size); })
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			SNew(STextBlock)
			.Text(Text)
			.AutoWrapText(bWrap)
			.Font(BodyFont())
			.ColorAndOpacity_Lambda([this, Status]() -> FSlateColor { return StatusColor(Status.Get()); })
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeStatusBlock(TSharedRef<STextBlock> Text, TAttribute<EWB_ToolsStatus> Status)
{
	const float Size = Value(&UWB_ToolsStyleProfile::StateShapeSize);
	const TWeakPtr<STextBlock> WeakText = Text;
	Text->SetFont(BodyFont());
	Text->SetColorAndOpacity(TAttribute<FSlateColor>::CreateLambda([this, Status]() -> FSlateColor { return StatusColor(Status.Get()); }));
	return SNew(SHorizontalBox)
		.Visibility_Lambda([WeakText]()
		{
			const TSharedPtr<STextBlock> Pinned = WeakText.Pin();
			return Pinned && !Pinned->GetText().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed;
		})
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Top).Padding(0.f, Step() * 0.5f, Step() * 2.f, 0.f)
		[
			SNew(SBox).WidthOverride(Size).HeightOverride(Size)
			.Visibility_Lambda([Status]() { return Status.Get() == EWB_ToolsStatus::Neutral ? EVisibility::Collapsed : EVisibility::Visible; })
			[
				SNew(SBorder).BorderImage_Lambda([this, Status, Size]() { return StatusShape(Status.Get(), Size); })
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center)
		[
			Text
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeEmptyMessage(TAttribute<FText> Text)
{
	return SNew(SBox)
		.Padding(Step() * 4.f)
		.HAlign(HAlign_Center)
		[
			SNew(STextBlock)
			.Text(Text)
			.AutoWrapText(true)
			.Justification(ETextJustify::Center)
			.Font(BodyFont())
			.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary))
		];
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeNumberField(float Value, TFunction<void(float)> OnCommit, int32 Axis, float Width)
{
	// Axis colors of the engine (Details panel Transform fields), so the WB Tools read like the rest of the editor.
	static const FLinearColor AxisColors[] = {
		SNumericEntryBox<float>::RedLabelBackgroundColor,
		SNumericEntryBox<float>::GreenLabelBackgroundColor,
		SNumericEntryBox<float>::BlueLabelBackgroundColor};
	TSharedRef<SNumericEntryBox<float>> Field = SNew(SNumericEntryBox<float>)
		.Font(MonoFont())
		.AllowSpin(false)
		.Value(TOptional<float>(Value))
		.LabelPadding(FMargin(0.f))
		.Label()
		[
			Axis >= 0 && Axis < 3 ? SNumericEntryBox<float>::BuildNarrowColorLabel(AxisColors[Axis]) : SNullWidget::NullWidget
		]
		.OnValueCommitted_Lambda([OnCommit](float NewValue, ETextCommit::Type) { OnCommit(NewValue); });
	return SNew(SBox).WidthOverride(Width > 0.f ? Width : Step() * 22.f)[Field];
}

TSharedRef<STextBlock> FWB_ToolsStyle::MakeSecondaryText(TAttribute<FText> Text, bool bWrap)
{
	return SNew(STextBlock)
		.Text(Text)
		.AutoWrapText(bWrap)
		.Font(SmallFont())
		.ColorAndOpacity(Color(&UWB_ToolsStyleProfile::TextSecondary));
}

TSharedRef<SWidget> FWB_ToolsStyle::MakeActiveFrame(TSharedRef<SWidget> Content, TAttribute<bool> bActive)
{
	const float Stripe = Value(&UWB_ToolsStyleProfile::ActiveStripeWidth);
	return SNew(SBorder)
		.BorderImage_Lambda([this, bActive]() { return Rounded(bActive.Get() ? Color(&UWB_ToolsStyleProfile::ActiveBackground) : FLinearColor::Transparent, 0.f); })
		.Padding(0.f)
		[
			SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth()
			[
				SNew(SImage).Image_Lambda([this, bActive, Stripe]()
				{
					return Solid(bActive.Get() ? Color(&UWB_ToolsStyleProfile::Active) : FLinearColor::Transparent, FVector2D(Stripe, 1.f));
				})
			]
			+ SHorizontalBox::Slot().FillWidth(1.f).VAlign(VAlign_Center).Padding(Step() * 2.f, 0.f, 0.f, 0.f)
			[
				Content
			]
		];
}

// ---- Styles of the native widgets ----

void FWB_ToolsStyle::BuildWidgetStyles()
{
	const FLinearColor Background = Color(&UWB_ToolsStyleProfile::Background);
	const FLinearColor Surface = Color(&UWB_ToolsStyleProfile::Surface);
	const FLinearColor Raised = Color(&UWB_ToolsStyleProfile::SurfaceRaised);
	const FLinearColor Border = Color(&UWB_ToolsStyleProfile::Border);
	const FLinearColor ControlBorder = Color(&UWB_ToolsStyleProfile::ControlBorder);
	const FLinearColor Separator = Color(&UWB_ToolsStyleProfile::RowSeparator);
	const FLinearColor Active = Color(&UWB_ToolsStyleProfile::Active);
	const FLinearColor ActiveBackground = Color(&UWB_ToolsStyleProfile::ActiveBackground);
	const FLinearColor TextPrimary = Color(&UWB_ToolsStyleProfile::TextPrimary);
	const FLinearColor TextSecondary = Color(&UWB_ToolsStyleProfile::TextSecondary);
	const FLinearColor TextDim = Color(&UWB_ToolsStyleProfile::TextDim);
	const float ControlRadius = Value(&UWB_ToolsStyleProfile::ControlRadius);

	// List rows: panel background, every other row on the separator color, hover on the raised surface, selection on the active background.
	RowStyle = FAppStyle::Get().GetWidgetStyle<FTableRowStyle>("TableView.Row");
	RowStyle
		.SetEvenRowBackgroundBrush(*Rounded(Background, 0.f))
		.SetOddRowBackgroundBrush(*Rounded(Separator, 0.f))
		.SetEvenRowBackgroundHoveredBrush(*Rounded(Raised, 0.f))
		.SetOddRowBackgroundHoveredBrush(*Rounded(Raised, 0.f))
		.SetActiveBrush(*Rounded(ActiveBackground, 0.f))
		.SetActiveHoveredBrush(*Rounded(ActiveBackground, 0.f, Active, 1.f))
		.SetInactiveBrush(*Rounded(ActiveBackground, 0.f))
		.SetInactiveHoveredBrush(*Rounded(ActiveBackground, 0.f, Active, 1.f))
		.SetActiveHighlightedBrush(*Rounded(ActiveBackground, 0.f))
		.SetInactiveHighlightedBrush(*Rounded(ActiveBackground, 0.f))
		.SetSelectorFocusedBrush(*Rounded(FLinearColor::Transparent, 0.f, Active, 1.f))
		.SetTextColor(TextPrimary)
		.SetSelectedTextColor(TextPrimary);

	// Column headers: surface of the cards, secondary text, a border line under them.
	FTableColumnHeaderStyle Column = FAppStyle::Get().GetWidgetStyle<FHeaderRowStyle>("TableView.Header").ColumnStyle;
	Column.SetNormalBrush(*Rounded(Surface, 0.f)).SetHoveredBrush(*Rounded(Raised, 0.f));
	HeaderStyle = FAppStyle::Get().GetWidgetStyle<FHeaderRowStyle>("TableView.Header");
	HeaderStyle
		.SetColumnStyle(Column)
		.SetLastColumnStyle(Column)
		.SetBackgroundBrush(*Rounded(Surface, 0.f))
		.SetHorizontalSeparatorBrush(*Rounded(Border, 0.f))
		.SetForegroundColor(TextSecondary);

	// Check boxes: box on the raised surface, check mark in the active color.
	CheckStyle = FAppStyle::Get().GetWidgetStyle<FCheckBoxStyle>("Checkbox");
	FSlateBrush Check = CheckStyle.CheckedImage;
	Check.TintColor = Active;
	FSlateBrush CheckHovered = CheckStyle.CheckedHoveredImage;
	CheckHovered.TintColor = Active;
	FSlateBrush CheckPressed = CheckStyle.CheckedPressedImage;
	CheckPressed.TintColor = Active;
	// Unchecked: an empty outlined box of the check mark's size, so the box is always visible and reads as clickable.
	auto MakeBox = [&Check](const FSlateBrush& Source)
	{
		FSlateBrush Box = Source;
		Box.ImageSize = Check.ImageSize;
		return Box;
	};
	const FSlateBrush Unchecked = MakeBox(*Rounded(Raised, ControlRadius, TextDim, 1.f));
	const FSlateBrush UncheckedHovered = MakeBox(*Rounded(Raised, ControlRadius, Active, 1.f));
	const FSlateBrush UncheckedPressed = MakeBox(*Rounded(ActiveBackground, ControlRadius, Active, 1.f));
	CheckStyle
		.SetUncheckedImage(Unchecked)
		.SetUncheckedHoveredImage(UncheckedHovered)
		.SetUncheckedPressedImage(UncheckedPressed)
		.SetBackgroundImage(*Rounded(Raised, ControlRadius, ControlBorder, 1.f))
		.SetBackgroundHoveredImage(*Rounded(Raised, ControlRadius, Active, 1.f))
		.SetBackgroundPressedImage(*Rounded(ActiveBackground, ControlRadius, Active, 1.f))
		.SetCheckedImage(Check)
		.SetCheckedHoveredImage(CheckHovered)
		.SetCheckedPressedImage(CheckPressed)
		.SetForegroundColor(TextPrimary)
		.SetHoveredForegroundColor(TextPrimary)
		.SetPressedForegroundColor(TextPrimary)
		.SetCheckedForegroundColor(TextPrimary)
		.SetCheckedHoveredForegroundColor(TextPrimary)
		.SetCheckedPressedForegroundColor(TextPrimary);

	// Text fields: raised surface, outline of the controls, active outline when focused.
	TextStyle = FAppStyle::Get().GetWidgetStyle<FEditableTextBoxStyle>("NormalEditableTextBox");
	TextStyle
		.SetBackgroundImageNormal(*Rounded(Raised, ControlRadius, ControlBorder, 1.f))
		.SetBackgroundImageHovered(*Rounded(Raised, ControlRadius, TextDim, 1.f))
		.SetBackgroundImageFocused(*Rounded(Raised, ControlRadius, Active, 1.f))
		.SetBackgroundImageReadOnly(*Rounded(Surface, ControlRadius, Border, 1.f))
		.SetBackgroundColor(FLinearColor::White)
		.SetFont(BodyFont())
		.SetForegroundColor(TextPrimary)
		.SetFocusedForegroundColor(TextPrimary)
		.SetReadOnlyForegroundColor(TextSecondary);

	SearchStyle = FAppStyle::Get().GetWidgetStyle<FSearchBoxStyle>("SearchBox");
	SearchStyle.SetTextBoxStyle(TextStyle).SetActiveFont(BodyFont());
}
