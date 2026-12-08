#pragma once

#include "CoreMinimal.h"
#include "Impact/Profile/WB_DestructibleProfile_Base.h"
#include "WB_DestructibleGlassProfile.generated.h"

class UNiagaraSystem;

/**
 * Profile of a destructible glass pane (devis nettoyage-doublons, lot D1).
 * Parent of the Blueprint PDA_DestructibleGlassProfile; same property names as its old Blueprint variables.
 * The default shatter FX is set on the Blueprint class, not in C++.
 */
UCLASS(BlueprintType, meta = (WBCollection = "Collection.Design.Destruction"))
class WRECKINGBALL_API UWB_DestructibleGlassProfile : public UWB_DestructibleProfile_Base
{
	GENERATED_BODY()

public:
	/** Niagara system played once when the glass shatters. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Glass")
	TObjectPtr<UNiagaraSystem> ShatterFX;
};
