#pragma once

#include "CoreMinimal.h"
#include "Item/FarmWeaponDefinition.h"

class UPotatoWalletComponent;

enum class EFarmUpgrade : uint8 { Power, Speed, Range, Growth, Income, Harvest, Rally, Count };

struct FFarmUpgradeQuote
{
	float Current = 0.f;
	float Next = 0.f;
	int32 Cost = 0;
	EFarmIngredient Ingredient = EFarmIngredient::None;
	int32 Required = 0;
};

/** 한 무기 또는 설치된 한 기에 귀속되는 강화 단계. 원본 정의는 읽기만 한다. */
struct FFarmGearLevels
{
	static TConstArrayView<EFarmUpgrade> Choices(const UFarmWeaponDefinition& Base);
	int32 GetTotalLevel() const;
	FFarmUpgradeQuote Quote(EFarmUpgrade Stat, const UFarmWeaponDefinition& Base,
		const UFarmWeaponDefinition& Current, bool bDiscount) const;
	bool Buy(EFarmUpgrade Stat, const UFarmWeaponDefinition& Base, UFarmWeaponDefinition& Current,
		UPotatoWalletComponent& Wallet, bool bDiscount = false);

private:
	uint8 Levels[static_cast<uint8>(EFarmUpgrade::Count)] = {};
};
