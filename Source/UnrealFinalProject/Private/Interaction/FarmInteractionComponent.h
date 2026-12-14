#pragma once

#include "Components/ActorComponent.h"
#include "FarmInteractionComponent.generated.h"

class APlayerController;
class APawn;
class UFarmInteractableComponent;

UCLASS()
class UFarmInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void UpdateInteraction(APlayerController& Player);
	void BeginHold(APlayerController& Player);
	void CancelHold();
	void Reset();
	const UFarmInteractableComponent* GetFocusedTarget() const { return FocusedTarget.Get(); }
	const UFarmInteractableComponent* GetHeldTarget() const { return HeldTarget.Get(); }
	bool IsCursorFocus() const { return bCursorFocus; }
	float GetHoldProgress() const;
	bool CanInteract(const APawn& Pawn, const UFarmInteractableComponent& Target) const;

private:
	void SetTarget(UFarmInteractableComponent* Target);
	void FindTarget(const APlayerController& Player, const APawn& Pawn);

	TWeakObjectPtr<UFarmInteractableComponent> FocusedTarget;
	TWeakObjectPtr<UFarmInteractableComponent> HeldTarget;
	TWeakObjectPtr<const APawn> LastPawn;
	double HoldStartedAt = 0;
	bool bCursorFocus = false;
	double NextScanAt = 0;
};
