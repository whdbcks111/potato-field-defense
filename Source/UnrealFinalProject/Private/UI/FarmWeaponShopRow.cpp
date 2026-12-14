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
	const auto* Definition = Tower ? &Tower->GetOffer() : nullptr;
	if (Definition && (Stat == EFarmUpgrade::Growth || Stat == EFarmUpgrade::Harvest))
	{
		Icon = Definition->CultivationIcon;
	}
	else if (Definition && (Stat == EFarmUpgrade::Income || Stat == EFarmUpgrade::Rally))
	{
		Icon = Definition->Icon;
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
	FText Label;
	FText Suffix;
	FText Summary;
	float Current = Offer.Current;
	float Next = Offer.Next;
	switch (UpgradeStat)
	{
	case EFarmUpgrade::Growth:
		Label = LOCTEXT("Growth", "성장 속도");
		Suffix = LOCTEXT("Times", "배");
		Summary = LOCTEXT("GrowFaster", "범위 안 감자가 더 빨리 자라요");
		break;
	case EFarmUpgrade::Income:
		Label = LOCTEXT("Income", "감자 보상");
		Suffix = LOCTEXT("Potatoes", "개");
		Summary = LOCTEXT("FirstShot", "매 웨이브 첫 발에 감자를 얻어요");
		break;
	case EFarmUpgrade::Harvest:
		Label = LOCTEXT("HarvestCut", "수확 단축");
		Suffix = LOCTEXT("Percent", "%");
		Current = (1.f - Current) * 100.f;
		Next = (1.f - Next) * 100.f;
		Summary = LOCTEXT("DigFaster", "감자를 캐는 시간이 줄어요");
		break;
	case EFarmUpgrade::Rally:
		Label = LOCTEXT("Rally", "연사 지원");
		Suffix = LOCTEXT("Percent", "%");
		Summary = LOCTEXT("RallyBonus", "주변 포탑의 공격 간격이 줄어요");
		break;
	case EFarmUpgrade::Range:
		{
			const bool bSupport = Tower && Tower->GetOffer().Cultivation.IsActive();
			Label = bSupport ? LOCTEXT("SupportRange", "지원 범위") : LOCTEXT("Range", "사거리");
			Suffix = LOCTEXT("Metres", "m");
			Current /= 100.f;
			Next /= 100.f;
			Summary = bSupport ? LOCTEXT("SupportReach", "지원과 공격 범위가 함께 넓어져요") : LOCTEXT("Reach", "더 먼 곳까지 닿아요");
		}
		break;
	case EFarmUpgrade::Speed:
		Label = LOCTEXT("Speed", "공격 간격");
		Suffix = LOCTEXT("Seconds", "초");
		Summary = LOCTEXT("Faster", "더 자주 공격해요");
		break;
	default:
		Label = LOCTEXT("Power", "공격력");
		Summary = LOCTEXT("Hit", "한 번에 더 큰 피해를 줘요");
		break;
	}
	if (ItemSummary)
	{
		ItemSummary->SetText(Summary);
	}
	FNumberFormattingOptions Format;
	Format.SetMaximumFractionalDigits(2);
	WeaponName->SetText(FText::Format(bMax ? LOCTEXT("FinalStat", "{0}  {1}{3}") : LOCTEXT("NextStat", "{0}  {1} → {2}{3}"),
		Label, FText::AsNumber(Current, &Format), FText::AsNumber(Next, &Format), Suffix));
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
