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
	return Recipe.PotatoPrice > 0 && PotatoCount >= Recipe.PotatoPrice &&
		(Recipe.Ingredient == EFarmIngredient::None ||
		(Recipe.IngredientCount > 0 && Count(Recipe.Ingredient) >= Recipe.IngredientCount));
}

bool UPotatoWalletComponent::TryCraft(const UFarmWeaponDefinition& Recipe)
{
	if (!CanCraft(Recipe))
	{
		return false;
	}
	PotatoCount -= Recipe.PotatoPrice;
	if (Recipe.Ingredient != EFarmIngredient::None)
	{
		int32& Balance = Materials.FindChecked(Recipe.Ingredient);
		Balance -= Recipe.IngredientCount;
		OnIngredientChanged.Broadcast(Recipe.Ingredient, Balance, nullptr);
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
