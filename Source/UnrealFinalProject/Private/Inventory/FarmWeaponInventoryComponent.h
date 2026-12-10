#pragma once

#include "Components/ActorComponent.h"
#include "FarmWeaponInventoryComponent.generated.h"

class UFarmWeaponDefinition;
class UPotatoWalletComponent;

UCLASS()
class UFarmWeaponInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool PurchaseOrEquip(UFarmWeaponDefinition& Weapon, UPotatoWalletComponent& Wallet);
	bool Owns(const UFarmWeaponDefinition& Weapon) const { return OwnedWeapons.Contains(&Weapon); }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	UFarmWeaponDefinition* GetEquippedWeapon() const { return EquippedWeapon; }

private:
	UPROPERTY(Transient)
	TArray<TObjectPtr<UFarmWeaponDefinition>> OwnedWeapons;

	UPROPERTY(Transient)
	TObjectPtr<UFarmWeaponDefinition> EquippedWeapon;
};
