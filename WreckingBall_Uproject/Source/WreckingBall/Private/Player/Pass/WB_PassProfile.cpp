#include "Player/Pass/WB_PassProfile.h"

#include "Impact/Interface/WB_ImpactSourceInterface.h"
#include "Impact/Profile/WB_PhysicsProfile.h"
#include "Player/Charge/WB_ChargeLibrary.h"
#include "GameFramework/Actor.h"

DEFINE_LOG_CATEGORY_STATIC(LogWBPass, Log, All);

namespace
{
	/** Iterations of the lead estimate (travel time <-> aim point). Technical value. */
	constexpr int32 LeadIterations = 3;
}

float UWB_PassProfile::GetPassSpeed(float Distance, float MaxKickSpeed, float SpeedMultiplier) const
{
	// Speed that still leaves PassArrivalSpeed at the receiver after rolling Distance: v0^2 = v1^2 + 2 a d. A charged pass multiplies it.
	float Speed = FMath::Sqrt(FMath::Square(PassArrivalSpeed) + 2.f * PassRollingDeceleration * FMath::Max(Distance, 0.f)) * FMath::Max(SpeedMultiplier, 1.f);
	if (MaxKickSpeed > 0.f)
	{
		Speed = FMath::Clamp(Speed, PassMinShareOfMaxKickSpeed * MaxKickSpeed, MaxKickSpeed);
	}
	return Speed;
}

bool UWB_PassProfile::ComputePassVelocity(FVector BallLocation, FVector ReceiverLocation, FVector ReceiverVelocity, float MaxKickSpeed, FVector& OutVelocity, float SpeedMultiplier) const
{
	BallLocation.Z = 0.f;
	ReceiverLocation.Z = 0.f;
	ReceiverVelocity.Z = 0.f;

	FVector AimPoint = ReceiverLocation;
	float Speed = GetPassSpeed(FVector::Dist(BallLocation, AimPoint), MaxKickSpeed, SpeedMultiplier);

	if (PassAimMode == EWB_PassAimMode::Lead)
	{
		for (int32 i = 0; i < LeadIterations; ++i)
		{
			const float Distance = FVector::Dist(BallLocation, AimPoint);
			// Mean speed of a ball slowing down from Speed to (about) PassArrivalSpeed.
			const float MeanSpeed = FMath::Max((Speed + FMath::Min(PassArrivalSpeed, Speed)) * 0.5f, 1.f);
			const float TravelTime = FMath::Min(Distance / MeanSpeed, PassMaxLeadTime);
			AimPoint = ReceiverLocation + ReceiverVelocity * TravelTime;
			Speed = GetPassSpeed(FVector::Dist(BallLocation, AimPoint), MaxKickSpeed, SpeedMultiplier);
		}
	}

	FVector Direction = AimPoint - BallLocation;
	if (!Direction.Normalize())
	{
		OutVelocity = FVector::ZeroVector;
		return false;
	}
	OutVelocity = Direction * Speed;
	return true;
}

bool UWB_PassProfile::ComputeFreePassVelocity(FVector Direction, float MaxKickSpeed, FVector& OutVelocity, float SpeedMultiplier) const
{
	Direction.Z = 0.f;
	if (!Direction.Normalize())
	{
		OutVelocity = FVector::ZeroVector;
		return false;
	}
	OutVelocity = Direction * GetPassSpeed(FreePassDistance, MaxKickSpeed, SpeedMultiplier);
	return true;
}

float UWB_PassProfile::GetChargeFromHoldTime(float HoldTime) const
{
	return bUseChargedPass ? UWB_ChargeLibrary::GetChargeFromHoldTime(HoldTime, PassChargeMinHoldTime, PassChargeTime) : 0.f;
}

float UWB_PassProfile::GetChargeSpeedMultiplier(float Charge) const
{
	return FMath::Lerp(1.f, PassFullChargeSpeedMultiplier, FMath::Clamp(Charge, 0.f, 1.f));
}

FVector UWB_PassProfile::ApplyPassLoft(FVector FlatVelocity, float Charge) const
{
	if (Charge < PassLoftMinCharge || Charge <= 0.f || PassFullChargeMaxLoftAngle <= 0.f)
	{
		return FlatVelocity;
	}
	// Same lift as the kick (ApplyKickLoft): the speed is kept, part of it goes up.
	const float Angle = FMath::DegreesToRadians(FMath::FRandRange(0.f, PassFullChargeMaxLoftAngle));
	const FVector Flat(FlatVelocity.X, FlatVelocity.Y, 0.f);
	return Flat * FMath::Cos(Angle) + FVector(0.f, 0.f, Flat.Size() * FMath::Sin(Angle));
}

bool UWB_PassProfile::ReadBallMaxKickSpeed(const AActor* Ball, float& OutMaxKickSpeed) const
{
	OutMaxKickSpeed = 0.f;
	const UWB_PhysicsProfile* Profile = IWB_ImpactSourceInterface::GetProfileOf(const_cast<AActor*>(Ball));
	if (!Profile)
	{
		UE_LOG(LogWBPass, Warning, TEXT("%s: %s is not an impact source with a physics profile (UWB_ImpactSourceInterface). Pass refused."), *GetName(), *GetNameSafe(Ball));
		return false;
	}
	OutMaxKickSpeed = static_cast<float>(Profile->MaxKickSpeed);
	return true;
}

void UWB_PassProfile::PostLoad()
{
	Super::PostLoad();
	RefreshPreview();
}

#if WITH_EDITOR
void UWB_PassProfile::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
	Super::PostEditChangeProperty(PropertyChangedEvent);
	RefreshPreview();
}
#endif

void UWB_PassProfile::ComputeTravel(float Speed, float Distance, float& OutTime, float& OutArrivalSpeed) const
{
	OutTime = 0.f;
	OutArrivalSpeed = 0.f;
	if (Speed <= 0.f)
	{
		return;
	}
	if (PassRollingDeceleration <= 0.f)
	{
		OutTime = Distance / Speed;
		OutArrivalSpeed = Speed;
		return;
	}
	// v1^2 = v0^2 - 2 a d; negative: the ball stops before the receiver.
	const float ArrivalSquared = FMath::Square(Speed) - 2.f * PassRollingDeceleration * Distance;
	if (ArrivalSquared < 0.f)
	{
		return;
	}
	OutArrivalSpeed = FMath::Sqrt(ArrivalSquared);
	OutTime = (Speed - OutArrivalSpeed) / PassRollingDeceleration;
}

void UWB_PassProfile::RefreshPreview()
{
	PreviewBallMaxKickSpeed = SimulatedBallPhysics ? static_cast<float>(SimulatedBallPhysics->MaxKickSpeed) : 0.f;

	const float FullMultiplier = bUseChargedPass ? PassFullChargeSpeedMultiplier : 1.f;
	PreviewWeakPassSpeed = GetPassSpeed(SimulatedPassDistance, PreviewBallMaxKickSpeed, 1.f);
	PreviewFullPassSpeed = GetPassSpeed(SimulatedPassDistance, PreviewBallMaxKickSpeed, FullMultiplier);
	bPreviewFullPassCapped = PreviewBallMaxKickSpeed > 0.f && GetPassSpeed(SimulatedPassDistance, 0.f, FullMultiplier) > PreviewBallMaxKickSpeed;
	PreviewWeakFreePassSpeed = GetPassSpeed(FreePassDistance, PreviewBallMaxKickSpeed, 1.f);
	PreviewFullFreePassSpeed = GetPassSpeed(FreePassDistance, PreviewBallMaxKickSpeed, FullMultiplier);

	ComputeTravel(PreviewWeakPassSpeed, SimulatedPassDistance, PreviewWeakTravelTime, PreviewWeakArrivalSpeed);
	ComputeTravel(PreviewFullPassSpeed, SimulatedPassDistance, PreviewFullTravelTime, PreviewFullArrivalSpeed);

	PreviewLoftStartHoldTime = bUseChargedPass ? FMath::Lerp(PassChargeMinHoldTime, PassChargeTime, PassLoftMinCharge) : 0.f;
}
