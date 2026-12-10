#pragma once

#include "Engine/DataAsset.h"
#include "FarmWeaponDefinition.generated.h"

class UStaticMesh;
class UTexture2D;

UCLASS(BlueprintType)
class UFarmWeaponDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Shop", meta = (ClampMin = "1", Tooltip = "무기를 처음 사는 데 필요한 감자의 수"))
	int32 PotatoPrice = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> HeldMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FRotator GripRotation = FRotator::ZeroRotator;
};
