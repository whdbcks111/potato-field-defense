#include "Character/FarmPlayerController.h"

#include "Engine/World.h"
#include "Gameplay/FarmTurret.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"
#include "UI/FarmHarvestHUD.h"

void AFarmPlayerController::BeginPlacement(UFarmTurretDefinition& Offer)
{
	if (Preview || PotatoWallet->GetPotatoCount() < Offer.PotatoPrice)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.Owner = this;
	Params.Instigator = GetPawn();
	Preview = GetWorld()->SpawnActor<AFarmTurret>(Params);
	if (!Preview || !Preview->BeginPlacement(Offer))
	{
		if (Preview)
		{
			Preview->Destroy();
			Preview = nullptr;
		}
		return;
	}
	CloseWeaponShop();
}

void AFarmPlayerController::FinishPlacement(bool bConfirm)
{
	if (!Preview)
	{
		return;
	}
	if (bConfirm)
	{
		const int32 Price = Preview->GetOffer().PotatoPrice;
		if (!Preview->UpdatePlacement(*this) || !PotatoWallet->TrySpend(Price))
		{
			return;
		}
		if (FarmHUD)
		{
			FarmHUD->ShowPotatoSpend(Price, PotatoWallet->GetPotatoCount());
		}
	}
	if (FarmHUD)
	{
		FarmHUD->ShowPlacement(nullptr);
	}
	if (bConfirm)
	{
		Preview->Install();
	}
	else
	{
		Preview->Destroy();
	}
	Preview = nullptr;
}
