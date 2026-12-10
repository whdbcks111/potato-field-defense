#include "Inventory/PotatoWalletComponent.h"

void UPotatoWalletComponent::StoreHarvest(int32 Amount, const FVector& Position)
{
	const int32 Granted = FMath::Clamp(Amount, 0, MAX_int32 - PotatoCount);
	if (Granted == 0)
	{
		return;
	}

	PotatoCount += Granted;
	OnPotatoesHarvested.Broadcast(Granted, PotatoCount, Position);
}
