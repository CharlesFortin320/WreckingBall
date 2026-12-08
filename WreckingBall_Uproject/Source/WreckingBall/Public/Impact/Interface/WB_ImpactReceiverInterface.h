#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Impact/WB_ImpactTypes.h"
#include "WB_ImpactReceiverInterface.generated.h"

/**
 * Impact receiver (devis nettoyage-doublons, lot D3): an actor that takes impacts (destructibles, characters).
 * Replaces the Blueprint interface BPI_ImpactReceiver. Implemented in Blueprint (Class Settings > Interfaces).
 */
UINTERFACE(BlueprintType, MinimalAPI, meta = (DisplayName = "WB Impact Receiver Interface"))
class UWB_ImpactReceiverInterface : public UInterface
{
	GENERATED_BODY()
};

class WRECKINGBALL_API IWB_ImpactReceiverInterface
{
	GENERATED_BODY()

public:
	/**
	 * Applies one impact to this receiver (damage, feedback, state). Returns true when the impact was accepted
	 * (above the thresholds, not on cooldown, destruction on). Call it with Execute_ApplyImpact from C++.
	 */
	UFUNCTION(BlueprintNativeEvent, BlueprintCallable, Category = "Impact|Receiver", meta = (ReturnDisplayName = "Accepted"))
	bool ApplyImpact(const FWB_ImpactData& ImpactData);
};
