#include "Gameplay/FarmTurret.h"

#include "Character/FarmPlayerController.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Character/FarmMonster.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/FarmWeaponShopTarget.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "Item/FarmTurretDefinition.h"
#include "Projectile/FarmPotatoProjectile.h"
#include "TimerManager.h"

namespace
{
	constexpr float BaseRadius = 65.0f;
	constexpr float MinSpacing = 300.0f;
}

UFarmTurretTarget::UFarmTurretTarget()
{
	InitSphereRadius(BaseRadius);
	InteractionRange = 180.0f;
	HoldDuration = 0.0f;
}

FText UFarmTurretTarget::GetInteractionText() const
{
	return NSLOCTEXT("Farm", "UpgradeTurret", "포탑 강화");
}

bool UFarmTurretTarget::TryInteract(APlayerController& Player)
{
	auto* Controller = Cast<AFarmPlayerController>(&Player);
	return Controller && Controller->OpenFarmMenu(*this);
}

AFarmTurret::AFarmTurret()
{
	Footprint = CreateDefaultSubobject<UFarmTurretTarget>(TEXT("Footprint"));
	SetRootComponent(Footprint);
	Footprint->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(Footprint);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Model->SetCanEverAffectNavigation(false);
}

bool AFarmTurret::BeginPlacement(UFarmTurretDefinition& Offer)
{
	const AFarmRaidDirector* Farm = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
	if (!Farm || !Offer.HeldMesh || !Offer.PreviewMaterial || !Offer.BlockedMaterial || !Offer.ProjectileMesh)
	{
		return false;
	}
	Definition = &Offer;
	Model->SetStaticMesh(Offer.HeldMesh);
	Model->SetMaterial(0, Offer.BlockedMaterial);
	Model->SetCastShadow(false);
	Model->SetVisibility(false);
	return true;
}

bool AFarmTurret::UpdatePlacement(APlayerController& Player)
{
	const AFarmRaidDirector* Farm = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
	int32 Width, Height;
	Player.GetViewportSize(Width, Height);
	if (!Farm || Width <= 0 || Height <= 0)
	{
		return false;
	}
	const FVector2D HalfSize = Farm->GetFenceHalfSize();
	FVector Ray, Direction;
	float X, Y;
	if (!Player.GetMousePosition(X, Y) || X < 0 || Y < 0 || X >= Width || Y >= Height
		|| !Player.DeprojectScreenPositionToWorld(X, Y, Ray, Direction) || Direction.Z > -0.1)
	{
		Model->SetVisibility(false);
		return false;
	}
	const FVector Location = Ray + Direction * ((Farm->GetActorLocation().Z + 4.0 - Ray.Z) / Direction.Z);
	Model->SetWorldLocation(Location);
	Model->SetVisibility(true);
	const FVector Local = FRotator(0, Farm->GetFenceYaw(), 0).UnrotateVector(Location - Farm->GetActorLocation());
	const bool bValid = FMath::Abs(Local.X) + BaseRadius + 40 < HalfSize.X
		&& FMath::Abs(Local.Y) + BaseRadius + 40 < HalfSize.Y && IsFree(Location);
	if (bValid != bCanInstall)
	{
		bCanInstall = bValid;
		Model->SetMaterial(0, bValid ? Definition->PreviewMaterial : Definition->BlockedMaterial);
	}
	return bValid;
}

FVector AFarmTurret::GetPreviewPosition() const
{
	return Model->GetComponentLocation();
}

bool AFarmTurret::HasCursor() const
{
	return Model->IsVisible();
}

bool AFarmTurret::IsFree(const FVector& Location) const
{
	TArray<FOverlapResult> Nearby;
	GetWorld()->OverlapMultiByObjectType(Nearby, Location, FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldDynamic), FCollisionShape::MakeSphere(MinSpacing),
		FCollisionQueryParams(SCENE_QUERY_STAT(FarmTurretSpace), false, this));
	for (const FOverlapResult& Hit : Nearby)
	{
		if (const auto* Other = Cast<AFarmTurret>(Hit.GetActor()))
		{
			if (FVector::DistSquared2D(Location, Other->GetActorLocation()) < FMath::Square(MinSpacing))
			{
				return false;
			}
		}
		if (const auto* Plant = Cast<UPotatoPlantTarget>(Hit.GetComponent()))
		{
			if (FVector::DistSquared2D(Location, Plant->GetComponentLocation()) < FMath::Square(110.0))
			{
				return false;
			}
		}
		if (const auto* Shop = Cast<UFarmWeaponShopTarget>(Hit.GetComponent()))
		{
			if (FVector::DistSquared2D(Location, Shop->GetInteractionPoint(Location)) < FMath::Square(180.0))
			{
				return false;
			}
		}
	}
	return true;
}

void AFarmTurret::Install()
{
	BaseOffer = Definition;
	Definition = DuplicateObject<UFarmTurretDefinition>(BaseOffer, this);
	SetActorLocation(GetPreviewPosition());
	Model->SetRelativeLocation(FVector::ZeroVector);
	Model->SetMaterial(0, nullptr);
	Model->SetCastShadow(true);
	Model->SetWorldRotation(FRotator(0, 180, 0));
	Footprint->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	FindEnemy();
}

void AFarmTurret::FindEnemy()
{
	AFarmMonster* Target = nullptr;
	double Best = FMath::Square(Definition->ProjectileRange);
	for (const auto& Entry : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
	{
		if (AFarmMonster* Enemy = Entry.Get(); Enemy && Enemy->GetHealth() > 0)
		{
			const double Distance = FVector::DistSquared2D(GetActorLocation(), Enemy->GetActorLocation());
			if (Distance < Best)
			{
				Target = Enemy;
				Best = Distance;
			}
		}
	}
	if (Target)
	{
		const FVector Start = GetActorLocation() + FVector(0, 0, 96);
		const FVector Direction = (Target->GetActorLocation() - Start).GetSafeNormal();
		Model->SetWorldRotation(Direction.GetSafeNormal2D().Rotation());
		FActorSpawnParameters Params;
		Params.Owner = this;
		Params.Instigator = GetInstigator();
		if (auto* Seed = GetWorld()->SpawnActor<AFarmPotatoProjectile>(Start, Direction.Rotation(), Params))
		{
			Seed->Launch(*Definition, Direction);
		}
	}
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AFarmTurret::FindEnemy, Target ? Definition->AttackInterval : 0.15f);
}

void AFarmTurret::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(AttackTimer);
	Super::EndPlay(EndPlayReason);
}

FFarmUpgradeQuote AFarmTurret::Quote(EFarmUpgrade Stat) const
{
	if (!BaseOffer || Stat >= EFarmUpgrade::Count)
	{
		return {};
	}
	const int32 Level = Levels[static_cast<int32>(Stat)];
	const int32 Cost = Level < 3 ? 4 + Level * 3 : 0;
	switch (Stat)
	{
	case EFarmUpgrade::Power:
		return {Definition->Damage, BaseOffer->Damage + .5f * (Level + 1), Cost};
	case EFarmUpgrade::Speed:
		return {Definition->AttackInterval, BaseOffer->AttackInterval * (1.f - .1f * (Level + 1)), Cost};
	default:
		return {Definition->ProjectileRange, BaseOffer->ProjectileRange + 100.f * (Level + 1), Cost};
	}
}

bool AFarmTurret::Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet)
{
	const FFarmUpgradeQuote Offer = Quote(Stat);
	if (Offer.Cost <= 0 || !Wallet.TrySpend(Offer.Cost))
	{
		return false;
	}
	++Levels[static_cast<int32>(Stat)];
	switch (Stat)
	{
	case EFarmUpgrade::Power:
		Definition->Damage = Offer.Next;
		break;
	case EFarmUpgrade::Speed:
		Definition->AttackInterval = Offer.Next;
		break;
	default:
		Definition->ProjectileRange = Offer.Next;
		break;
	}
	return true;
}
