#include "Character/FarmSweetPotatoZombie.h"

#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AFarmSweetPotatoZombie::AFarmSweetPotatoZombie()
{
	GetCapsuleComponent()->InitCapsuleSize(36.0f, 73.0f);
	GetCharacterMovement()->MaxWalkSpeed = 115.0f;
}
