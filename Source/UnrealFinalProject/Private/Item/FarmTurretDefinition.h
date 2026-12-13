#pragma once

#include "Item/FarmWeaponDefinition.h"
#include "FarmTurretDefinition.generated.h"

class UMaterialInterface;

/** 한 번 설치할 때마다 비용을 내는 가판대 상품. */
UCLASS(BlueprintType)
class UFarmTurretDefinition : public UFarmWeaponDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Placement")
	TObjectPtr<UMaterialInterface> PreviewMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Placement")
	TObjectPtr<UMaterialInterface> BlockedMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "s", ClampMin = "0"))
	float SlowDuration = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "cm", ClampMin = "0", Tooltip = "명중 후 다음 적으로 옮겨갈 수 있는 최대 거리"))
	float ArcRange = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	TObjectPtr<UTexture2D> ImpactSheet;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	FIntPoint FrameSize;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	int32 FrameCount = 0;
};
