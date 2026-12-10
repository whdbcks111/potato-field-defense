#include "UI/FarmWeaponShopRow.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Item/FarmWeaponDefinition.h"

#define LOCTEXT_NAMESPACE "FarmWeaponShop"

void UFarmWeaponShopRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OfferButton->OnClicked.AddDynamic(this, &UFarmWeaponShopRow::ActivateOffer);
}

void UFarmWeaponShopRow::SetOffer(UFarmWeaponDefinition& Definition)
{
	Weapon = &Definition;
	WeaponIcon->SetBrushFromTexture(Definition.Icon);
	WeaponName->SetText(Definition.DisplayName);
	PriceCount->SetText(FText::AsNumber(Definition.PotatoPrice));
}

void UFarmWeaponShopRow::Refresh(int32 PotatoCount, const UFarmWeaponInventoryComponent& Inventory)
{
	const bool bOwned = Inventory.Owns(*Weapon);
	const bool bEquipped = Inventory.GetEquippedWeapon() == Weapon;
	const bool bAffordable = PotatoCount >= Weapon->PotatoPrice;
	PriceGroup->SetVisibility(bOwned ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
	OfferButton->SetIsEnabled(!bEquipped && (bOwned || bAffordable));
	if (bEquipped)
	{
		OfferLabel->SetText(LOCTEXT("Equipped", "장착 중"));
	}
	else if (bOwned)
	{
		OfferLabel->SetText(LOCTEXT("Equip", "장착"));
	}
	else
	{
		OfferLabel->SetText(bAffordable ? LOCTEXT("Buy", "구매") : LOCTEXT("NeedPotatoes", "감자 부족"));
	}
}

void UFarmWeaponShopRow::ActivateOffer()
{
	if (AFarmPlayerController* Player = GetOwningPlayer<AFarmPlayerController>())
	{
		Player->PurchaseOrEquipWeapon(*Weapon);
	}
}

#undef LOCTEXT_NAMESPACE
