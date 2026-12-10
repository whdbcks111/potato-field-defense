#include "Inventory/FarmWeaponInventoryComponent.h"

#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmWeaponDefinition.h"

bool UFarmWeaponInventoryComponent::PurchaseOrEquip(UFarmWeaponDefinition& Weapon, UPotatoWalletComponent& Wallet)
{
	if (EquippedWeapon == &Weapon)
	{
		return false;
	}
	if (!Owns(Weapon))
	{
		if (!Wallet.TrySpend(Weapon.PotatoPrice))
		{
			return false;
		}
		OwnedWeapons.Add(&Weapon);
	}
	EquippedWeapon = &Weapon;
	return true;
}
