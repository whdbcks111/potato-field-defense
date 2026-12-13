#pragma once

#include "Gameplay/FarmSeason.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmPerks.generated.h"

/** 한 농장을 함께 지키는 동안만 적용하는 보너스. */
UCLASS()
class UFarmPerks : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	bool Has(EFarmPerk Perk) const { return Owned.Contains(Perk); }
	const TArray<EFarmPerk>& GetOwned() const { return Owned; }
	const TArray<int32>& GetChoices() const { return Choices; }
	bool Offer(const UFarmSeason& Season);
	bool Pick(const UFarmSeason& Season, int32 Index);
	float Strength(bool bTower) const;
	float Delay(bool bTower) const;
	bool IsEcho(bool bTower, int32 AttackNumber) const;

private:
	TArray<EFarmPerk> Owned;
	TArray<int32> Choices;
};
