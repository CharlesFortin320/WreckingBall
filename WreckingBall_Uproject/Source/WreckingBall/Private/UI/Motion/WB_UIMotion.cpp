#include "UI/Motion/WB_UIMotion.h"

#include "Curves/CurveFloat.h"

#include UE_INLINE_GENERATED_CPP_BY_NAME(WB_UIMotion)

float FWB_UITween::Evaluate(float Alpha) const
{
	const float A = FMath::Clamp(Alpha, 0.f, 1.f);
	if (Curve)
	{
		return Curve->GetFloatValue(A);
	}
	switch (Ease)
	{
	case EWB_UIEase::EaseOut:
		return 1.f - FMath::Pow(1.f - A, 3.f);
	case EWB_UIEase::EaseInOut:
		return A < 0.5f ? 4.f * A * A * A : 1.f - FMath::Pow(-2.f * A + 2.f, 3.f) * 0.5f;
	case EWB_UIEase::BackOut:
	{
		const float C1 = Overshoot;
		const float C3 = C1 + 1.f;
		const float T = A - 1.f;
		return 1.f + C3 * T * T * T + C1 * T * T;
	}
	case EWB_UIEase::BounceOut:
	{
		// Standard bounce-out (Penner): constants shape the curve, they are not tuning values.
		constexpr float N1 = 7.5625f;
		constexpr float D1 = 2.75f;
		float T = A;
		if (T < 1.f / D1)
		{
			return N1 * T * T;
		}
		if (T < 2.f / D1)
		{
			T -= 1.5f / D1;
			return N1 * T * T + 0.75f;
		}
		if (T < 2.5f / D1)
		{
			T -= 2.25f / D1;
			return N1 * T * T + 0.9375f;
		}
		T -= 2.625f / D1;
		return N1 * T * T + 0.984375f;
	}
	case EWB_UIEase::Linear:
	default:
		return A;
	}
}
