#pragma once

#include "CoreMinimal.h"
#include "FarmCultivation.generated.h"

/** 작물 한 포기에 적용하는 농사 보너스. 같은 효과는 가장 큰 혜택 하나만 적용한다. */
USTRUCT()
struct FFarmCultivation
{
	GENERATED_BODY()

	UPROPERTY(EditDefaultsOnly, Category = "Cultivation", meta = (ClampMin = "1", ClampMax = "4", Tooltip = "성장 확률을 그대로 두고 판정하는 빈도를 올린다."))
	float GrowthRate = 1.f;

	UPROPERTY(EditDefaultsOnly, Category = "Cultivation", meta = (ClampMin = "0.1", ClampMax = "1", Tooltip = "기본 수확 시간에 곱할 비율"))
	float HarvestTimeScale = 1.f;

	bool Improves(const FFarmCultivation& Current) const
	{
		return GrowthRate > Current.GrowthRate || HarvestTimeScale < Current.HarvestTimeScale;
	}

	bool IsActive() const { return Improves(FFarmCultivation{}); }

	void Include(const FFarmCultivation& Other)
	{
		GrowthRate = FMath::Max(GrowthRate, Other.GrowthRate);
		HarvestTimeScale = FMath::Min(HarvestTimeScale, Other.HarvestTimeScale);
	}
};
