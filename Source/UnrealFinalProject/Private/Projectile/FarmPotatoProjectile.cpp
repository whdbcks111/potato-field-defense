#include "Projectile/FarmPotatoProjectile.h"

#include "Character/FarmSweetPotatoZombie.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Item/FarmWeaponDefinition.h"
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
	Damage = Weapon.Damage;
	SplashRadius = Weapon.SplashRadius;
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
	TSet<AFarmSweetPotatoZombie*> Targets;
	if (auto* Enemy = Cast<AFarmSweetPotatoZombie>(Hit.GetActor()))
	{
		Targets.Add(Enemy);
	}
	if (SplashRadius > 0.0f)
	{
		TArray<FOverlapResult> Overlaps;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(PotatoCannonSplash), false, GetOwner());
		GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity,
			FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(SplashRadius), Params);
		for (const FOverlapResult& Overlap : Overlaps)
		{
			if (auto* Enemy = Cast<AFarmSweetPotatoZombie>(Overlap.GetActor()))
			{
				Targets.Add(Enemy);
			}
		}
	}
	for (AFarmSweetPotatoZombie* Enemy : Targets)
	{
		UGameplayStatics::ApplyDamage(Enemy, Damage, GetInstigatorController(), this, UDamageType::StaticClass());
	}
	Destroy();
}
