#pragma once

#include "Components/ActorComponent.h"
#include "PotatoWalletComponent.generated.h"

DECLARE_MULTICAST_DELEGATE_ThreeParams(FPotatoesHarvested, int32, int32, const FVector&);

UCLASS()
class UPotatoWalletComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintPure, Category = "Potatoes")
	int32 GetPotatoCount() const { return PotatoCount; }

	void StoreHarvest(int32 Amount, const FVector& Position);
	bool TrySpend(int32 Amount);
	FPotatoesHarvested OnPotatoesHarvested;

private:
	UPROPERTY(VisibleInstanceOnly, Category = "Potatoes")
	int32 PotatoCount = 0;
};
