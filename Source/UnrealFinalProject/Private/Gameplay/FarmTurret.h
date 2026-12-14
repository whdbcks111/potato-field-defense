#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/FarmInteractableComponent.h"
#include "Item/FarmGearLevels.h"
#include "FarmTurret.generated.h"

class UFarmTurretDefinition;
class UPotatoWalletComponent;

UCLASS()
class UFarmTurretTarget : public UFarmInteractableComponent
{
	GENERATED_BODY()

public:
	UFarmTurretTarget();
	virtual bool IsAvailable() const override;
	virtual void SetInteractionFocus(bool bFocused) override;
	virtual FText GetInteractionText() const override;
	virtual bool TryInteract(APlayerController& Player) override;
};

UCLASS()
class AFarmTurret : public AActor
{
	GENERATED_BODY()

public:
	AFarmTurret();
	static UFarmTurretTarget* FindUpgradeTargetAtCursor(const APlayerController& Player);
	bool BeginPlacement(UFarmTurretDefinition& Offer);
	bool UpdatePlacement(APlayerController& Player);
	void Install();
	void Highlight(bool bFocused);
	FFarmUpgradeQuote Quote(EFarmUpgrade Stat) const;
	bool Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet);
	const UFarmTurretDefinition& GetOffer() const { return *Definition; }
	int32 GetDismantleRefund() const;
	int32 GetUpgradeCount() const { return Levels.GetTotalLevel(); }
	FVector GetStarAnchor() const;
	float GetLevelChangedAt() const { return LevelChangedAt; }
	FVector GetPreviewPosition() const;
	bool HasCursor() const;
	bool CanInstall() const { return bCanInstall; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsFree(const FVector& Location) const;
	void FindEnemy();
	void FireAt(class AFarmMonster& Target, float Power, bool bPrimary);
	float DelayScale(const class UFarmMonsterRegistry& Registry) const;
	int32 AttackNumber = 0;
	int32 IncomeWave = 0;

	UPROPERTY()
	TObjectPtr<UFarmTurretTarget> Footprint;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Model;

	UPROPERTY()
	TObjectPtr<UFarmTurretDefinition> BaseOffer;

	UPROPERTY()
	TObjectPtr<UFarmTurretDefinition> Definition;

	FFarmGearLevels Levels;
	float LevelChangedAt = 0.f;
	FTimerHandle AttackTimer;
	bool bCanInstall = false;
};
