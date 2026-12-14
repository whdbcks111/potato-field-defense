#include "UI/FarmWeaponShop.h"

#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/ScrollBox.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "InputCoreTypes.h"
#include "Audio/FarmSoundManager.h"
#include "Gameplay/FarmTurret.h"
#include "Gameplay/FarmMonsterRegistry.h"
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
	FScrollBarStyle Bar = RecipeScroll->GetWidgetBarStyle();
	Bar.NormalThumbImage = FSlateRoundedBoxBrush(FLinearColor(.27f, .48f, .10f), 7.f);
	Bar.HoveredThumbImage = FSlateRoundedBoxBrush(FLinearColor(.38f, .62f, .15f), 7.f);
	Bar.DraggedThumbImage = FSlateRoundedBoxBrush(FLinearColor(.16f, .33f, .06f), 7.f);
	Bar.VerticalBackgroundImage = FSlateRoundedBoxBrush(FLinearColor(.89f, .71f, .32f), 7.f);
	RecipeScroll->SetWidgetBarStyle(Bar);
	UpgradeTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowWeaponUpgrades);
	GearTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowGear);
	FenceTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowFences);
	TowerTab->OnClicked.AddDynamic(this, &UFarmWeaponShop::ShowTowers);
	DismantleButton->OnClicked.AddDynamic(this, &UFarmWeaponShop::OnDismantle);
	CloseButton->OnClicked.AddDynamic(this, &UFarmWeaponShop::Close);
}

void UFarmWeaponShop::ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers, float SavedTowerOffset, bool bShowTowers)
{
	Recipes = Offers;
	TowerOffset = SavedTowerOffset;
	Select(bShowTowers ? ETab::Towers : ETab::Weapons);
}

float UFarmWeaponShop::GetTowerScrollOffset() const
{
	return Selected == ETab::Towers ? RecipeScroll->GetScrollOffset() : TowerOffset;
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

void UFarmWeaponShop::ShowFences()
{
	Select(ETab::Fences);
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmWeaponShop::ShowWeaponUpgrades()
{
	Select(ETab::Upgrades);
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmWeaponShop::Select(ETab Tab)
{
	if (Selected == ETab::Towers)
	{
		TowerOffset = RecipeScroll->GetScrollOffset();
	}
	else if (Selected == ETab::Weapons)
	{
		WeaponOffset = RecipeScroll->GetScrollOffset();
	}
	RecipeScroll->EndInertialScrolling();
	Selected = Tab;
	const FLinearColor Active(.62f, .86f, .29f, 1.f);
	GearTab->SetBackgroundColor(Tab == ETab::Weapons ? Active : FLinearColor::White);
	FenceTab->SetBackgroundColor(Tab == ETab::Fences ? Active : FLinearColor::White);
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
		FillCatalog();
	}
}

void UFarmWeaponShop::FillCatalog()
{
	ShopOffers->ClearChildren();
	ShopTitle->SetText(NSLOCTEXT("Farm", "Kitchen", "감자 제작소"));
	const bool bTowers = Selected == ETab::Towers;
	RecipeScroll->SetScrollOffset(bTowers ? TowerOffset : Selected == ETab::Weapons ? WeaponOffset : 0.f);
	auto AddRow = [this]()
	{
		auto* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
		ShopOffers->AddChildToVerticalBox(Row);
		const int32 Order = FMath::Min(3, ShopOffers->GetChildrenCount() - 1);
		Arrive(Row, FVector2D(64, 0), .035f * Order, .96f, .24f);
		return Row;
	};
	for (UFarmWeaponDefinition* Recipe : Recipes)
	{
		if (Selected != ETab::Fences && Recipe && Recipe->IsA<UFarmTurretDefinition>() == bTowers)
		{
			AddRow()->SetOffer(*Recipe);
		}
	}
	if (Selected == ETab::Fences)
	{
		auto* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
		if (Raid && Raid->GetFenceIcon())
		{
			for (int32 Index = 0; Index < Raid->GetApproaches().Num(); ++Index)
			{
				AddRow()->SetFence(*Raid, Index);
			}
		}
	}
	if (RecipeTip)
	{
		RecipeTip->SetText(Selected == ETab::Fences ?
			NSLOCTEXT("Farm", "FenceScroll", "보강한 문은 이번 판 내내 유지됩니다. 갈림길을 지난 적은 계속 전진합니다.") : bTowers ?
			NSLOCTEXT("Farm", "TowerScroll", "휠로 목록 내리기    좌클릭으로 설치    우클릭으로 취소") :
			NSLOCTEXT("Farm", "WeaponScroll", "휠로 목록 내리기    새순과 결정은 좀비를 처치하면 얻습니다"));
	}
	Refresh();
}

void UFarmWeaponShop::ShowUpgrades(AFarmTurret& Tower)
{
	Catalog->SetVisibility(ESlateVisibility::Collapsed);
	FillUpgrades(&Tower);
	TowerToDismantle = &Tower;
	DismantleBox->SetVisibility(ESlateVisibility::SelfHitTestInvisible);
	Arrive(DismantleBox, FVector2D(0, 16), .12f, .93f);
}

void UFarmWeaponShop::OnDismantle()
{
	const AFarmTurret* Tower = TowerToDismantle.Get();
	if (bDismissing || !Tower)
	{
		return;
	}
	const double Now = GetWorld()->GetRealTimeSeconds();
	if (ConfirmAfter == 0.0)
	{
		// 한 번의 더블클릭으로 철거까지 이어지지 않게 한다.
		ConfirmAfter = Now + .4;
		ShopOffers->SetIsEnabled(false);
		RecipeTip->SetText(FText::Format(NSLOCTEXT("Farm", "Refund", "감자 {0}개 환급   강화 비용과 특수 재료는 돌려받지 못해요"),
			FText::AsNumber(Tower->GetDismantleRefund())));
		DismantleText->SetText(NSLOCTEXT("Farm", "ConfirmDismantle", "철거 확정"));
		DismantleButton->SetStyle(TowerTab->GetStyle());
		Punch(DismantleButton, .09f);
		UFarmSoundManager::Cue(this, TEXT("Click"));
		return;
	}
	if (Now >= ConfirmAfter)
	{
		if (auto* Player = GetOwningPlayer<AFarmPlayerController>())
		{
			Player->DismantleTower();
		}
	}
}

void UFarmWeaponShop::FillUpgrades(AFarmTurret* Tower)
{
	ShopOffers->ClearChildren();
	RecipeScroll->ScrollToStart();
	const UFarmWeaponDefinition* Item = Tower ? &Tower->GetOffer() : Inventory.IsValid() ? Inventory->GetEquippedWeapon() : nullptr;
	ShopTitle->SetText(Tower ? NSLOCTEXT("Farm", "UpgradeTurret", "포탑 강화") :
		NSLOCTEXT("Farm", "UpgradeWeapon", "무기 강화"));
	if (RecipeTip)
	{
		RecipeTip->SetText(Item ? FText::Format(NSLOCTEXT("Farm", "UpgradeHint", "{0}   능력별 최대 3단계"), Item->DisplayName) :
			NSLOCTEXT("Farm", "MakeFirst", "무기를 만들어 장착하면 강화할 수 있어요."));
	}
	if (!OfferRowClass || !Item)
	{
		return;
	}
	const auto Choices = FFarmGearLevels::Choices(*Item);
	for (int32 Index = 0; Index < Choices.Num(); ++Index)
	{
		auto* Row = CreateWidget<UFarmWeaponShopRow>(GetOwningPlayer(), OfferRowClass);
		Row->SetUpgrade(Tower, Choices[Index],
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
