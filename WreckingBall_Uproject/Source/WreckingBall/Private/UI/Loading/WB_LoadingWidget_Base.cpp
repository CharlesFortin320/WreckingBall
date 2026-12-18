#include "UI/Loading/WB_LoadingWidget_Base.h"

#include "Components/Image.h"
#include "HAL/PlatformTime.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UI/Loading/WB_LoadingScreenData.h"

const UWB_LoadingScreenData* UWB_LoadingWidget_Base::GetLoadingData() const
{
	return UWB_LoadingScreenData::GetLoadingScreenData();
}

double UWB_LoadingWidget_Base::GetRealTime()
{
	return FPlatformTime::Seconds();
}

void UWB_LoadingWidget_Base::UpdateSpinner(UImage* Spinner)
{
	if (!Spinner || !Spinner->IsVisible())
	{
		return;
	}

	const UWB_LoadingScreenData* Data = GetLoadingData();
	if (!Data)
	{
		return;
	}

	TObjectPtr<UMaterialInstanceDynamic>& Material = SpinnerMaterials.FindOrAdd(Spinner);
	if (!Material)
	{
		Material = Spinner->GetDynamicMaterial();
		if (!Material)
		{
			return;
		}
	}

	const double Turns = GetRealTime() * Data->SpinnerTurnsPerSecond;
	Material->SetScalarParameterValue(SpinnerTurnParameter, static_cast<float>(FMath::Frac(Turns)));
}
