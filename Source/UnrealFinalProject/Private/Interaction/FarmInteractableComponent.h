#pragma once

#include "Components/SphereComponent.h"
#include "FarmInteractableComponent.generated.h"

class APlayerController;

UCLASS(Abstract)
class UFarmInteractableComponent : public USphereComponent
{
	GENERATED_BODY()

public:
	UFarmInteractableComponent();

	float GetInteractionRange() const { return InteractionRange; }
	float GetHoldDuration() const { return HoldDuration; }
	virtual FText GetInteractionText() const;
	virtual bool IsAvailable() const { return true; }
	virtual bool TryInteract(APlayerController& Player) { return false; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (Units = "cm", ClampMin = "1"))
	float InteractionRange = 135.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (Units = "s", ClampMin = "0.01"))
	float HoldDuration = 2.0f;
};
