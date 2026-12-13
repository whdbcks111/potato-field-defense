#include "Gameplay/FarmRaidDirector.h"

#include "Audio/FarmSoundManager.h"
#include "Character/FarmMonster.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/PotatoHarvestComponent.h"

AFarmRaidDirector::AFarmRaidDirector()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("RaidOrigin")));
}

void AFarmRaidDirector::BeginPlay()
{
	Super::BeginPlay();
	for (AActor* PlotActor : TargetPlots)
	{
		if (UPotatoHarvestComponent* Plot = IsValid(PlotActor) ? PlotActor->FindComponentByClass<UPotatoHarvestComponent>() : nullptr)
		{
			Plots.AddUnique(Plot);
		}
	}
	if (BossClass && BossClass->HasAnyClassFlags(CLASS_Abstract))
	{
		BossClass = nullptr;
	}
	MonsterSequence.RemoveAll([](const TSubclassOf<AFarmMonster>& Type)
	{
		return !Type || Type->HasAnyClassFlags(CLASS_Abstract);
	});
	if (MonsterSequence.IsEmpty() && ZombieClass && !ZombieClass->HasAnyClassFlags(CLASS_Abstract))
	{
		MonsterSequence.Add(ZombieClass);
	}
	if (HasAuthority() && !MonsterSequence.IsEmpty() && ZombieCount > 0 && !SpawnLocations.IsEmpty() && !Plots.IsEmpty())
	{
		GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->RegisterDirector(*this);
	}
}

int32 AFarmRaidDirector::GetPlantCount() const
{
	int32 Total = 0;
	for (const auto& Plot : Plots)
	{
		if (Plot.IsValid())
		{
			Total += Plot->GetPlantCount();
		}
	}
	return Total;
}

void AFarmRaidDirector::StartRun()
{
	if (!bStarted && HasAuthority())
	{
		bStarted = true;
		BeginPreparation();
	}
}

void AFarmRaidDirector::BeginPreparation()
{
	const float Duration = WaveNumber == 0 ? FirstWaveDelay : PreparationDuration;
	if (Duration <= 0.0f)
	{
		BeginWave();
		return;
	}
	bPreparing = true;
	GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(TEXT("Orchard"));
	UFarmSoundManager::Cue(this, WaveNumber ? TEXT("Ready") : TEXT("Start"));
	PhaseStart = GetWorld()->GetTimeSeconds();
	PhaseEnd = PhaseStart + Duration;
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &AFarmRaidDirector::BeginWave, Duration);
}

void AFarmRaidDirector::BeginWave()
{
	bPreparing = false;
	++WaveNumber;
	GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(IsBossWave() ? TEXT("Royal") : TEXT("Dash"));
	UFarmSoundManager::Cue(this, IsBossWave() ? TEXT("Boss") : TEXT("Wave"));
	SpawnedCount = 0;
	PhaseStart = GetWorld()->GetTimeSeconds();
	PhaseEnd = PhaseStart + WaveDuration;
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &AFarmRaidDirector::CheckWaveClear, WaveDuration);
	// 간격이 길더라도 마지막 몬스터가 웨이브 안에 등장하도록 한다.
	WaveCount = ZombieCount + WaveNumber - 1 + (IsBossWave() ? 1 : 0);
	const float Interval = FMath::Min(SpawnInterval * ZombieCount, WaveDuration) / WaveCount;
	GetWorldTimerManager().SetTimer(SpawnTimer, this, &AFarmRaidDirector::SpawnMonster, Interval, true);
	SpawnMonster();
}

void AFarmRaidDirector::CheckWaveClear()
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	WaveMonsters.RemoveAllSwap([](const TWeakObjectPtr<AFarmMonster>& Entry)
	{
		const AFarmMonster* Monster = Entry.Get();
		return !Monster || Monster->GetHealth() <= 0.0f;
	});
	RemainingAfterTimeout = WaveMonsters.Num();
	if (RemainingAfterTimeout == 0)
	{
		BeginPreparation();
		return;
	}
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &AFarmRaidDirector::CheckWaveClear, 0.1f);
}

void AFarmRaidDirector::SpawnMonster()
{
	if (bPreparing || GetWorld()->GetTimeSeconds() >= PhaseEnd)
	{
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Position = GetActorTransform().TransformPosition(SpawnLocations[SpawnedCount % SpawnLocations.Num()]);
	const int32 Index = SpawnedCount - (IsBossWave() ? 1 : 0);
	const TSubclassOf<AFarmMonster> Type = Index < 0 ? BossClass : MonsterSequence[Index % MonsterSequence.Num()];
	if (AFarmMonster* Monster = GetWorld()->SpawnActor<AFarmMonster>(Type, Position, FRotator::ZeroRotator, Spawn))
	{
		WaveMonsters.Add(Monster);
		UFarmSoundManager::Cue(this, TEXT("Growl"), .28f, Index < 0 ? .65f : 1.f);
		Monster->StartRaid(Plots, 1.0f + HealthGrowth * (WaveNumber - 1),
			1.0f + FMath::Min(.35f, .012f * (WaveNumber - 1)));
	}
	if (++SpawnedCount >= WaveCount)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
	}
}

void AFarmRaidDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	GetWorldTimerManager().ClearTimer(PhaseTimer);
	if (UFarmMonsterRegistry* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>())
	{
		Registry->UnregisterDirector(*this);
	}
	Super::EndPlay(EndPlayReason);
}
