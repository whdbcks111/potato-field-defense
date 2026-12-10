#pragma once

#include "GameFramework/PlayerController.h"
#include "FarmPlayerController.generated.h"

class UFarmHarvestHUD;
class UFarmInteractionComponent;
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

protected:
	virtual void BeginPlay() override;
	virtual void SetupInputComponent() override;
	virtual void PlayerTick(float DeltaTime) override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void StartInteraction();
	void StopInteraction();
	void DisplayHarvest(int32 Amount, int32 Total, const FVector& Position);
	void UpdateHarvestPresentation();
	void StopHarvestPresentation();

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputAction> InteractionAction;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Input")
	TObjectPtr<UInputMappingContext> InteractionMapping;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|HUD")
	TSubclassOf<UFarmHarvestHUD> FarmHUDClass;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Harvest")
	TObjectPtr<UAnimMontage> HarvestMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Farm|Harvest")
	TObjectPtr<UStaticMesh> HarvestHoeMesh;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UFarmInteractionComponent> Interaction;

	UPROPERTY(VisibleAnywhere, Category = "Farm")
	TObjectPtr<UPotatoWalletComponent> PotatoWallet;

	UPROPERTY(Transient)
	TObjectPtr<UFarmHarvestHUD> FarmHUD;

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> HarvestHoe;

	TWeakObjectPtr<USkeletalMeshComponent> HarvestingMesh;
};
