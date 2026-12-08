#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WB_DestructibleHealthInterface.generated.h"

/**
 * Health of a destructible, read by C++ (devis nettoyage-doublons, lot D4: replaces the reads by variable name).
 * Implemented in Blueprint by BP_Destructible_Base (Class Settings > Interfaces). Read it through UWB_DestructibleLibrary::GetDestructibleHealth.
 */
UINTERFACE(BlueprintType, MinimalAPI, meta = (DisplayName = "WB Destructible Health Interface"))
class UWB_DestructibleHealthInterface : public UInterface
{
	GENERATED_BODY()
};

class WRECKINGBALL_API IWB_DestructibleHealthInterface
{
	GENERATED_BODY()

public:
	/** Health left right now. Call it with Execute_GetCurrentHealth from C++. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Destructible|Health", meta = (ReturnDisplayName = "CurrentHealth"))
	float GetCurrentHealth() const;

	/** Health when intact (profile MaxHealth times the health multiplier of this actor). Call it with Execute_GetMaxHealth from C++. */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Destructible|Health", meta = (ReturnDisplayName = "MaxHealth"))
	float GetMaxHealth() const;
};
