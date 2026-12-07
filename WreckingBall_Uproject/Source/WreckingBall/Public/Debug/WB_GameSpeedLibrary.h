#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "WB_GameSpeedLibrary.generated.h"

/**
 * Project Settings > Game > WB Debug: limits of the debug game speed (WB.Debug.GameSpeed, AI Inspector slider).
 * The speed of each developer at the start of a Play In Editor is in Editor Preferences > WB Tools.
 */
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "WB Debug"))
class WRECKINGBALL_API UWB_GameSpeedSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	/** Slowest debug game speed (0.25 = a quarter of the normal speed). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Game Speed", meta = (ClampMin = "0.01", ClampMax = "1"))
	float MinGameSpeed = 0.25f;

	/** Fastest debug game speed (3 = three times the normal speed). */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Game Speed", meta = (ClampMin = "1", ClampMax = "20"))
	float MaxGameSpeed = 3.f;

	/** Step of the AI Inspector slider: the speed snaps to a multiple of it. */
	UPROPERTY(Config, EditAnywhere, BlueprintReadOnly, Category = "Game Speed", meta = (ClampMin = "0.01", ClampMax = "1"))
	float GameSpeedStep = 0.05f;

	virtual FName GetContainerName() const override { return TEXT("Project"); }
	virtual FName GetCategoryName() const override { return TEXT("Game"); }
};

/**
 * Debug game speed: the global time dilation of the world (1 = normal speed, 0.5 = half speed), clamped to the limits of UWB_GameSpeedSettings.
 * Console: WB.Debug.GameSpeed <value> (no argument: prints the current speed). Back to 1 with each new Play In Editor (then the developer's default applies).
 */
UCLASS()
class WRECKINGBALL_API UWB_GameSpeedLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	/** Sets the game speed of the world (clamped to Min / Max Game Speed). Returns the speed applied. */
	UFUNCTION(BlueprintCallable, Category = "Debug|GameSpeed", meta = (WorldContext = "WorldContextObject"))
	static float SetGameSpeed(const UObject* WorldContextObject, float Speed);

	/** Current game speed of the world (1 = normal). */
	UFUNCTION(BlueprintPure, Category = "Debug|GameSpeed", meta = (WorldContext = "WorldContextObject"))
	static float GetGameSpeed(const UObject* WorldContextObject);

	/** Limits and slider step of the debug game speed (Project Settings > Game > WB Debug). */
	UFUNCTION(BlueprintPure, Category = "Debug|GameSpeed")
	static void GetGameSpeedRange(float& OutMin, float& OutMax, float& OutStep);
};
