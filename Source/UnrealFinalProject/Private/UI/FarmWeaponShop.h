#pragma once

#include "UI/FarmMotionWidget.h"
#include "FarmWeaponShop.generated.h"

class AFarmTurret;
class UButton;
class UPotatoWalletComponent;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UFarmWeaponShopRow;
class UTextBlock;
class UVerticalBox;

UCLASS(Abstract)
class UFarmWeaponShop : public UFarmMotionWidget
{
	GENERATED_BODY()

public:
	void Dismiss();
	void ShowUpgrades(AFarmTurret& Tower);
	void ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers);
	void Refresh();

protected:
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	bool bDismissing = false;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ShopPanel;

	UFUNCTION()
	void Close();

	UFUNCTION()
	void ShowGear();

	UFUNCTION()
	void ShowTowers();

	UFUNCTION()
	void ShowWeaponUpgrades();

	UFUNCTION()
	void Previous();

	UFUNCTION()
	void Next();

	enum class ETab : uint8 { Weapons, Towers, Upgrades };
	void Select(ETab Tab);
	void FillPage();
	void FillUpgrades(AFarmTurret* Tower);

	ETab Selected = ETab::Weapons;
	int32 Page = 0;
	int32 Pages = 1;
	TWeakObjectPtr<UPotatoWalletComponent> Wallet;
	TWeakObjectPtr<UFarmWeaponInventoryComponent> Inventory;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFarmWeaponDefinition>> Recipes;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> UpgradeTab;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> PreviousPage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> NextPage;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PageText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> Pager;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> RecipeTip;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SproutBalance;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CrystalBalance;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> GearTab;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> TowerTab;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Catalog;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> CloseButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ShopBalance;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> ShopTitle;

	UPROPERTY(EditDefaultsOnly, Category = "Shop")
	TArray<TObjectPtr<UTexture2D>> UpgradeIcons;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UVerticalBox> ShopOffers;

	UPROPERTY(EditDefaultsOnly, Category = "Shop")
	TSubclassOf<UFarmWeaponShopRow> OfferRowClass;
};
