#pragma once

#include "Effects/FarmHitFlash.h"
#include "GameFramework/Character.h"
#include "FarmSweetPotatoZombie.generated.h"

class UAnimSequenceBase;
class UFarmCombatEffects;
class USkeletalMesh;
class UPotatoHarvestComponent;
class UPotatoPlantTarget;

UCLASS()
class AFarmSweetPotatoZombie : public ACharacter
{
	GENERATED_BODY()

public:
	AFarmSweetPotatoZombie();
	void AssignPlots(const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& InPlots);

	UFUNCTION(BlueprintPure, Category = "Zombie")
	float GetHealth() const { return Health; }

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

private:
	void FindPlant();
	void Strike(UPotatoPlantTarget& Plant, const FVector& Direction, double Now);
	bool UpdateKnockback(float DeltaSeconds);

	UPROPERTY(EditDefaultsOnly, Category = "Zombie", meta = (ClampMin = "1"))
	float MaxHealth = 3.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie", meta = (Units = "cm", ClampMin = "1"))
	float AttackRange = 86.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie", meta = (Units = "s", ClampMin = "0.1"))
	float AttackInterval = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Zombie", meta = (Units = "s", ClampMin = "0.0"))
	float AttackWindup = .38f;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<USkeletalMesh> BodyMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	FTransform BodyTransform = FTransform::Identity;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> WalkAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Animation")
	TObjectPtr<UAnimSequenceBase> AttackAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects")
	TObjectPtr<UFarmCombatEffects> CombatEffects;

	TArray<TWeakObjectPtr<UPotatoHarvestComponent>> Plots;
	TWeakObjectPtr<UPotatoHarvestComponent> TargetPlot;
	TWeakObjectPtr<UPotatoPlantTarget> TargetPlant;
	FFarmHitFlash HitFlash;
	FVector KnockbackOffset = FVector::ZeroVector;
	float KnockbackElapsed = 0.0f;
	double NextAttackAt = 0.0;
	double ImpactAt = 0.0;
	float Health = 0.0f;
	bool bPlayingWalk = false;
};
