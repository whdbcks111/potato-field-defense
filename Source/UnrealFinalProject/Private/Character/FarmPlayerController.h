#pragma once

#include "GameFramework/PlayerController.h"
#include "FarmPlayerController.generated.h"

class UFarmHarvestHUD;
class UFarmInteractionComponent;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UFarmWeaponShop;
class UFarmWeaponShopTarget;
class UAnimMontage;
class USkeletalMeshComponent;
class UStaticMesh;
class UStaticMeshComponent;
class UInputAction;
class UInputMappingContext;
class UPotatoWalletComponent;

UCLASS()
class AFarmPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AFarmPlayerController();
	bool OpenWeaponShop(UFarmWeaponShopTarget& Shop);
	void CloseWeaponShop();
	void PurchaseOrEquipWeapon(UFarmWeaponDefinition& Weapon);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void StartInteraction();
	void StopInteraction();
	void AttackWithWeapon();
	void DisplayHarvest(int32 Amount, int32 Total, const FVector& Position);
	void UpdateHarvestPresentation();
	void StopHarvestPresentation();
	void UpdateHeldWeapon();
	void ClearHeldWeapon();

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputAction> InteractionAction;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputAction> AttackAction;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputMappingContext> InteractionMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|HUD")
	TSubclassOf<UFarmHarvestHUD> FarmHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Shop")
	TSubclassOf<UFarmWeaponShop> WeaponShopClass;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Harvest")
	TObjectPtr<UAnimMontage> HarvestMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Harvest")
	TObjectPtr<UStaticMesh> HarvestHoeMesh;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UFarmInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UPotatoWalletComponent> PotatoWallet;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UFarmWeaponInventoryComponent> WeaponInventory;

	UPROPERTY(Transient)
	TObjectPtr<UFarmHarvestHUD> FarmHUD;

	UPROPERTY(Transient)
	TObjectPtr<UFarmWeaponShop> WeaponShop;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HeldWeapon;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HarvestHoe;

	TWeakObjectPtr<USkeletalMeshComponent> HarvestingMesh;
	TWeakObjectPtr<UFarmWeaponShopTarget> ActiveShop;
	TWeakObjectPtr<APawn> WeaponPawn;
	double NextAllowedAttack = 0.0;
	bool bCursorWasVisible = false;
};
