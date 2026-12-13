#include "Gameplay/FarmPerks.h"

bool UFarmPerks::Offer(const UFarmSeason& Season)
{
	Choices.Reset();
	TArray<int32> Bag;
	for (int32 Index = 0; Index < Season.Gifts.Num(); ++Index)
	{
		if (!Has(Season.Gifts[Index].Perk))
		{
			Bag.Add(Index);
		}
	}
	while (Choices.Num() < 3 && !Bag.IsEmpty())
	{
		const int32 Draw = FMath::RandHelper(Bag.Num());
		Choices.Add(Bag[Draw]);
		Bag.RemoveAtSwap(Draw);
	}
	return !Choices.IsEmpty();
}

bool UFarmPerks::Pick(const UFarmSeason& Season, int32 Index)
{
	if (!Choices.IsValidIndex(Index) || !Season.Gifts.IsValidIndex(Choices[Index]))
	{
		return false;
	}
	Owned.AddUnique(Season.Gifts[Choices[Index]].Perk);
	Choices.Reset();
	return true;
}

float UFarmPerks::Strength(bool bTower) const
{
	return bTower ? (Has(EFarmPerk::Gears) ? 1.24f : 1.f) : (Has(EFarmPerk::Grip) ? 1.48f : 1.f);
}

float UFarmPerks::Delay(bool bTower) const
{
	return bTower ? (Has(EFarmPerk::Clock) ? .84f : 1.f) : (Has(EFarmPerk::Rhythm) ? .75f : 1.f);
}

bool UFarmPerks::IsEcho(bool bTower, int32 AttackNumber) const
{
	return bTower ? Has(EFarmPerk::Double) && AttackNumber % 4 == 0 : Has(EFarmPerk::Echo) && AttackNumber % 3 == 0;
}
