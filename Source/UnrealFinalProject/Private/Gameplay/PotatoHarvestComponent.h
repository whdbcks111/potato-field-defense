#pragma once

#include "Components/ActorComponent.h"
#include "InstanceDataTypes.h"
#include "Interaction/FarmInteractableComponent.h"
#include "TimerManager.h"
#include "PotatoHarvestComponent.generated.h"

class UInstancedStaticMeshComponent;
class UFarmCropHealthBar;
class UStaticMesh;
class UWidgetComponent;
class UPotatoPlantTarget;

UCLASS(ClassGroup = (Farm), meta = (BlueprintSpawnableComponent))
class UPotatoHarvestComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool TryHarvest(UPotatoPlantTarget& Target, APlayerController& Player);
	UPotatoPlantTarget* FindClosestPlant(const FVector& Position) const;
	void ShowPlantHealth(UPotatoPlantTarget& Target) const;
	bool DamagePlant(UPotatoPlantTarget& Target);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void EnsureGrowthTimer();
	void RollGrowth();
	bool SetPlantStage(UPotatoPlantTarget& Plant, int32 NewStageIndex);
	float GetGrowthInterval() const { return FMath::Max(0.1f, GrowthInterval); }

	UPROPERTY(EditAnywhere, Category = "Growth", meta = (Tooltip = "싹이 나오기 전부터 수확 가능 상태까지 순서대로 배치한 메시"))
	TArray<TObjectPtr<UStaticMesh>> StageMeshes;

	UPROPERTY(EditAnywhere, Category = "Growth", meta = (Tooltip = "고구마 좀비가 망가뜨린 자리에 남는 흙 메시"))
	TObjectPtr<UStaticMesh> RuinedSoilMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health")
	TSubclassOf<UFarmCropHealthBar> CropHealthBarClass;

	UPROPERTY(EditAnywhere, Category = "Growth", meta = (Units = "s", ClampMin = "0.1", Tooltip = "포기마다 성장 확률을 판정하는 간격"))
	float GrowthInterval = 2.0f;

	UPROPERTY(EditAnywhere, Category = "Growth", meta = (ClampMin = "0.0", ClampMax = "1.0", Tooltip = "판정 한 번에 각 포기가 한 단계 자랄 확률"))
	float GrowthChance = .5f;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UInstancedStaticMeshComponent>> StageVisuals;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UPotatoPlantTarget>> Plants;

	UPROPERTY(Transient)
	TObjectPtr<UInstancedStaticMeshComponent> RuinedSoil;

	FTimerHandle GrowthTimer;
	int32 GrowingPlants = 0;
};

UCLASS(NotBlueprintable)
class UPotatoPlantTarget : public UFarmInteractableComponent
{
	GENERATED_BODY()

public:
	void Initialize(UPotatoHarvestComponent& FromPlot) { Plot = &FromPlot; }
	virtual FText GetInteractionText() const override;
	virtual bool IsAvailable() const override;
	virtual bool TryInteract(APlayerController& Player) override;

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	friend class UPotatoHarvestComponent;
	static constexpr int32 MaxHealth = 2;
	void ShowHealthBar(TSubclassOf<UFarmCropHealthBar> WidgetClass);
	void RemoveHealthBar();

	UPROPERTY(Transient)
	TObjectPtr<UWidgetComponent> HealthBar;

	TWeakObjectPtr<UPotatoHarvestComponent> Plot;
	FTransform CropTransform;
	FPrimitiveInstanceId VisualId;
	double NextGrowthRollAt = 0.0;
	int32 StageIndex = 0;
	int32 HitsUntilRuined = MaxHealth;
	FTimerHandle HealthBarTimer;
};
