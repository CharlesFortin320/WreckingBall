#include "UI/Kit/WB_UILibrary.h"

#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "Rendering/SlateRenderer.h"
#include "UI/Kit/WB_UIPalette.h"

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
