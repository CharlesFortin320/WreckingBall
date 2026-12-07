#include "Debug/WB_GameSpeedLibrary.h"

#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Kismet/GameplayStatics.h"

float UWB_GameSpeedLibrary::SetGameSpeed(const UObject* WorldContextObject, float Speed)
{
	float Min = 1.f;
	float Max = 1.f;
	float Step = 0.f;
	GetGameSpeedRange(Min, Max, Step);
	const float Applied = FMath::Clamp(Speed, Min, Max);
	UGameplayStatics::SetGlobalTimeDilation(WorldContextObject, Applied);
	return GetGameSpeed(WorldContextObject);
}

float UWB_GameSpeedLibrary::GetGameSpeed(const UObject* WorldContextObject)
{
	return UGameplayStatics::GetGlobalTimeDilation(WorldContextObject);
}

void UWB_GameSpeedLibrary::GetGameSpeedRange(float& OutMin, float& OutMax, float& OutStep)
{
	const UWB_GameSpeedSettings* Settings = GetDefault<UWB_GameSpeedSettings>();
	OutMin = Settings->MinGameSpeed;
	OutMax = FMath::Max(Settings->MaxGameSpeed, OutMin);
	OutStep = Settings->GameSpeedStep;
}

// ---- Console ----

#if !UE_BUILD_SHIPPING
namespace
{
	FAutoConsoleCommandWithWorldAndArgs GGameSpeedCommand(
		TEXT("WB.Debug.GameSpeed"),
		TEXT("Game speed of the match: WB.Debug.GameSpeed <value> (1 normal, 0.5 half speed; limits in Project Settings > Game > WB Debug). No argument: prints the current speed."),
		FConsoleCommandWithWorldAndArgsDelegate::CreateLambda([](const TArray<FString>& Args, UWorld* World)
		{
			if (!World)
			{
				return;
			}
			if (Args.IsEmpty())
			{
				float Min = 1.f;
				float Max = 1.f;
				float Step = 0.f;
				UWB_GameSpeedLibrary::GetGameSpeedRange(Min, Max, Step);
				UE_LOG(LogTemp, Display, TEXT("WB.Debug.GameSpeed: %.2f (limits %.2f to %.2f)."), UWB_GameSpeedLibrary::GetGameSpeed(World), Min, Max);
				return;
			}
			const float Applied = UWB_GameSpeedLibrary::SetGameSpeed(World, FCString::Atof(*Args[0]));
			UE_LOG(LogTemp, Display, TEXT("WB.Debug.GameSpeed: %.2f."), Applied);
		}));
}
#endif
