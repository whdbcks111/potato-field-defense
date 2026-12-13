#include "UI/FarmWeaponShop.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InputCoreTypes.h"
#include "Audio/FarmSoundManager.h"
#include "Gameplay/FarmTurret.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"
#include "UI/FarmWeaponShopRow.h"

void UFarmWeaponShop::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Arrive(ShopPanel, FVector2D(0, 90), 0.f, .84f);
	Wallet = GetOwningPlayer()->FindComponentByClass<UPotatoWalletComponent>();
	Inventory = GetOwningPlayer()->FindComponentByClass<UFarmWeaponInventoryComponent>();
	if (UpgradeTab && PreviousPage && NextPage)
	{
		UpgradeTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowWeaponUpgrades);
		PreviousPage->OnClicked.AddDynamic(this, &UFarmWeaponShop::Previous);
		NextPage->OnClicked.AddDynamic(this, &UFarmWeaponShop::Next);
	}
	GearTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowGear);
	TowerTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowTowers);
	CloseButton->OnClicked.AddDynamic(this, &UFarmWeaponShop::Close);
}

void UFarmWeaponShop::ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers)
{
	Recipes = Offers;
	Select(ETab::Weapons);
}

void UFarmWeaponShop::ShowGear()
{
	Select(ETab::Weapons);
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmWeaponShop::ShowTowers()
{
	Select(ETab::Towers);
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmWeaponShop::ShowWeaponUpgrades()
{
	Select(ETab::Upgrades);
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmWeaponShop::Select(ETab Tab)
{
	Selected = Tab;
	Page = 0;
	const FLinearColor Active(.62f, .86f, .29f, 1.f);
	GearTab->SetBackgroundColor(Tab == ETab::Weapons ? Active : FLinearColor::White);
	TowerTab->SetBackgroundColor(Tab == ETab::Towers ? Active : FLinearColor::White);
	if (UpgradeTab)
	{
		UpgradeTab->SetBackgroundColor(Tab == ETab::Upgrades ? Active : FLinearColor::White);
	}
	if (Tab == ETab::Upgrades)
	{
		FillUpgrades(nullptr);
	}
	else
	{
		FillPage();
	}
}

void UFarmWeaponShop::Previous()
{
	Page = (Page + Pages - 1) % Pages;
	UFarmSoundManager::Cue(this, TEXT("Click"));
	FillPage();
}

void UFarmWeaponShop::Next()
{
	Page = (Page + 1) % Pages;
	UFarmSoundManager::Cue(this, TEXT("Click"));
	FillPage();
}

void UFarmWeaponShop::FillPage()
{
	constexpr int32 PerPage = 4;
	ShopOffers->ClearChildren();
	ShopTitle->SetText(NSLOCTEXT("Farm", "Kitchen", "감자 제작소"));
	int32 Index = 0;
	for (UFarmWeaponDefinition* Recipe : Recipes)
	{
		if (!Recipe || Recipe->IsA<UFarmTurretDefinition>() != (Selected == ETab::Towers))
		{
			continue;
		}
		if (Index++ / PerPage == Page && OfferRowClass)
		{
			auto* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
			Row->SetOffer(*Recipe);
			ShopOffers->AddChildToVerticalBox(Row);
			Arrive(Row, FVector2D(64, 0), .035f * (ShopOffers->GetChildrenCount() - 1), .96f, .24f);
		}
	}
	Pages = FMath::Max(1, FMath::DivideAndRoundUp(Index, PerPage));
	if (Pager && PageText && RecipeTip)
	{
		Pager->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		PageText->SetText(FText::Format(NSLOCTEXT("Farm", "Page", "{0} / {1}"), Page + 1, Pages));
		RecipeTip->SetText(Selected == ETab::Towers ?
			NSLOCTEXT("Farm", "Confirm", "설치할 때 재료가 들어요. 우클릭으로 취소해요.") :
			NSLOCTEXT("Farm", "Drops", "좀비를 잡으면 새순과 결정을 얻을 수 있어요."));
	}
	Refresh();
}

void UFarmWeaponShop::ShowUpgrades(AFarmTurret& Tower)
{
	Catalog->SetVisibility(ESlateVisibility::Collapsed);
	FillUpgrades(&Tower);
}

void UFarmWeaponShop::FillUpgrades(AFarmTurret* Tower)
{
	ShopOffers->ClearChildren();
	if (Pager)
	{
		Pager->SetVisibility(ESlateVisibility::Collapsed);
	}
	const UFarmWeaponDefinition* Item = Tower ? &Tower->GetOffer() : Inventory.IsValid() ? Inventory->GetEquippedWeapon() : nullptr;
	ShopTitle->SetText(Tower ? NSLOCTEXT("Farm", "UpgradeTurret", "포탑 강화") :
		NSLOCTEXT("Farm", "UpgradeWeapon", "무기 강화"));
	if (RecipeTip)
	{
		RecipeTip->SetText(Item ? FText::Format(NSLOCTEXT("Farm", "UpgradeHint", "{0}  ·  능력마다 세 번까지 강화해요"), Item->DisplayName) :
			NSLOCTEXT("Farm", "MakeFirst", "무기를 만들어 장착하면 강화할 수 있어요."));
	}
	if (!OfferRowClass || !Item)
	{
		return;
	}
	for (int32 Index = 0; Index < static_cast<int32>(EFarmUpgrade::Count); ++Index)
	{
		auto* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
		Row->SetUpgrade(Tower, static_cast<EFarmUpgrade>(Index),
			UpgradeIcons.IsValidIndex(Index) ? UpgradeIcons[Index].Get() : nullptr);
		ShopOffers->AddChildToVerticalBox(Row);
		Arrive(Row, FVector2D(0, 35), .045f * Index, .96f, .24f);
	}
	Refresh();
}

void UFarmWeaponShop::Refresh()
{
	if (!Wallet.IsValid() || !Inventory.IsValid())
	{
		return;
	}
	const FText Balance = FText::AsNumber(Wallet->GetPotatoCount());
	if (!Balance.EqualTo(ShopBalance->GetText()))
	{
		Punch(ShopBalance);
		ShopBalance->SetText(Balance);
	}
	if (SproutBalance && CrystalBalance)
	{
		SproutBalance->SetText(FText::AsNumber(Wallet->Count(EFarmIngredient::Sprout)));
		CrystalBalance->SetText(FText::AsNumber(Wallet->Count(EFarmIngredient::Crystal)));
	}
	if (UpgradeTab)
	{
		UpgradeTab->SetIsEnabled(Inventory->GetEquippedWeapon() != nullptr);
	}
	for (UWidget* Widget : ShopOffers->GetAllChildren())
	{
		CastChecked<UFarmWeaponShopRow>(Widget)->Refresh(*Wallet.Get(), *Inventory.Get());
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

void UFarmWeaponShop::Dismiss()
{
	bDismissing = true;
	SetVisibility(ESlateVisibility::HitTestInvisible);
	Depart(ShopPanel, FVector2D(0, 110));
}

void UFarmWeaponShop::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	if (bDismissing && !IsMoving(ShopPanel))
	{
		RemoveFromParent();
	}
}
