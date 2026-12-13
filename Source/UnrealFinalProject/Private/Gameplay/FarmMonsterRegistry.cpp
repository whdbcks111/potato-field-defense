#include "Gameplay/FarmMonsterRegistry.h"

#include "Gameplay/FarmTurret.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "Item/FarmTurretDefinition.h"

void UFarmMonsterRegistry::RefreshCultivation(const AFarmTurret& ChangedTower) const
{
	const AFarmRaidDirector* Raid = GetDirector();
	if (!Raid || GetWorld()->bIsTearingDown || !ChangedTower.GetOffer().Cultivation.IsActive())
	{
		return;
	}
	for (const auto& Plot : Raid->GetPlots())
	{
		if (Plot.IsValid())
		{
			Plot->RefreshCultivation(Towers);
		}
	}
}

void UFarmMonsterRegistry::AddTower(AFarmTurret& Tower)
{
	Towers.AddUnique(&Tower);
	RefreshCultivation(Tower);
}

void UFarmMonsterRegistry::RemoveTower(AFarmTurret& Tower)
{
	Towers.RemoveSwap(&Tower);
	RefreshCultivation(Tower);
}
