#include "Combat/FarmWeaponAttackComponent.h"

#include "Character/FarmMonster.h"
#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "Gameplay/FarmPerks.h"
#include "GameFramework/PlayerController.h"
#include "Item/FarmWeaponDefinition.h"
#include "Projectile/FarmPotatoProjectile.h"

FVector UFarmWeaponAttackComponent::GetCursorAim(const APlayerController& Player, APawn& Pawn)
{
	FVector Direction = Pawn.GetActorForwardVector().GetSafeNormal2D();
	FVector RayOrigin;
	FVector RayDirection;
	if (Player.DeprojectMousePositionToWorld(RayOrigin, RayDirection) && RayDirection.Z < -UE_KINDA_SMALL_NUMBER)
	{
		const UCapsuleComponent* Capsule = Pawn.FindComponentByClass<UCapsuleComponent>();
		const float GroundZ = Pawn.GetActorLocation().Z - (Capsule ? Capsule->GetScaledCapsuleHalfHeight() : 0.0f);
		const double Distance = (GroundZ - RayOrigin.Z) / RayDirection.Z;
		FVector AimPoint = RayOrigin + RayDirection * Distance;
		FHitResult CursorHit;
		const FCollisionQueryParams Params(SCENE_QUERY_STAT(FarmAim), false, &Pawn);
		Player.GetWorld()->SweepSingleByObjectType(CursorHit, RayOrigin, RayOrigin + RayDirection * 6000.0, FQuat::Identity,
			FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(14.0f), Params);
		if (const AFarmMonster* Enemy = Cast<AFarmMonster>(CursorHit.GetActor()))
		{
			AimPoint = Enemy->GetActorLocation();
		}
		const FVector TowardMouse = AimPoint - Pawn.GetActorLocation();
		if (Distance > 0.0 && TowardMouse.SizeSquared2D() > FMath::Square(24.0f))
		{
			Direction = TowardMouse.GetSafeNormal2D();
		}
	}
	return Direction;
}

bool UFarmWeaponAttackComponent::TryFire(APawn& Pawn, const UFarmWeaponDefinition& Weapon, const FVector& AimDirection)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const FVector Direction = AimDirection.GetSafeNormal2D();
	if (Now < NextAllowedAttack || !Weapon.ProjectileMesh || Direction.IsNearlyZero())
	{
		return false;
	}

	Pawn.SetActorRotation(Direction.Rotation());
	const FVector Start = Pawn.GetActorLocation() + Direction * 42.0f + FVector(0, 0, 8);
	FActorSpawnParameters Spawn;
	Spawn.Owner = &Pawn;
	Spawn.Instigator = &Pawn;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	bool bFired = false;
	const UFarmPerks* Perks = GetWorld()->GetSubsystem<UFarmPerks>();
	const bool bCombo = Weapon.Technique == EFarmTechnique::Combo && ChipCount == 4;
	const bool bEcho = Perks->IsEcho(false, AttackNumber + 1);
	const float Power = (bCombo ? 3.f : 1.f) * (bEcho ? 2.f : 1.f);
	for (int32 Index = 0; Index < Weapon.Volley; ++Index)
	{
		const FVector Aim = Direction.RotateAngleAxis((Index - .5f * (Weapon.Volley - 1)) * 13.f, FVector::UpVector);
		if (auto* Shot = GetWorld()->SpawnActor<AFarmPotatoProjectile>(Start, Aim.Rotation(), Spawn))
		{
			Shot->Launch(Weapon, Aim, Power, Index == 0);
			bFired = true;
		}
	}
	if (bFired)
	{
		++AttackNumber;
		if (Weapon.Technique == EFarmTechnique::Combo)
		{
			ChipCount = (ChipCount + 1) % 5;
		}
		NextAllowedAttack = Now + Weapon.AttackInterval * Perks->Delay(false);
	}
	return bFired;
}
