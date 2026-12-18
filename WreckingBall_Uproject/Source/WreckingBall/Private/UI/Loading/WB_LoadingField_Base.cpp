#include "UI/Loading/WB_LoadingField_Base.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Loading/WB_LoadingScreenData.h"

namespace WB_LoadingField
{
	const FName BackgroundColor(TEXT("BackgroundColor"));
	const FName GridColor(TEXT("GridColor"));
	const FName LineColor(TEXT("LineColor"));
	const FName LeftNetColor(TEXT("LeftNetColor"));
	const FName RightNetColor(TEXT("RightNetColor"));
	const FName DrawProgress(TEXT("DrawProgress"));
}

UMaterialInstanceDynamic* UWB_LoadingField_Base::GetFieldMaterial()
{
	if (FieldMaterial || !FieldImage)
	{
		return FieldMaterial;
	}

	FieldMaterial = FieldImage->GetDynamicMaterial();
	if (FieldMaterial)
	{
		if (const UWB_LoadingScreenData* Data = GetLoadingData())
		{
			FieldMaterial->SetVectorParameterValue(WB_LoadingField::BackgroundColor, Data->BlueprintBackground);
			FieldMaterial->SetVectorParameterValue(WB_LoadingField::GridColor, Data->GridColor);
			FieldMaterial->SetVectorParameterValue(WB_LoadingField::LineColor, Data->FieldLineColor);
		}
	}
	return FieldMaterial;
}

void UWB_LoadingField_Base::SetTeams(const FWB_LoadingTeamEntry& LeftTeam, const FWB_LoadingTeamEntry& RightTeam)
{
	if (UMaterialInstanceDynamic* Material = GetFieldMaterial())
	{
		Material->SetVectorParameterValue(WB_LoadingField::LeftNetColor, LeftTeam.Definition.IndicatorColor);
		Material->SetVectorParameterValue(WB_LoadingField::RightNetColor, RightTeam.Definition.IndicatorColor);
	}
	ApplyGoalLabel(LeftGoalChip, LeftGoalText, LeftTeam);
	ApplyGoalLabel(RightGoalChip, RightGoalText, RightTeam);
}

void UWB_LoadingField_Base::ApplyGoalLabel(UBorder* Chip, UTextBlock* Text, const FWB_LoadingTeamEntry& Team) const
{
	if (Chip)
	{
		Chip->SetBrushColor(Team.Definition.IndicatorColor);
	}
	if (Text)
	{
		FFormatNamedArguments Args;
		Args.Add(TEXT("Team"), Team.Definition.DisplayName);
		Text->SetText(FText::Format(GoalFormat, Args));
	}
}

void UWB_LoadingField_Base::PlayDrawAnim()
{
	DrawStartTime = GetRealTime();
	if (UMaterialInstanceDynamic* Material = GetFieldMaterial())
	{
		Material->SetScalarParameterValue(WB_LoadingField::DrawProgress, 0.f);
	}
}

void UWB_LoadingField_Base::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);

	if (DrawStartTime < 0.0)
	{
		return;
	}

	const UWB_LoadingScreenData* Data = GetLoadingData();
	UMaterialInstanceDynamic* Material = GetFieldMaterial();
	if (!Data || !Material)
	{
		DrawStartTime = -1.0;
		return;
	}

	const float Duration = FMath::Max(Data->FieldDrawDuration, KINDA_SMALL_NUMBER);
	const float Alpha = FMath::Clamp(static_cast<float>(GetRealTime() - DrawStartTime) / Duration, 0.f, 1.f);
	const float Eased = 1.f - FMath::Pow(1.f - Alpha, 3.f); // Ease-out (devis section 2.2).
	Material->SetScalarParameterValue(WB_LoadingField::DrawProgress, Eased);
	if (Alpha >= 1.f)
	{
		DrawStartTime = -1.0;
	}
}
