#include "UI/Kit/WB_UILibrary.h"

#include "CommonActivatableWidget.h"
#include "CommonTextBlock.h"
#include "Widgets/CommonActivatableWidgetContainer.h"
#include "Components/Border.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "UI/Derby/WB_DerbyLayout.h"
#include "UI/Kit/WB_UIPalette.h"
#include "UI/Motion/WB_MotionSet.h"
#include "UI/Motion/WB_UIMotion.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_UILibrary)

DEFINE_LOG_CATEGORY_STATIC(LogWBUI, Log, All);

const UWB_UIPalette* UWB_UILibrary::GetUIPalette()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_UIPalette* Palette = Settings ? Settings->UIPalette.LoadSynchronous() : nullptr;
	if (!Palette)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBUI, Warning, TEXT("No UI palette: set Project Settings > Game > Wrecking Ball UI > UI Palette (DA_UIPalette)."));
		}
	}
	return Palette;
}

const UWB_UIMotion* UWB_UILibrary::GetUIMotion()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_UIMotion* Motion = Settings ? Settings->UIMotion.LoadSynchronous() : nullptr;
	if (!Motion)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBUI, Warning, TEXT("No UI motion: set Project Settings > Game > Wrecking Ball UI > UI Motion (DA_UIMotion_Hub)."));
		}
	}
	return Motion;
}

const UWB_DerbyLayout* UWB_UILibrary::GetDerbyLayout()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_DerbyLayout* Asset = Settings ? Settings->DerbyLayout.LoadSynchronous() : nullptr;
	if (!Asset)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBUI, Warning, TEXT("No Derby Layout: set Project Settings > Game > Wrecking Ball UI > Derby Layout (DA_DerbyLayout_Default)."));
		}
	}
	return Asset;
}

const UWB_MotionSet* UWB_UILibrary::GetMotionSet()
{
	const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
	const UWB_MotionSet* Asset = Settings ? Settings->MotionSet.LoadSynchronous() : nullptr;
	if (!Asset)
	{
		static bool bWarned = false;
		if (!bWarned)
		{
			bWarned = true;
			UE_LOG(LogWBUI, Warning, TEXT("No Motion Set: set Project Settings > Game > Wrecking Ball UI > Motion Set (DA_MotionSet_Default)."));
		}
	}
	return Asset;
}

bool UWB_UILibrary::GetUIColor(FGameplayTag Tag, FLinearColor& OutColor)
{
	const UWB_UIPalette* Palette = GetUIPalette();
	if (!Palette)
	{
		OutColor = FLinearColor(1.f, 0.f, 1.f, 1.f);
		return false;
	}
	if (!Palette->FindColor(Tag, OutColor))
	{
		UE_LOG(LogWBUI, Warning, TEXT("UI palette %s has no color %s: add it to Colors."), *Palette->GetName(), *Tag.ToString());
		return false;
	}
	return true;
}

bool UWB_UILibrary::GetUISurfaceBrush(FGameplayTag Tag, FSlateBrush& OutBrush)
{
	OutBrush = FSlateBrush();
	const UWB_UIPalette* Palette = GetUIPalette();
	if (!Palette)
	{
		return false;
	}
	FWB_UISurface Surface;
	if (!Palette->FindSurface(Tag, Surface))
	{
		UE_LOG(LogWBUI, Warning, TEXT("UI palette %s has no surface %s: add it to Surfaces."), *Palette->GetName(), *Tag.ToString());
		return false;
	}
	OutBrush = Surface.Brush;
	return true;
}

void UWB_UILibrary::SetBorderOutlineColor(UBorder* Target, FLinearColor OutlineColor)
{
	if (!Target)
	{
		return;
	}
	FSlateBrush Brush = Target->Background;
	Brush.OutlineSettings.Color = FSlateColor(OutlineColor);
	Brush.OutlineSettings.bUseBrushTransparency = false;
	Target->SetBrush(Brush);
}

FText UWB_UILibrary::GetNameInitials(const FText& Name)
{
	static const TCHAR* Separators[] = { TEXT(" "), TEXT("_"), TEXT("-"), TEXT(".") };
	const FString NameString = Name.ToString();
	TArray<FString> Words;
	NameString.ParseIntoArray(Words, Separators, UE_ARRAY_COUNT(Separators), true);
	if (Words.IsEmpty())
	{
		return FText::GetEmpty();
	}
	const FString Initials = Words.Num() > 1 ? Words[0].Left(1) + Words[1].Left(1) : Words[0].Left(2);
	return FText::FromString(Initials.ToUpper());
}

FText UWB_UILibrary::TruncateDisplayName(const FText& Name, const FText& Suffix, const FSlateFontInfo& Font, float MaxWidth)
{
	const FString NameString = Name.ToString();
	const FString SuffixString = Suffix.ToString();
	if (!FSlateApplication::IsInitialized() || !Font.HasValidFont())
	{
		return FText::FromString(NameString + SuffixString);
	}
	const TSharedRef<FSlateFontMeasure> Measure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	auto Fits = [&Measure, &Font, MaxWidth](const FString& Text)
	{
		return Measure->Measure(Text, Font).X <= MaxWidth;
	};

	if (Fits(NameString + SuffixString))
	{
		return FText::FromString(NameString + SuffixString);
	}

	// Longest prefix of the name that fits with the ellipsis and the suffix (binary search on the character count).
	const FString Ellipsis(TEXT("…"));
	int32 Low = 0;
	int32 High = NameString.Len();
	while (Low < High)
	{
		const int32 Mid = (Low + High + 1) / 2;
		if (Fits(NameString.Left(Mid).TrimEnd() + Ellipsis + SuffixString))
		{
			Low = Mid;
		}
		else
		{
			High = Mid - 1;
		}
	}
	return FText::FromString(NameString.Left(Low).TrimEnd() + Ellipsis + SuffixString);
}

FSlateFontInfo UWB_UILibrary::GetTextStyleFont(const FWB_TextStyleOptions& Options, const FSlateFontInfo& FallbackFont)
{
	FSlateFontInfo Font = FallbackFont;
	if (const UCommonTextStyle* Style = Options.TextStyle ? GetDefault<UCommonTextStyle>(Options.TextStyle) : nullptr)
	{
		Style->GetFont(Font);
	}
	if (Options.bOverrideOutline)
	{
		Font.OutlineSettings.OutlineSize = FMath::Max(0, Options.OutlineSize);
		Font.OutlineSettings.OutlineColor = Options.OutlineColor;
	}
	return Font;
}

void UWB_UILibrary::ApplyTextStyle(UTextBlock* Target, const FWB_TextStyleOptions& Options, const FSlateFontInfo& FallbackFont, FLinearColor FallbackColor)
{
	if (!Target)
	{
		return;
	}

	FLinearColor Color = FallbackColor;
	FVector2D ShadowOffset = FVector2D::ZeroVector;
	FLinearColor ShadowColor = FLinearColor::Transparent;
	if (const UCommonTextStyle* Style = Options.TextStyle ? GetDefault<UCommonTextStyle>(Options.TextStyle) : nullptr)
	{
		Style->GetColor(Color);
		if (Style->bUsesDropShadow)
		{
			Style->GetShadowOffset(ShadowOffset);
			Style->GetShadowColor(ShadowColor);
		}
	}
	if (Options.bOverrideShadow)
	{
		ShadowOffset = Options.ShadowOffset;
		ShadowColor = Options.ShadowColor;
	}

	Target->SetFont(GetTextStyleFont(Options, FallbackFont));
	Target->SetColorAndOpacity(FSlateColor(Color));
	Target->SetShadowOffset(ShadowOffset);
	Target->SetShadowColorAndOpacity(ShadowColor);
}

bool UWB_UILibrary::GetWidgetRectInPanel(const UWidget* Widget, const UWidget* Panel, FVector2D& OutPosition, FVector2D& OutSize)
{
	OutPosition = FVector2D::ZeroVector;
	OutSize = FVector2D::ZeroVector;
	if (!Widget || !Panel)
	{
		return false;
	}
	const FGeometry& WidgetGeometry = Widget->GetCachedGeometry();
	const FGeometry& PanelGeometry = Panel->GetCachedGeometry();
	if (WidgetGeometry.GetLocalSize().IsNearlyZero() || PanelGeometry.GetLocalSize().IsNearlyZero())
	{
		return false;
	}
	const FVector2D TopLeft = PanelGeometry.AbsoluteToLocal(WidgetGeometry.LocalToAbsolute(FVector2D::ZeroVector));
	const FVector2D BottomRight = PanelGeometry.AbsoluteToLocal(WidgetGeometry.LocalToAbsolute(WidgetGeometry.GetLocalSize()));
	OutPosition = TopLeft;
	OutSize = BottomRight - TopLeft;
	return true;
}

void UWB_UILibrary::BindToDisplayedWidgetChanged(UCommonActivatableWidgetContainerBase* Container, FWB_OnDisplayedWidgetChanged Event)
{
	if (!Container || !Event.IsBound())
	{
		return;
	}

	// One binding per listener: a second Construct must not call the event twice.
	UObject* Listener = Event.GetUObject();
	Container->OnDisplayedWidgetChanged().RemoveAll(Listener);
	Container->OnDisplayedWidgetChanged().AddWeakLambda(Listener, [Event](UCommonActivatableWidget* DisplayedWidget)
	{
		Event.ExecuteIfBound(DisplayedWidget);
	});
}
