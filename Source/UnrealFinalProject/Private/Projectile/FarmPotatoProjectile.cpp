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
		if (CombatEffects)
		{
			FFarmBurstSprite Wave = CombatEffects->Shock;
			Wave.Width = 2.36f * SplashRadius;
			AFarmSeedImpact::Play(*GetWorld(), Wave, Start - FVector(0, 0, 82));
		}
		Impact(FHitResult());
		return;
	}
	Collision->IgnoreActorWhenMoving(GetOwner(), true);
	if (Target && (Weapon.Technique == EFarmTechnique::Fan || Weapon.Technique == EFarmTechnique::Hunter))
	{
		// 앞줄이 뒤쪽 지정 대상의 탄환까지 가로채지 않도록 한다.
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			if (auto* Other = Entry.Get(); Other && Other != Target)
			{
				Collision->IgnoreActorWhenMoving(Other, true);
			}
		}
	}
	bPoweredChip = Weapon.Technique == EFarmTechnique::Combo && Power >= 3.f;
	const float Scale = Weapon.ProjectileScale * (Power > 1.f ? 1.42f : 1.f);
	AFarmSeedImpact::Follow(FlightEffect, *this, Weapon.Flight, Weapon.Flight.Sheet && (Weapon.Technique != EFarmTechnique::Combo || bPoweredChip));
	Collision->SetSphereRadius(6.0f * Scale);
	Visual->SetStaticMesh(Weapon.ProjectileMesh);
	Visual->SetRelativeScale3D(FVector(Scale * 1.32f));
	Visual->SetCastShadow(false);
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
	if (!bLanded && Recipe && (Recipe->Technique == EFarmTechnique::Lob || Recipe->GroundEffect))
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
	while (Targets.Num() < 3)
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
		if (Recipe->ArcRange > 0.f && Recipe->Technique != EFarmTechnique::Bounce)
		{
			AddLinks(*First, Targets);
		}
	}
	if (SplashRadius > 0.f)
	{
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			AFarmMonster* Enemy = Entry.Get();
			if (!Enemy || Enemy->GetHealth() <= 0.f || Enemy == First)
			{
				continue;
			}
			const FVector Location = Enemy->GetActorLocation();
			if (FVector::DistSquared2D(Location, GetActorLocation()) <= FMath::Square(SplashRadius))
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
	if (Recipe->Technique == EFarmTechnique::Pulse)
	{
		Destroy();
		return;
	}
	if (Recipe->ImpactSheet)
	{
		// 장판 자체가 범위를 나타내므로 튀는 음식은 적의 얼굴보다 낮고 작게 유지한다.
		const float Span = Recipe->GroundEffect ? 1.04f : 1.58f;
		const float Width = SplashRadius > 0.f ? FMath::Clamp(SplashRadius * Span, 165.f, 355.f) : 155.f;
		AFarmSeedImpact::Play(*GetWorld(), *Recipe, Center - FVector(0, 0, Recipe->GroundEffect ? 48 : 0), Width);
	}
	else
	{
		AFarmImpactBurst::Spawn(*GetWorld(), CombatEffects, ImpactKind, Center);
	}
	if (First && (Recipe->Technique == EFarmTechnique::Bounce || Recipe->Technique == EFarmTechnique::Pierce))
	{
		ContinueShot(*First);
		return;
	}
	if (Recipe->GroundEffect && SplashRadius > 0.f && Recipe->GroundSeconds > 0.f)
	{
		AFarmSeedImpact::Follow(FlightEffect, *this, Recipe->Flight, false);
		SpreadFood();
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
	const bool bFinish = Recipe->Technique == EFarmTechnique::Execute && Enemy.GetHealth() <= .5f * Enemy.GetMaxHealth();
	if (bFinish)
	{
		Power *= 2.6f;
	}
	if ((bFinish || bPoweredChip) && CombatEffects)
	{
		AFarmSeedImpact::Play(*GetWorld(), CombatEffects->Critical, Enemy.GetActorLocation());
	}
	UGameplayStatics::ApplyPointDamage(&Enemy, Power, Direction, Hit, GetInstigatorController(), this, UDamageType::StaticClass());
	if (Enemy.GetHealth() <= 0.f)
	{
		return;
	}
	const EFarmSlow Slow = Recipe->Technique == EFarmTechnique::Honey ? EFarmSlow::Honey :
		Recipe->Technique == EFarmTechnique::Plain ? EFarmSlow::Frost : EFarmSlow::Food;
	Enemy.ApplySlow(Recipe->SlowDuration, Slow);
	if (Perks->Has(EFarmPerk::Cold))
	{
		Enemy.ApplySlow(.68f, EFarmSlow::Frost);
	}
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

// 첫 충돌 후 실제 감자 메시가 다음 대상까지 이동한 시점에 피해를 준다.
void AFarmPotatoProjectile::ContinueShot(AFarmMonster& First)
{
	Movement->Deactivate();
	Collision->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	SegmentStart = GetActorLocation();
	Pierced.Add(&First);
	TravelSeconds = (Recipe->ProjectileRange - FVector::Distance(Start, SegmentStart)) / Recipe->ProjectileSpeed;
	if (Recipe->Technique == EFarmTechnique::Bounce)
	{
		double Best = FMath::Square(Recipe->ArcRange);
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			AFarmMonster* Other = Entry.Get();
			if (Other && Other != &First && Other->GetHealth() > 0.f)
			{
				const double Dist = FVector::DistSquared2D(First.GetActorLocation(), Other->GetActorLocation());
				if (Dist < Best)
				{
					Best = Dist;
					BounceTarget = Other;
				}
			}
		}
		if (!BounceTarget.IsValid())
		{
			Destroy();
			return;
		}
		TravelSeconds = FMath::Clamp(FMath::Sqrt(Best) / Recipe->ProjectileSpeed, .16, .32);
	}
	if (TravelSeconds <= 0.f)
	{
		Destroy();
		return;
	}
	SetLifeSpan(TravelSeconds + .25f);
	GetWorldTimerManager().SetTimer(EffectTimer, this, &AFarmPotatoProjectile::AdvanceShot, .016f, true);
}

void AFarmPotatoProjectile::AdvanceShot()
{
	const float T = FMath::Clamp(1.f - (GetLifeSpan() - .25f) / TravelSeconds, 0.f, 1.f);
	if (Recipe->Technique == EFarmTechnique::Bounce)
	{
		auto* Target = BounceTarget.Get();
		if (!Target || Target->GetHealth() <= 0.f)
		{
			Destroy();
			return;
		}
		const FVector To = Target->GetActorLocation();
		SetActorLocation(FMath::Lerp(SegmentStart, To, T) + FVector(0, 0, 440.f * T * (1.f - T)));
		if (T >= 1.f)
		{
			ApplyHit(*Target, (To - SegmentStart).GetSafeNormal2D(), FHitResult());
			AFarmSeedImpact::Play(*GetWorld(), *Recipe, To);
		}
	}
	else
	{
		const FVector From = GetActorLocation();
		const FVector To = SegmentStart + TravelDirection * (T * TravelSeconds * Recipe->ProjectileSpeed);
		SetActorLocation(To);
		TArray<AFarmMonster*, TInlineAllocator<8>> Hits;
		for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
		{
			if (auto* Enemy = Entry.Get(); Enemy && !Pierced.Contains(Enemy) && Enemy->GetHealth() > 0.f &&
				FMath::PointDistToSegmentSquared(Enemy->GetActorLocation(), From, To) < FMath::Square(78.f))
			{
				Hits.Add(Enemy);
				Pierced.Add(Enemy);
			}
		}
		for (auto* Enemy : Hits)
		{
			ApplyHit(*Enemy, TravelDirection, FHitResult());
			AFarmSeedImpact::Play(*GetWorld(), *Recipe, Enemy->GetActorLocation());
		}
	}
	if (T >= 1.f)
	{
		Destroy();
	}
}

void AFarmPotatoProjectile::EndPlay(const EEndPlayReason::Type Reason)
{
	GetWorldTimerManager().ClearTimer(EffectTimer);
	if (auto* Effect = FlightEffect.Get())
	{
		Effect->Destroy();
	}
	Super::EndPlay(Reason);
}

void AFarmPotatoProjectile::SpreadFood()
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
	// 같은 위치에 여러 번 떨어져도 음식의 모양이 겹치지 않게 한다.
	const float Spin = FMath::Fmod(137.508f * (GetUniqueID() % 360), 360.f);
	Visual->SetWorldRotation(FRotator(0.f, Spin, 0.f));
	Visual->SetCastShadow(false);
	Visual->SetRelativeScale3D(FVector(.15f));
	SetLifeSpan(Recipe->GroundSeconds);
	GetWorldTimerManager().SetTimer(EffectTimer, this, &AFarmPotatoProjectile::UpdateGround, .035f, true);
}

void AFarmPotatoProjectile::UpdateGround()
{
	const float Age = Recipe->GroundSeconds - GetLifeSpan();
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
	const bool bHoney = Recipe->Technique == EFarmTechnique::Honey;
	const bool bCheese = Recipe->Technique == EFarmTechnique::Gratin;
	NextSizzle = GetWorld()->GetTimeSeconds() + (bHoney ? .12 : .45);
	if (CombatEffects && (bCheese || Recipe->Technique == EFarmTechnique::Lob))
	{
		const FVector Offset = FRotator(0, Age * 275.f, 0).Vector() * (.53f * Radius);
		AFarmSeedImpact::Play(*GetWorld(), CombatEffects->Sizzle, GetActorLocation() + Offset);
	}
	if (!bHoney && !bCheese)
	{
		return;
	}
	for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
	{
		AFarmMonster* Enemy = Entry.Get();
		if (Enemy && Enemy->GetHealth() > 0.f && FVector::DistSquared2D(Enemy->GetActorLocation(), GetActorLocation()) <= FMath::Square(Radius))
		{
			if (bCheese)
			{
				Enemy->Ignite(.17f * Damage);
			}
			Enemy->ApplySlow(bHoney ? .38f : .65f, bHoney ? EFarmSlow::Honey : EFarmSlow::Food);
		}
	}
}
