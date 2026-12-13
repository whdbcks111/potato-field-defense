#pragma once

#include "UI/FarmMotionWidget.h"
#include "FarmWeaponShopRow.generated.h"

class UPotatoWalletComponent;
class UButton;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UImage;
class AFarmRaidDirector;
class AFarmTurret;
enum class EFarmUpgrade : uint8;
class UTextBlock;

UCLASS(Abstract)
class UFarmWeaponShopRow : public UFarmMotionWidget
{
	GENERATED_BODY()

public:
	void SetFence(AFarmRaidDirector& Director, int32 Index);
	void SetUpgrade(AFarmTurret* Tower, EFarmUpgrade Stat, UTexture2D* Icon);
	bool IsTower() const;
	void SetOffer(UFarmWeaponDefinition& Definition);
	void Refresh(const UPotatoWalletComponent& Wallet, const UFarmWeaponInventoryComponent& Inventory);

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void ActivateOffer();
	void RefreshUpgrade(const UPotatoWalletComponent& Wallet, const UFarmWeaponInventoryComponent& Inventory);
	TWeakObjectPtr<AFarmRaidDirector> Raid;
	int32 FenceIndex = INDEX_NONE;
	bool bHandUpgrade = false;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ItemSummary;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> IngredientGroup;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> IngredientIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> IngredientPrice;

	UPROPERTY(EditDefaultsOnly, Category = "Craft")
	TObjectPtr<UTexture2D> SproutTexture;

	UPROPERTY(EditDefaultsOnly, Category = "Craft")
	TObjectPtr<UTexture2D> CrystalTexture;

	TWeakObjectPtr<AFarmTurret> Upgrading;
	EFarmUpgrade UpgradeStat{};

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> WeaponIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> WeaponName;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PriceCount;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PriceGroup;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> OfferButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> OfferLabel;

	UPROPERTY(Transient)
	TObjectPtr<UFarmWeaponDefinition> Weapon;
};
