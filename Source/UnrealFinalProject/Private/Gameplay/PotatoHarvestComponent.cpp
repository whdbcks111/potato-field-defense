#include "Gameplay/PotatoHarvestComponent.h"

#include "Character/FarmPlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/World.h"
#include "Inventory/PotatoWalletComponent.h"

#define LOCTEXT_NAMESPACE "PotatoHarvest"

namespace
{
	constexpr int32 StageCount = 10;
	// M_PP_FarmToon에서 작물의 외곽선에만 사용하는 스텐실 값이다.
	constexpr int32 PotatoOutlineStencil = 17;
}

void UPotatoHarvestComponent::BeginPlay()
{
	Super::BeginPlay();
	AActor* Owner = GetOwner();
	UInstancedStaticMeshComponent* Layout = Owner->FindComponentByClass<UInstancedStaticMeshComponent>();
	if (!Layout || StageMeshes.Num() != StageCount || StageMeshes.Contains(nullptr))
	{
		return;
	}

	TArray<FTransform> PlantTransforms;
	PlantTransforms.Reserve(Layout->GetInstanceCount());
	for (int32 Index = 0; Index < Layout->GetInstanceCount(); ++Index)
	{
		FTransform Transform;
		if (Layout->GetInstanceTransform(Index, Transform, false))
		{
			PlantTransforms.Add(Transform);
		}
	}

	Layout->ClearInstances();
	Layout->SetStaticMesh(StageMeshes[0]);
	StageVisuals.Reserve(StageCount);
	StageVisuals.Add(Layout);
	for (int32 Stage = 1; Stage < StageCount; ++Stage)
	{
		UInstancedStaticMeshComponent* Visual = NewObject<UInstancedStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		Visual->SetupAttachment(Layout);
		Visual->SetMobility(EComponentMobility::Movable);
		Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Visual->SetCanEverAffectNavigation(false);
		Visual->SetStaticMesh(StageMeshes[Stage]);
		Visual->SetCustomDepthStencilValue(PotatoOutlineStencil);
		Visual->SetRenderCustomDepth(true);
		Visual->RegisterComponent();
		StageVisuals.Add(Visual);
	}
	if (RuinedSoilMesh)
	{
		RuinedSoil = NewObject<UInstancedStaticMeshComponent>(Owner, NAME_None, RF_Transient);
		RuinedSoil->SetupAttachment(Layout);
		RuinedSoil->SetMobility(EComponentMobility::Movable);
		RuinedSoil->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		RuinedSoil->SetCanEverAffectNavigation(false);
		RuinedSoil->SetStaticMesh(RuinedSoilMesh);
		RuinedSoil->RegisterComponent();
	}

	Plants.Reserve(PlantTransforms.Num());
	for (const FTransform& Transform : PlantTransforms)
	{
		const FPrimitiveInstanceId VisualId = Layout->AddInstanceById(Transform, false);
		if (!VisualId.IsValid())
		{
			continue;
		}
		UPotatoPlantTarget* Target = NewObject<UPotatoPlantTarget>(Owner, NAME_None, RF_Transient);
		Target->Initialize(*this);
		Target->CropTransform = Transform;
		Target->VisualId = VisualId;
		Target->SetupAttachment(Layout);
		Target->SetRelativeLocation(Transform.GetLocation());
		Target->RegisterComponent();
		Plants.Add(Target);
	}

	GrowingPlants = Plants.Num();
	EnsureGrowthTimer();
}

void UPotatoHarvestComponent::EnsureGrowthTimer()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (GrowingPlants > 0 && GrowthChance > 0.0f && !Timers.IsTimerActive(GrowthTimer))
	{
		Timers.SetTimer(GrowthTimer, this, &UPotatoHarvestComponent::RollGrowth, GetGrowthInterval(), true);
	}
}

void UPotatoHarvestComponent::RollGrowth()
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (UPotatoPlantTarget* Plant : Plants)
	{
		if (Plant->StageIndex == StageCount - 1 || Now < Plant->NextGrowthRollAt
			|| (GrowthChance < 1.0f && FMath::FRand() >= GrowthChance))
		{
			continue;
		}

		const int32 NextStage = Plant->StageIndex + 1;
		if (SetPlantStage(*Plant, NextStage) && NextStage == StageCount - 1)
		{
			--GrowingPlants;
		}
	}
	if (GrowingPlants == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	}
}

bool UPotatoHarvestComponent::SetPlantStage(UPotatoPlantTarget& Plant, int32 NewStageIndex)
{
	UInstancedStaticMeshComponent& CurrentVisual = *StageVisuals[Plant.StageIndex];
	if (!CurrentVisual.IsValidId(Plant.VisualId))
	{
		return false;
	}

	const FPrimitiveInstanceId NewId = StageVisuals[NewStageIndex]->AddInstanceById(Plant.CropTransform, false);
	if (!NewId.IsValid())
	{
		return false;
	}

	CurrentVisual.RemoveInstanceById(Plant.VisualId);
	Plant.VisualId = NewId;
	Plant.StageIndex = NewStageIndex;
	return true;
}

void UPotatoHarvestComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	Super::EndPlay(EndPlayReason);
}

bool UPotatoHarvestComponent::TryHarvest(UPotatoPlantTarget& Target, APlayerController& Player)
{
	if (Target.Plot.Get() != this || !Target.IsAvailable())
	{
		return false;
	}
	UPotatoWalletComponent* Wallet = Player.FindComponentByClass<UPotatoWalletComponent>();
	if (!Wallet || !SetPlantStage(Target, 0))
	{
		return false;
	}

	Target.NextGrowthRollAt = GetWorld()->GetTimeSeconds() + GetGrowthInterval();
	++GrowingPlants;
	EnsureGrowthTimer();
	Wallet->StoreHarvest(FMath::RandRange(1, 3), Target.GetComponentLocation());
	return true;
}

UPotatoPlantTarget* UPotatoHarvestComponent::FindClosestPlant(const FVector& Position) const
{
	UPotatoPlantTarget* Closest = nullptr;
	double ClosestDistance = TNumericLimits<double>::Max();
	for (UPotatoPlantTarget* Plant : Plants)
	{
		const double Candidate = FVector::DistSquared2D(Position, Plant->GetComponentLocation());
		if (Candidate < ClosestDistance)
		{
			ClosestDistance = Candidate;
			Closest = Plant;
		}
	}
	return Closest;
}

bool UPotatoHarvestComponent::DamagePlant(UPotatoPlantTarget& Target)
{
	const int32 Index = Plants.IndexOfByKey(&Target);
	if (Index == INDEX_NONE)
	{
		return false;
	}
	UInstancedStaticMeshComponent& Visual = *StageVisuals[Target.StageIndex];
	if (!Visual.IsValidId(Target.VisualId))
	{
		return false;
	}
	if (--Target.HitsUntilRuined > 0)
	{
		return true;
	}
	if (RuinedSoil)
	{
		RuinedSoil->AddInstanceById(Target.CropTransform, false);
	}
	Visual.RemoveInstanceById(Target.VisualId);
	if (Target.StageIndex < StageCount - 1 && --GrowingPlants == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	}
	Plants.RemoveAtSwap(Index, EAllowShrinking::No);
	Target.DestroyComponent();
	return true;
}

FText UPotatoPlantTarget::GetInteractionText() const
{
	return LOCTEXT("HarvestPotato", "감자 캐기");
}

bool UPotatoPlantTarget::IsAvailable() const
{
	return StageIndex == StageCount - 1 && Plot.IsValid() && IsRegistered();
}

bool UPotatoPlantTarget::TryInteract(APlayerController& Player)
{
	UPotatoHarvestComponent* OwnerPlot = Plot.Get();
	return OwnerPlot && OwnerPlot->TryHarvest(*this, Player);
}

#undef LOCTEXT_NAMESPACE
