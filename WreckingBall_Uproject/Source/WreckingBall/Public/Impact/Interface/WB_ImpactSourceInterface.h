#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "WB_ImpactSourceInterface.generated.h"

class UWB_PhysicsProfile;

/**
 * Impact source (devis nettoyage-doublons, lot D2): an actor that can hit things (ball, physics object, Dashing character).
 * Replaces the Blueprint interface BPI_ImpactSource. Implemented in Blueprint (Class Settings > Interfaces).
 */
UINTERFACE(BlueprintType, MinimalAPI, meta = (DisplayName = "WB Impact Source Interface"))
class UWB_ImpactSourceInterface : public UInterface
{
	GENERATED_BODY()
};

class WRECKINGBALL_API IWB_ImpactSourceInterface
{
	GENERATED_BODY()

public:
	/**
	 * Physics profile of this source: mass, damage multiplier, kick, grab, size... used by the impacts, the grab and the AI.
	 * Call it with Execute_GetPhysicsProfile from C++. Null when the source has none.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Impact|Source", meta = (ReturnDisplayName = "Profile"))
	UWB_PhysicsProfile* GetPhysicsProfile();

	/** True when this source may damage destructibles right now (e.g. a physics object not held, a character while Dashing). */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Impact|Source", meta = (ReturnDisplayName = "CanDamage"))
	bool CanDealImpactDamage();

	/** Physics profile of Actor when it implements the impact source interface, else null. */
	static UWB_PhysicsProfile* GetProfileOf(UObject* Actor);
};
