#pragma once

#include "Interaction/FarmInteractableComponent.h"
#include "FarmWeaponShopTarget.generated.h"

class UFarmWeaponDefinition;

UCLASS(ClassGroup = (Farm), meta = (BlueprintSpawnableComponent))
class UFarmWeaponShopTarget : public UFarmInteractableComponent
{
	GENERATED_BODY()

public:
	UFarmWeaponShopTarget();
	virtual FVector GetInteractionPoint(const FVector& Origin) const override;
	virtual FText GetInteractionText() const override;
	virtual bool IsAvailable() const override;
	virtual bool TryInteract(APlayerController& Player) override;

	const TArray<TObjectPtr<UFarmWeaponDefinition>>& GetOffers() const { return WeaponOffers; }

private:
	UPROPERTY(EditAnywhere, Category = "Shop", meta = (Tooltip = "가판대에서 보여 줄 무기와 진열 순서"))
	TArray<TObjectPtr<UFarmWeaponDefinition>> WeaponOffers;
};
