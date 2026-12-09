#include "Player/Kick/WB_KickProfile.h"

#include "Curves/CurveFloat.h"
#include "Impact/Profile/WB_DestructibleProfile_Base.h"
#include "Impact/Profile/WB_PhysicsProfile.h"

float UWB_KickProfile::GetStrengthForCharge(float Charge) const
{
	return FMath::Lerp(KickWeakStrength, KickFullStrength, FMath::Clamp(Charge, 0.f, 1.f));
}

float UWB_KickProfile::GetChargeStep(float TickSeconds) const
{
	return KickChargeTime > UE_KINDA_SMALL_NUMBER ? TickSeconds / KickChargeTime : 1.f;
}

void UWB_KickProfile::PostLoad()
{
	Super::PostLoad();
	RefreshPreview();
}

#if WITH_EDITOR
void UWB_KickProfile::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RefreshPreview();
}
#endif

float UWB_KickProfile::ComputeKickSpeed(float Strength, float& OutUncappedSpeed) const
{
	// ThrowPhysicActor: impulse = strength x KickImpulse, capped at MaxKickSpeed x mass; the ball speed is impulse / mass.
	OutUncappedSpeed = PreviewBallMassKg > 0.f ? Strength * PreviewBallKickImpulse / PreviewBallMassKg : 0.f;
	return PreviewBallMaxKickSpeed > 0.f ? FMath::Min(OutUncappedSpeed, PreviewBallMaxKickSpeed) : OutUncappedSpeed;
}

float UWB_KickProfile::ComputeWallDamage(float Speed, float& OutEnergy) const
{
	// Same math as UWB_DestructibleLibrary::ComputeImpactDamage (head-on hit): energy = 0.5 x mass x (speed in m/s)^2, then the wall's curve x the ball's DamageMultiplier.
	OutEnergy = 0.5f * PreviewBallMassKg * FMath::Square(Speed / 100.f);
	const float DamageMultiplier = SimulatedBallPhysics ? static_cast<float>(SimulatedBallPhysics->DamageMultiplier) : 1.f;
	const float MinImpactSpeed = SimulatedBallPhysics ? static_cast<float>(SimulatedBallPhysics->MinImpactSpeed) : 0.f;
	const UCurveFloat* Curve = SimulatedWall ? SimulatedWall->EnergyToDamageCurve.Get() : nullptr;
	if (!Curve || Speed < MinImpactSpeed)
	{
		return 0.f;
	}
	const float Damage = Curve->GetFloatValue(OutEnergy) * DamageMultiplier;
	// The wall refuses a hit under its MinDamagePerHit.
	return Damage >= PreviewWallMinDamage ? Damage : 0.f;
}

int32 UWB_KickProfile::ComputeHits(float Damage) const
{
	if (Damage <= 0.f || PreviewWallHealth <= 0.f)
	{
		return 0;
	}
	const int32 MaxStates = SimulatedBallPhysics ? SimulatedBallPhysics->MaxStatesPerHit : 1;
	if (MaxStates >= 2)
	{
		return FMath::CeilToInt(PreviewWallHealth / Damage);
	}
	// MaxStatesPerHit 1: the first hit on an intact wall leaves at least 1 health.
	return 1 + FMath::CeilToInt(FMath::Max(PreviewWallHealth - Damage, 1.f) / Damage);
}

void UWB_KickProfile::RefreshPreview()
{
	PreviewBallMassKg = PreviewBallKickImpulse = PreviewBallMaxKickSpeed = PreviewMaxLoftAngle = 0.f;
	PreviewWallHealth = PreviewWallMinDamage = 0.f;
	if (SimulatedBallPhysics)
	{
		PreviewBallMassKg = static_cast<float>(SimulatedBallPhysics->MassKg);
		PreviewBallKickImpulse = static_cast<float>(SimulatedBallPhysics->KickImpulse);
		PreviewBallMaxKickSpeed = static_cast<float>(SimulatedBallPhysics->MaxKickSpeed);
		PreviewMaxLoftAngle = static_cast<float>(SimulatedBallPhysics->KickMaxLoftAngle);
	}
	if (SimulatedWall)
	{
		PreviewWallHealth = static_cast<float>(SimulatedWall->MaxHealth);
		PreviewWallMinDamage = static_cast<float>(SimulatedWall->MinDamagePerHit);
	}

	float Uncapped = 0.f;
	PreviewWeakKickSpeed = ComputeKickSpeed(KickWeakStrength, Uncapped);
	PreviewFullKickSpeed = ComputeKickSpeed(KickFullStrength, Uncapped);
	bPreviewFullKickCapped = Uncapped > PreviewFullKickSpeed;

	PreviewWeakDamage = ComputeWallDamage(PreviewWeakKickSpeed, PreviewWeakEnergy);
	PreviewFullDamage = ComputeWallDamage(PreviewFullKickSpeed, PreviewFullEnergy);
	PreviewHitsWeak = ComputeHits(PreviewWeakDamage);
	PreviewHitsFull = ComputeHits(PreviewFullDamage);
}
