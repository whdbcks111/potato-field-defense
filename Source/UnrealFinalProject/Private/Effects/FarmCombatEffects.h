#pragma once

#include "Engine/DataAsset.h"
#include "FarmCombatEffects.generated.h"

class UMaterialInterface;

UCLASS(BlueprintType)
class UFarmCombatEffects : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects")
	TObjectPtr<UMaterialInterface> HitFlashMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects")
	TObjectPtr<UMaterialInterface> ParticleMaterial;
};
