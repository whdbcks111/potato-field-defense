#pragma once

#include "Engine/DataAsset.h"
#include "FarmCombatEffects.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UTexture2D;

USTRUCT(BlueprintType)
struct FFarmBurstSprite
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Sprite")
	TObjectPtr<UTexture2D> Sheet;

	UPROPERTY(EditAnywhere, Category = "Sprite")
	FIntPoint FrameSize = FIntPoint::ZeroValue;

	UPROPERTY(EditAnywhere, Category = "Sprite", meta = (ClampMin = "1"))
	int32 FrameCount = 1;

	UPROPERTY(EditAnywhere, Category = "Sprite", meta = (ClampMin = "1", Units = "cm"))
	float Width = 160.f;

	UPROPERTY(EditAnywhere, Category = "Sprite", meta = (Units = "cm"))
	float HeightOffset = 0.f;
};

UCLASS(BlueprintType)
class UFarmCombatEffects : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects")
	TObjectPtr<UMaterialInterface> HitFlashMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Fragments")
	TObjectPtr<UStaticMesh> Leaf;

	UPROPERTY(EditDefaultsOnly, Category = "Fragments")
	TObjectPtr<UStaticMesh> Clod;

	UPROPERTY(EditDefaultsOnly, Category = "Fragments")
	TObjectPtr<UStaticMesh> Yam;

	UPROPERTY(EditDefaultsOnly, Category = "Fragments")
	TObjectPtr<UStaticMesh> Peel;

	UPROPERTY(EditDefaultsOnly, Category = "Bursts")
	FFarmBurstSprite PeelHit;

	UPROPERTY(EditDefaultsOnly, Category = "Bursts")
	FFarmBurstSprite SpudHit;

	UPROPERTY(EditDefaultsOnly, Category = "Bursts")
	FFarmBurstSprite Uproot;

	UPROPERTY(EditDefaultsOnly, Category = "Bursts")
	FFarmBurstSprite Defeat;

	UPROPERTY(EditDefaultsOnly, Category = "Bursts")
	FFarmBurstSprite Chain;
};
