#include "Player/Look/WB_CharacterLookComponent.h"

#include "Components/MeshComponent.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Pawn.h"
#include "Session/WB_PlayerState.h"

UWB_CharacterLookComponent::UWB_CharacterLookComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	SetIsReplicatedByDefault(true);
}

void UWB_CharacterLookComponent::BeginPlay()
{
	Super::BeginPlay();

	// The PlayerState may have been set before this component began play: pull its look once.
	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (const AWB_PlayerState* PlayerState = Pawn ? Pawn->GetPlayerState<AWB_PlayerState>() : nullptr)
	{
		ApplyLook(PlayerState->GetLook());
	}
}

void UWB_CharacterLookComponent::ApplyLook(const FWB_PlayerLook& Look)
{
	AppliedLook = Look;
	OnLookApplied.Broadcast(AppliedLook);
}

void UWB_CharacterLookComponent::StartFadeOut(float Duration)
{
	if (GetOwner() && GetOwner()->HasAuthority())
	{
		MulticastStartFadeOut(Duration);
	}
}

void UWB_CharacterLookComponent::MulticastStartFadeOut_Implementation(float Duration)
{
	if (Duration <= 0.f)
	{
		SetFadeOpacity(0.f);
		FinishFade();
		return;
	}
	bFading = true;
	FadeDuration = Duration;
	FadeElapsed = 0.f;
	SetFadeOpacity(1.f);
	SetComponentTickEnabled(true);
}

void UWB_CharacterLookComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	if (!bFading)
	{
		SetComponentTickEnabled(false);
		return;
	}
	FadeElapsed += DeltaTime;
	const float Opacity = 1.f - FMath::Clamp(FadeElapsed / FadeDuration, 0.f, 1.f);
	SetFadeOpacity(Opacity);
	if (Opacity <= 0.f)
	{
		FinishFade();
	}
}

void UWB_CharacterLookComponent::SetFadeOpacity(float Opacity)
{
	if (!FadeParameterName.IsNone())
	{
		if (const AActor* Owner = GetOwner())
		{
			Owner->ForEachComponent<UMeshComponent>(false, [this, Opacity](UMeshComponent* Mesh)
			{
				Mesh->SetScalarParameterValueOnMaterials(FadeParameterName, Opacity);
			});
		}
	}
	OnFadeUpdated.Broadcast(Opacity);
}

void UWB_CharacterLookComponent::FinishFade()
{
	bFading = false;
	SetComponentTickEnabled(false);
	if (AActor* Owner = GetOwner())
	{
		Owner->SetActorHiddenInGame(true);
	}
	OnFadeFinished.Broadcast();
}
