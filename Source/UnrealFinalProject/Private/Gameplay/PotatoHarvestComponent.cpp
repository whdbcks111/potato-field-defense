#include "Gameplay/PotatoHarvestComponent.h"
#include "Gameplay/FarmPerks.h"
#include "Gameplay/FarmTurret.h"
#include "Item/FarmTurretDefinition.h"

#include "Audio/FarmSoundManager.h"
#include "Character/FarmPlayerController.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/WidgetComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Effects/FarmImpactBurst.h"
#include "Engine/World.h"
#include "Inventory/PotatoWalletComponent.h"
#include "UI/FarmCropHealthBar.h"

#define LOCTEXT_NAMESPACE "PotatoHarvest"

namespace
{
	constexpr int32 StageCount = 10;
	// M_PP_FarmToon에서 작물의 외곽선에만 사용하는 스텐실 값이다.
	constexpr int32 PotatoOutlineStencil = 17;
	constexpr int32 RipePotatoStencil = 18;

	void ApplyPlantOutline(UStaticMeshComponent& Mesh, int32 StageIndex, bool bAlive = true)
	{
		Mesh.SetCustomDepthStencilValue(bAlive && StageIndex == StageCount - 1 ? RipePotatoStencil : PotatoOutlineStencil);
		Mesh.SetRenderCustomDepth(StageIndex != 0);
	}

	constexpr float HealthBarDuration = 2.1f;
	constexpr float HealthBarHeight = 74.0f;
	constexpr float CropBreakVisualDuration = .29f;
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
		ApplyPlantOutline(*Visual, Stage);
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

	PlantingBounds.Init();
	Plants.Reserve(PlantTransforms.Num());
	for (const FTransform& Transform : PlantTransforms)
	{
		const FPrimitiveInstanceId VisualId = StageVisuals.Last()->AddInstanceById(Transform, false);
		if (!VisualId.IsValid())
		{
			continue;
		}
		UPotatoPlantTarget* Target = NewObject<UPotatoPlantTarget>(Owner, NAME_None, RF_Transient);
		Target->Initialize(*this);
		Target->StageIndex = StageCount - 1;
		Target->CropTransform = Transform;
		Target->VisualId = VisualId;
		Target->SetupAttachment(Layout);
		Target->SetRelativeLocation(Transform.GetLocation());
		Target->RegisterComponent();
		Plants.Add(Target);
		PlantingBounds += Transform.GetLocation();
	}

	RefreshGrowthTimer();
}

float UPotatoHarvestComponent::GrowthDelay(const UPotatoPlantTarget& Plant) const
{
	return FMath::Max(.1f, GrowthInterval) / Plant.Cultivation.GrowthRate;
}

void UPotatoHarvestComponent::CollectBeneficiaries(const FFarmCultivation& Bonus,
	TArray<TWeakObjectPtr<UPotatoPlantTarget>>& Out) const
{
	for (UPotatoPlantTarget* Plant : Plants)
	{
		if (Bonus.Improves(Plant->Cultivation))
		{
			Out.Add(Plant);
		}
	}
}

void UPotatoHarvestComponent::RefreshCultivation(const TArray<TWeakObjectPtr<AFarmTurret>>& Towers)
{
	const double Now = GetWorld()->GetTimeSeconds();
	for (UPotatoPlantTarget* Plant : Plants)
	{
		FFarmCultivation Bonus;
		for (const auto& Ref : Towers)
		{
			const AFarmTurret* Tower = Ref.Get();
			if (Tower && Tower->GetOffer().Covers(Tower->GetActorLocation(), Plant->GetComponentLocation()))
			{
				Bonus.Include(Tower->GetOffer().Cultivation);
			}
		}

		// 사거리가 바뀌어도 이미 진행한 성장 시간의 비율을 보존한다.
		if (Plant->StageIndex < StageCount - 1 && Bonus.GrowthRate != Plant->Cultivation.GrowthRate)
		{
			const double Remaining = FMath::Max(0., Plant->NextGrowthRollAt - Now);
			Plant->NextGrowthRollAt = Now + Remaining * Plant->Cultivation.GrowthRate / Bonus.GrowthRate;
		}
		Plant->Cultivation = Bonus;
	}
	RefreshGrowthTimer();
}

void UPotatoHarvestComponent::RefreshGrowthTimer()
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	double Next = TNumericLimits<double>::Max();
	for (const auto& Plant : Plants)
	{
		if (Plant->StageIndex < StageCount - 1)
		{
			Next = FMath::Min(Next, Plant->NextGrowthRollAt);
		}
	}
	if (GrowthChance <= 0.f || Next == TNumericLimits<double>::Max())
	{
		Timers.ClearTimer(GrowthTimer);
		return;
	}
	// 밭마다 가장 일찍 판정할 포기에 맞춰 타이머 하나만 예약한다.
	const float Delay = FMath::Max(.001, Next - GetWorld()->GetTimeSeconds());
	Timers.SetTimer(GrowthTimer, this, &UPotatoHarvestComponent::RollGrowth, Delay, false);
}

void UPotatoHarvestComponent::RollGrowth()
{
	const float Chance = GrowthChance * (GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Rain) ? 1.7f : 1.f);
	const double Now = GetWorld()->GetTimeSeconds();
	for (UPotatoPlantTarget* Plant : Plants)
	{
		if (Plant->StageIndex == StageCount - 1 || Now < Plant->NextGrowthRollAt)
		{
			continue;
		}
		// 실패한 포기도 다음 간격을 온전히 기다린다.
		Plant->NextGrowthRollAt = FMath::Max(Now, Plant->NextGrowthRollAt + GrowthDelay(*Plant));
		if (Chance >= 1.f || FMath::FRand() < Chance)
		{
			SetPlantStage(*Plant, Plant->StageIndex + 1);
		}
	}
	RefreshGrowthTimer();
}

bool UPotatoHarvestComponent::SetPlantStage(UPotatoPlantTarget& Plant, int32 NewStageIndex)
{
	UInstancedStaticMeshComponent& CurrentVisual = *StageVisuals[Plant.StageIndex];
	if (!CurrentVisual.IsValidId(Plant.VisualId))
	{
		return false;
	}

	UInstancedStaticMeshComponent* NextVisual = StageVisuals[NewStageIndex];
	const FPrimitiveInstanceId NewId = NextVisual->AddInstanceById(Plant.GetInstanceTransform(), false);
	if (!NewId.IsValid())
	{
		return false;
	}

	CurrentVisual.RemoveInstanceById(Plant.VisualId);
	Plant.VisualId = NewId;
	Plant.StageIndex = NewStageIndex;
	if (Plant.HitVisual)
	{
		Plant.HitInstance = NextVisual;
		Plant.HitVisual->SetStaticMesh(NextVisual->GetStaticMesh());
		ApplyPlantOutline(*Plant.HitVisual, NewStageIndex);
	}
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

	Target.NextGrowthRollAt = GetWorld()->GetTimeSeconds() + GrowthDelay(Target);
	RefreshGrowthTimer();
	UFarmSoundManager::Cue(this, TEXT("Harvest"));
	const int32 Extra = GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Basket) ? 1 : 0;
	Wallet->StoreHarvest(FMath::RandRange(1, 3) + Extra, Target.GetComponentLocation());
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

// 두둑은 충돌이 없다. 파괴된 포기도 처음 심은 면의 높이와 범위는 유지한다.
double UPotatoHarvestComponent::GroundHeight(const FVector& Position, float Radius) const
{
	if (!PlantingBounds.IsValid || StageVisuals.IsEmpty())
	{
		return Position.Z;
	}
	const FTransform& Layout = StageVisuals[0]->GetComponentTransform();
	const FVector Local = Layout.InverseTransformPosition(Position);
	const FVector Nearest = Layout.TransformPosition(PlantingBounds.GetClosestPointTo(Local));
	constexpr float RowMargin = 100.f;
	return FVector::DistSquared2D(Position, Nearest) <= FMath::Square(Radius + RowMargin)
		? FMath::Max(Nearest.Z + 1.0, Position.Z) : Position.Z;
}

void UPotatoHarvestComponent::MendSurvivors()
{
	for (UPotatoPlantTarget* Plant : Plants)
	{
		if (Plant->HitsUntilRuined < UPotatoPlantTarget::MaxHealth)
		{
			Plant->HitsUntilRuined = UPotatoPlantTarget::MaxHealth;
			ShowPlantHealth(*Plant);
		}
	}
}

void UPotatoHarvestComponent::CollectPlants(TArray<FVector>& Out) const
{
	for (const auto& Plant : Plants)
	{
		Out.Add(Plant->GetComponentLocation());
	}
}

void UPotatoHarvestComponent::DamageArea(FVector Center, float Radius)
{
	// 파괴 시 배열에서 제거되므로 뒤에서부터 판정한다.
	for (int32 Index = Plants.Num() - 1; Index >= 0; --Index)
	{
		UPotatoPlantTarget* Plant = Plants[Index];
		const FVector Delta = Plant->GetComponentLocation() - Center;
		if (Delta.SizeSquared2D() <= FMath::Square(Radius))
		{
			DamagePlant(*Plant, Delta.GetSafeNormal2D());
		}
	}
}

void UPotatoHarvestComponent::ShowPlantHealth(UPotatoPlantTarget& Target) const
{
	if (Target.Plot.Get() == this && Target.IsPlantAlive())
	{
		Target.ShowHealthBar(CropHealthBarClass);
	}
}

bool UPotatoHarvestComponent::DamagePlant(UPotatoPlantTarget& Target, const FVector& Direction)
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
	UFarmSoundManager::Cue(this, TEXT("Impact"), .41f);
	if (!Target.bUsedMulch && GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Mulch))
	{
		Target.bUsedMulch = true;
	}
	else
	{
		--Target.HitsUntilRuined;
	}
	if (CombatEffects && CombatEffects->HitFlashMaterial && GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		Target.StartHitVisual(Visual, CombatEffects->HitFlashMaterial, Direction);
	}
	if (Target.HitsUntilRuined > 0)
	{
		ShowPlantHealth(Target);
		return true;
	}
	if (RuinedSoil)
	{
		RuinedSoil->AddInstanceById(Target.CropTransform, false);
	}
	Visual.RemoveInstanceById(Target.VisualId);
	Target.VisualId = FPrimitiveInstanceId();
	Plants.RemoveAtSwap(Index, EAllowShrinking::No);
	RefreshGrowthTimer();
	AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, EFarmImpactKind::CropBreak, Target.GetComponentLocation() + FVector(0, 0, 12));
	UFarmSoundManager::Cue(this, TEXT("Wilt"));
	Target.FinishDestruction(CropHealthBarClass);
	return true;
}

UPotatoPlantTarget::UPotatoPlantTarget()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

FTransform UPotatoPlantTarget::GetInstanceTransform() const
{
	FTransform Transform = CropTransform;
	if (HitVisual)
	{
		Transform.SetScale3D(FVector::ZeroVector);
	}
	return Transform;
}

void UPotatoPlantTarget::StartHitVisual(UInstancedStaticMeshComponent& Instance, UMaterialInterface* FlashMaterial,
	const FVector& Direction)
{
	if (!HitVisual)
	{
		HitVisual = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
		HitVisual->SetupAttachment(GetAttachParent());
		HitVisual->SetMobility(EComponentMobility::Movable);
		HitVisual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HitVisual->SetCanEverAffectNavigation(false);
		HitVisual->SetStaticMesh(Instance.GetStaticMesh());

		HitVisual->SetRelativeTransform(CropTransform);
		HitVisual->RegisterComponent();
		HitInstance = &Instance;
		Instance.UpdateInstanceTransformById(VisualId, GetInstanceTransform(), false, true);
	}

	ApplyPlantOutline(*HitVisual, StageIndex, HitsUntilRuined > 0);
	HitDirection = GetAttachParent()->GetComponentTransform().InverseTransformVectorNoScale(Direction).GetSafeNormal2D();
	HitElapsed = 0.0f;
	HitFlash.Start(*HitVisual, FlashMaterial);
	SetComponentTickEnabled(true);
}

void UPotatoPlantTarget::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	HitElapsed += DeltaTime;
	const float Duration = HitsUntilRuined > 0 ? FFarmHitFlash::Duration : CropBreakVisualDuration;
	if (HitElapsed >= Duration)
	{
		const bool bBroken = HitsUntilRuined == 0;
		RemoveHitVisual(!bBroken);
		if (bBroken)
		{
			DestroyComponent();
		}
		return;
	}

	HitFlash.Update(DeltaTime);
	const float Alpha = HitElapsed / Duration;
	const float Recoil = FMath::Sin(UE_PI * FMath::Sqrt(Alpha));
	FTransform Transform = CropTransform;
	Transform.AddToTranslation((HitDirection * 22.0f + FVector(0, 0, 7)) * Recoil);
	const FVector Tilt = (FVector::UpVector ^ HitDirection).GetSafeNormal();
	if (!Tilt.IsNearlyZero())
	{
		Transform.ConcatenateRotation(FQuat(Tilt, FMath::DegreesToRadians(17.0f * Recoil)));
	}
	if (HitsUntilRuined == 0)
	{
		Transform.MultiplyScale3D(FVector(1.0f - FMath::SmoothStep(.12f, 1.0f, Alpha)));
	}
	HitVisual->SetRelativeTransform(Transform);
}

void UPotatoPlantTarget::RemoveHitVisual(bool bRestoreInstance)
{
	if (UInstancedStaticMeshComponent* Instance = HitInstance.Get(); bRestoreInstance && Instance && Instance->IsValidId(VisualId))
	{
		Instance->UpdateInstanceTransformById(VisualId, CropTransform, false, true);
	}
	HitInstance.Reset();
	HitFlash.Stop();
	if (HitVisual)
	{
		HitVisual->DestroyComponent();
		HitVisual = nullptr;
	}
	SetComponentTickEnabled(false);
}

void UPotatoPlantTarget::ShowHealthBar(TSubclassOf<UFarmCropHealthBar> WidgetClass)
{
	UWorld* World = GetWorld();
	if (!WidgetClass || !World || World->GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!HealthBar)
	{
		HealthBar = UFarmCropHealthBar::CreateIndicator(*this, WidgetClass, HealthBarHeight);
		if (!HealthBar)
		{
			return;
		}
	}

	if (UFarmCropHealthBar* Bar = Cast<UFarmCropHealthBar>(HealthBar->GetUserWidgetObject()))
	{
		Bar->ShowHealth(static_cast<float>(HitsUntilRuined) / MaxHealth);
	}
	if (HitsUntilRuined > 0)
	{
		World->GetTimerManager().SetTimer(HealthBarTimer, this, &UPotatoPlantTarget::RemoveHealthBar, HealthBarDuration);
	}
}

void UPotatoPlantTarget::FinishDestruction(TSubclassOf<UFarmCropHealthBar> WidgetClass)
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(HealthBarTimer);
	ShowHealthBar(WidgetClass);
	if (HealthBar)
	{
		// 포기와 분리한 잔상은 밭이 소유하고, 밭이 먼저 사라지면 콜백도 무효화된다.
		UWidgetComponent* Trail = HealthBar;
		HealthBar = nullptr;
		Trail->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
		const UFarmCropHealthBar* Bar = Cast<UFarmCropHealthBar>(Trail->GetUserWidgetObject());
		if (Bar)
		{
			FTimerHandle TrailTimer;
			Timers.SetTimer(TrailTimer, FTimerDelegate::CreateWeakLambda(Trail, [Trail]()
			{
				Trail->DestroyComponent();
			}), Bar->GetTrailTime() + .08f, false);
		}
		else
		{
			Trail->DestroyComponent();
		}
	}

	// 피격 메시가 있으면 파괴 연출을 끝내는 프레임에 포기를 정리한다.
	if (!HitVisual)
	{
		DestroyComponent();
	}
}

void UPotatoPlantTarget::RemoveHealthBar()
{
	if (HealthBar)
	{
		HealthBar->DestroyComponent();
		HealthBar = nullptr;
	}
}

void UPotatoPlantTarget::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(HealthBarTimer);
	}
	RemoveHealthBar();
	RemoveHitVisual(false);
	Super::EndPlay(EndPlayReason);
}

FText UPotatoPlantTarget::GetInteractionText() const
{
	if (Cultivation.HarvestTimeScale < 1.f)
	{
		return FText::Format(LOCTEXT("FastHarvest", "빠른 수확 {0}초"), FText::AsNumber(GetHoldDuration()));
	}
	return LOCTEXT("HarvestPotato", "감자 캐기");
}

bool UPotatoPlantTarget::IsAvailable() const
{
	return StageIndex == StageCount - 1 && Plot.IsValid() && IsPlantAlive();
}

bool UPotatoPlantTarget::TryInteract(APlayerController& Player)
{
	UPotatoHarvestComponent* OwnerPlot = Plot.Get();
	return OwnerPlot && OwnerPlot->TryHarvest(*this, Player);
}

#undef LOCTEXT_NAMESPACE
