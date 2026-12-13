#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmWeaponDefinition.h"

void UPotatoWalletComponent::StoreHarvest(int32 Amount, const FVector& Position)
{
	const int32 Granted = FMath::Clamp(Amount, 0, MAX_int32 - PotatoCount);
	if (Granted == 0)
	{
		return;
	}

	PotatoCount += Granted;
	OnPotatoesHarvested.Broadcast(Granted, PotatoCount, Position);
}

bool UPotatoWalletComponent::TrySpend(int32 Amount)
{
	if (Amount <= 0 || Amount > PotatoCount)
	{
		return false;
	}

	PotatoCount -= Amount;
	return true;
}

bool UPotatoWalletComponent::CanCraft(const UFarmWeaponDefinition& Recipe) const
{
	return CanPay(Recipe.PotatoPrice, Recipe.Ingredient, Recipe.IngredientCount);
}

bool UPotatoWalletComponent::TryCraft(const UFarmWeaponDefinition& Recipe)
{
	return TryPay(Recipe.PotatoPrice, Recipe.Ingredient, Recipe.IngredientCount);
}

bool UPotatoWalletComponent::CanPay(int32 Price, EFarmIngredient Kind, int32 Required) const
{
	return Price > 0 && PotatoCount >= Price && (Kind == EFarmIngredient::None || (Required > 0 && Count(Kind) >= Required));
}

bool UPotatoWalletComponent::TryPay(int32 Price, EFarmIngredient Kind, int32 Required)
{
	if (!CanPay(Price, Kind, Required))
	{
		return false;
	}
	PotatoCount -= Price;
	if (Kind != EFarmIngredient::None)
	{
		int32& Balance = Materials.FindChecked(Kind);
		Balance -= Required;
		OnIngredientChanged.Broadcast(Kind, Balance, nullptr);
	}
	return true;
}

void UPotatoWalletComponent::Collect(EFarmIngredient Kind, const FVector& Position)
{
	if (Kind != EFarmIngredient::None)
	{
		int32& Balance = Materials.FindOrAdd(Kind);
		if (Balance < MAX_int32)
		{
			++Balance;
			OnIngredientChanged.Broadcast(Kind, Balance, &Position);
		}
	}
}
