#include "Item/FarmGearLevels.h"

#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"

int32 FFarmGearLevels::GetTotalLevel() const
{
	int32 Total = 0;
	for (const uint8 Level : Levels)
	{
		Total += Level;
	}
	return Total;
}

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
	const EFarmIngredient Kind = Level == 1 ? EFarmIngredient::Sprout : Level == 2 ? EFarmIngredient::Crystal : EFarmIngredient::None;
	const int32 Required = Level == 1 ? 3 : Level == 2 ? 2 : 0;
	const float Tier = FMath::Min(Level + 1, 3);
	switch (Stat)
	{
	case EFarmUpgrade::Power:
		return {Current.Damage, Base.Damage * (1.f + (bTower ? .50f : .70f) * Tier), Cost, Kind, Required};
	case EFarmUpgrade::Speed:
		return {Current.AttackInterval, Base.AttackInterval * (1.f - .1f * Tier), Cost, Kind, Required};
	default:
		return {Current.ProjectileRange, Base.ProjectileRange + (bTower ? 100.f : 150.f) * Tier, Cost, Kind, Required};
	}
}

bool FFarmGearLevels::Buy(EFarmUpgrade Stat, const UFarmWeaponDefinition& Base, UFarmWeaponDefinition& Current,
	UPotatoWalletComponent& Wallet, bool bDiscount)
{
	const auto Offer = Quote(Stat, Base, Current, bDiscount);
	if (Offer.Cost <= 0 || &Base == &Current || !Wallet.TryPay(Offer.Cost, Offer.Ingredient, Offer.Required))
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
