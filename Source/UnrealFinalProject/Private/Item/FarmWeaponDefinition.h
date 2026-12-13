#pragma once

#include "Engine/DataAsset.h"
#include "Effects/FarmCombatEffects.h"
#include "FarmWeaponDefinition.generated.h"

class UStaticMesh;
class UTexture2D;
class UFarmCombatEffects;

UENUM(BlueprintType)
enum class EFarmIngredient : uint8
{
	None, Sprout, Crystal
};

UENUM(BlueprintType)
enum class EFarmTechnique : uint8
{
	Plain, Pierce, Bounce, Mash, Gratin, Combo, Gust, Burn, Execute, Mark,
	Fan, Pulse, Rally, Hunter, Income, Lob, Honey
};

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

	UPROPERTY(EditDefaultsOnly, Category = "Craft")
	FText Summary;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (ClampMin = "1", ClampMax = "7"))
	int32 Volley = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Craft", meta = (ClampMin = "1", Tooltip = "제작에 필요한 감자 수"))
	int32 PotatoPrice = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Craft")
	EFarmIngredient Ingredient = EFarmIngredient::None;

	UPROPERTY(EditDefaultsOnly, Category = "Craft", meta = (ClampMin = "1", EditCondition = "Ingredient != EFarmIngredient::None"))
	int32 IngredientCount = 1;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	EFarmTechnique Technique = EFarmTechnique::Plain;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	FName FireCue;

	UPROPERTY(EditDefaultsOnly, Category = "Attack")
	TObjectPtr<UStaticMesh> GroundEffect;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "s", ClampMin = "0", ToolTip = "착탄 후 지면에 남는 시간"))
	float GroundSeconds = 3.1f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "s", ClampMin = "0"))
	float SlowDuration = 0.0f;

	UPROPERTY(EditDefaultsOnly, Category = "Attack", meta = (Units = "cm", ClampMin = "0", Tooltip = "명중 후 다음 적으로 옮겨갈 수 있는 최대 거리"))
	float ArcRange = 0.f;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	TObjectPtr<UTexture2D> ImpactSheet;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	FFarmBurstSprite Flight;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	FIntPoint FrameSize;

	UPROPERTY(EditDefaultsOnly, Category = "Impact")
	int32 FrameCount = 0;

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

	UPROPERTY(EditDefaultsOnly, Category = "Weapon", meta = (ToolTip = "손 위치를 따라가되 회전은 농부의 정면을 기준으로 적용합니다."))
	bool bAlignToFacing = false;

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
