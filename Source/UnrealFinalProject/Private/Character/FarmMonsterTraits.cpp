#include "Character/FarmMonster.h"

#include "Audio/FarmSoundManager.h"
#include "Components/SkeletalMeshComponent.h"
#include "Effects/FarmImpactBurst.h"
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
	bElite = bInElite;
	if (bElite)
	{
		SetActorScale3D(FVector(1.22f));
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
	const float Chilled = FrostUntil > Now ? 1.f - FrostPenalty : 1.f;
	const float Haste = HasteUntil > Now ? (Trait == EFarmTrait::Skater ? 2.15f : 1.3f) : 1.f;
	GetCharacterMovement()->MaxWalkSpeed = UnslowedSpeed * Chilled * Haste;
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
	if ((FrostUntil > 0 && Now >= FrostUntil) || (HasteUntil > 0 && Now >= HasteUntil))
	{
		if (Now >= FrostUntil)
		{
			FrostUntil = 0.;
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
