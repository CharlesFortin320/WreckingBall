#include "Player/Feint/WB_PlayerFeintProfile.h"

#include "Grab/WB_GrabTags.h"

UWB_PlayerFeintProfile::UWB_PlayerFeintProfile()
{
	// Starting values of the devis feinte (2026-11-29): small objects ignored in the window, Medium and bigger knock Down and stop the feint.
	FeintImmuneMaxObjectSize = WBTags::Object_Size_Small;
	FeintKnockdownMinObjectSize = WBTags::Object_Size_Medium;
	FeintBlockingMinObjectSize = WBTags::Object_Size_Medium;

	// Ease in-out turn (flat start and end), to calibrate.
	FRichCurve* Rotation = FeintRotationCurve.GetRichCurve();
	const FKeyHandle Start = Rotation->AddKey(0.f, 0.f);
	const FKeyHandle End = Rotation->AddKey(1.f, 1.f);
	Rotation->SetKeyInterpMode(Start, RCIM_Cubic);
	Rotation->SetKeyInterpMode(End, RCIM_Cubic);
	Rotation->SetKeyTangentMode(Start, RCTM_Auto);
	Rotation->SetKeyTangentMode(End, RCTM_Auto);
	Rotation->AutoSetTangents();
}

namespace
{
	float EvalUnitCurve(const FRuntimeFloatCurve& Curve, float Alpha)
	{
		const float Clamped = FMath::Clamp(Alpha, 0.f, 1.f);
		const FRichCurve* Rich = Curve.GetRichCurveConst();
		return (Rich && Rich->GetNumKeys() > 0) ? Rich->Eval(Clamped) : Clamped;
	}
}

float UWB_PlayerFeintProfile::EvaluateRotation(float Alpha) const
{
	return EvalUnitCurve(FeintRotationCurve, Alpha);
}

float UWB_PlayerFeintProfile::EvaluateDistance(float Alpha) const
{
	return EvalUnitCurve(FeintSpeedCurve, Alpha);
}

void UWB_PlayerFeintProfile::PostLoad()
{
	Super::PostLoad();
	RefreshPreview();
}

#if WITH_EDITOR
void UWB_PlayerFeintProfile::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RefreshPreview();
}
#endif

void UWB_PlayerFeintProfile::RefreshPreview()
{
	PreviewFeintSpeed = FeintDuration > UE_KINDA_SMALL_NUMBER ? FeintDistance / FeintDuration : 0.f;
}
