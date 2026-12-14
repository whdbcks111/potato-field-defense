#pragma once

#include "GameFramework/PlayerController.h"
#include "FarmPlayerController.generated.h"

class UFarmHarvestHUD;
class UFarmRunScreen;
class UFarmSoundBank;
class AFarmRaidDirector;
class AFarmTurret;
class UFarmTurretDefinition;
class UFarmInteractionComponent;
class UFarmWeaponDefinition;
class UFarmWeaponInventoryComponent;
class UFarmWeaponShop;
class UFarmInteractableComponent;
enum class EFarmIngredient : uint8;
enum class EFarmUpgrade : uint8;
class UAnimMontage;
class USkeletalMeshComponent;
class USpringArmComponent;
class UStaticMesh;
class UFarmAttachmentComponent;
class UFarmWeaponAttackComponent;
class UInputAction;
class UInputMappingContext;
class UPotatoWalletComponent;

UCLASS()
class AFarmPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	AFarmPlayerController();
	bool OpenFarmMenu(UFarmInteractableComponent& Target);
	void BuyUpgrade(EFarmUpgrade Stat);
	void DismantleTower();
	void RepairFence(int32 Index);
	void SetMenuOpen(bool bOpen);
	void StartFarm();
	bool IsShopping() const { return WeaponShop != nullptr; }
	bool IsPlacing() const { return Preview != nullptr; }
	bool IsArmed() const;
	void CloseWeaponShop();
	void PurchaseOrEquipWeapon(UFarmWeaponDefinition& Weapon);

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void StartInteraction();
	void TogglePauseMenu();

	UPROPERTY(EditDefaultsOnly, Category = "Farm|HUD")
	TSubclassOf<UFarmRunScreen> RunScreenClass;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputAction> PauseAction;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Audio")
	TObjectPtr<UFarmSoundBank> Sounds;

	UPROPERTY(Transient)
	TObjectPtr<UFarmRunScreen> RunScreen;

	bool bMenuOpen = false;
	bool bFallbackStarted = false;
	double NextStep = 0;
	int32 NextHarvestSound = 0;
	double LastShotTime = -1.;
	void StopInteraction();
	void BeginAttack();
	void EndAttack();
	void AttackWithWeapon();
	void BeginPlacement(UFarmTurretDefinition& Offer);
	void FinishPlacement(bool bConfirm);
	void UpdatePlacementCamera(float DeltaTime);
	void PanPlacementCamera(const AFarmRaidDirector& Raid, float DeltaTime);
	void ResetPlacementCamera();

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Camera", meta = (ClampMin = "1.0", ClampMax = "2.0", ToolTip = "포탑 배치 중 농부를 따라가는 카메라의 거리 배율"))
	float PlacementZoom = 1.95f;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Camera", meta = (ClampMin = "1.0", ClampMax = "2.0", ToolTip = "웨이브와 남은 적 정리 중 시야 배율"))
	float WaveZoom = 1.55f;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Camera", meta = (ClampMin = "0", Units = "cm/s", ToolTip = "포탑 배치 중 화면 가장자리에서 카메라가 이동하는 최대 속도"))
	float PlacementPanSpeed = 2600.f;

	TWeakObjectPtr<USpringArmComponent> PlacementArm;
	FVector NormalTargetOffset = FVector::ZeroVector;
	float NormalArmLength = 0.f;
	float CameraScale = 1.f;

	bool CanUseFarmMenu(const UFarmInteractableComponent& Target) const;
	void RestoreInput();

	UPROPERTY(Transient)
	TObjectPtr<AFarmTurret> Preview;

	bool bAttackHeld = false;

	void DisplayIngredient(EFarmIngredient Ingredient, int32 Total, const FVector* Drop);
	void DisplayHarvest(int32 Amount, int32 Total, const FVector& Position);
	void UpdateHarvestPresentation();
	void StopHarvestPresentation();
	void UpdateHeldWeapon();
	void UpdateWeaponPose();

	UFUNCTION()
	void HandlePawnChanged(APawn* PreviousPawn, APawn* NewPawn);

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

	float TowerScrollOffset = 0.f;
	bool bReturnToTowers = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Farm", meta = (AllowPrivateAccess = "true"))
	TObjectPtr<UFarmAttachmentComponent> Attachments;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UFarmWeaponAttackComponent> WeaponAttack;

	TWeakObjectPtr<USkeletalMeshComponent> PlayerMesh;
	TWeakObjectPtr<UFarmInteractableComponent> ActiveShop;
};
