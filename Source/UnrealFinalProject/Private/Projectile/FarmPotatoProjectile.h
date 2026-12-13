#pragma once

#include "GameFramework/Actor.h"
#include "FarmPotatoProjectile.generated.h"

enum class EFarmImpactKind : uint8;
class UFarmWeaponDefinition;
class AFarmMonster;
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
	void Launch(const UFarmWeaponDefinition& Weapon, FVector Direction, float Power, bool bSound, AFarmMonster* Target = nullptr);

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
	TObjectPtr<const UFarmWeaponDefinition> Recipe;

	virtual void LifeSpanExpired() override;
	void ApplyHit(AFarmMonster& Enemy, FVector Direction, const FHitResult& Hit);
	void SpreadGratin();
	void Sizzle();
	void AddLinks(AFarmMonster& First, TSet<AFarmMonster*>& Targets) const;
	bool bTower = false;
	bool bLanded = false;
	FVector Start;
	FTimerHandle HeatTimer;
	double NextSizzle = 0.;

	EFarmImpactKind ImpactKind{};
	FVector TravelDirection = FVector::ZeroVector;
	float Damage = 0.0f;
	float SplashRadius = 0.0f;
};
