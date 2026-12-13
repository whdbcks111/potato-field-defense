#include "UI/FarmWeaponShopRow.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Item/FarmWeaponDefinition.h"
#include "Gameplay/FarmTurret.h"
#include "Item/FarmTurretDefinition.h"

#define LOCTEXT_NAMESPACE "FarmWeaponShop"

void UFarmWeaponShopRow::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	OfferButton->OnClicked.AddDynamic(this, &UFarmWeaponShopRow::ActivateOffer);
}

bool UFarmWeaponShopRow::IsTower() const
{
	return Weapon && Weapon->IsA<UFarmTurretDefinition>();
}

void UFarmWeaponShopRow::SetOffer(UFarmWeaponDefinition& Definition)
{
	Weapon = &Definition;
	WeaponIcon->SetBrushFromTexture(Definition.Icon);
	WeaponName->SetText(Definition.DisplayName);
	PriceCount->SetText(FText::Format(LOCTEXT("Detail", "{0}    {1}"), FText::AsNumber(Definition.PotatoPrice), Definition.Summary));
}

void UFarmWeaponShopRow::SetUpgrade(AFarmTurret& Tower, EFarmUpgrade Stat, UTexture2D* Icon)
{
	Upgrading = &Tower;
	UpgradeStat = Stat;
	WeaponIcon->SetBrushFromTexture(Icon);
}

void UFarmWeaponShopRow::RefreshUpgrade(int32 PotatoCount)
{
	const AFarmTurret* Tower = Upgrading.Get();
	if (!Tower)
	{
		OfferButton->SetIsEnabled(false);
		return;
	}
	const FFarmUpgradeQuote Offer = Tower->Quote(UpgradeStat);
	const bool bMax = Offer.Cost == 0;
	const bool bEnough = PotatoCount >= Offer.Cost;
	const bool bRange = UpgradeStat == EFarmUpgrade::Range;
	const bool bSpeed = UpgradeStat == EFarmUpgrade::Speed;
	const float Unit = bRange ? 100.f : 1.f;
	const FText Label = bRange ? LOCTEXT("Range", "사거리") : bSpeed ? LOCTEXT("Speed", "공격 간격") : LOCTEXT("Power", "공격력");
	const FText Suffix = bRange ? LOCTEXT("Metres", "m") : bSpeed ? LOCTEXT("Seconds", "초") : FText::GetEmpty();
	FNumberFormattingOptions Format;
	Format.SetMaximumFractionalDigits(2);
	WeaponName->SetText(FText::Format(bMax ? LOCTEXT("FinalStat", "{0}  {1}{3}") : LOCTEXT("NextStat", "{0}  {1} → {2}{3}"),
		Label, FText::AsNumber(Offer.Current / Unit, &Format), FText::AsNumber(Offer.Next / Unit, &Format), Suffix));
	PriceGroup->SetVisibility(bMax ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	PriceCount->SetText(FText::AsNumber(Offer.Cost));
	OfferButton->SetIsEnabled(!bMax && bEnough);
	OfferLabel->SetText(bMax ? LOCTEXT("Max", "최대") : bEnough ? LOCTEXT("Enhance", "강화") : LOCTEXT("NeedPotatoes", "감자 부족"));
}

void UFarmWeaponShopRow::Refresh(int32 PotatoCount, const UFarmWeaponInventoryComponent& Inventory)
{
	if (!Weapon)
	{
		RefreshUpgrade(PotatoCount);
		return;
	}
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
		if (Weapon)
		{
			Player->PurchaseOrEquipWeapon(*Weapon);
		}
		else if (Upgrading.IsValid())
		{
			Player->BuyUpgrade(UpgradeStat);
		}
	}
}

#undef LOCTEXT_NAMESPACE
