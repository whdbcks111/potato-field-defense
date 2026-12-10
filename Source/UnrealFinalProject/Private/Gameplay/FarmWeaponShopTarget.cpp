#include "Gameplay/FarmWeaponShopTarget.h"

#include "Character/FarmPlayerController.h"
#include "Item/FarmWeaponDefinition.h"

UFarmWeaponShopTarget::UFarmWeaponShopTarget()
{
	InteractionRange = 175.0f;
	HoldDuration = 0.0f;
}

FText UFarmWeaponShopTarget::GetInteractionText() const
{
	return NSLOCTEXT("FarmShop", "OpenShop", "상점 열기");
}

bool UFarmWeaponShopTarget::IsAvailable() const
{
	return WeaponOffers.Num() > 0;
}

bool UFarmWeaponShopTarget::TryInteract(APlayerController& Player)
{
	AFarmPlayerController* Controller = Cast<AFarmPlayerController>(&Player);
	return Controller && Controller->OpenWeaponShop(*this);
}
