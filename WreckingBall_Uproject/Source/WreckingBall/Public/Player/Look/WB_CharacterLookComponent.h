#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Player/Look/WB_PlayerLook.h"
#include "WB_CharacterLookComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnLookApplied, const FWB_PlayerLook&, Look);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FWB_OnFadeUpdated, float, Opacity);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FWB_OnFadeFinished);

/**
 * Look and fade of a character (devis fondations-hub, D6), on BP_GenericCharacter. Stores nothing: the look comes from the AWB_PlayerState of
 * the player (or bot) that controls the character, which calls ApplyLook whenever the look or the pawn changes. The real dressing of the mesh
 * comes with the Cosmetic station (H7): bind OnLookApplied in the Blueprint until then.
 * Fade (HM-08): StartFadeOut, called by the server, plays on every machine; the opacity goes from 1 to 0, is written to the material parameter
 * FadeParameterName of the meshes of the character, and is broadcast by OnFadeUpdated; at 0 the character is hidden and OnFadeFinished fires.
 */
UCLASS(ClassGroup = (WreckingBall), meta = (BlueprintSpawnableComponent))
class WRECKINGBALL_API UWB_CharacterLookComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UWB_CharacterLookComponent();

	/**
	 * Scalar material parameter that receives the opacity of the fade (1 = visible, 0 = gone) on every mesh of the character.
	 * None: no material parameter is written (OnFadeUpdated still fires, and the character is hidden at the end).
	 */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Look|Fade")
	FName FadeParameterName;

	/** Called when a look was applied to the character (from its PlayerState). The Blueprint dresses the mesh here until H7. */
	UPROPERTY(BlueprintAssignable, Category = "Look")
	FWB_OnLookApplied OnLookApplied;

	/** Called every frame of a fade with the opacity (1 = visible, 0 = gone). */
	UPROPERTY(BlueprintAssignable, Category = "Look|Fade")
	FWB_OnFadeUpdated OnFadeUpdated;

	/** Called when a fade reached 0: the character is hidden. The server removes it then (hub GameMode). */
	UPROPERTY(BlueprintAssignable, Category = "Look|Fade")
	FWB_OnFadeFinished OnFadeFinished;

	/** Applies Look to the character and fires OnLookApplied. Called by AWB_PlayerState; safe to call again with the same look. */
	UFUNCTION(BlueprintCallable, Category = "Look")
	void ApplyLook(const FWB_PlayerLook& Look);

	/** Last look applied to the character (a copy of the PlayerState look, for the Blueprint and the debug). */
	UFUNCTION(BlueprintPure, Category = "Look")
	const FWB_PlayerLook& GetAppliedLook() const { return AppliedLook; }

	/** Server only. Fades the character out over Duration seconds on every machine (HM-08). Duration 0 or less: hidden at once. */
	UFUNCTION(BlueprintCallable, BlueprintAuthorityOnly, Category = "Look|Fade")
	void StartFadeOut(float Duration);

	/** True while a fade is playing. */
	UFUNCTION(BlueprintPure, Category = "Look|Fade")
	bool IsFading() const { return bFading; }

	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

protected:
	virtual void BeginPlay() override;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastStartFadeOut(float Duration);

	/** Writes Opacity to the meshes and fires OnFadeUpdated. */
	void SetFadeOpacity(float Opacity);

	/** Ends the fade: hides the character and fires OnFadeFinished. */
	void FinishFade();

	FWB_PlayerLook AppliedLook;
	bool bFading = false;
	float FadeDuration = 0.f;
	float FadeElapsed = 0.f;
};
