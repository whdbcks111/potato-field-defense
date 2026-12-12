#pragma once

#include "Effects/FarmHitFlash.h"
#include "GameFramework/Character.h"
#include "FarmMonster.generated.h"

class UAnimSequenceBase;
class UFarmCropHealthBar;
class UFarmCombatEffects;
class USkeletalMesh;
class UPotatoHarvestComponent;
class UPotatoPlantTarget;

UCLASS(Abstract, Blueprintable)
class AFarmMonster : public ACharacter
{
	GENERATED_BODY()

public:
	AFarmMonster();
	void ApplyFrost(float Duration);
	void StartRaid(const TArray<TWeakObjectPtr<UPotatoHarvestComponent>>& InPlots, float HealthScale, float SpeedScale);

	UFUNCTION(BlueprintPure, Category = "Monster")
	float GetHealth() const { return Health; }

	UFUNCTION(BlueprintPure, Category = "Monster")
	float GetMaxHealth() const { return MaxHealth; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void LifeSpanExpired() override;
	virtual float TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) override;

	/** 기본 행동은 가까운 포기를 공격한다. 특수 몬스터는 이동과 공격 선택을 교체할 수 있다. */
	virtual void UpdateBehavior(float DeltaSeconds);

	UFUNCTION(BlueprintNativeEvent, Category = "Monster")
	void PerformPlantAttack(UPotatoPlantTarget* Plant, FVector Direction);

private:
	void FindPlant();
	void Strike(UPotatoPlantTarget& Plant, const FVector& Direction, double Now);
	bool UpdateKnockback(float DeltaSeconds);

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (ClampMin = "1"))
	float MaxHealth = 6.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (ClampMin = "0", ClampMax = "1", Tooltip = "밀려나는 거리의 배율. 0이면 공격도 끊기지 않는다."))
	float PushScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (ClampMin = "0", ClampMax = "1", Tooltip = "서리에 의한 이동 속도 감소율"))
	float FrostPenalty = .40f;

	UPROPERTY(EditDefaultsOnly, Category = "Appearance")
	TObjectPtr<UMaterialInterface> BodyColor;

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (Units = "cm", ClampMin = "1"))
	float AttackRange = 86.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (Units = "s", ClampMin = "0.1"))
	float AttackInterval = 1.3f;

	UPROPERTY(EditDefaultsOnly, Category = "Monster", meta = (Units = "s", ClampMin = "0.0"))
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

	UPROPERTY(EditDefaultsOnly, Category = "Monster|UI")
	TSubclassOf<UFarmCropHealthBar> HealthBarClass;

	UPROPERTY(EditDefaultsOnly, Category = "Monster|UI", meta = (Units = "cm", ToolTip = "캡슐 꼭대기에서 체력바까지의 높이"))
	float HealthBarGap = 24.0f;

	TWeakObjectPtr<UFarmCropHealthBar> HealthBar;
	TArray<TWeakObjectPtr<UPotatoHarvestComponent>> Plots;
	TWeakObjectPtr<UPotatoHarvestComponent> TargetPlot;
	TWeakObjectPtr<UPotatoPlantTarget> TargetPlant;
	FFarmHitFlash HitFlash;
	FVector KnockbackOffset = FVector::ZeroVector;
	float KnockbackElapsed = 0.0f;
	double NextAttackAt = 0.0;
	double ImpactAt = 0.0;
	float Health = 0.0f;
	float UnslowedSpeed = 0.0f;
	double FrostUntil = 0.0;
	bool bPlayingWalk = false;
};
