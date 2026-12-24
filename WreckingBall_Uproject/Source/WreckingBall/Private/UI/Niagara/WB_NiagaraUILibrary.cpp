#include "UI/Niagara/WB_NiagaraUILibrary.h"

#include "Components/Widget.h"
#include "NiagaraComponent.h"
#include "UObject/UnrealType.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBNiagaraUI, Log, All);

namespace WB_NiagaraUI
{
	// Name of the protected UPROPERTY that holds the component in UNiagaraUIWidget (NiagaraUIRenderer plugin, UE 5.9).
	static const FName ComponentPropertyName(TEXT("NiagaraComponent"));
}

UNiagaraComponent* UWB_NiagaraUILibrary::GetNiagaraUIComponent(UWidget* NiagaraUIWidget)
{
	if (!NiagaraUIWidget)
	{
		UE_LOG(LogWBNiagaraUI, Warning, TEXT("GetNiagaraUIComponent: no widget given."));
		return nullptr;
	}

	// Read by reflection: the plugin's widget class is not exported, so it can be neither cast to nor subclassed from this module.
	const FObjectProperty* Property = FindFProperty<FObjectProperty>(NiagaraUIWidget->GetClass(), WB_NiagaraUI::ComponentPropertyName);
	if (!Property || !Property->PropertyClass || !Property->PropertyClass->IsChildOf(UNiagaraComponent::StaticClass()))
	{
		UE_LOG(LogWBNiagaraUI, Warning, TEXT("GetNiagaraUIComponent: %s is not a Niagara UI Widget (is the NiagaraUIRenderer plugin enabled?)."), *NiagaraUIWidget->GetName());
		return nullptr;
	}

	UNiagaraComponent* Component = Cast<UNiagaraComponent>(Property->GetObjectPropertyValue_InContainer(NiagaraUIWidget));
	if (!Component)
	{
		UE_LOG(LogWBNiagaraUI, Warning, TEXT("GetNiagaraUIComponent: %s has no component yet (no Niagara System set, or not built on screen)."), *NiagaraUIWidget->GetName());
	}
	return Component;
}

bool UWB_NiagaraUILibrary::RestartNiagaraUIEffect(UWidget* NiagaraUIWidget, int32 Seed)
{
	UNiagaraComponent* Component = GetNiagaraUIComponent(NiagaraUIWidget);
	if (!Component)
	{
		return false;
	}

	// Reinitialize, not Reset: ResetSystem keeps the random streams, so the same seed would not give the same burst.
	Component->SetRandomSeedOffset(Seed);
	Component->ReinitializeSystem();
	return true;
}
