#pragma once

#include "Components/ActorComponent.h"
#include "PotatoWalletComponent.generated.h"

class UFarmWeaponDefinition;
enum class EFarmIngredient : uint8;

DECLARE_MULTICAST_DELEGATE_ThreeParams(FFarmIngredientChanged, EFarmIngredient, int32, const FVector*);
DECLARE_MULTICAST_DELEGATE_ThreeParams(FPotatoesHarvested, int32, int32, const FVector&);

UCLASS()
class UPotatoWalletComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Potatoes")
	int32 GetPotatoCount() const { return PotatoCount; }

	void StoreHarvest(int32 Amount, const FVector& Position);
	bool TrySpend(int32 Amount);
	bool CanPay(int32 Price, EFarmIngredient Kind, int32 Required) const;
	bool TryPay(int32 Price, EFarmIngredient Kind, int32 Required);
	bool CanCraft(const UFarmWeaponDefinition& Recipe) const;
	bool TryCraft(const UFarmWeaponDefinition& Recipe);
	void Collect(EFarmIngredient Kind, const FVector& Position);
	int32 Count(EFarmIngredient Kind) const { return Materials.FindRef(Kind); }
	FFarmIngredientChanged OnIngredientChanged;
	FPotatoesHarvested OnPotatoesHarvested;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Potatoes")
	int32 PotatoCount = 0;
	TMap<EFarmIngredient, int32> Materials;
};
