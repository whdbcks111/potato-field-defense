#pragma once

#include "GameFramework/Actor.h"
#include "FarmPotatoProjectile.generated.h"

enum class EFarmImpactKind : uint8;
class UFarmWeaponDefinition;
class AFarmMonster;
class AFarmSeedImpact;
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
	void SpreadFood();
	void UpdateGround();
	void ContinueShot(AFarmMonster& First);
	void AdvanceShot();
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	void AddLinks(AFarmMonster& First, TSet<AFarmMonster*>& Targets) const;
	bool bTower = false;
	bool bLanded = false;
	FVector Start;
	FTimerHandle EffectTimer;
	TWeakObjectPtr<AFarmSeedImpact> FlightEffect;
	TWeakObjectPtr<AFarmMonster> BounceTarget;
	TSet<TWeakObjectPtr<AFarmMonster>> Pierced;
	FVector SegmentStart = FVector::ZeroVector;
	float TravelSeconds = 0.f;
	bool bPoweredChip = false;
	double NextSizzle = 0.;

	EFarmImpactKind ImpactKind{};
	FVector TravelDirection = FVector::ZeroVector;
	float Damage = 0.0f;
	float SplashRadius = 0.0f;
};
