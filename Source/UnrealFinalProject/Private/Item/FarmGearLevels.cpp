#include "Item/FarmGearLevels.h"

#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"

FFarmUpgradeQuote FFarmGearLevels::Quote(EFarmUpgrade Stat, const UFarmWeaponDefinition& Base,
	const UFarmWeaponDefinition& Current, bool bDiscount) const
{
	if (Stat >= EFarmUpgrade::Count)
	{
		return {};
	}
	const bool bTower = Base.IsA<UFarmTurretDefinition>();
	const int32 Level = Levels[static_cast<uint8>(Stat)];
	const int32 Cost = Level >= 3 ? 0 : (bTower ? 4 + Level * 3 : 6 + Level * 5) - int32(bDiscount);
	const float Tier = FMath::Min(Level + 1, 3);
	switch (Stat)
	{
	case EFarmUpgrade::Power:
		return {Current.Damage, Base.Damage * (1.f + (bTower ? .40f : .70f) * Tier), Cost};
	case EFarmUpgrade::Speed:
		return {Current.AttackInterval, Base.AttackInterval * (1.f - .1f * Tier), Cost};
	default:
		return {Current.ProjectileRange, Base.ProjectileRange + (bTower ? 100.f : 150.f) * Tier, Cost};
	}
}

bool FFarmGearLevels::Buy(EFarmUpgrade Stat, const UFarmWeaponDefinition& Base, UFarmWeaponDefinition& Current,
	UPotatoWalletComponent& Wallet, bool bDiscount)
{
	const auto Offer = Quote(Stat, Base, Current, bDiscount);
	if (Offer.Cost <= 0 || &Base == &Current || !Wallet.TrySpend(Offer.Cost))
	{
		return false;
	}
	++Levels[static_cast<uint8>(Stat)];
	switch (Stat)
	{
	case EFarmUpgrade::Power:
		Current.Damage = Offer.Next;
		break;
	case EFarmUpgrade::Speed:
		Current.AttackInterval = Offer.Next;
		break;
	default:
		Current.ProjectileRange = Offer.Next;
		break;
	}
	return true;
}
