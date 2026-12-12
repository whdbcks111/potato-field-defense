#include "Gameplay/FarmRaidDirector.h"

#include "Character/FarmMonster.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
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
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &AFarmRaidDirector::SpawnMonster, SpawnInterval, true, FirstWaveDelay);
	}
}

void AFarmRaidDirector::SpawnMonster()
{
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Position = GetActorTransform().TransformPosition(SpawnLocations[SpawnedCount % SpawnLocations.Num()]);
	const TSubclassOf<AFarmMonster> Type = MonsterSequence[SpawnedCount % MonsterSequence.Num()];
	if (AFarmMonster* Monster = GetWorld()->SpawnActor<AFarmMonster>(Type, Position, FRotator::ZeroRotator, Spawn))
	{
		Monster->AssignPlots(Plots);
	}
	if (++SpawnedCount >= ZombieCount)
	{
		GetWorldTimerManager().ClearTimer(SpawnTimer);
	}
}

void AFarmRaidDirector::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SpawnTimer);
	Super::EndPlay(EndPlayReason);
}
