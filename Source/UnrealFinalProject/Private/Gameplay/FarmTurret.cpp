#include "Gameplay/FarmTurret.h"

#include "Character/FarmPlayerController.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Character/FarmMonster.h"
#include "Components/SphereComponent.h"
#include "Effects/FarmSeedImpact.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Engine/OverlapResult.h"
#include "SceneView.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/FarmPerks.h"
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

bool UFarmTurretTarget::IsAvailable() const
{
	return IsQueryCollisionEnabled() && IsValid(GetOwner()) && !GetOwner()->IsActorBeingDestroyed();
}

void UFarmTurretTarget::SetInteractionFocus(bool bFocused)
{
	if (auto* Tower = Cast<AFarmTurret>(GetOwner()))
	{
		Tower->Highlight(bFocused);
	}
}

void AFarmTurret::Highlight(bool bFocused)
{
	// M_PP_FarmToon에서 17·18은 작물, 19는 선택된 포탑에 쓴다.
	Model->SetCustomDepthStencilValue(bFocused ? 19 : 0);
	Model->SetRenderCustomDepth(bFocused);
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
		&& FMath::Abs(Local.Y) + BaseRadius + 40 < HalfSize.Y && Farm->IsClearOfRoads(Location, BaseRadius) && IsFree(Location);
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

UFarmTurretTarget* AFarmTurret::FindUpgradeTargetAtCursor(const APlayerController& Player)
{
	const auto* Registry = Player.GetWorld()->GetSubsystem<UFarmMonsterRegistry>();
	const ULocalPlayer* Local = Player.GetLocalPlayer();
	float X, Y;
	if (!Registry || Registry->GetTowers().IsEmpty() || !Local || !Local->ViewportClient || !Player.GetMousePosition(X, Y))
	{
		return nullptr;
	}

	FSceneViewProjectionData View;
	FViewport* Viewport = Local->ViewportClient->Viewport;
	if (!Viewport || !Local->GetProjectionData(Viewport, View))
	{
		return nullptr;
	}
	const FIntRect& Rect = View.GetConstrainedViewRect();
	if (!Rect.Contains(FIntPoint(FMath::FloorToInt(X), FMath::FloorToInt(Y))))
	{
		return nullptr;
	}

	// 투영은 한 번 준비하고, 모델 크기에 커서 여유를 더해 화면에서 가장 가까운 한 기를 고른다.
	const FMatrix Projection = View.ComputeViewProjectionMatrix();
	const double Padding = FMath::Clamp(Rect.Height() * .016, 8., 24.);
	const double FocalLength = .5 * Rect.Width() * View.ProjectionMatrix.M[0][0];
	const FVector2D Cursor(X, Y);
	double BestDistance = TNumericLimits<double>::Max();
	UFarmTurretTarget* Best = nullptr;
	for (const auto& WeakTower : Registry->GetTowers())
	{
		const AFarmTurret* Tower = WeakTower.Get();
		if (!Tower || !Tower->Footprint->IsAvailable() || Tower->IsHidden() || !Tower->Model->IsVisible())
		{
			continue;
		}
		const FBoxSphereBounds& Bounds = Tower->Model->Bounds;
		const FVector4 Clip = Projection.TransformFVector4(FVector4(Bounds.Origin, 1.));
		if (Clip.W <= 0 || FMath::Abs(Clip.X) > Clip.W || FMath::Abs(Clip.Y) > Clip.W)
		{
			continue;
		}

		const FVector2D Center(Rect.Min.X + .5 * Rect.Width() * (1. + Clip.X / Clip.W),
			Rect.Min.Y + .5 * Rect.Height() * (1. - Clip.Y / Clip.W));
		const double Radius = Bounds.BoxExtent.GetMax() * FocalLength / Clip.W + Padding;
		const double Distance = FVector2D::DistSquared(Cursor, Center);
		if (Distance <= FMath::Square(Radius) && Distance < BestDistance)
		{
			Best = Tower->Footprint;
			BestDistance = Distance;
		}
	}
	return Best;
}

FVector AFarmTurret::GetStarAnchor() const
{
	return Model->Bounds.Origin + FVector::UpVector * Model->Bounds.BoxExtent.Z;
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
	GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->AddTower(*this);
	FindEnemy();
}

float AFarmTurret::DelayScale(const UFarmMonsterRegistry& Registry) const
{
	float Scale = GetWorld()->GetSubsystem<UFarmPerks>()->Delay(true);
	int32 BestRally = 0;
	for (const auto& Weak : Registry.GetTowers())
	{
		const auto* Other = Weak.Get();
		if (Other && Other != this && Other->Definition->Technique == EFarmTechnique::Rally &&
			Other->Definition->Covers(Other->GetActorLocation(), GetActorLocation()))
		{
			BestRally = FMath::Max(BestRally, Other->Definition->RallyReductionPercent);
		}
	}
	if (BestRally > 0)
	{
		Scale *= 1.f - .01f * BestRally;
		if (Definition->CombatEffects)
		{
			AFarmSeedImpact::Play(*GetWorld(), Definition->CombatEffects->Rally, GetActorLocation());
		}
	}
	for (const auto& Weak : Registry.GetMonsters())
	{
		const auto* Enemy = Weak.Get();
		if (Enemy && Enemy->JamsTowers() && FVector::DistSquared2D(GetActorLocation(), Enemy->GetActorLocation()) < FMath::Square(480.f))
		{
			return Scale * 1.45f;
		}
	}
	return Scale;
}

void AFarmTurret::FindEnemy()
{
	const auto* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>();
	const bool bHunter = Definition->Technique == EFarmTechnique::Hunter;
	AFarmMonster* Target = nullptr;
	double Best = TNumericLimits<double>::Max();
	for (const auto& Entry : Registry->GetMonsters())
	{
		if (AFarmMonster* Enemy = Entry.Get(); Enemy && Enemy->GetHealth() > 0)
		{
			const double Distance = FVector::DistSquared2D(GetActorLocation(), Enemy->GetActorLocation());
			const double Score = bHunter ? -Enemy->GetMaxHealth() : Distance;
			if (Distance <= FMath::Square(Definition->ProjectileRange) && Score < Best)
			{
				Target = Enemy;
				Best = Score;
			}
		}
	}
	float Delay = .15f;
	if (Target)
	{
		const float Power = GetWorld()->GetSubsystem<UFarmPerks>()->IsEcho(true, ++AttackNumber) ? 2.f : 1.f;
		Delay = Definition->AttackInterval * DelayScale(*Registry);
		FireAt(*Target, Power, true);
		if (Definition->Technique == EFarmTechnique::Fan)
		{
			int32 Count = 1;
			for (const auto& Entry : Registry->GetMonsters())
			{
				AFarmMonster* Other = Entry.Get();
				if (Other && Other != Target && Other->GetHealth() > 0.f &&
					FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation()) <= FMath::Square(Definition->ProjectileRange))
				{
					FireAt(*Other, Power, false);
					if (++Count >= Definition->Volley)
					{
						break;
					}
				}
			}
		}
		else if (Definition->Technique == EFarmTechnique::Income)
		{
			if (auto* Raid = Registry->GetDirector(); Raid && IncomeWave != Raid->GetWaveNumber())
			{
				IncomeWave = Raid->GetWaveNumber();
				if (Definition->CombatEffects)
				{
					AFarmSeedImpact::Play(*GetWorld(), Definition->CombatEffects->Income, GetActorLocation());
				}
				Raid->Reward(Definition->IncomePotatoes, GetActorLocation() + FVector(0, 0, 170));
			}
		}
	}
	GetWorldTimerManager().SetTimer(AttackTimer, this, &AFarmTurret::FindEnemy, Delay);
}

void AFarmTurret::FireAt(AFarmMonster& Target, float Power, bool bPrimary)
{
	const FVector Start = GetActorLocation() + FVector(0, 0, 96);
	const FVector Direction = (Target.GetActorLocation() - Start).GetSafeNormal();
	if (bPrimary)
	{
		Model->SetWorldRotation(Direction.GetSafeNormal2D().Rotation());
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = GetInstigator();
	if (auto* Seed = GetWorld()->SpawnActor<AFarmPotatoProjectile>(Start, Direction.Rotation(), Params))
	{
		Seed->Launch(*Definition, Direction, Power, bPrimary, &Target);
	}
}

void AFarmTurret::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(AttackTimer);
	if (BaseOffer)
	{
		if (auto* Registry = GetWorld()->GetSubsystem<UFarmMonsterRegistry>())
		{
			Registry->RemoveTower(*this);
		}
	}
	Super::EndPlay(EndPlayReason);
}

int32 AFarmTurret::GetDismantleRefund() const
{
	return BaseOffer ? BaseOffer->PotatoPrice / 2 : 0;
}

FFarmUpgradeQuote AFarmTurret::Quote(EFarmUpgrade Stat) const
{
	const bool bDiscount = GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Thrift);
	return BaseOffer ? Levels.Quote(Stat, *BaseOffer, *Definition, bDiscount) : FFarmUpgradeQuote{};
}

bool AFarmTurret::Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet)
{
	const bool bDiscount = GetWorld()->GetSubsystem<UFarmPerks>()->Has(EFarmPerk::Thrift);
	if (!BaseOffer || !Levels.Buy(Stat, *BaseOffer, *Definition, Wallet, bDiscount))
	{
		return false;
	}
	LevelChangedAt = GetWorld()->GetTimeSeconds();
	if (Stat == EFarmUpgrade::Range || Stat == EFarmUpgrade::Growth || Stat == EFarmUpgrade::Harvest)
	{
		GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->RefreshCultivation(*this);
	}
	return true;
}
