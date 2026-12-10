#include "Interaction/FarmInteractableComponent.h"

UFarmInteractableComponent::UFarmInteractableComponent()
{
	InitSphereRadius(8.0f);
	SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	SetCollisionObjectType(ECC_WorldDynamic);
	SetCollisionResponseToAllChannels(ECR_Ignore);
	SetGenerateOverlapEvents(false);
	SetCanEverAffectNavigation(false);
}

FText UFarmInteractableComponent::GetInteractionText() const
{
	return NSLOCTEXT("Farm", "Interact", "상호작용");
}
