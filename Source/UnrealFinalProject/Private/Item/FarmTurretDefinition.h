#pragma once

#include "Item/FarmWeaponDefinition.h"
#include "Gameplay/FarmCultivation.h"
#include "FarmTurretDefinition.generated.h"

class UMaterialInterface;

/** 배치가 확정될 때마다 재료를 소비하는 포탑 제작법. */
UCLASS(BlueprintType)
class UFarmTurretDefinition : public UFarmWeaponDefinition
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Cultivation")
	FFarmCultivation Cultivation;

	UPROPERTY(EditDefaultsOnly, Category = "Cultivation", meta = (Tooltip = "배치 시 이 포탑의 효과를 새로 받는 포기 위에 표시한다."))
	TObjectPtr<UTexture2D> CultivationIcon;

	UPROPERTY(EditDefaultsOnly, Category = "Support", meta = (ClampMin = "0", ClampMax = "60", Tooltip = "주변 포탑의 공격 간격 감소율(%)"))
	int32 RallyReductionPercent = 26;

	UPROPERTY(EditDefaultsOnly, Category = "Support", meta = (ClampMin = "0", Tooltip = "웨이브 첫 발에 얻는 감자 수"))
	int32 IncomePotatoes = 2;

	bool Covers(const FVector& Center, const FVector& Position) const
	{
		return FVector::DistSquared2D(Center, Position) <= FMath::Square(ProjectileRange);
	}

	UPROPERTY(EditDefaultsOnly, Category = "Placement")
	TObjectPtr<UMaterialInterface> PreviewMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Placement")
	TObjectPtr<UMaterialInterface> BlockedMaterial;
};
