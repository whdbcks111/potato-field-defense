#pragma once

#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Gameplay/FarmSeason.h"
#include "FarmRaidDirector.generated.h"

class AFarmMonster;
class UPotatoHarvestComponent;
class UPotatoWalletComponent;

UCLASS()
class AFarmRaidDirector : public AActor
{
	GENERATED_BODY()

public:
	AFarmRaidDirector();

	void StartRun(UPotatoWalletComponent& InWallet);
	void Reward(int32 Amount, FVector Position);
	int32 Savings() const;
	void RollDrop(bool bBoss, bool bElite, const FVector& Position);
	bool IsFinalBattle() const { return bFinalBattle; }
	bool IsVictory() const { return bVictory; }
	bool IsEndless() const { return bEndless; }
	bool IsChoosing() const { return bChoosing; }
	bool TakeGift(int32 Index);
	bool ContinueEndless();
	const UFarmSeason* GetSeason() const { return Season; }
	const FFarmWave* WaveInfo(int32 Number) const;
	FText GetBossTitle() const;
	void StrikeArea(FVector Center, float Radius);
	int32 GetPlantCount() const;
	const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& GetPlots() const { return Plots; }
	bool HasStarted() const { return bStarted; }
	float GetFenceYaw() const { return FenceYaw; }
	FVector2D GetFenceHalfSize() const { return FenceHalfSize; }
	bool IsBossWave() const { return !bPreparing && HasBoss(WaveNumber); }
	bool IsPreparing() const { return bPreparing; }
	int32 GetWaveNumber() const { return WaveNumber; }
	int32 GetRemainingAfterTimeout() const { return RemainingAfterTimeout; }
	double GetPhaseStart() const { return PhaseStart; }
	double GetPhaseEnd() const { return PhaseEnd; }

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditInstanceOnly, Category = "Placement", meta = (Units = "deg", ToolTip = "울타리의 로컬 X축이 바라보는 방향"))
	float FenceYaw = 32.0f;

	UPROPERTY(EditInstanceOnly, Category = "Placement", meta = (Units = "cm", ToolTip = "맵 중심에서 울타리까지의 거리"))
	FVector2D FenceHalfSize = FVector2D(2600.0, 2060.0);

	UPROPERTY(EditAnywhere, Category = "Raid")
	TObjectPtr<UFarmSeason> Season;

	TWeakObjectPtr<UPotatoWalletComponent> Wallet;
	FRandomStream Drops;
	bool bVictory = false;
	bool bEndless = false;
	bool bChoosing = false;
	bool HasBoss(int32 Number) const;
	void BeginPreparation();
	void BeginWave();
	void SpawnNextGroup();
	void SpawnMonster();
	void CheckWaveClear();
	void CheckFinalBoss();
	bool bFinalBattle = false;
	bool bAwaitingFinalBoss = false;
	TWeakObjectPtr<AFarmMonster> King;
	FTimerHandle FinalTimer;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (DisplayName = "Default Monster", Tooltip = "등장 순서가 비어 있을 때 소환하는 기본 몬스터"))
	TSubclassOf<AFarmMonster> ZombieClass;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Tooltip = "10의 배수 웨이브에서 첫 번째로 추가 소환하는 보스"))
	TSubclassOf<AFarmMonster> BossClass;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (ClampMin = "0", Tooltip = "웨이브마다 기본 체력에 더하는 비율"))
	float HealthGrowth = 0.07f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Tooltip = "유효한 클래스만 순서대로 반복한다. 같은 종류를 여러 번 배치할 수 있다."))
	TArray<TSubclassOf<AFarmMonster>> MonsterSequence;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (Tooltip = "좀비가 공격할 감자밭 액터"))
	TArray<TObjectPtr<AActor>> TargetPlots;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (MakeEditWidget, Tooltip = "울타리 문 안쪽, 밭으로 가는 길과 연결된 출발점"))
	TArray<FVector> SpawnLocations;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0"))
	float FirstWaveDelay = 75.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "1", Tooltip = "웨이브 사이에 몬스터가 나오지 않는 시간"))
	float PreparationDuration = 35.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0", Tooltip = "보스가 등장하기 직전의 준비 시간에 더할 초"))
	float BossPreparationBonus = 15.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "1", Tooltip = "첫 웨이브의 소환 제한 시간. 시간이 끝나면 남은 몬스터를 모두 처치해야 다음 준비가 시작된다."))
	float WaveDuration = 45.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0", Tooltip = "30웨이브까지 웨이브마다 늘어나는 시간"))
	float WaveDurationGrowth = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Units = "s", ClampMin = "0.1", Tooltip = "무리가 출발하는 간격의 기준값. 전투 시간 전체에 고르게 나눈다."))
	float SpawnInterval = 4.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (ClampMin = "1", DisplayName = "First Wave Monster Count", Tooltip = "첫 웨이브의 일반 몬스터 수"))
	int32 ZombieCount = 12;

	TArray<TWeakObjectPtr<UPotatoHarvestComponent>> Plots;
	TArray<TWeakObjectPtr<AFarmMonster>> WaveMonsters;
	FTimerHandle PhaseTimer;
	FTimerHandle SpawnTimer;
	double PhaseStart = 0.0;
	double PhaseEnd = 0.0;
	int32 WaveNumber = 0;
	bool bPreparing = false;
	bool bStarted = false;
	int32 SpawnedCount = 0;
	TArray<float> SpawnTimes;
	int32 RemainingAfterTimeout = 0;
};
