#include "Character/FarmPlayerController.h"

#include "Engine/World.h"
#include "Audio/FarmSoundManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "Gameplay/FarmTurret.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmTurretDefinition.h"
#include "UI/FarmHarvestHUD.h"

void AFarmPlayerController::BeginPlacement(UFarmTurretDefinition& Offer)
{
	if (Preview || !PotatoWallet->CanCraft(Offer))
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
	if (!PlacementArm.IsValid() && GetPawn())
	{
		PlacementArm = GetPawn()->FindComponentByClass<USpringArmComponent>();
		if (PlacementArm.IsValid())
		{
			NormalArmLength = PlacementArm->TargetArmLength;
			PlacementBlend = 0.f;
		}
	}
	CloseWeaponShop();
}

void AFarmPlayerController::UpdatePlacementCamera(float DeltaTime)
{
	USpringArmComponent* Arm = PlacementArm.Get();
	if (!Arm)
	{
		return;
	}
	constexpr float BlendSeconds = .38f;
	PlacementBlend = FMath::FInterpConstantTo(PlacementBlend, IsPlacing() ? 1.f : 0.f, DeltaTime, 1.f / BlendSeconds);
	const float Alpha = FMath::SmoothStep(0.f, 1.f, PlacementBlend);
	Arm->TargetArmLength = FMath::Lerp(NormalArmLength, NormalArmLength * PlacementZoom, Alpha);
	if (!IsPlacing() && PlacementBlend <= 0.f)
	{
		ResetPlacementCamera();
	}
}

void AFarmPlayerController::ResetPlacementCamera()
{
	if (USpringArmComponent* Arm = PlacementArm.Get())
	{
		Arm->TargetArmLength = NormalArmLength;
	}
	PlacementArm.Reset();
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
		if (!Preview->UpdatePlacement(*this) || !PotatoWallet->TryCraft(Preview->GetOffer()))
		{
			UFarmSoundManager::Cue(this, TEXT("Invalid"));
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
		UFarmSoundManager::Cue(this, TEXT("Place"));
	}
	else
	{
		UFarmSoundManager::Cue(this, TEXT("Close"));
		Preview->Destroy();
	}
	Preview = nullptr;
}
