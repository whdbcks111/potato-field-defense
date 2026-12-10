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
	if (GrowingPlants > 0 && GrowthChance > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(GrowthTimer, this, &UPotatoHarvestComponent::RollGrowth,
			FMath::Max(0.1f, GrowthInterval), true);
	}
}

void UPotatoHarvestComponent::RollGrowth()
{
	for (UPotatoPlantTarget* Plant : Plants)
	{
		if (Plant->StageIndex == StageCount - 1 || (GrowthChance < 1.0f && FMath::FRand() >= GrowthChance))
		{
			continue;
		}
		UInstancedStaticMeshComponent& CurrentVisual = *StageVisuals[Plant->StageIndex];
		if (!CurrentVisual.IsValidId(Plant->VisualId))
		{
			continue;
		}
		const FPrimitiveInstanceId NextId = StageVisuals[Plant->StageIndex + 1]->AddInstanceById(Plant->CropTransform, false);
		if (!NextId.IsValid())
		{
			continue;
		}
		CurrentVisual.RemoveInstanceById(Plant->VisualId);
		Plant->VisualId = NextId;
		if (++Plant->StageIndex == StageCount - 1)
		{
			--GrowingPlants;
		}
	}
	if (GrowingPlants == 0)
	{
		GetWorld()->GetTimerManager().ClearTimer(GrowthTimer);
	}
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
	const int32 PlantIndex = Plants.IndexOfByKey(&Target);
	UInstancedStaticMeshComponent& Visual = *StageVisuals[Target.StageIndex];
	if (!Wallet || PlantIndex == INDEX_NONE || !Visual.IsValidId(Target.VisualId))
	{
		return false;
	}

	const FVector Position = Target.GetComponentLocation();
	Visual.RemoveInstanceById(Target.VisualId);
	Plants.RemoveAtSwap(PlantIndex, EAllowShrinking::No);
	Target.DestroyComponent();
	Wallet->StoreHarvest(FMath::RandRange(1, 3), Position);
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
