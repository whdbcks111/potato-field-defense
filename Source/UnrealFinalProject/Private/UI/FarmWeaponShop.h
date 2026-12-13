#pragma once

#include "Blueprint/UserWidget.h"
#include "FarmWeaponShop.generated.h"

class AFarmTurret;
class UButton;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UFarmWeaponShopRow;
class UTextBlock;
class UVerticalBox;

UCLASS(Abstract)
class UFarmWeaponShop : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowUpgrades(AFarmTurret& Tower);
	void ShowOffers(const TArray<TObjectPtr<UFarmWeaponDefinition>>& Offers);
	void Refresh(int32 PotatoCount, const UFarmWeaponInventoryComponent& Inventory);

protected:
	virtual void NativeOnInitialized() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& KeyEvent) override;

private:
	UFUNCTION()
	void Close();

	UFUNCTION()
	void ShowGear();

	UFUNCTION()
	void ShowTowers();

	void Filter(bool bTowers);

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
