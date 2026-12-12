#pragma once

#include "Character/FarmMonster.h"
#include "Gameplay/FarmRaidDirector.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmMonsterRegistry.generated.h"

/** 월드별로 웨이브 진행자와 화면에 표시할 몬스터를 등록한다. */
UCLASS()
class UFarmMonsterRegistry : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterDirector(AFarmRaidDirector& Director) { RaidDirector = &Director; }
	void UnregisterDirector(const AFarmRaidDirector& Director)
	{
		if (RaidDirector.Get() == &Director)
		{
			RaidDirector.Reset();
		}
	}
	const AFarmRaidDirector* GetDirector() const { return RaidDirector.Get(); }
	void Register(AFarmMonster& Monster) { Monsters.AddUnique(&Monster); }
	void Unregister(AFarmMonster& Monster) { Monsters.RemoveSwap(&Monster); }
	const TArray<TWeakObjectPtr<AFarmMonster>>& GetMonsters() const { return Monsters; }

private:
	TWeakObjectPtr<AFarmRaidDirector> RaidDirector;
	TArray<TWeakObjectPtr<AFarmMonster>> Monsters;
};
