#pragma once

#include "Components/ActorComponent.h"
#include "Item/FarmGearLevels.h"
#include "FarmWeaponInventoryComponent.generated.h"

class UFarmWeaponDefinition;
class UPotatoWalletComponent;

USTRUCT()
struct FFarmOwnedWeapon
{
	GENERATED_BODY()

	UPROPERTY(Transient)
	TObjectPtr<UFarmWeaponDefinition> Stats;

	FFarmGearLevels Levels;
};

UCLASS()
class UFarmWeaponInventoryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool PurchaseOrEquip(UFarmWeaponDefinition& Weapon, UPotatoWalletComponent& Wallet);
	const UFarmWeaponDefinition* EquippedStats() const;
	FFarmUpgradeQuote Quote(EFarmUpgrade Stat) const;
	bool Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet);
	bool Owns(const UFarmWeaponDefinition& Weapon) const { return OwnedWeapons.Contains(&Weapon); }

	UFUNCTION(BlueprintPure, Category = "Weapons")
	UFarmWeaponDefinition* GetEquippedWeapon() const { return EquippedWeapon; }

private:
	UPROPERTY(Transient)
	TMap<TObjectPtr<UFarmWeaponDefinition>, FFarmOwnedWeapon> OwnedWeapons;

	UPROPERTY(Transient)
	TObjectPtr<UFarmWeaponDefinition> EquippedWeapon;
};
