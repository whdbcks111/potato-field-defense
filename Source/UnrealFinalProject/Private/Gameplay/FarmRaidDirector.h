#pragma once

#include "GameFramework/Actor.h"
#include "TimerManager.h"
#include "Gameplay/FarmSeason.h"
#include "FarmRaidDirector.generated.h"

class AFarmMonster;
class UPotatoHarvestComponent;
class UPotatoWalletComponent;

USTRUCT()
struct FFarmApproach
{
	GENERATED_BODY()

	UPROPERTY(EditInstanceOnly, Category = "Route")
	FText Name;

	// 첫 지점은 갈림길, 끝에서 두 번째는 합류 지점이다.
	UPROPERTY(EditInstanceOnly, Category = "Route")
	TArray<FVector> Waypoints;

	UPROPERTY(EditInstanceOnly, Category = "Route", meta = (ClampMin = "1", Units = "cm", ToolTip = "길 중심선부터 가장자리까지의 거리"))
	float RoadHalfWidth = 195.f;

	bool OverlapsRoad(const FVector& Spawn, const FVector& Position, float Radius) const;

	UPROPERTY(EditInstanceOnly, Category = "Route")
	TArray<TObjectPtr<AActor>> Fence;

	bool bRepaired = false;
};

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
	const TArray<FFarmApproach>& GetApproaches() const { return Approaches; }
	bool RepairFence(int32 Index);
	int32 GetRepairPrice() const { return RepairPrice; }
	UTexture2D* GetFenceIcon() const { return FenceIcon; }
	bool IsClearOfRoads(const FVector& Position, float Radius) const;
	void StrikeArea(FVector Center, float Radius);
	int32 GetPlantCount() const;
	const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& GetPlots() const { return Plots; }
	bool HasStarted() const { return bStarted; }
	float GetFenceYaw() const { return FenceYaw; }
	FVector2D GetFenceHalfSize() const { return FenceHalfSize; }
	bool IsBossWave() const { return !bPreparing && HasBoss(WaveNumber); }
	bool IsPreparing() const { return bPreparing; }
	bool SkipPreparation();
	bool ToggleFastForward();
	bool IsFastForward() const { return bFastForward; }
	void ResetSpeed();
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
	float HealthGrowth = 0.09f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (Tooltip = "유효한 클래스만 순서대로 반복한다. 같은 종류를 여러 번 배치할 수 있다."))
	TArray<TSubclassOf<AFarmMonster>> MonsterSequence;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (Tooltip = "좀비가 공격할 감자밭 액터"))
	TArray<TObjectPtr<AActor>> TargetPlots;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (MakeEditWidget, Tooltip = "울타리 문 안쪽, 밭으로 가는 길과 연결된 출발점"))
	TArray<FVector> SpawnLocations;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (TitleProperty = "Name", ToolTip = "출발점 순서에 맞춘 길목과 지름길 울타리"))
	TArray<FFarmApproach> Approaches;

	UPROPERTY(EditInstanceOnly, Category = "Raid", meta = (ToolTip = "길목 울타리와 포탑이 겹치지 않도록 배치에서 제외할 구간"))
	TArray<TObjectPtr<AActor>> RoadFences;

	UPROPERTY(EditInstanceOnly, Category = "Raid")
	TObjectPtr<UTexture2D> FenceIcon;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (ClampMin = "1", ToolTip = "지름길 한 곳을 보강하는 감자 수"))
	int32 RepairPrice = 8;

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
	float SpawnInterval = 8.0f;

	UPROPERTY(EditAnywhere, Category = "Raid", meta = (ClampMin = "1", DisplayName = "First Wave Monster Count", Tooltip = "첫 웨이브의 일반 몬스터 수"))
	int32 ZombieCount = 15;

	TArray<TWeakObjectPtr<UPotatoHarvestComponent>> Plots;
	TArray<TWeakObjectPtr<AFarmMonster>> WaveMonsters;
	FTimerHandle PhaseTimer;
	FTimerHandle SpawnTimer;
	double PhaseStart = 0.0;
	double PhaseEnd = 0.0;
	int32 WaveNumber = 0;
	bool bFastForward = false;
	bool bPreparing = false;
	bool bStarted = false;
	int32 SpawnedCount = 0;
	TArray<float> SpawnTimes;
	int32 RemainingAfterTimeout = 0;
};
