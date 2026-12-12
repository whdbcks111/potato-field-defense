#pragma once

#include "Character/FarmMonster.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmMonsterRegistry.generated.h"

/** 해당 월드의 화면 표시 대상만 등록한다. 몬스터를 소유하지 않는다. */
UCLASS()
class UFarmMonsterRegistry : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void Register(AFarmMonster& Monster) { Monsters.AddUnique(&Monster); }
	void Unregister(AFarmMonster& Monster) { Monsters.RemoveSwap(&Monster); }
	const TArray<TWeakObjectPtr<AFarmMonster>>& GetMonsters() const { return Monsters; }

private:
	TArray<TWeakObjectPtr<AFarmMonster>> Monsters;
};
