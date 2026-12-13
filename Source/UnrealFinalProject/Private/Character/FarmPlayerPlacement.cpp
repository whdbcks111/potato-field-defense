#include "Character/FarmPlayerController.h"

#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "Audio/FarmSoundManager.h"
#include "GameFramework/SpringArmComponent.h"
#include "Gameplay/FarmTurret.h"
#include "Gameplay/FarmMonsterRegistry.h"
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
	CloseWeaponShop();
}

void AFarmPlayerController::UpdatePlacementCamera(float DeltaTime)
{
	const AFarmRaidDirector* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
	const bool bWave = Raid && Raid->HasStarted() && !Raid->IsPreparing() && !Raid->IsVictory();
	const float Desired = IsPlacing() ? FMath::Max(PlacementZoom, WaveZoom) : bWave ? WaveZoom : 1.f;
	if (!PlacementArm.IsValid())
	{
		if (Desired <= 1.f || !GetPawn())
		{
			return;
		}
		PlacementArm = GetPawn()->FindComponentByClass<USpringArmComponent>();
		if (!PlacementArm.IsValid())
		{
			return;
		}
		NormalArmLength = PlacementArm->TargetArmLength;
		NormalTargetOffset = PlacementArm->TargetOffset;
		CameraScale = 1.f;
	}
	CameraScale = FMath::FInterpTo(CameraScale, Desired, DeltaTime, 8.f);
	if (FMath::IsNearlyEqual(CameraScale, Desired, .001f))
	{
		CameraScale = Desired;
	}
	PlacementArm->TargetArmLength = NormalArmLength * CameraScale;
	if (IsPlacing() && Raid && GetPawn())
	{
		PanPlacementCamera(*Raid, DeltaTime);
	}
	else
	{
		PlacementArm->TargetOffset = FMath::VInterpTo(PlacementArm->TargetOffset, NormalTargetOffset, DeltaTime, 10.f);
		if (PlacementArm->TargetOffset.Equals(NormalTargetOffset, 1.))
		{
			PlacementArm->TargetOffset = NormalTargetOffset;
		}
	}
	if (CameraScale == 1.f && Desired == 1.f && PlacementArm->TargetOffset == NormalTargetOffset)
	{
		ResetPlacementCamera();
	}
}

void AFarmPlayerController::PanPlacementCamera(const AFarmRaidDirector& Raid, float DeltaTime)
{
	int32 Width, Height;
	GetViewportSize(Width, Height);
	float X, Y;
	if (!PlayerCameraManager || !GetMousePosition(X, Y) || X < 0 || Y < 0 || X >= Width || Y >= Height)
	{
		return;
	}

	// 가장자리로 갈수록 가속하고, 안쪽으로 옮기면 그 자리에서 조준한다.
	const auto Edge = [](float Pixel, float Extent)
	{
		const float Band = Extent * .1f;
		return FMath::SmoothStep(Extent - Band, Extent, Pixel) - (1.f - FMath::SmoothStep(0.f, Band, Pixel));
	};
	const FVector Input(-Edge(Y, Height), Edge(X, Width), 0.);
	const FRotator View(0., PlayerCameraManager->GetCameraRotation().Yaw, 0.);
	const FVector Step = View.RotateVector(Input.GetClampedToMaxSize(1.)) * PlacementPanSpeed * FMath::Min(DeltaTime, .05f);
	const FVector Origin = PlacementArm->GetComponentLocation() + NormalTargetOffset;
	const FVector Target = PlacementArm->GetComponentLocation() + PlacementArm->TargetOffset + Step;

	// 울타리 방향과 화면 축이 다르므로 농장의 로컬 좌표에서 시야 중심만 제한한다.
	const FRotator FarmRotation(0., Raid.GetFenceYaw(), 0.);
	FVector Local = FarmRotation.UnrotateVector(Target - Raid.GetActorLocation());
	const FVector2D Limit = Raid.GetFenceHalfSize() * .84;
	Local.X = FMath::Clamp(Local.X, -Limit.X, Limit.X);
	Local.Y = FMath::Clamp(Local.Y, -Limit.Y, Limit.Y);
	PlacementArm->TargetOffset = NormalTargetOffset + (Raid.GetActorLocation() + FarmRotation.RotateVector(Local) - Origin);
}

void AFarmPlayerController::ResetPlacementCamera()
{
	if (USpringArmComponent* Arm = PlacementArm.Get())
	{
		Arm->TargetArmLength = NormalArmLength;
		Arm->TargetOffset = NormalTargetOffset;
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
