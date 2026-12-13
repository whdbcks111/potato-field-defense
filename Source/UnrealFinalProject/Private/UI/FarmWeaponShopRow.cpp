#include "UI/FarmWeaponShopRow.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmWeaponDefinition.h"
#include "Gameplay/FarmTurret.h"
#include "Gameplay/FarmRaidDirector.h"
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
	PriceCount->SetText(FText::AsNumber(Definition.PotatoPrice));
	if (ItemSummary)
	{
		ItemSummary->SetText(Definition.Summary);
	}
	if (Definition.Ingredient != EFarmIngredient::None && IngredientIcon && IngredientPrice)
	{
		IngredientIcon->SetBrushFromTexture(Definition.Ingredient == EFarmIngredient::Sprout ? SproutTexture : CrystalTexture);
		IngredientPrice->SetText(FText::AsNumber(Definition.IngredientCount));
	}
}

void UFarmWeaponShopRow::SetFence(AFarmRaidDirector& Director, int32 Index)
{
	Raid = &Director;
	FenceIndex = Index;
	WeaponIcon->SetBrushFromTexture(Director.GetFenceIcon());
	WeaponName->SetText(Director.GetApproaches()[Index].Name);
	PriceCount->SetText(FText::AsNumber(Director.GetRepairPrice()));
	if (IngredientGroup)
	{
		IngredientGroup->SetVisibility(ESlateVisibility::Collapsed);
	}
}

void UFarmWeaponShopRow::SetUpgrade(AFarmTurret* Tower, EFarmUpgrade Stat, UTexture2D* Icon)
{
	Upgrading = Tower;
	bHandUpgrade = Tower == nullptr;
	if (IngredientGroup)
	{
		IngredientGroup->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (ItemSummary)
	{
		const bool bSupportsCrops = Tower && Tower->GetOffer().Cultivation.IsActive();
		const FText RangeText = bSupportsCrops ? LOCTEXT("CultivationReach", "농사 효과 범위도 넓어져요") : LOCTEXT("Reach", "더 먼 곳까지 닿아요");
		ItemSummary->SetText(Stat == EFarmUpgrade::Range ? RangeText :
			Stat == EFarmUpgrade::Speed ? LOCTEXT("Faster", "더 자주 공격해요") : LOCTEXT("Hit", "한 번에 더 큰 피해를 줘요"));
	}
	UpgradeStat = Stat;
	WeaponIcon->SetBrushFromTexture(Icon);
}

void UFarmWeaponShopRow::RefreshUpgrade(const UPotatoWalletComponent& Wallet, const UFarmWeaponInventoryComponent& Inventory)
{
	const AFarmTurret* Tower = Upgrading.Get();
	if (!Tower && !bHandUpgrade)
	{
		OfferButton->SetIsEnabled(false);
		return;
	}
	const FFarmUpgradeQuote Offer = bHandUpgrade ? Inventory.Quote(UpgradeStat) : Tower->Quote(UpgradeStat);
	const bool bMax = Offer.Cost == 0;
	const bool bEnough = Wallet.CanPay(Offer.Cost, Offer.Ingredient, Offer.Required);
	const bool bShort = Wallet.GetPotatoCount() < Offer.Cost;
	const bool bSprout = Offer.Ingredient == EFarmIngredient::Sprout;
	const FSlateColor Missing(FLinearColor(.64f, .08f, .035f, 1.f));
	const FSlateColor Enough(FLinearColor(.045f, .082f, .031f, 1.f));
	PriceCount->SetColorAndOpacity(bShort ? Missing : Enough);
	if (IngredientGroup && IngredientPrice && IngredientIcon)
	{
		IngredientGroup->SetVisibility(Offer.Required > 0 ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		IngredientIcon->SetBrushFromTexture(bSprout ? SproutTexture : CrystalTexture);
		IngredientPrice->SetText(FText::AsNumber(Offer.Required));
		IngredientPrice->SetColorAndOpacity(Wallet.Count(Offer.Ingredient) < Offer.Required ? Missing : Enough);
	}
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
	const FText Need = bSprout ? LOCTEXT("Sprouts", "새순 부족") : LOCTEXT("Stones", "결정 부족");
	OfferLabel->SetText(bMax ? LOCTEXT("Max", "최대") : bEnough ? LOCTEXT("Enhance", "강화") :
		bShort ? LOCTEXT("NeedPotatoes", "감자 부족") : Need);
}

void UFarmWeaponShopRow::Refresh(const UPotatoWalletComponent& Wallet, const UFarmWeaponInventoryComponent& Inventory)
{
	if (FenceIndex != INDEX_NONE)
	{
		const bool bRepaired = !Raid.IsValid() || Raid->GetApproaches()[FenceIndex].bRepaired;
		const bool bReady = !bRepaired && Wallet.GetPotatoCount() >= Raid->GetRepairPrice();
		PriceGroup->SetVisibility(bRepaired ? ESlateVisibility::Hidden : ESlateVisibility::HitTestInvisible);
		OfferButton->SetIsEnabled(bReady);
		OfferLabel->SetText(bRepaired ? LOCTEXT("Sealed", "보강 완료") : bReady ? LOCTEXT("Repair", "보강") : LOCTEXT("NeedPotatoes", "감자 부족"));
		if (ItemSummary)
		{
			ItemSummary->SetText(bRepaired ? LOCTEXT("Detour", "좀비가 굽은 길로 돌아와요") : LOCTEXT("Shortcut", "지름길을 막아 좀비를 늦춰요"));
		}
		return;
	}
	if (!Weapon)
	{
		RefreshUpgrade(Wallet, Inventory);
		return;
	}
	const bool bOwned = Inventory.Owns(*Weapon);
	const bool bEquipped = Inventory.GetEquippedWeapon() == Weapon;
	const bool bAffordable = Wallet.CanCraft(*Weapon);
	const bool bSpecial = Weapon->Ingredient != EFarmIngredient::None;
	const FSlateColor Missing(FLinearColor(.64f, .08f, .035f, 1.f));
	const FSlateColor Enough(FLinearColor(.045f, .082f, .031f, 1.f));
	PriceCount->SetColorAndOpacity(Wallet.GetPotatoCount() >= Weapon->PotatoPrice ? Enough : Missing);
	if (IngredientGroup && IngredientPrice)
	{
		IngredientGroup->SetVisibility(!bOwned && bSpecial ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		IngredientPrice->SetColorAndOpacity(Wallet.Count(Weapon->Ingredient) >= Weapon->IngredientCount ? Enough : Missing);
	}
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
		if (bAffordable)
		{
			OfferLabel->SetText(IsTower() ? LOCTEXT("Place", "배치") : LOCTEXT("Craft", "제작"));
		}
		else
		{
			const FText Need = Weapon->Ingredient == EFarmIngredient::Sprout ? LOCTEXT("Sprouts", "새순 부족") : LOCTEXT("Stones", "결정 부족");
			OfferLabel->SetText(Wallet.GetPotatoCount() < Weapon->PotatoPrice ? LOCTEXT("NeedPotatoes", "감자 부족") : Need);
		}
	}
}

void UFarmWeaponShopRow::ActivateOffer()
{
	if (AFarmPlayerController* Player = GetOwningPlayer<AFarmPlayerController>())
	{
		Punch(WeaponIcon, .23f);
		if (FenceIndex != INDEX_NONE)
		{
			Player->RepairFence(FenceIndex);
		}
		else if (Weapon)
		{
			Player->PurchaseOrEquipWeapon(*Weapon);
		}
		else if (bHandUpgrade || Upgrading.IsValid())
		{
			Player->BuyUpgrade(UpgradeStat);
		}
	}
}

#undef LOCTEXT_NAMESPACE
