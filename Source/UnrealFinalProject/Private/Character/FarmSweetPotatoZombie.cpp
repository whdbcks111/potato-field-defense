#include "Character/FarmSweetPotatoZombie.h"

#include "Animation/AnimSequenceBase.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "Engine/SkeletalMesh.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gameplay/PotatoHarvestComponent.h"

AFarmSweetPotatoZombie::AFarmSweetPotatoZombie()
{
	PrimaryActorTick.bCanEverTick = true;
	GetCapsuleComponent()->InitCapsuleSize(36.0f, 73.0f);
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	bUseControllerRotationYaw = false;
	UCharacterMovementComponent* Move = GetCharacterMovement();
	Move->bRunPhysicsWithNoController = true;
	Move->bOrientRotationToMovement = true;
	Move->RotationRate = FRotator(0.0f, 650.0f, 0.0f);
	Move->MaxWalkSpeed = 115.0f;
}

void AFarmSweetPotatoZombie::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	if (BodyMesh)
	{
		GetMesh()->SetSkeletalMeshAsset(BodyMesh);
		GetMesh()->SetRelativeTransform(BodyTransform);
	}
}

void AFarmSweetPotatoZombie::AssignPlots(const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& InPlots)
{
	Plots = InPlots;
	FindPlant();
}

void AFarmSweetPotatoZombie::FindPlant()
{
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

void AFarmSweetPotatoZombie::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (Health <= 0.0f)
	{
		return;
	}
	if (!TargetPlant.IsValid())
	{
		FindPlant();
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
		AddMovementInput(Direction);
		if (!bPlayingWalk && WalkAnimation)
		{
			GetMesh()->PlayAnimation(WalkAnimation, true);
			GetMesh()->SetPlayRate(1.0f);
			bPlayingWalk = true;
		}
		return;
	}

	Strike(*Plant, Direction, GetWorld()->GetTimeSeconds());
}

void AFarmSweetPotatoZombie::Strike(UPotatoPlantTarget& Plant, const FVector& Direction, double Now)
{
	GetCharacterMovement()->StopMovementImmediately();
	if (!Direction.IsNearlyZero())
	{
		SetActorRotation(Direction.Rotation());
	}
	if (ImpactAt > 0.0 && Now >= ImpactAt)
	{
		ImpactAt = 0.0;
		if (UPotatoHarvestComponent* Plot = TargetPlot.Get())
		{
			Plot->DamagePlant(Plant);
		}
		return;
	}
	if (ImpactAt != 0.0 || Now < NextAttackAt)
	{
		return;
	}

	bPlayingWalk = false;
	ImpactAt = Now + AttackWindup;
	NextAttackAt = Now + AttackInterval;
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

float AFarmSweetPotatoZombie::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser)
{
	if (Health <= 0.0f)
	{
		return 0.0f;
	}
	const float Applied = FMath::Clamp(Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser), 0.0f, Health);
	Health -= Applied;
	if (Health <= 0.0f)
	{
		GetCharacterMovement()->DisableMovement();
		GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		GetMesh()->Stop();
		SetActorScale3D(GetActorScale3D() * .78f);
		SetLifeSpan(.22f);
	}
	return Applied;
}
