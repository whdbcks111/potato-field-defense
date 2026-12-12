#include "Projectile/FarmPotatoProjectile.h"

#include "Character/FarmMonster.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Effects/FarmImpactBurst.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Item/FarmTurretDefinition.h"
#include "Effects/FarmSeedImpact.h"
#include "Kismet/GameplayStatics.h"

AFarmPotatoProjectile::AFarmPotatoProjectile()
{
	Collision = CreateDefaultSubobject<USphereComponent>(TEXT("Collision"));
	Collision->InitSphereRadius(6.0f);
	Collision->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Collision->SetCollisionObjectType(ECC_WorldDynamic);
	Collision->SetCollisionResponseToAllChannels(ECR_Ignore);
	Collision->SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Block);
	Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Collision->SetCanEverAffectNavigation(false);
	SetRootComponent(Collision);

	Visual = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Visual"));
	Visual->SetupAttachment(Collision);
	Visual->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Visual->SetCanEverAffectNavigation(false);

	Movement = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Movement"));
	Movement->SetUpdatedComponent(Collision);
	Movement->ProjectileGravityScale = 0.0f;
	Movement->bRotationFollowsVelocity = true;
	Movement->bAutoActivate = false;
	Movement->OnProjectileStop.AddDynamic(this, &AFarmPotatoProjectile::Impact);
}

void AFarmPotatoProjectile::Launch(const UFarmWeaponDefinition& Weapon, const FVector& Direction)
{
	Turret = Cast<UFarmTurretDefinition>(&Weapon);
	Damage = Weapon.Damage;
	SplashRadius = Weapon.SplashRadius;
	CombatEffects = Weapon.CombatEffects;
	const bool bUseRing = Weapon.ImpactStyle == EFarmWeaponImpact::OrangeRing
		|| (Weapon.ImpactStyle == EFarmWeaponImpact::ByRadius && SplashRadius > 0.0f);
	ImpactKind = bUseRing ? EFarmImpactKind::Cannon : EFarmImpactKind::Slingshot;
	TravelDirection = Direction;
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
	Collision->SetSphereRadius(6.0f * Weapon.ProjectileScale);
	Visual->SetStaticMesh(Weapon.ProjectileMesh);
	Visual->SetRelativeScale3D(FVector(Weapon.ProjectileScale));
	Movement->Velocity = Direction * Weapon.ProjectileSpeed;
	Movement->MaxSpeed = Weapon.ProjectileSpeed;
	SetLifeSpan(Weapon.ProjectileRange / FMath::Max(1.0f, Weapon.ProjectileSpeed));
	Movement->Activate();
}

void AFarmPotatoProjectile::Impact(const FHitResult& Hit)
{
	TSet<AFarmMonster*> Targets;
	AFarmMonster* DirectHit = Cast<AFarmMonster>(Hit.GetActor());
	if (DirectHit)
	{
		Targets.Add(DirectHit);
	}
	if (SplashRadius > 0.0f)
	{
		TArray<FOverlapResult> Overlaps;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(PotatoCannonSplash), false, GetOwner());
		GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity,
			FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(SplashRadius), Params);
		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (auto* Enemy = Cast<AFarmMonster>(Overlap.GetActor()))
			{
				Targets.Add(Enemy);
			}
		}
	}
	for (AFarmMonster* Enemy : Targets)
	{
		const FVector RadialDirection = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		const FVector Direction = Enemy == DirectHit || RadialDirection.IsNearlyZero() ? TravelDirection : RadialDirection;
		if (Turret)
		{
			Enemy->ApplyFrost(Turret->SlowDuration);
		}
		UGameplayStatics::ApplyPointDamage(Enemy, Damage, Direction, Hit, GetInstigatorController(), this, UDamageType::StaticClass());
	}
	if (Turret && Turret->ImpactSheet)
	{
		AFarmSeedImpact::Play(*GetWorld(), *Turret, Hit.ImpactPoint);
	}
	else
	{
		AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, ImpactKind, Hit.ImpactPoint);
	}
	Destroy();
}
