#pragma once

#include "GameFramework/Actor.h"
#include "Interaction/FarmInteractableComponent.h"
#include "FarmTurret.generated.h"

class UFarmTurretDefinition;
class UPotatoWalletComponent;

enum class EFarmUpgrade : uint8 { Power, Speed, Range, Count };

struct FFarmUpgradeQuote
{
	float Current;
	float Next;
	int32 Cost;
};

UCLASS()
class UFarmTurretTarget : public UFarmInteractableComponent
{
	GENERATED_BODY()

public:
	UFarmTurretTarget();
	virtual FText GetInteractionText() const override;
	virtual bool TryInteract(APlayerController& Player) override;
};

UCLASS()
class AFarmTurret : public AActor
{
	GENERATED_BODY()

public:
	AFarmTurret();
	bool BeginPlacement(UFarmTurretDefinition& Offer);
	bool UpdatePlacement(APlayerController& Player);
	void Install();
	FFarmUpgradeQuote Quote(EFarmUpgrade Stat) const;
	bool Upgrade(EFarmUpgrade Stat, UPotatoWalletComponent& Wallet);
	const UFarmTurretDefinition& GetOffer() const { return *Definition; }
	FVector GetPreviewPosition() const;
	bool HasCursor() const;
	bool CanInstall() const { return bCanInstall; }

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool IsFree(const FVector& Location) const;
	void FindEnemy();

	UPROPERTY()
	TObjectPtr<UFarmTurretTarget> Footprint;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Model;

	UPROPERTY()
	TObjectPtr<UFarmTurretDefinition> BaseOffer;

	UPROPERTY()
	TObjectPtr<UFarmTurretDefinition> Definition;

	uint8 Levels[static_cast<int32>(EFarmUpgrade::Count)] = {};
	FTimerHandle AttackTimer;
	bool bCanInstall = false;
};
