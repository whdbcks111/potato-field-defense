#pragma once

#include "Engine/DataAsset.h"
#include "FarmWeaponDefinition.generated.h"

class UStaticMesh;
class UTexture2D;
class UFarmCombatEffects;

UENUM(BlueprintType)
enum class EFarmWeaponImpact : uint8
{
	ByRadius,
	GoldSparks,
	OrangeRing
};

UCLASS(BlueprintType)
class UFarmWeaponDefinition : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FText DisplayName;

	UPROPERTY(EditDefaultsOnly, Category = "Shop")
	FText Summary;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", ClampMax = "7"))
	int32 Volley = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Shop", meta = (ClampMin = "1", Tooltip = "무기를 처음 사는 데 필요한 감자의 수"))
	int32 PotatoPrice = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<UTexture2D> Icon;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> HeldMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon", meta = (ToolTip = "장착할 소켓 또는 본 이름"))
	FName GripSocket = TEXT("hand_r");

	UPROPERTY(EditDefaultsOnly, Category = "Weapon", meta = (Units = "cm"))
	FVector GripOffset = FVector::ZeroVector;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon", meta = (ClampMin = "0.01", ToolTip = "본 크기를 상속하지 않는 월드 배율"))
	float GripScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FRotator GripRotation = FRotator::ZeroRotator;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TObjectPtr<UStaticMesh> ProjectileMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1"))
	float Damage = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "s", ClampMin = "0.05"))
	float AttackInterval = .42f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1"))
	float ProjectileSpeed = 1450.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "cm", ClampMin = "1"))
	float ProjectileRange = 1450.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "cm", ClampMin = "0"))
	float SplashRadius = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "0.1"))
	float ProjectileScale = 1.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects", meta = (ToolTip = "기본값은 기존 무기의 피해 범위에 맞춰 효과를 선택한다"))
	EFarmWeaponImpact ImpactStyle = EFarmWeaponImpact::ByRadius;

	UPROPERTY(EditDefaultsOnly, Category = "Combat Effects")
	TObjectPtr<UFarmCombatEffects> CombatEffects;
};
