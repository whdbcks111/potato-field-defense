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
	virtual float GetHoldDuration() const { return HoldDuration; }
	virtual FVector GetInteractionPoint(const FVector& Origin) const { return GetComponentLocation(); }
	virtual FText GetInteractionText() const;
	virtual void SetInteractionFocus(bool bFocused) {}
	virtual bool IsAvailable() const { return true; }
	virtual bool TryInteract(APlayerController& Player) { return false; }

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (Units = "cm", ClampMin = "1"))
	float InteractionRange = 135.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction", meta = (Units = "s", ClampMin = "0.0", Tooltip = "0초면 버튼을 한 번 눌렀을 때 즉시 실행한다."))
	float HoldDuration = 2.0f;
};
