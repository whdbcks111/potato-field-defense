#include "Gameplay/FarmRaidDirector.h"

#include "Audio/FarmSoundManager.h"
#include "Character/FarmMonster.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/FarmPerks.h"
#include "Gameplay/FarmWaveSchedule.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmWeaponDefinition.h"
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

void AFarmRaidDirector::Reward(int32 Amount, FVector Position)
{
	if (Wallet.IsValid())
	{
		Wallet->StoreHarvest(Amount, Position);
	}
}

int32 AFarmRaidDirector::Savings() const
{
	return Wallet.IsValid() ? Wallet->GetPotatoCount() : 0;
}

void AFarmRaidDirector::RollDrop(bool bBoss, bool bElite, const FVector& Position)
{
	if (!Wallet.IsValid() || !bStarted || GetPlantCount() == 0)
	{
		return;
	}
	const float Roll = Drops.FRand();
	if (bBoss || Roll < (bElite ? .38f : .055f))
	{
		Wallet->Collect(EFarmIngredient::Crystal, Position);
	}
	else if (bElite || Roll < .23f)
	{
		Wallet->Collect(EFarmIngredient::Sprout, Position);
	}
}

void AFarmRaidDirector::StartRun(UPotatoWalletComponent& InWallet)
{
	if (!bStarted && HasAuthority())
	{
		Wallet = &InWallet;
		Drops.GenerateNewSeed();
		bStarted = true;
		BeginPreparation();
	}
}

bool AFarmRaidDirector::HasBoss(int32 Number) const
{
	if (Number <= 0 || Number % 10 != 0)
	{
		return false;
	}
	const FFarmWave* Info = WaveInfo(Number);
	return BossClass || (Info && Info->Boss);
}

void AFarmRaidDirector::BeginPreparation()
{
	if (WaveNumber > 0)
	{
		const UFarmPerks* Perks = GetWorld()->GetSubsystem<UFarmPerks>();
		if (Perks->Has(EFarmPerk::Nurse))
		{
			for (const auto& Plot : Plots)
			{
				if (Plot.IsValid())
				{
					Plot->MendSurvivors();
				}
			}
		}
		if (Perks->Has(EFarmPerk::Market))
		{
			Reward(4, GetActorLocation());
		}
	}
	const float Duration = WaveNumber == 0 ? FirstWaveDelay
		: PreparationDuration + (HasBoss(WaveNumber + 1) ? BossPreparationBonus : 0.f);
	if (Duration <= 0.0f)
	{
		BeginWave();
		return;
	}
	bPreparing = true;
	bFinalBattle = false;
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
	const float Duration = FarmWaveSchedule::Duration(WaveNumber, WaveDuration, WaveDurationGrowth);
	PhaseStart = GetWorld()->GetTimeSeconds();
	PhaseEnd = PhaseStart + Duration;
	const int32 Total = FarmWaveSchedule::RegularCount(WaveNumber, ZombieCount) + (IsBossWave() ? 1 : 0);
	FarmWaveSchedule::Build(SpawnTimes, Total, Duration, SpawnInterval, SpawnLocations.Num());
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &AFarmRaidDirector::CheckWaveClear, Duration);
	SpawnNextGroup();
}

void AFarmRaidDirector::SpawnNextGroup()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (bPreparing || Now >= PhaseEnd)
	{
		return;
	}

	// 첫 소환 시각을 기준으로 예약해 프레임 지연이 후반 무리에 누적되지 않도록 한다.
	const double Elapsed = Now - PhaseStart;
	while (SpawnTimes.IsValidIndex(SpawnedCount))
	{
		const double Delay = SpawnTimes[SpawnedCount] - Elapsed;
		if (Delay > 0.001)
		{
			GetWorldTimerManager().SetTimer(SpawnTimer, this, &AFarmRaidDirector::SpawnNextGroup, static_cast<float>(Delay));
			return;
		}
		SpawnMonster();
		++SpawnedCount;
	}
}

void AFarmRaidDirector::CheckWaveClear()
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	// 한 프레임에 마지막 소환과 종료 시각을 모두 지났다면 예약된 무리를 먼저 반영한다.
	while (SpawnedCount < SpawnTimes.Num())
	{
		SpawnMonster();
		++SpawnedCount;
	}
	WaveMonsters.RemoveAllSwap([](const TWeakObjectPtr<AFarmMonster>& Entry)
	{
		const AFarmMonster* Monster = Entry.Get();
		return !Monster || Monster->GetHealth() <= 0.0f;
	});
	RemainingAfterTimeout = WaveMonsters.Num() + (bAwaitingFinalBoss ? 1 : 0);
	if (RemainingAfterTimeout == 0)
	{
		if (GetPlantCount() == 0)
		{
			return;
		}
		if (Season && WaveNumber == Season->Waves.Num() && !bEndless)
		{
			bVictory = true;
			return;
		}
		const FFarmWave* Info = WaveInfo(WaveNumber);
		if (Info && Info->bReward && GetWorld()->GetSubsystem<UFarmPerks>()->Offer(*Season))
		{
			bChoosing = true;
			return;
		}
		BeginPreparation();
		return;
	}
	GetWorldTimerManager().SetTimer(PhaseTimer, this, &AFarmRaidDirector::CheckWaveClear, 0.1f);
}

void AFarmRaidDirector::SpawnMonster()
{
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Position = GetActorTransform().TransformPosition(SpawnLocations[SpawnedCount % SpawnLocations.Num()]);
	const int32 Index = SpawnedCount - (IsBossWave() ? 1 : 0);
	const FFarmWave* Info = WaveInfo(WaveNumber);
	const auto& Order = Info && !Info->Order.IsEmpty() ? Info->Order : MonsterSequence;
	const auto Boss = Info && Info->Boss ? Info->Boss : BossClass;
	TSubclassOf<AFarmMonster> Type = Index < 0 ? Boss : Order[Index % Order.Num()];
	if (!Type || Type->HasAnyClassFlags(CLASS_Abstract))
	{
		Type = MonsterSequence[0];
	}
	if (AFarmMonster* Monster = GetWorld()->SpawnActor<AFarmMonster>(Type, Position, FRotator::ZeroRotator, Spawn))
	{
		WaveMonsters.Add(Monster);
		if (Index < 0 && Season && Season->FinalBoss && WaveNumber == Season->Waves.Num())
		{
			King = Monster;
			bAwaitingFinalBoss = true;
			GetWorldTimerManager().SetTimer(FinalTimer, this, &AFarmRaidDirector::CheckFinalBoss, .15f, true);
		}
		const bool bElite = Index >= 0 && Info && Info->EliteInterval > 0 && (Index + 1) % Info->EliteInterval == 0;
		Monster->SetRank(Index < 0, bElite);
		const float EndlessGrowth = bEndless ? .12f * (WaveNumber - Season->Waves.Num()) : 0.f;
		Monster->StartRaid(Plots, 1.0f + HealthGrowth * (WaveNumber - 1) + EndlessGrowth,
			1.0f + FMath::Min(.35f, .012f * (WaveNumber - 1)));
	}
}

void AFarmRaidDirector::CheckFinalBoss()
{
	if (King.IsValid())
	{
		return;
	}
	const FVector Entrance = GetActorTransform().TransformPosition(SpawnLocations.Last());
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AFarmMonster* Root = GetWorld()->SpawnActor<AFarmMonster>(Season->FinalBoss, Entrance, FRotator::ZeroRotator, Params);
	if (!Root)
	{
		return;
	}
	GetWorldTimerManager().ClearTimer(FinalTimer);
	bAwaitingFinalBoss = false;
	bFinalBattle = true;
	WaveMonsters.Add(Root);
	Root->SetRank(true, false);
	Root->StartRaid(Plots, 1.f + HealthGrowth * (WaveNumber - 1), 1.f);
	auto* Audio = GetWorld()->GetSubsystem<UFarmSoundManager>();
	Audio->Music(TEXT("Roots"));
}

void AFarmRaidDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	GetWorldTimerManager().ClearTimer(PhaseTimer);
	GetWorldTimerManager().ClearTimer(FinalTimer);
	if (UFarmMonsterRegistry* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>())
	{
		Registry->UnregisterDirector(*this);
	}
	Super::EndPlay(EndPlayReason);
}

const FFarmWave* AFarmRaidDirector::WaveInfo(int32 Number) const
{
	if (!Season || Number < 1 || Season->Waves.IsEmpty())
	{
		return nullptr;
	}
	const int32 Count = Season->Waves.Num();
	// 무한 모드에서는 가장 어려운 마지막 열 편성을 반복한다.
	const int32 Cycle = FMath::Min(10, Count);
	const int32 Slot = Number <= Count ? Number - 1 : Count - Cycle + (Number - Count - 1) % Cycle;
	return &Season->Waves[Slot];
}

FText AFarmRaidDirector::GetBossTitle() const
{
	if (bFinalBattle)
	{
		return NSLOCTEXT("Farm", "RootBoss", "덩굴 대왕");
	}
	const FFarmWave* Info = WaveInfo(WaveNumber);
	return Info && IsBossWave() ? Info->Theme : FText::GetEmpty();
}

bool AFarmRaidDirector::TakeGift(int32 Index)
{
	if (!bChoosing || !Season || !GetWorld()->GetSubsystem<UFarmPerks>()->Pick(*Season, Index))
	{
		return false;
	}
	bChoosing = false;
	BeginPreparation();
	return true;
}

bool AFarmRaidDirector::ContinueEndless()
{
	if (!bVictory)
	{
		return false;
	}
	bVictory = false;
	bEndless = true;
	BeginPreparation();
	return true;
}

void AFarmRaidDirector::StrikeArea(FVector Center, float Radius)
{
	for (const auto& Ref : Plots)
	{
		if (UPotatoHarvestComponent* Plot = Ref.Get())
		{
			Plot->DamageArea(Center, Radius);
		}
	}
}
