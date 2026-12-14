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
class UScrollBox;
class UVerticalBox;

UCLASS(Abstract)
class UFarmWeaponShop : public UFarmMotionWidget
{
	GENERATED_BODY()

public:
	void Dismiss();
	void ShowUpgrades(AFarmTurret& Tower);
	void ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers, float SavedTowerOffset, bool bShowTowers);
	float GetTowerScrollOffset() const;
	void Refresh();

protected:
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	bool bDismissing = false;
	TWeakObjectPtr<AFarmTurret> TowerToDismantle;
	double ConfirmAfter = 0.0;

	UFUNCTION()
	void OnDismantle();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> DismantleBox;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> DismantleButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> DismantleText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> ShopPanel;

	UFUNCTION()
	void Close();

	UFUNCTION()
	void ShowGear();

	UFUNCTION()
	void ShowTowers();

	UFUNCTION()
	void ShowFences();

	UFUNCTION()
	void ShowWeaponUpgrades();

	enum class ETab : uint8 { Weapons, Towers, Fences, Upgrades };
	void Select(ETab Tab);
	void FillCatalog();
	void FillUpgrades(AFarmTurret* Tower);

	ETab Selected = ETab::Weapons;
	float WeaponOffset = 0.f;
	float TowerOffset = 0.f;
	TWeakObjectPtr<UPotatoWalletComponent> Wallet;
	TWeakObjectPtr<UFarmWeaponInventoryComponent> Inventory;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UFarmWeaponDefinition>> Recipes;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UButton> UpgradeTab;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UScrollBox> RecipeScroll;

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
	TObjectPtr<UButton> FenceTab;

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
