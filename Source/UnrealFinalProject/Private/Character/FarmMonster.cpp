#include "Character/FarmMonster.h"

#include "Audio/FarmSoundManager.h"
#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/FarmPerks.h"
#include "Gameplay/FarmTurret.h"
#include "Materials/MaterialInterface.h"
#include "UI/FarmCropHealthBar.h"
#include "UObject/ConstructorHelpers.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Effects/FarmImpactBurst.h"
#include "Effects/FarmSeedImpact.h"
#include "Engine/DamageEvents.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/PotatoHarvestComponent.h"

namespace
{
	constexpr float KnockbackDuration = .24f;
	constexpr float DefeatHoldDuration = .45f;
	constexpr float BossBurstAt = 1.16f;
	constexpr float BossDefeatDuration = BossBurstAt + .84f;
}

AFarmMonster::AFarmMonster()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 650.0f, 0.0f);
	static ConstructorHelpers::FClassFinder<UFarmCropHealthBar> DefaultBar(TEXT("/Game/UI/Farm/Health/WBP_FarmCropHealthBar"));
	HealthBarClass = DefaultBar.Class;
}

void AFarmMonster::BeginPlay()
{
	Health = MaxHealth;
	Super::BeginPlay();
	if (BodyMesh)
	{
		GetMesh()->SetSkeletalMeshAsset(BodyMesh);
		GetMesh()->SetRelativeTransform(BodyTransform);
		if (BodyColor)
		{
			GetMesh()->SetMaterial(0, BodyColor);
		}
	}

	if (GetNetMode() != NM_DedicatedServer && Health > 0.0f)
	{
		GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->Register(*this);
		const float Height = GetCapsuleComponent()->GetUnscaledCapsuleHalfHeight() + HealthBarGap;
		if (UWidgetComponent* Indicator = UFarmCropHealthBar::CreateIndicator(*GetCapsuleComponent(), HealthBarClass, Height))
		{
			HealthIndicator = Indicator;
			HealthBar = Cast<UFarmCropHealthBar>(Indicator->GetUserWidgetObject());
			if (HealthBar.IsValid())
			{
				HealthBar->ShowHealth(Health / MaxHealth);
			}
		}
	}
}

void AFarmMonster::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UFarmMonsterRegistry* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>())
	{
		Registry->Unregister(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void AFarmMonster::StartRaid(const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& InPlots, float HealthScale, float SpeedScale)
{
	MaxHealth *= HealthScale * (bElite ? 1.6f : 1.f);
	Health = MaxHealth;
	UnslowedSpeed = GetCharacterMovement()->MaxWalkSpeed * SpeedScale * (bElite ? 1.14f : 1.f);
	UpdatePace(GetWorld()->GetTimeSeconds());
	NextSkill = GetWorld()->GetTimeSeconds() + 1.5;
	Plots = InPlots;
	FindPlant();
}

void AFarmMonster::FindPlant()
{
	Warnings.Reset();
	TargetPlot.Reset();
	TargetPlant.Reset();
	ImpactAt = 0.0;
	double BestDistance = TNumericLimits<double>::Max();
	for (const TWeakObjectPtr<UPotatoHarvestComponent>& PlotReference : Plots)
	{
		UPotatoHarvestComponent* Plot = PlotReference.Get();
		UPotatoPlantTarget* Plant = Plot ? Plot->FindClosestPlant(GetActorLocation()) : nullptr;
		if (!Plant)
		{
			continue;
		}
		const double Distance = FVector::DistSquared2D(GetActorLocation(), Plant->GetComponentLocation());
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			TargetPlot = Plot;
			TargetPlant = Plant;
		}
	}
}

void AFarmMonster::ApplySlow(float Duration, EFarmSlow Source)
{
	if (Duration > 0.0f && Health > 0.0f)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		SlowUntil = FMath::Max(SlowUntil, Now + Duration);
		if (Source == EFarmSlow::Frost)
		{
			FrostUntil = FMath::Max(FrostUntil, Now + Duration);
		}
		if (Source == EFarmSlow::Honey)
		{
			StickyUntil = FMath::Max(StickyUntil, Now + Duration);
		}
		UpdatePace(Now);
	}
}

void AFarmMonster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Health > 0.0f)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		AdvanceTraits(Now);
		if (Health > 0.f)
		{
			HitFlash.Update(DeltaSeconds, Now < FrostUntil);
			UpdateStatusEffects(Now);
		}
	}
	if (bBoss && Health <= 0.f && DefeatElapsed < BossBurstAt)
	{
		UpdateBossDefeat(DeltaSeconds);
		return;
	}
	if (UpdateKnockback(DeltaSeconds) || Health <= 0.0f)
	{
		return;
	}
	UpdateBehavior(DeltaSeconds);
}

void AFarmMonster::FollowApproach(AFarmRaidDirector& Raid, int32 Entrance, bool bUseShortcut)
{
	RouteOwner = &Raid;
	EntranceIndex = Entrance;
	bShortcut = bUseShortcut;
}

void AFarmMonster::WalkTowards(const FVector& Direction)
{
	AddMovementInput(Direction);
	if (!bPlayingWalk && WalkAnimation)
	{
		GetMesh()->PlayAnimation(WalkAnimation, true);
		GetMesh()->SetPlayRate(GetCharacterMovement()->MaxWalkSpeed / 135.0f);
		bPlayingWalk = true;
	}
}

bool AFarmMonster::FollowRoad()
{
	const AFarmRaidDirector* Raid = RouteOwner.Get();
	if (!Raid || !Raid->GetApproaches().IsValidIndex(EntranceIndex))
	{
		return false;
	}
	const FFarmApproach& Route = Raid->GetApproaches()[EntranceIndex];
	while (Route.Waypoints.IsValidIndex(WaypointIndex))
	{
		const FVector Delta = Route.Waypoints[WaypointIndex] - GetActorLocation();
		if (Delta.SizeSquared2D() > FMath::Square(64.))
		{
			WalkTowards(Delta.GetSafeNormal2D());
			return true;
		}
		// 갈림길을 이미 지난 적은 보강해도 되돌아가지 않는다.
		WaypointIndex = WaypointIndex == 0 && bShortcut && !Route.bRepaired && Route.Waypoints.Num() > 3
			? Route.Waypoints.Num() - 2 : WaypointIndex + 1;
	}
	RouteOwner.Reset();
	FindPlant();
	return false;
}

void AFarmMonster::UpdateBehavior(float DeltaSeconds)
{
	if (FollowRoad())
	{
		return;
	}
	if ((!TargetPlant.IsValid() || !TargetPlant->IsPlantAlive()) && Warnings.IsEmpty())
	{
		FindPlant();
	}
	if (!Warnings.IsEmpty())
	{
		if (GetWorld()->GetTimeSeconds() >= ImpactAt)
		{
			OnImpact();
			if (AFarmRaidDirector* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector())
			{
				for (const FFarmWarning& Warning : Warnings)
				{
					Raid->StrikeArea(Warning.Center, Warning.Radius);
					AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, EFarmImpactKind::Cannon, Warning.Center);
				}
			}
			Warnings.Reset();
			ImpactAt = 0.;
		}
		return;
	}
	UPotatoPlantTarget* Plant = TargetPlant.Get();
	if (!Plant)
	{
		if (bPlayingWalk)
		{
			GetMesh()->Stop();
			bPlayingWalk = false;
		}
		return;
	}

	const FVector Offset = Plant->GetComponentLocation() - GetActorLocation();
	const FVector Direction = Offset.GetSafeNormal2D();
	if (Offset.SizeSquared2D() > FMath::Square(AttackRange))
	{
		ImpactAt = 0.0;
		WalkTowards(Direction);
		return;
	}

	Strike(*Plant, Direction, GetWorld()->GetTimeSeconds());
}

void AFarmMonster::Strike(UPotatoPlantTarget& Plant, const FVector& Direction, double Now)
{
	GetCharacterMovement()->StopMovementImmediately();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
	if (ImpactAt > 0.0 && Now >= ImpactAt)
	{
		ImpactAt = 0.0;
		PerformPlantAttack(&Plant, Direction);
		return;
	}
	if (ImpactAt != 0.0 || Now < NextAttackAt)
	{
		return;
	}

	bPlayingWalk = false;
	ImpactAt = Now + AttackWindup;
	NextAttackAt = Now + AttackInterval;
	Telegraph(Plant);
	if (const UPotatoHarvestComponent* Plot = TargetPlot.Get())
	{
		Plot->ShowPlantHealth(Plant);
	}
	if (AttackAnimation)
	{
		GetMesh()->PlayAnimation(AttackAnimation, false);
		GetMesh()->SetPlayRate(AttackAnimation->GetPlayLength() / FMath::Max(0.1f, AttackInterval * .9f));
	}
	else
	{
		GetMesh()->Stop();
	}
}

void AFarmMonster::PerformPlantAttack_Implementation(UPotatoPlantTarget* Plant, FVector Direction)
{
	if (UPotatoHarvestComponent* Plot = TargetPlot.Get(); Plot && Plant && Plant == TargetPlant.Get())
	{
		if (Trait == EFarmTrait::Spore)
		{
			AFarmImpactBurst::Arc(*GetWorld(), CombatEffects, GetActorLocation(), Plant->GetComponentLocation());
		}
		Plot->DamagePlant(*Plant, Direction);
	}
}

float AFarmMonster::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (Health <= 0.0f)
	{
		return 0.0f;
	}
	if (Trait == EFarmTrait::Shell && DamageAmount > 0.f && ExposedUntil <= GetWorld()->GetTimeSeconds())
	{
		DamageAmount = FMath::Max(DamageAmount * .5f, DamageAmount - .8f);
	}
	if (ExposedUntil > GetWorld()->GetTimeSeconds())
	{
		DamageAmount *= 1.35f;
	}
	// 갑옷과 약점 효과가 반영된 실제 피해로 마무리 조건을 판단한다.
	if (!bBoss && DamageAmount > 0.f && DamageEvent.IsOfType(FPointDamageEvent::ClassID)
		&& Health - DamageAmount <= .12f * MaxHealth && GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Finish))
	{
		DamageAmount = Health;
	}
	const float Applied = FMath::Clamp(Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser), 0.0f, Health);
	if (Applied <= 0.0f)
	{
		return 0.0f;
	}

	FVector Away = DamageCauser ? (GetActorLocation() - DamageCauser->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		Away = static_cast<const FPointDamageEvent&>(DamageEvent).ShotDirection.GetSafeNormal2D();
	}
	if (Away.IsNearlyZero())
	{
		Away = -GetActorForwardVector().GetSafeNormal2D();
	}
	// 포탑은 약하게 밀지만 이미 시작한 작물 공격은 끊지 않는다.
	const bool bTowerHit = DamageCauser && Cast<AFarmTurret>(DamageCauser->GetOwner());
	if (DamageCauser != this && PushScale > 0.0f && (!bTowerHit || (ImpactAt <= 0.0 && !bBoss && GetWorld()->GetTimeSeconds() >= NextTowerPush)))
	{
		if (bTowerHit)
		{
			NextTowerPush = GetWorld()->GetTimeSeconds() + 1.2;
		}
		const float Distance = bTowerHit ? 10.f : FMath::Lerp(56.f, 86.f, FMath::Clamp(Applied - 1.f, 0.f, 1.f));
		Warnings.Reset();
		KnockbackOffset = Away * Distance * PushScale;
		KnockbackElapsed = 0.0f;
		if (!bTowerHit)
		{
			ImpactAt = 0.0;
			bPlayingWalk = false;
			GetCharacterMovement()->StopMovementImmediately();
			GetMesh()->Stop();
		}
	}
	if (CombatEffects)
	{
		HitFlash.Start(*BodyVisual(), CombatEffects->HitFlashMaterial, Applied < Health);
	}

	Health -= Applied;
	UFarmSoundManager::Cue(this, Health > 0.f ? TEXT("Hurt") : TEXT("Burst"), .35f);
	if (HealthBar.IsValid())
	{
		HealthBar->ShowHealth(Health / MaxHealth);
	}
	if (Health <= 0.0f)
	{
		UpdateStatusEffects(GetWorld()->GetTimeSeconds());
		Warnings.Reset();
		if (UFarmMonsterRegistry* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>())
		{
			Registry->Unregister(*this);
		}
		GetMesh()->Stop();
		GetCharacterMovement()->DisableMovement();
		GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
		if (bBoss && HealthIndicator.IsValid())
		{
			HealthIndicator->SetVisibility(false);
		}
		SetLifeSpan(bBoss ? BossDefeatDuration : DefeatHoldDuration);
	}
	return Applied;
}

void AFarmMonster::UpdateBossDefeat(float DeltaSeconds)
{
	DefeatElapsed += DeltaSeconds;
	const FBoxSphereBounds& Bounds = BodyVisual()->Bounds;
	const FVector Center = Bounds.Origin;
	constexpr float Times[] = { .12f, .45f, .72f, .92f };
	// 몸 둘레에서 점점 짧은 간격으로 터뜨리고, 마지막 폭발 뒤에도 파편은 독립적으로 움직인다.
	while (CombatEffects && DefeatStep < UE_ARRAY_COUNT(Times) && DefeatElapsed >= Times[DefeatStep])
	{
		// 몸 뒤로 섬광이 숨지 않도록 카메라를 향한 면에서 바깥쪽으로 퍼뜨린다.
		FVector Eye = Center + FVector::UpVector * 1000.;
		FRotator View = FRotator::ZeroRotator;
		if (const auto* Player = GetWorld()->GetFirstPlayerController())
		{
			Player->GetPlayerViewPoint(Eye, View);
		}
		const FVector TowardEye = (Eye - Center).GetSafeNormal();
		const FVector Right = View.RotateVector(FVector::RightVector);
		const FVector Up = FVector::CrossProduct(Right, TowardEye).GetSafeNormal();
		const float Angle = .55f + 2.4f * DefeatStep;
		const FVector Outward = Right * FMath::Cos(Angle) + Up * FMath::Sin(Angle);
		const double Radius = FMath::Clamp(Bounds.SphereRadius, 115., 250.);
		const FVector At = Center + TowardEye * (Radius + 24.) + Outward * (Radius * .59);
		FFarmBurstSprite Spark = DefeatStep % 2 ? CombatEffects->Critical : CombatEffects->SpudHit;
		Spark.HeightOffset = 0.f;
		Spark.Width = 330.f + 46.f * DefeatStep;
		AFarmSeedImpact::Play(*GetWorld(), Spark, At, Outward * 94.);
		UFarmSoundManager::Cue(this, TEXT("Burst"), .32f, .88f + DefeatStep * .12f);
		++DefeatStep;
	}
	if (DefeatElapsed >= BossBurstAt)
	{
		AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, EFarmImpactKind::BossDefeat, Center);
		UFarmSoundManager::Cue(this, TEXT("Burst"), .94f, .66f);
		SetActorHiddenInGame(true);
	}
}

void AFarmMonster::LifeSpanExpired()
{
	if (Health <= 0.0f)
	{
		if (!bBoss)
		{
			AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, EFarmImpactKind::ZombieDefeat, BodyVisual()->Bounds.Origin);
		}
		if (AFarmRaidDirector* Director = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector())
		{
			Director->RollDrop(bBoss, bElite, BodyVisual()->Bounds.Origin);
		}
	}
	Super::LifeSpanExpired();
}

bool AFarmMonster::UpdateKnockback(float DeltaSeconds)
{
	if (KnockbackOffset.IsNearlyZero())
	{
		return false;
	}
	const float Previous = FMath::InterpEaseOut(0.0f, 1.0f, KnockbackElapsed / KnockbackDuration, 3.0f);
	KnockbackElapsed = FMath::Min(KnockbackDuration, KnockbackElapsed + DeltaSeconds);
	const float Next = FMath::InterpEaseOut(0.0f, 1.0f, KnockbackElapsed / KnockbackDuration, 3.0f);
	FHitResult BlockingHit;
	AddActorWorldOffset(KnockbackOffset * (Next - Previous), true, &BlockingHit);
	if (BlockingHit.bBlockingHit || KnockbackElapsed >= KnockbackDuration)
	{
		KnockbackOffset = FVector::ZeroVector;
	}
	return true;
}
