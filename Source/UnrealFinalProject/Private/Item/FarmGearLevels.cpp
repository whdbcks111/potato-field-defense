#include "Item/FarmGearLevels.h"

#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"

TConstArrayView<EFarmUpgrade> FFarmGearLevels::Choices(const UFarmWeaponDefinition& Base)
{
	static constexpr EFarmUpgrade Attack[] = { EFarmUpgrade::Power, EFarmUpgrade::Speed, EFarmUpgrade::Range };
	static constexpr EFarmUpgrade Mill[] = { EFarmUpgrade::Growth, EFarmUpgrade::Income, EFarmUpgrade::Range };
	static constexpr EFarmUpgrade Drum[] = { EFarmUpgrade::Harvest, EFarmUpgrade::Rally, EFarmUpgrade::Range };
	if (Base.IsA<UFarmTurretDefinition>())
	{
		switch (Base.Technique)
		{
		case EFarmTechnique::Income:
			return Mill;
		case EFarmTechnique::Rally:
			return Drum;
		default:
			break;
		}
	}
	return Attack;
}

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
	if (!Choices(Base).Contains(Stat) || Current.GetClass() != Base.GetClass())
	{
		return {};
	}
	const bool bTower = Base.IsA<UFarmTurretDefinition>();
	const int32 Level = Levels[static_cast<uint8>(Stat)];
	const int32 Cost = Level >= 3 ? 0 : (bTower ? 4 + Level * 3 : 6 + Level * 5) - int32(bDiscount);
	const EFarmIngredient Kind = Level == 1 ? EFarmIngredient::Sprout : Level == 2 ? EFarmIngredient::Crystal : EFarmIngredient::None;
	const int32 Required = Level == 1 ? 3 : Level == 2 ? 2 : 0;
	const int32 Tier = FMath::Min(Level + 1, 3);
	if (const auto* Tower = Cast<UFarmTurretDefinition>(&Base))
	{
		const auto& Live = *CastChecked<UFarmTurretDefinition>(&Current);
		switch (Stat)
		{
		case EFarmUpgrade::Growth:
			return {Live.Cultivation.GrowthRate, Tower->Cultivation.GrowthRate + .25f * Tier, Cost, Kind, Required};
		case EFarmUpgrade::Income:
			return {float(Live.IncomePotatoes), float(Tower->IncomePotatoes + Tier), Cost, Kind, Required};
		case EFarmUpgrade::Harvest:
			return {Live.Cultivation.HarvestTimeScale, FMath::Max(.1f, Tower->Cultivation.HarvestTimeScale - .1f * Tier), Cost, Kind, Required};
		case EFarmUpgrade::Rally:
			return {float(Live.RallyReductionPercent), float(Tower->RallyReductionPercent + 4 * Tier), Cost, Kind, Required};
		default:
			break;
		}
	}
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
	case EFarmUpgrade::Growth:
		CastChecked<UFarmTurretDefinition>(&Current)->Cultivation.GrowthRate = Offer.Next;
		break;
	case EFarmUpgrade::Harvest:
		CastChecked<UFarmTurretDefinition>(&Current)->Cultivation.HarvestTimeScale = Offer.Next;
		break;
	case EFarmUpgrade::Income:
		CastChecked<UFarmTurretDefinition>(&Current)->IncomePotatoes = FMath::RoundToInt(Offer.Next);
		break;
	case EFarmUpgrade::Rally:
		CastChecked<UFarmTurretDefinition>(&Current)->RallyReductionPercent = FMath::RoundToInt(Offer.Next);
		break;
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
