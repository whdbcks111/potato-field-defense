#pragma once

#include "Engine/DataAsset.h"
#include "FarmSeason.generated.h"

class AFarmMonster;
class UTexture2D;

UENUM()
enum class EFarmPerk : uint8
{
	Grip, Rhythm, Echo, Duel, HarvestMoon,
	Gears, Clock, Double, Thrift, Shatter,
	Basket, Rain, Mulch, Market, Nurse,
	Cold, Ember, Curse, Gust, Finish
};

USTRUCT(BlueprintType)
struct FFarmGift
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	EFarmPerk Perk = EFarmPerk::Grip;

	UPROPERTY(EditAnywhere)
	FText Title;

	UPROPERTY(EditAnywhere)
	FText Detail;

	UPROPERTY(EditAnywhere)
	TObjectPtr<UTexture2D> Icon;
};

USTRUCT(BlueprintType)
struct FFarmWave
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere)
	TArray<TSubclassOf<AFarmMonster>> Order;

	UPROPERTY(EditAnywhere)
	TSubclassOf<AFarmMonster> Boss;

	UPROPERTY(EditAnywhere)
	FText Theme;

	UPROPERTY(EditAnywhere, meta = (ClampMin = "0", ToolTip = "몇 번째마다 정예 적이 오는지 지정한다. 0이면 정예가 없다."))
	int32 EliteInterval = 0;

	UPROPERTY(EditAnywhere)
	bool bReward = false;
};

/** 한 판의 고정 편성과 보상 후보. 선택 내역은 매번 새로 시작한다. */
UCLASS(BlueprintType)
class UFarmSeason : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Season")
	TArray<FFarmWave> Waves;

	UPROPERTY(EditAnywhere, Category = "Season")
	TSubclassOf<AFarmMonster> FinalBoss;

	UPROPERTY(EditAnywhere, Category = "Season")
	TArray<FFarmGift> Gifts;
};
