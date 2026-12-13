#include "Projectile/FarmPotatoProjectile.h"

#include "Audio/FarmSoundManager.h"
#include "Character/FarmMonster.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Effects/FarmImpactBurst.h"
#include "Gameplay/FarmPerks.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "TimerManager.h"
#include "Engine/World.h"
#include "GameFramework/DamageType.h"
#include "Gameplay/FarmMonsterRegistry.h"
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

void AFarmPotatoProjectile::Launch(const UFarmWeaponDefinition& Weapon, FVector Direction, float Power, bool bSound, AFarmMonster* Target)
{
	Recipe = &Weapon;
	bTower = Weapon.IsA<UFarmTurretDefinition>();
	Damage = Weapon.Damage * Power * GetWorld()->GetSubsystem<UFarmPerks>()->Strength(bTower);
	SplashRadius = Weapon.SplashRadius;
	CombatEffects = Weapon.CombatEffects;
	Start = GetActorLocation();
	const bool bUseRing = Weapon.ImpactStyle == EFarmWeaponImpact::OrangeRing
		|| (Weapon.ImpactStyle == EFarmWeaponImpact::ByRadius && SplashRadius > 0.0f);
	ImpactKind = bUseRing ? EFarmImpactKind::Cannon : EFarmImpactKind::Slingshot;
	if (bSound)
	{
		UFarmSoundManager::Cue(this, Weapon.FireCue, bTower ? .20f : .46f, Power > 1.f ? .8f : 1.f);
	}
	TravelDirection = Direction;
	if (Weapon.Technique == EFarmTechnique::Pulse)
	{
		SplashRadius = Weapon.ProjectileRange;
		Impact(FHitResult());
		return;
	}
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
	const float Scale = Weapon.ProjectileScale * (Power > 1.f ? 1.42f : 1.f);
	Collision->SetSphereRadius(6.0f * Scale);
	Visual->SetStaticMesh(Weapon.ProjectileMesh);
	Visual->SetRelativeScale3D(FVector(Scale));
	float Duration = Weapon.ProjectileRange / FMath::Max(1.0f, Weapon.ProjectileSpeed);
	Movement->Velocity = Direction * Weapon.ProjectileSpeed;
	if (Weapon.Technique == EFarmTechnique::Lob && Target)
	{
		Duration = FMath::Clamp(float(FVector::Dist2D(Start, Target->GetActorLocation())) / Weapon.ProjectileSpeed, .48f, 1.12f);
		const FVector Landing = Target->GetActorLocation() + Target->GetVelocity() * Duration;
		Movement->ProjectileGravityScale = 2.5f;
		Movement->Velocity = (Landing - Start) / Duration - FVector(0., 0., .5f * Movement->GetGravityZ() * Duration);
		Collision->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	else if (Weapon.Technique == EFarmTechnique::Mark)
	{
		double Best = FMath::Square(Weapon.ProjectileRange);
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			if (AFarmMonster* Enemy = Entry.Get())
			{
				const FVector Offset = Enemy->GetActorLocation() - Start;
				if (Offset.SizeSquared2D() < Best && Offset.GetSafeNormal2D().Dot(Direction) > .76)
				{
					Best = Offset.SizeSquared2D();
					Movement->HomingTargetComponent = Enemy->GetRootComponent();
				}
			}
		}
		Movement->bIsHomingProjectile = Movement->HomingTargetComponent.IsValid();
		Movement->HomingAccelerationMagnitude = 8500.f;
		Movement->MaxSpeed = Weapon.ProjectileSpeed;
	}
	SetLifeSpan(Duration);
	Movement->Activate();
}

void AFarmPotatoProjectile::LifeSpanExpired()
{
	if (!bLanded && Recipe && (Recipe->Technique == EFarmTechnique::Lob || Recipe->Technique == EFarmTechnique::Gratin))
	{
		Impact(FHitResult());
		return;
	}
	Super::LifeSpanExpired();
}

void AFarmPotatoProjectile::AddLinks(AFarmMonster& First, TSet<AFarmMonster*>& Targets) const
{
	AFarmMonster* From = &First;
	const auto& Monsters = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters();
	while (Targets.Num() < (Recipe->Technique == EFarmTechnique::Bounce ? 2 : 3))
	{
		AFarmMonster* Next = nullptr;
		double Best = FMath::Square(Recipe->ArcRange);
		for (const auto& Ref : Monsters)
		{
			auto* Other = Ref.Get();
			if (!Other || Targets.Contains(Other) || Other->GetHealth() <= 0.f)
			{
				continue;
			}
			const double Distance = FVector::DistSquared2D(From->GetActorLocation(), Other->GetActorLocation());
			if (Distance < Best)
			{
				Best = Distance;
				Next = Other;
			}
		}
		if (!Next)
		{
			break;
		}
		Targets.Add(Next);
		AFarmImpactBurst::Arc(*GetWorld(), CombatEffects, From->GetActorLocation(), Next->GetActorLocation());
		AFarmSeedImpact::Play(*GetWorld(), *Recipe, Next->GetActorLocation());
		From = Next;
	}
}

void AFarmPotatoProjectile::Impact(const FHitResult& Hit)
{
	if (bLanded || !Recipe)
	{
		return;
	}
	bLanded = true;
	TSet<AFarmMonster*> Targets;
	AFarmMonster* First = Cast<AFarmMonster>(Hit.GetActor());
	if (First)
	{
		Targets.Add(First);
		if (Recipe->ArcRange > 0.f)
		{
			AddLinks(*First, Targets);
		}
	}
	const bool bPierce = First && Recipe->Technique == EFarmTechnique::Pierce;
	if (SplashRadius > 0.f || bPierce)
	{
		const FVector End = Start + TravelDirection * Recipe->ProjectileRange;
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			AFarmMonster* Enemy = Entry.Get();
			if (!Enemy || Enemy->GetHealth() <= 0.f || Enemy == First)
			{
				continue;
			}
			const FVector Location = Enemy->GetActorLocation();
			if (bPierce && FMath::PointDistToSegmentSquared(Location, GetActorLocation(), End) < FMath::Square(78.f))
			{
				AFarmImpactBurst::Arc(*GetWorld(), CombatEffects, GetActorLocation(), Location);
				AFarmSeedImpact::Play(*GetWorld(), *Recipe, Location);
				Targets.Add(Enemy);
			}
			else if (FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(SplashRadius))
			{
				Targets.Add(Enemy);
			}
		}
	}
	for (AFarmMonster* Enemy : Targets)
	{
		const FVector Offset = (Enemy->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
		ApplyHit(*Enemy, Enemy == First || Offset.IsNearlyZero() ? TravelDirection : Offset, Hit);
		if (Recipe->Technique == EFarmTechnique::Pulse)
		{
			AFarmSeedImpact::Play(*GetWorld(), *Recipe, Enemy->GetActorLocation());
		}
	}
	const FVector Center = Hit.bBlockingHit ? FVector(Hit.ImpactPoint) : GetActorLocation();
	if (Recipe->ImpactSheet)
	{
		AFarmSeedImpact::Play(*GetWorld(), *Recipe, Center);
	}
	else
	{
		AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, ImpactKind, Center);
	}
	if (Recipe->Technique == EFarmTechnique::Gratin && Recipe->GroundEffect)
	{
		SpreadGratin();
		return;
	}
	Destroy();
}

void AFarmPotatoProjectile::ApplyHit(AFarmMonster& Enemy, FVector Direction, const FHitResult& Hit)
{
	const UFarmPerks* Perks = GetWorld()->GetSubsystem<UFarmPerks>();
	float Power = Damage;
	if (!bTower && Perks->Has(EFarmPerk::HarvestMoon))
	{
		const auto* Director = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
		Power *= 1.f + .01f * FMath::Min(Director ? Director->Savings() : 0, 30);
	}
	if ((!bTower && Enemy.IsBoss() && Perks->Has(EFarmPerk::Duel)) ||
		(bTower && Enemy.IsSlowed() && Perks->Has(EFarmPerk::Shatter)))
	{
		Power *= bTower ? 1.4f : 1.65f;
	}
	if (Recipe->Technique == EFarmTechnique::Execute && Enemy.GetHealth() <= .5f * Enemy.GetMaxHealth())
	{
		Power *= 2.6f;
	}
	UGameplayStatics::ApplyPointDamage(&Enemy, Power, Direction, Hit, GetInstigatorController(), this, UDamageType::StaticClass());
	if (Enemy.GetHealth() <= 0.f)
	{
		return;
	}
	Enemy.ApplyFrost(FMath::Max(Recipe->SlowDuration, Perks->Has(EFarmPerk::Cold) ? .68f : 0.f));
	if (Recipe->Technique == EFarmTechnique::Burn || Perks->Has(EFarmPerk::Ember))
	{
		Enemy.Ignite(Damage * (Recipe->Technique == EFarmTechnique::Burn ? .48f : .12f));
	}
	if (Recipe->Technique == EFarmTechnique::Mark || Perks->Has(EFarmPerk::Curse))
	{
		Enemy.Expose(Recipe->Technique == EFarmTechnique::Mark ? 5.f : 1.25f);
	}
	if (Recipe->Technique == EFarmTechnique::Gust || Perks->Has(EFarmPerk::Gust))
	{
		Enemy.Push(Recipe->Technique == EFarmTechnique::Gust ? 210.f : 32.f, Direction);
	}
}

// 그라탕은 바닥에서 퍼지고, 위에 남아 있거나 뒤늦게 들어온 적도 익힌다.
void AFarmPotatoProjectile::SpreadGratin()
{
	Movement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	FHitResult Floor;
	FVector At = GetActorLocation();
	if (GetWorld()->LineTraceSingleByObjectType(Floor, At, At - FVector(0, 0, 400), FCollisionObjectQueryParams(ECC_WorldStatic)))
	{
		At.Z = Floor.ImpactPoint.Z + 4.f;
	}
	else
	{
		At.Z -= 77.f;
	}
	if (const auto* Director = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector())
	{
		for (const auto& Plot : Director->GetPlots())
		{
			if (Plot.IsValid())
			{
				At.Z = Plot->GroundHeight(At, SplashRadius);
			}
		}
	}
	SetActorLocation(At);
	Visual->SetStaticMesh(Recipe->GroundEffect);
	// 같은 위치에 여러 번 떨어져도 치즈가 굳는 방향이 겹치지 않게 한다.
	const float Spin = FMath::Fmod(137.508f * (GetUniqueID() % 360), 360.f);
	Visual->SetWorldRotation(FRotator(0.f, Spin, 0.f));
	Visual->SetCastShadow(false);
	Visual->SetRelativeScale3D(FVector(.15f));
	SetLifeSpan(3.1f);
	GetWorldTimerManager().SetTimer(HeatTimer, this, &AFarmPotatoProjectile::Sizzle, .05f, true);
}

void AFarmPotatoProjectile::Sizzle()
{
	const float Age = 3.1f - GetLifeSpan();
	const float Flow = FMath::Clamp(Age * 4.f, 0.f, 1.f);
	const float Spread = 1.f - FMath::Square(1.f - Flow);
	const float Cool = FMath::SmoothStep(0.f, .34f, GetLifeSpan());
	const float Scale = FMath::Max(.05f, Spread * Cool);
	const float Radius = Scale * SplashRadius;
	const float Rise = .9f + .10f * FMath::Sin(Age * 9.f);
	Visual->SetRelativeScale3D(FVector(Radius / 100.f, Radius / 100.f, Cool * Rise));
	if (GetWorld()->GetTimeSeconds() < NextSizzle)
	{
		return;
	}
	NextSizzle = GetWorld()->GetTimeSeconds() + .45;
	for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
	{
		AFarmMonster* Enemy = Entry.Get();
		if (Enemy && FVector::DistSquared2D(Enemy->GetActorLocation(), GetActorLocation()) <= FMath::Square(Radius))
		{
			Enemy->Ignite(.17f * Damage);
			Enemy->ApplyFrost(.65f);
		}
	}
}
