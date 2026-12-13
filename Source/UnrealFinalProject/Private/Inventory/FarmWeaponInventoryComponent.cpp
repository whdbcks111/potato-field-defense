#include "Inventory/FarmWeaponInventoryComponent.h"

#include "Inventory/PotatoWalletComponent.h"
#include "Gameplay/FarmPerks.h"
#include "Engine/World.h"
#include "Item/FarmWeaponDefinition.h"

bool UFarmWeaponInventoryComponent::PurchaseOrEquip(UFarmWeaponDefinition& Weapon, UPotatoWalletComponent& Wallet)
{
	if (EquippedWeapon == &Weapon)
	{
		return false;
	}
	if (!Owns(Weapon))
	{
		if (!Wallet.TryCraft(Weapon))
		{
			return false;
		}
		OwnedWeapons.Add(&Weapon).Stats = DuplicateObject<UFarmWeaponDefinition>(&Weapon, this);
	}
	EquippedWeapon = &Weapon;
	return true;
}

const UFarmWeaponDefinition* UFarmWeaponInventoryComponent::EquippedStats() const
{
	const auto* Item = OwnedWeapons.Find(EquippedWeapon);
	return Item ? Item->Stats.Get() : nullptr;
}

FFarmUpgradeQuote UFarmWeaponInventoryComponent::Quote(EFarmUpgrade Stat) const
{
	const auto* Item = OwnedWeapons.Find(EquippedWeapon);
	return Item ? Item->Levels.Quote(Stat, *EquippedWeapon, *Item->Stats, GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Thrift)) : FFarmUpgradeQuote{};
}

bool UFarmWeaponInventoryComponent::Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet)
{
	auto* Item = OwnedWeapons.Find(EquippedWeapon);
	return Item && Item->Levels.Buy(Stat, *EquippedWeapon, *Item->Stats, Wallet, GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Thrift));
}
