#include "Gameplay/FarmRaidDirector.h"

#include "Character/FarmSweetPotatoZombie.h"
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
	if (HasAuthority() && ZombieClass && ZombieCount > 0 && !SpawnLocations.IsEmpty() && !Plots.IsEmpty())
	{
		GetWorldTimerManager().SetTimer(SpawnTimer, this, &AFarmRaidDirector::SpawnZombie, SpawnInterval, true, FirstWaveDelay);
	}
}

void AFarmRaidDirector::SpawnZombie()
{
	FActorSpawnParameters Spawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
	const FVector Position = GetActorTransform().TransformPosition(SpawnLocations[SpawnedCount % SpawnLocations.Num()]);
	if (AFarmSweetPotatoZombie* Zombie = GetWorld()->SpawnActor<AFarmSweetPotatoZombie>(ZombieClass, Position, FRotator::ZeroRotator, Spawn))
	{
		Zombie->AssignPlots(Plots);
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
