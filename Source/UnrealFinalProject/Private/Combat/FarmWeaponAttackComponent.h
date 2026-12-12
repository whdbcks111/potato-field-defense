#pragma once

#include "Components/ActorComponent.h"
#include "FarmWeaponAttackComponent.generated.h"

class UFarmWeaponDefinition;

UCLASS()
class UFarmWeaponAttackComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool TryFire(APawn& Pawn, const UFarmWeaponDefinition& Weapon, const FVector& AimDirection);
	static FVector GetCursorAim(const APlayerController& Player, APawn& Pawn);

private:
	double NextAllowedAttack = 0.0;
};
