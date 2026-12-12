#pragma once

#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "FarmRaidDirector.generated.h"

class AFarmMonster;
class UPotatoHarvestComponent;

UCLASS()
class AFarmRaidDirector : public AActor
{
	GENERATED_BODY()

public:
	AFarmRaidDirector();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void SpawnMonster();

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (DisplayName = "Default Monster", Tooltip = "등장 순서가 비어 있을 때 소환하는 기본 몬스터"))
	TSubclassOf<AFarmMonster> ZombieClass;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Tooltip = "유효한 클래스만 순서대로 반복한다. 같은 종류를 여러 번 배치할 수 있다."))
	TArray<TSubclassOf<AFarmMonster>> MonsterSequence;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (Tooltip = "좀비가 공격할 감자밭 액터"))
	TArray<TObjectPtr<AActor>> TargetPlots;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (MakeEditWidget, Tooltip = "울타리 문 안쪽, 밭으로 가는 길과 연결된 출발점"))
	TArray<FVector> SpawnLocations;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0"))
	float FirstWaveDelay = 45.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0.1"))
	float SpawnInterval = 4.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (ClampMin = "1", DisplayName = "Monster Count"))
	int32 ZombieCount = 5;

	TArray<TWeakObjectPtr<UPotatoHarvestComponent>> Plots;
	FTimerHandle SpawnTimer;
	int32 SpawnedCount = 0;
};
