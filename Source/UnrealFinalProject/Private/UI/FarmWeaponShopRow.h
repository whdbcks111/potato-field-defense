#pragma once

#include "Blueprint/UserWidget.h"
#include "FarmWeaponShopRow.generated.h"

class UButton;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UImage;
class AFarmTurret;
enum class EFarmUpgrade : uint8;
class UTextBlock;

UCLASS(Abstract)
class UFarmWeaponShopRow : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetUpgrade(AFarmTurret& Tower, EFarmUpgrade Stat, UTexture2D* Icon);
	bool IsTower() const;
	void SetOffer(UFarmWeaponDefinition& Definition);
	void Refresh(int32 PotatoCount, const UFarmWeaponInventoryComponent& Inventory);

protected:
	virtual void NativeOnInitialized() override;

private:
	UFUNCTION()
	void ActivateOffer();
	void RefreshUpgrade(int32 PotatoCount);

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
