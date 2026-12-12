#include "Gameplay/FarmWeaponShopTarget.h"

#include "Character/FarmPlayerController.h"
#include "Item/FarmWeaponDefinition.h"

namespace
{
	// L_Farm 가판대의 상호작용 기준점은 앞쪽 중앙이다.
	constexpr double StallDepth = 230.0;
	constexpr double StallHalfWidth = 229.0;
}

UFarmWeaponShopTarget::UFarmWeaponShopTarget()
{
	InitSphereRadius(FVector2D(StallDepth, StallHalfWidth).Size());
	InteractionRange = 175.0f;
	HoldDuration = 0.0f;
}

FVector UFarmWeaponShopTarget::GetInteractionPoint(const FVector& Origin) const
{
	const FTransform& Transform = GetComponentTransform();
	const FVector Local = Transform.InverseTransformPosition(Origin);
	return Transform.TransformPosition(FVector(
		FMath::Clamp(Local.X, -StallDepth, 0.0),
		FMath::Clamp(Local.Y, -StallHalfWidth, StallHalfWidth), 0.0));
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
