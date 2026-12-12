#pragma once

#include "GameFramework/Actor.h"
#include "FarmTurret.generated.h"

class UFarmTurretDefinition;
class UCameraComponent;
class USphereComponent;

UCLASS()
class AFarmTurret : public AActor
{
	GENERATED_BODY()

public:
	AFarmTurret();
	bool BeginPlacement(APlayerController& Player, UFarmTurretDefinition& Offer);
	bool UpdatePlacement(APlayerController& Player);
	void Install();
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
	TObjectPtr<USphereComponent> Footprint;

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Model;

	UPROPERTY()
	TObjectPtr<UCameraComponent> Overview;

	UPROPERTY()
	TObjectPtr<UFarmTurretDefinition> Definition;

	FTimerHandle AttackTimer;
	bool bCanInstall = false;
};
