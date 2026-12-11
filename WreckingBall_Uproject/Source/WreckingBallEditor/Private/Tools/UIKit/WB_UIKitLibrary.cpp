// Fill out your copyright notice in the Description page of Project Settings.

#include "Tools/UIKit/WB_UIKitLibrary.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "CommonButtonBase.h"
#include "CommonTextBlock.h"
#include "Engine/Blueprint.h"
#include "Engine/Font.h"
#include "Engine/FontFace.h"
#include "FileHelpers.h"
#include "Materials/MaterialInstanceConstant.h"
#include "Misc/PackageName.h"
#include "Tools/Framework/WB_ToolIds.h"
#include "Tools/Framework/WB_ToolsEditorUtils.h"
#include "UI/Kit/WB_UIPalette.h"
#include "UObject/Package.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_UIKitLibrary)

#define LOCTEXT_NAMESPACE "WBUIKit"

namespace WBUIKit
{
	// Parameter names of MF_UI_ToyBox (devis main-menu-hub, lot M): technical names, not tuning values.
	const FName ParamFillColor(TEXT("FillColor"));
	const FName ParamOutlineColor(TEXT("OutlineColor"));
	const FName ParamShadowColor(TEXT("ShadowColor"));
	const FName ParamRadius(TEXT("Radius"));
	const FName ParamOutlineWidth(TEXT("OutlineWidth"));
	const FName ParamShadowOffsetY(TEXT("ShadowOffsetY"));

	/** State of one preview or apply pass. */
	struct FContext
	{
		const UWB_UIPalette* Palette = nullptr;
		bool bWrite = false;
		FWB_UIKitReport& Report;
		/** Objects already Modify()'d in this pass, and the packages to save. */
		TSet<UObject*> Touched;
		TArray<UPackage*> Packages;

		explicit FContext(FWB_UIKitReport& InReport) : Report(InReport) {}
	};

	/** The asset a change belongs to: the Blueprint of a class default object, otherwise the object itself. */
	UObject* GetAsset(UObject* Target)
	{
		if (Target && Target->HasAnyFlags(RF_ClassDefaultObject))
		{
			if (UBlueprint* Blueprint = UBlueprint::GetBlueprintFromClass(Target->GetClass()))
			{
				return Blueprint;
			}
		}
		return Target;
	}

	void RecordChange(FContext& C, UObject* Target, const FString& What)
	{
		UObject* Asset = GetAsset(Target);
		C.Report.Changes.Add({ FSoftObjectPath(Asset), What });
		if (C.bWrite && !C.Touched.Contains(Target))
		{
			C.Touched.Add(Target);
			Target->Modify();
			C.Packages.AddUnique(Asset->GetPackage());
		}
	}

	/** Color of Tag in the palette. False (with a warning naming Where) when the tag is set but the palette has no such color. */
	bool FindColor(FContext& C, const FGameplayTag& Tag, const FString& Where, FLinearColor& OutColor)
	{
		if (!Tag.IsValid())
		{
			return false;
		}
		if (!C.Palette->FindColor(Tag, OutColor))
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s: the palette has no color %s (add it to Colors)."), *Where, *Tag.ToString()), FSoftObjectPath(C.Palette));
			return false;
		}
		return true;
	}

	/** Writes a struct property found by name (Struct checks its type), when its value differs. */
	void SetStruct(FContext& C, UObject* Target, FName Name, UScriptStruct* Struct, const void* Value)
	{
		FStructProperty* Property = FindFProperty<FStructProperty>(Target->GetClass(), Name);
		if (!Property || Property->Struct != Struct)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s has no %s property %s (engine change?)."), *Target->GetClass()->GetName(), *Struct->GetName(), *Name.ToString()));
			return;
		}
		void* Current = Property->ContainerPtrToValuePtr<void>(Target);
		if (Property->Identical(Current, Value, PPF_None))
		{
			return;
		}
		RecordChange(C, Target, Name.ToString());
		if (C.bWrite)
		{
			Property->CopyCompleteValue(Current, Value);
		}
	}

	void SetBool(FContext& C, UObject* Target, FName Name, bool bValue)
	{
		FBoolProperty* Property = FindFProperty<FBoolProperty>(Target->GetClass(), Name);
		if (!Property)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s has no bool property %s (engine change?)."), *Target->GetClass()->GetName(), *Name.ToString()));
			return;
		}
		void* Current = Property->ContainerPtrToValuePtr<void>(Target);
		if (Property->GetPropertyValue(Current) == bValue)
		{
			return;
		}
		RecordChange(C, Target, Name.ToString());
		if (C.bWrite)
		{
			Property->SetPropertyValue(Current, bValue);
		}
	}

	/** Writes a TSubclassOf property; an empty soft class leaves it unchanged. */
	void SetClass(FContext& C, UObject* Target, FName Name, const TSoftClassPtr<UCommonTextStyle>& Value, const FString& Where)
	{
		if (Value.IsNull())
		{
			return;
		}
		UClass* NewClass = Value.LoadSynchronous();
		if (!NewClass)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s: text style %s not found."), *Where, *Value.ToString()), FSoftObjectPath(C.Palette));
			return;
		}
		FClassProperty* Property = FindFProperty<FClassProperty>(Target->GetClass(), Name);
		if (!Property)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s has no class property %s (engine change?)."), *Target->GetClass()->GetName(), *Name.ToString()));
			return;
		}
		void* Current = Property->ContainerPtrToValuePtr<void>(Target);
		if (Property->GetObjectPropertyValue(Current) == NewClass)
		{
			return;
		}
		RecordChange(C, Target, Name.ToString());
		if (C.bWrite)
		{
			Property->SetObjectPropertyValue(Current, NewClass);
		}
	}

	void ApplyTextStyle(FContext& C, const FWB_UITextStyleSpec& Spec, int32 Index)
	{
		const FString Where = FString::Printf(TEXT("Text style %d"), Index);
		UClass* Class = Spec.Style.LoadSynchronous();
		if (!Class)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s: style %s not found (set Style in TextStyles)."), *Where, *Spec.Style.ToString()), FSoftObjectPath(C.Palette));
			return;
		}
		UObject* Style = Class->GetDefaultObject();
		const FString StyleWhere = Class->GetName();

		FStructProperty* FontProperty = FindFProperty<FStructProperty>(Class, TEXT("Font"));
		if (FontProperty && FontProperty->Struct == FSlateFontInfo::StaticStruct())
		{
			FSlateFontInfo Font = *FontProperty->ContainerPtrToValuePtr<FSlateFontInfo>(Style);
			if (Spec.Font)
			{
				Font.FontObject = const_cast<UObject*>(Spec.Font.Get());
			}
			else
			{
				C.Report.Result.AddWarning(FString::Printf(TEXT("%s: no Font set, the font of the style is kept."), *StyleWhere), FSoftObjectPath(C.Palette));
			}
			Font.TypefaceFontName = Spec.Typeface;
			Font.Size = Spec.Size;
			Font.OutlineSettings.OutlineSize = Spec.OutlineSize;
			FLinearColor OutlineColor;
			if (FindColor(C, Spec.OutlineColor, StyleWhere, OutlineColor))
			{
				Font.OutlineSettings.OutlineColor = OutlineColor;
			}
			SetStruct(C, Style, TEXT("Font"), FSlateFontInfo::StaticStruct(), &Font);
		}
		else
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s has no Font property (is it a CommonTextStyle?)."), *StyleWhere));
		}

		FLinearColor Color;
		if (FindColor(C, Spec.Color, StyleWhere, Color))
		{
			SetStruct(C, Style, TEXT("Color"), TBaseStructure<FLinearColor>::Get(), &Color);
		}

		const bool bShadow = !Spec.ShadowOffset.IsNearlyZero();
		SetBool(C, Style, TEXT("bUsesDropShadow"), bShadow);
		if (bShadow)
		{
			SetStruct(C, Style, TEXT("ShadowOffset"), TBaseStructure<FVector2D>::Get(), &Spec.ShadowOffset);
			FLinearColor ShadowColor;
			if (FindColor(C, Spec.ShadowColor, StyleWhere, ShadowColor))
			{
				SetStruct(C, Style, TEXT("ShadowColor"), TBaseStructure<FLinearColor>::Get(), &ShadowColor);
			}
		}
	}

	/** Copies the brush of a palette surface into a brush property of a button style. An empty tag leaves it unchanged. */
	void SetSurfaceBrush(FContext& C, UObject* Style, FName Property, const FGameplayTag& Surface, const FString& Where)
	{
		if (!Surface.IsValid())
		{
			return;
		}
		FWB_UISurface Found;
		if (!C.Palette->FindSurface(Surface, Found))
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("%s: the palette has no surface %s (add it to Surfaces)."), *Where, *Surface.ToString()), FSoftObjectPath(C.Palette));
			return;
		}
		SetStruct(C, Style, Property, FSlateBrush::StaticStruct(), &Found.Brush);
	}

	void ApplyButtonStyle(FContext& C, const FWB_UIButtonStyleSpec& Spec, int32 Index)
	{
		UClass* Class = Spec.Style.LoadSynchronous();
		if (!Class)
		{
			C.Report.Result.AddWarning(FString::Printf(TEXT("Button style %d: style %s not found (set Style in ButtonStyles)."), Index, *Spec.Style.ToString()), FSoftObjectPath(C.Palette));
			return;
		}
		UObject* Style = Class->GetDefaultObject();
		const FString Where = Class->GetName();
		SetSurfaceBrush(C, Style, TEXT("NormalBase"), Spec.Normal, Where);
		SetSurfaceBrush(C, Style, TEXT("NormalHovered"), Spec.Focused, Where);
		SetSurfaceBrush(C, Style, TEXT("NormalPressed"), Spec.Pressed, Where);
		SetSurfaceBrush(C, Style, TEXT("Disabled"), Spec.Disabled, Where);
		SetSurfaceBrush(C, Style, TEXT("SelectedBase"), Spec.Selected, Where);
		SetSurfaceBrush(C, Style, TEXT("SelectedHovered"), Spec.Selected, Where);
		SetSurfaceBrush(C, Style, TEXT("SelectedPressed"), Spec.Pressed, Where);
		SetClass(C, Style, TEXT("NormalTextStyle"), Spec.TextStyle, Where);
		SetClass(C, Style, TEXT("NormalHoveredTextStyle"), Spec.FocusedTextStyle, Where);
		SetClass(C, Style, TEXT("SelectedTextStyle"), Spec.SelectedTextStyle, Where);
		SetClass(C, Style, TEXT("SelectedHoveredTextStyle"), Spec.SelectedTextStyle, Where);
		SetClass(C, Style, TEXT("DisabledTextStyle"), Spec.DisabledTextStyle, Where);
	}

	void SetVectorParam(FContext& C, UMaterialInstanceConstant* Instance, FName Name, const FLinearColor& Value)
	{
		FLinearColor Current;
		if (!Instance->GetVectorParameterValue(FHashedMaterialParameterInfo(Name), Current))
		{
			return;	// The material has no such parameter: nothing to drive.
		}
		if (Current.Equals(Value, KINDA_SMALL_NUMBER))
		{
			return;
		}
		RecordChange(C, Instance, Name.ToString());
		if (C.bWrite)
		{
			Instance->SetVectorParameterValueEditorOnly(FMaterialParameterInfo(Name), Value);
		}
	}

	void SetScalarParam(FContext& C, UMaterialInstanceConstant* Instance, FName Name, float Value)
	{
		float Current = 0.f;
		if (!Instance->GetScalarParameterValue(FHashedMaterialParameterInfo(Name), Current))
		{
			return;
		}
		if (FMath::IsNearlyEqual(Current, Value))
		{
			return;
		}
		RecordChange(C, Instance, Name.ToString());
		if (C.bWrite)
		{
			Instance->SetScalarParameterValueEditorOnly(FMaterialParameterInfo(Name), Value);
		}
	}

	/** Pushes the colors and the shape of a surface into its material instance, when the brush uses one. */
	void ApplySurfaceMaterial(FContext& C, const FGameplayTag& Tag, const FWB_UISurface& Surface)
	{
		UMaterialInstanceConstant* Instance = Cast<UMaterialInstanceConstant>(Surface.Brush.GetResourceObject());
		if (!Instance)
		{
			if (Surface.Brush.GetResourceObject())
			{
				C.Report.Result.AddInfo(FString::Printf(TEXT("%s: the brush is not a material instance, its colors are not driven."), *Tag.ToString()), FSoftObjectPath(C.Palette));
			}
			return;
		}
		const FString Where = Tag.ToString();
		const int32 ChangesBefore = C.Report.Changes.Num();
		FLinearColor Color;
		if (FindColor(C, Surface.FillColor, Where, Color))
		{
			SetVectorParam(C, Instance, ParamFillColor, Color);
		}
		if (FindColor(C, Surface.OutlineColor, Where, Color))
		{
			SetVectorParam(C, Instance, ParamOutlineColor, Color);
		}
		if (FindColor(C, Surface.ShadowColor, Where, Color))
		{
			SetVectorParam(C, Instance, ParamShadowColor, Color);
		}
		SetScalarParam(C, Instance, ParamRadius, Surface.Radius);
		SetScalarParam(C, Instance, ParamOutlineWidth, Surface.OutlineWidth);
		SetScalarParam(C, Instance, ParamShadowOffsetY, Surface.ShadowOffsetY);
		if (C.bWrite && C.Report.Changes.Num() > ChangesBefore)
		{
			Instance->PostEditChange();
		}
	}

	FWB_UIKitReport Run(bool bWrite)
	{
		FWB_UIKitReport Report;
		FContext C(Report);
		C.bWrite = bWrite;

		const UWB_UIDeveloperSettings* Settings = GetDefault<UWB_UIDeveloperSettings>();
		C.Palette = Settings ? Settings->UIPalette.LoadSynchronous() : nullptr;
		if (!C.Palette)
		{
			Report.Result.Status = EWB_ToolsStatus::Error;
			Report.Result.Summary = TEXT("No UI palette: set Project Settings > Game > Wrecking Ball UI > UI Palette (DA_UIPalette).");
			return Report;
		}

		TOptional<FScopedToolTransaction> Transaction;
		if (bWrite)
		{
			Transaction.Emplace(WBToolIds::UIPalette, LOCTEXT("Apply", "Apply UI Palette"));
		}

		for (int32 Index = 0; Index < C.Palette->TextStyles.Num(); ++Index)
		{
			ApplyTextStyle(C, C.Palette->TextStyles[Index], Index);
		}
		for (int32 Index = 0; Index < C.Palette->ButtonStyles.Num(); ++Index)
		{
			ApplyButtonStyle(C, C.Palette->ButtonStyles[Index], Index);
		}
		for (const TPair<FGameplayTag, FWB_UISurface>& Pair : C.Palette->Surfaces)
		{
			ApplySurfaceMaterial(C, Pair.Key, Pair.Value);
		}

		const int32 NumAssets = [&Report]()
		{
			TSet<FSoftObjectPath> Assets;
			for (const FWB_UIKitChange& Change : Report.Changes)
			{
				Assets.Add(Change.Asset);
			}
			return Assets.Num();
		}();

		if (!bWrite)
		{
			Report.Result.Summary = Report.Changes.Num() == 0
				? FString::Printf(TEXT("Up to date: %d text style(s), %d button style(s) and %d surface(s) match %s."),
					C.Palette->TextStyles.Num(), C.Palette->ButtonStyles.Num(), C.Palette->Surfaces.Num(), *C.Palette->GetName())
				: FString::Printf(TEXT("%d value(s) in %d asset(s) differ from %s. Apply to write them."), Report.Changes.Num(), NumAssets, *C.Palette->GetName());
			if (Report.Result.Status == EWB_ToolsStatus::Neutral && Report.Changes.Num() == 0)
			{
				Report.Result.Status = EWB_ToolsStatus::Success;
			}
			return Report;
		}

		if (Report.Changes.Num() == 0 && Transaction.IsSet())
		{
			Transaction->Cancel();
		}
		if (C.Packages.Num() > 0 && !UEditorLoadingAndSavingUtils::SavePackages(C.Packages, /*bOnlyDirty=*/false))
		{
			Report.Result.AddError(TEXT("The changed assets could not all be saved: save them by hand."));
		}
		Report.Result.Summary = FString::Printf(TEXT("Applied %s: %d value(s) written in %d asset(s), saved."), *C.Palette->GetName(), Report.Changes.Num(), NumAssets);
		return Report;
	}
}

FWB_UIKitReport UWB_UIKitLibrary::PreviewUIPalette()
{
	return WBUIKit::Run(/*bWrite=*/false);
}

FWB_UIKitReport UWB_UIKitLibrary::ApplyUIPalette()
{
	FWB_UIKitReport Report = WBUIKit::Run(/*bWrite=*/true);
	if (Report.Result.Status == EWB_ToolsStatus::Neutral)
	{
		Report.Result.Status = EWB_ToolsStatus::Success;
	}
	FWB_ToolsEditorUtils::Report(WBToolIds::UIPalette, Report.Result);
	return Report;
}

FWB_ToolResult UWB_UIKitLibrary::CreateCompositeFont(const FString& AssetPath, const TArray<FWB_UIFontTypeface>& Typefaces)
{
	FWB_ToolResult Result;
	auto Finish = [&Result]() -> FWB_ToolResult
	{
		FWB_ToolsEditorUtils::Report(WBToolIds::UIPalette, Result);
		return Result;
	};
	auto Fail = [&Result, &Finish](const FString& Why) -> FWB_ToolResult
	{
		Result.Status = EWB_ToolsStatus::Error;
		Result.Summary = TEXT("Font not created: ") + Why;
		return Finish();
	};

	const FString PackageName = FPackageName::ObjectPathToPackageName(AssetPath);
	const FString AssetName = FPackageName::GetLongPackageAssetName(PackageName);
	if (!FPackageName::IsValidLongPackageName(PackageName) || AssetName.IsEmpty())
	{
		return Fail(FString::Printf(TEXT("%s is not a valid asset path (e.g. /Game/Art/UI/Fonts/Font_UI_Body)."), *AssetPath));
	}
	if (FPackageName::DoesPackageExist(PackageName) || FindPackage(nullptr, *PackageName))
	{
		return Fail(FString::Printf(TEXT("%s already exists (never overwritten)."), *PackageName));
	}
	if (Typefaces.Num() == 0)
	{
		return Fail(TEXT("no typeface given."));
	}
	for (const FWB_UIFontTypeface& Typeface : Typefaces)
	{
		if (Typeface.Name.IsNone() || !Typeface.Face)
		{
			return Fail(TEXT("every typeface needs a Name and a Font Face."));
		}
	}

	UPackage* Package = CreatePackage(*PackageName);
	UFont* Font = NewObject<UFont>(Package, *AssetName, RF_Public | RF_Standalone | RF_Transactional);
	Font->FontCacheType = EFontCacheType::Runtime;
	for (const FWB_UIFontTypeface& Typeface : Typefaces)
	{
		FTypefaceEntry& Entry = Font->GetMutableInternalCompositeFont().DefaultTypeface.Fonts.AddDefaulted_GetRef();
		Entry.Name = Typeface.Name;
		Entry.Font = FFontData(Typeface.Face);
	}
	// Default typeface of the font when a font info names none; text styles always name theirs.
	Font->LegacyFontName = Typefaces[0].Name;
	FAssetRegistryModule::AssetCreated(Font);
	Font->MarkPackageDirty();

	if (!UEditorLoadingAndSavingUtils::SavePackages({ Package }, /*bOnlyDirty=*/false))
	{
		Result.AddError(TEXT("The font could not be saved: save it by hand."), FSoftObjectPath(Font));
	}
	for (const FWB_UIFontTypeface& Typeface : Typefaces)
	{
		Result.AddInfo(FString::Printf(TEXT("%s -> %s"), *Typeface.Name.ToString(), *Typeface.Face->GetName()), FSoftObjectPath(Typeface.Face));
	}
	if (Result.Status == EWB_ToolsStatus::Neutral)
	{
		Result.Status = EWB_ToolsStatus::Success;
	}
	Result.Summary = FString::Printf(TEXT("Created %s (Runtime) with %d typeface(s)."), *AssetName, Typefaces.Num());
	return Finish();
}

#undef LOCTEXT_NAMESPACE
