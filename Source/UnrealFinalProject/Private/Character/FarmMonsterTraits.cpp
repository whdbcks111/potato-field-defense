#include "Character/FarmMonster.h"

#include "Audio/FarmSoundManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/FarmImpactBurst.h"
#include "Effects/FarmSeedImpact.h"
#include "Effects/FarmCombatEffects.h"
#include "Components/CapsuleComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/DamageEvents.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "UI/FarmCropHealthBar.h"

UMeshComponent* AFarmMonster::BodyVisual() const
{
	return GetMesh();
}

void AFarmMonster::SetRank(bool bInBoss, bool bInElite)
{
	bBoss = bInBoss;
	UFarmSoundManager::Cue(this, EntranceCue, bBoss ? .54f : bInElite ? .24f : .16f, bInElite ? .88f : 1.f);
	bElite = bInElite && !bBoss;
	if (!bBoss && !bElite)
	{
		return;
	}
	const float OldHeight = GetCapsuleComponent()->GetScaledCapsuleHalfHeight();
	const float Scale = bBoss ? (Trait == EFarmTrait::Root ? 1.45f : 1.78f) : 1.22f;
	SetActorScale3D(FVector(Scale));
	// 발을 지면에 고정하고 머리 위로 체력바를 올린다. 공격 예고는 월드 좌표를 유지한다.
	AddActorWorldOffset(FVector(0, 0, GetCapsuleComponent()->GetScaledCapsuleHalfHeight() - OldHeight));
	if (bBoss && HealthIndicator.IsValid())
	{
		const FBoxSphereBounds& Bounds = BodyVisual()->Bounds;
		const double Top = Bounds.Origin.Z + Bounds.BoxExtent.Z - GetActorLocation().Z;
		const double Height = FMath::Max(Top / Scale, 185.) + HealthBarGap;
		HealthIndicator->SetRelativeLocation(FVector(0, 0, Height));
	}
}

void AFarmMonster::Push(float Distance, FVector Direction)
{
	if (PushScale > 0.f && Health > 0.f && Warnings.IsEmpty())
	{
		KnockbackOffset += Direction.GetSafeNormal2D() * Distance * PushScale;
		KnockbackElapsed = 0.f;
	}
}

void AFarmMonster::Ignite(float Strength)
{
	if (!TicksLeft)
	{
		BurnAt = GetWorld()->GetTimeSeconds() + .5;
	}
	BurnDamage = FMath::Max(BurnDamage, Strength);
	TicksLeft = 4;
}

void AFarmMonster::Expose(float Duration)
{
	ExposedUntil = FMath::Max(ExposedUntil, GetWorld()->GetTimeSeconds() + Duration);
}

void AFarmMonster::UpdatePace(double Now)
{
	const float Chilled = SlowUntil > Now ? 1.f - FrostPenalty : 1.f;
	const float Haste = HasteUntil > Now ? (Trait == EFarmTrait::Skater ? 2.15f : 1.3f) : 1.f;
	GetCharacterMovement()->MaxWalkSpeed = UnslowedSpeed * Chilled * Haste;
}

void AFarmMonster::UpdateStatusEffects(double Now)
{
	if (!CombatEffects || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const bool bAlive = Health > 0.f;
	const float Scale = FMath::Clamp(GetCapsuleComponent()->GetScaledCapsuleHalfHeight() / 75.f, .8f, 2.5f);
	AFarmSeedImpact::Follow(FireEffect, *this, CombatEffects->Flames, bAlive && TicksLeft > 0, Scale);
	AFarmSeedImpact::Follow(FrostEffect, *this, CombatEffects->IceShards, bAlive && Now < FrostUntil, Scale);
	AFarmSeedImpact::Follow(StickyEffect, *this, CombatEffects->StickyDrops, bAlive && Now < StickyUntil, Scale);
	AFarmSeedImpact::Follow(MarkEffect, *this, CombatEffects->Blossom, bAlive && Now < ExposedUntil, Scale);
}

void AFarmMonster::AdvanceTraits(double Now)
{
	if (TicksLeft && Now >= BurnAt)
	{
		--TicksLeft;
		BurnAt += .5;
		TakeDamage(BurnDamage, FDamageEvent(), nullptr, this);
		if (!TicksLeft)
		{
			BurnDamage = 0.f;
		}
		if (Health <= 0.f)
		{
			return;
		}
	}
	if ((SlowUntil > 0 && Now >= SlowUntil) || (HasteUntil > 0 && Now >= HasteUntil))
	{
		if (Now >= SlowUntil)
		{
			SlowUntil = 0.;
		}
		if (Now >= HasteUntil)
		{
			HasteUntil = 0.;
		}
		UpdatePace(Now);
	}
	if (Now < NextSkill)
	{
		return;
	}
	NextSkill = Now + 4.;
	if (Trait == EFarmTrait::Skater)
	{
		HasteUntil = Now + 1.3;
		UpdatePace(Now);
	}
	else if (Trait == EFarmTrait::Medic || Trait == EFarmTrait::Piper)
	{
		AidAllies(Now);
	}
}

void AFarmMonster::AidAllies(double Now)
{
	int32 Helped = 0;
	for (const auto& Ref : GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetMonsters())
	{
		AFarmMonster* Other = Ref.Get();
		if (!Other || Other == this || Other->Health <= 0.f || Other->IsBoss()
			|| FVector::DistSquared2D(GetActorLocation(), Other->GetActorLocation()) > FMath::Square(470.f))
		{
			continue;
		}
		if (Trait == EFarmTrait::Medic)
		{
			if (Other->Health >= Other->MaxHealth)
			{
				continue;
			}
			Other->Health = FMath::Min(Other->MaxHealth, Other->Health + Other->MaxHealth * .2f);
			if (Other->HealthBar.IsValid())
			{
				Other->HealthBar->ShowHealth(Other->Health / Other->MaxHealth);
			}
		}
		else
		{
			Other->HasteUntil = Now + 2.4;
			Other->UpdatePace(Now);
		}
		AFarmImpactBurst::Arc(*GetWorld(), CombatEffects, GetActorLocation(), Other->GetActorLocation());
		if (Helped == 0)
		{
			UFarmSoundManager::Cue(this, Trait == EFarmTrait::Medic ? TEXT("Milk") : TEXT("Flute"), .21f);
		}
		if (++Helped == 3)
		{
			break;
		}
	}
}

float AFarmMonster::GetWindupProgress() const
{
	return Warnings.IsEmpty() ? 0.f : FMath::Clamp(1.f - float(ImpactAt - GetWorld()->GetTimeSeconds()) / AttackWindup, 0.f, 1.f);
}

void AFarmMonster::Telegraph(const UPotatoPlantTarget& Plant)
{
	float Radius;
	int32 Count = 1;
	switch (Trait)
	{
	case EFarmTrait::Brute:
		Radius = 155.f;
		break;
	case EFarmTrait::Chef:
		Radius = 244.f;
		break;
	case EFarmTrait::Sage:
		Radius = 140.f;
		Count = 2;
		break;
	case EFarmTrait::King:
		Radius = 182.f;
		Count = 2;
		break;
	case EFarmTrait::Root:
		Radius = 130.f;
		Count = Health < MaxHealth * .5f ? 5 : 3;
		break;
	default:
		return;
	}
	Warnings.Add({Plant.GetComponentLocation(), Radius});
	if (Count > 1)
	{
		TArray<FVector> Nearby;
		for (const auto& Plot : Plots)
		{
			if (Plot.IsValid())
			{
				Plot->CollectPlants(Nearby);
			}
		}
		const FVector Here = GetActorLocation();
		Nearby.Sort([Here](const FVector& A, const FVector& B)
		{
			return FVector::DistSquared2D(Here, A) < FVector::DistSquared2D(Here, B);
		});
		for (const FVector& Candidate : Nearby)
		{
			if (!Warnings.ContainsByPredicate([&](const FFarmWarning& Area)
			{
				return FVector::DistSquared2D(Area.Center, Candidate) < FMath::Square(Radius * 2.f);
			}))
			{
				Warnings.Add({Candidate, Radius});
				if (Warnings.Num() >= Count)
				{
					break;
				}
			}
		}
	}
	UFarmSoundManager::Cue(this, TEXT("Alert"), .35f, bBoss ? .8f : 1.15f);
}

void AFarmMonster::OnImpact()
{
	UFarmSoundManager::Cue(this, Trait == EFarmTrait::Root ? TEXT("Thorns") : TEXT("Slam"), .48f);
}
