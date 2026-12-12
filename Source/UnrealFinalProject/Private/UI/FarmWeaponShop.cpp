#include "UI/FarmWeaponShop.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InputCoreTypes.h"
#include "Gameplay/FarmTurret.h"
#include "Item/FarmWeaponDefinition.h"
#include "UI/FarmWeaponShopRow.h"

void UFarmWeaponShop::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	CloseButton->OnClicked.AddDynamic(this, &UFarmWeaponShop::Close);
}

void UFarmWeaponShop::ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers)
{
	ShopOffers->ClearChildren();
	if (!OfferRowClass)
	{
		return;
	}

	for (UFarmWeaponDefinition* Weapon : Offers)
	{
		if (Weapon)
		{
			UFarmWeaponShopRow* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
			Row->SetOffer(*Weapon);
			ShopOffers->AddChildToVerticalBox(Row);
		}
	}
}

void UFarmWeaponShop::ShowUpgrades(AFarmTurret& Tower)
{
	ShopTitle->SetText(NSLOCTEXT("Farm", "UpgradeTurret", "포탑 강화"));
	ShopOffers->ClearChildren();
	if (!OfferRowClass)
	{
		return;
	}
	for (int32 Index = 0; Index < static_cast<int32>(EFarmUpgrade::Count); ++Index)
	{
		auto* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
		Row->SetUpgrade(Tower, static_cast<EFarmUpgrade>(Index),
			UpgradeIcons.IsValidIndex(Index) ? UpgradeIcons[Index].Get() : nullptr);
		ShopOffers->AddChildToVerticalBox(Row);
	}
}

void UFarmWeaponShop::Refresh(int32 PotatoCount, const UFarmWeaponInventoryComponent& Inventory)
{
	ShopBalance->SetText(FText::AsNumber(PotatoCount));
	for (UWidget* Widget : ShopOffers->GetAllChildren())
	{
		CastChecked<UFarmWeaponShopRow>(Widget)->Refresh(PotatoCount, Inventory);
	}
}

FReply UFarmWeaponShop::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent)
{
	if (KeyEvent.GetKey() == EKeys::Escape)
	{
		Close();
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(Geometry, KeyEvent);
}

void UFarmWeaponShop::Close()
{
	if (AFarmPlayerController* Player = GetOwningPlayer<AFarmPlayerController>())
	{
		Player->CloseWeaponShop();
	}
}
