#pragma once

#include "GameFramework/Actor.h"
#include "FarmPotatoProjectile.generated.h"

enum class EFarmImpactKind : uint8;
class UFarmWeaponDefinition;
class UFarmTurretDefinition;
class UFarmCombatEffects;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class AFarmPotatoProjectile : public AActor
{
	GENERATED_BODY()

public:
	AFarmPotatoProjectile();
	void Launch(const UFarmWeaponDefinition& Weapon, const FVector& Direction);

private:
	UFUNCTION()
	void Impact(const FHitResult& Hit);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USphereComponent> Collision;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Visual;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UProjectileMovementComponent> Movement;

	UPROPERTY(Transient)
	TObjectPtr<UFarmCombatEffects> CombatEffects;

	UPROPERTY(Transient)
	TObjectPtr<const UFarmTurretDefinition> Turret;

	EFarmImpactKind ImpactKind{};
	FVector TravelDirection = FVector::ZeroVector;
	float Damage = 0.0f;
	float SplashRadius = 0.0f;
};
