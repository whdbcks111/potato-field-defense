#include "Character/FarmPlayerController.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Combat/FarmWeaponAttackComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Equipment/FarmAttachmentComponent.h"
#include "Gameplay/FarmWeaponShopTarget.h"
#include "Gameplay/FarmTurret.h"
#include "Item/FarmTurretDefinition.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "InputAction.h"
#include "Interaction/FarmInteractableComponent.h"
#include "Interaction/FarmInteractionComponent.h"
#include "Inventory/FarmWeaponInventoryComponent.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Item/FarmWeaponDefinition.h"
#include "Math/RotationMatrix.h"
#include "UI/FarmHarvestHUD.h"
#include "UI/FarmWeaponShop.h"
#include "Audio/FarmSoundManager.h"
#include "UI/FarmRunScreen.h"
#include "Gameplay/FarmMonsterRegistry.h"

namespace
{
	const FName WeaponSlot(TEXT("Weapon"));
	const FName HoeSlot(TEXT("HarvestTool"));
	const FName RightHand(TEXT("hand_r"));
	const FName LeftHand(TEXT("hand_l"));
}

AFarmPlayerController::AFarmPlayerController()
{
	Attachments = CreateDefaultSubobject<UFarmAttachmentComponent>(TEXT("FarmAttachments"));
	WeaponAttack = CreateDefaultSubobject<UFarmWeaponAttackComponent>(TEXT("FarmWeaponAttack"));
	Interaction = CreateDefaultSubobject<UFarmInteractionComponent>(TEXT("FarmInteraction"));
	PotatoWallet = CreateDefaultSubobject<UPotatoWalletComponent>(TEXT("PotatoWallet"));
	WeaponInventory = CreateDefaultSubobject<UFarmWeaponInventoryComponent>(TEXT("WeaponInventory"));
}

void AFarmPlayerController::BeginPlay()
{
	Super::BeginPlay();
	if (!IsLocalController())
	{
		return;
	}

	RestoreInput();
	OnPossessedPawnChanged.AddDynamic(this, &AFarmPlayerController::HandlePawnChanged);
	HandlePawnChanged(nullptr, GetPawn());

	if (auto* EnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InteractionMapping)
		{
			EnhancedInput->AddMappingContext(InteractionMapping, 0);
		}
	}

	GetWorld()->GetSubsystem<UFarmSoundManager>()->SetBank(Sounds);
	if (FarmHUDClass)
	{
		FarmHUD = CreateWidget<UFarmHarvestHUD>(this, FarmHUDClass);
		if (FarmHUD)
		{
			FarmHUD->SetInitialCount(PotatoWallet->GetPotatoCount());
			FarmHUD->AddToPlayerScreen();
			PotatoWallet->OnIngredientChanged.AddUObject(this, &AFarmPlayerController::DisplayIngredient);
			PotatoWallet->OnPotatoesHarvested.AddUObject(this, &AFarmPlayerController::DisplayHarvest);
		}
	}
	if (RunScreenClass)
	{
		RunScreen = CreateWidget<UFarmRunScreen>(this, RunScreenClass);
		if (RunScreen)
		{
			RunScreen->AddToPlayerScreen(20);
			SetMenuOpen(true);
		}
	}
}

bool AFarmPlayerController::IsArmed() const
{
	return WeaponInventory->GetEquippedWeapon() != nullptr;
}

void AFarmPlayerController::StartFarm()
{
	if (AFarmRaidDirector* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector())
	{
		Raid->StartRun(*PotatoWallet);
	}
	SetViewTargetWithBlend(GetPawn(), .55f, VTBlend_Cubic);
	SetMenuOpen(false);
}

void AFarmPlayerController::TogglePauseMenu()
{
	if (RunScreen && !WeaponShop && !bMenuOpen)
	{
		RunScreen->PauseRun();
	}
}

void AFarmPlayerController::SetMenuOpen(bool bOpen)
{
	if (bMenuOpen == bOpen)
	{
		return;
	}
	bMenuOpen = bOpen;
	if (FarmHUD)
	{
		FarmHUD->ShowPlayHUD(!bOpen);
	}
	if (bOpen)
	{
		EndAttack();
		StopInteraction();
		Interaction->Reset();
		CloseWeaponShop();
		FinishPlacement(false);
		SetIgnoreMoveInput(true);
		FInputModeUIOnly Mode;
		Mode.SetWidgetToFocus(RunScreen->TakeWidget());
		Mode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		SetInputMode(Mode);
	}
	else
	{
		SetIgnoreMoveInput(false);
		RestoreInput();
	}
}

void AFarmPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	UEnhancedInputComponent* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent);
	if (!EnhancedInput)
	{
		return;
	}
	if (PauseAction)
	{
		EnhancedInput->BindAction(PauseAction, ETriggerEvent::Started, this, &AFarmPlayerController::TogglePauseMenu);
	}
	if (InteractionAction)
	{
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Started, this, &AFarmPlayerController::StartInteraction);
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Completed, this, &AFarmPlayerController::StopInteraction);
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Canceled, this, &AFarmPlayerController::StopInteraction);
	}
	if (AttackAction)
	{
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Started, this, &AFarmPlayerController::BeginAttack);
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Completed, this, &AFarmPlayerController::EndAttack);
		EnhancedInput->BindAction(AttackAction, ETriggerEvent::Canceled, this, &AFarmPlayerController::EndAttack);
	}
}

void AFarmPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	UpdatePlacementCamera(DeltaTime);
	if (!RunScreen && IsLocalController() && !bFallbackStarted)
	{
		bFallbackStarted = true;
		StartFarm();
	}
	if (!IsLocalController() || bMenuOpen)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (GetPawn() && GetPawn()->GetVelocity().SizeSquared2D() > 10000 && Now >= NextStep)
	{
		UFarmSoundManager::Cue(this, TEXT("Step"), .23f);
		NextStep = Now + .28;
	}
	UpdateWeaponPose();
	if (Preview)
	{
		Preview->UpdatePlacement(*this);
		if (FarmHUD)
		{
			FarmHUD->ShowPlacement(Preview);
		}
		return;
	}

	if (WeaponShop)
	{
		const auto* Shop = ActiveShop.Get();
		if (Shop && CanUseFarmMenu(*Shop))
		{
			return;
		}
		CloseWeaponShop();
	}

	Interaction->UpdateInteraction(*this);
	if (bAttackHeld)
	{
		AttackWithWeapon();
	}
	UpdateHarvestPresentation();
	if (FarmHUD)
	{
		const UFarmInteractableComponent* Target = Interaction->GetFocusedTarget();
		FarmHUD->ShowInteraction(Target, Interaction->GetHoldProgress(), Interaction->IsCursorFocus());
	}
}

void AFarmPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	EndAttack();
	FinishPlacement(false);
	ResetPlacementCamera();
	Interaction->Reset();
	StopHarvestPresentation();
	CloseWeaponShop();
	if (RunScreen)
	{
		RunScreen->RemoveFromParent();
		RunScreen = nullptr;
	}
	OnPossessedPawnChanged.RemoveDynamic(this, &AFarmPlayerController::HandlePawnChanged);
	PotatoWallet->OnPotatoesHarvested.RemoveAll(this);
	PotatoWallet->OnIngredientChanged.RemoveAll(this);
	if (FarmHUD)
	{
		FarmHUD->RemoveFromParent();
		FarmHUD = nullptr;
	}
	if (auto* EnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InteractionMapping)
		{
			EnhancedInput->RemoveMappingContext(InteractionMapping);
		}
	}
	Super::EndPlay(EndPlayReason);
}

void AFarmPlayerController::StartInteraction()
{
	if (Preview)
	{
		FinishPlacement(false);
		return;
	}
	if (WeaponShop)
	{
		return;
	}
	Interaction->BeginHold(*this);
	UpdateHarvestPresentation();
}

void AFarmPlayerController::StopInteraction()
{
	Interaction->CancelHold();
	StopHarvestPresentation();
}

void AFarmPlayerController::DisplayIngredient(EFarmIngredient Ingredient, int32 Total, const FVector* Drop)
{
	if (FarmHUD)
	{
		FarmHUD->ShowIngredient(Ingredient, Total, Drop);
	}
	if (WeaponShop && Drop)
	{
		WeaponShop->Refresh();
	}
}

void AFarmPlayerController::DisplayHarvest(int32 Amount, int32 Total, const FVector& Position)
{
	FarmHUD->PlayHarvest(Amount, Total, Position);
	if (WeaponShop)
	{
		WeaponShop->Refresh();
	}
}

bool AFarmPlayerController::CanUseFarmMenu(const UFarmInteractableComponent& Target) const
{
	if (!GetPawn() || bMenuOpen || Preview)
	{
		return false;
	}
	if (Target.IsA<UFarmTurretTarget>())
	{
		// 열 때 고른 한 기만 유지한다. 강화 버튼으로 커서를 옮겨도 대상은 바뀌지 않는다.
		return Target.IsAvailable() && (WeaponShop ? ActiveShop.Get() == &Target : Interaction->GetFocusedTarget() == &Target);
	}
	return Interaction->CanInteract(*GetPawn(), Target);
}

bool AFarmPlayerController::OpenFarmMenu(UFarmInteractableComponent& Shop)
{
	if (!IsLocalController() || WeaponShop || !WeaponShopClass || !CanUseFarmMenu(Shop))
	{
		return false;
	}

	auto* Vendor = Cast<UFarmWeaponShopTarget>(&Shop);
	auto* Tower = Cast<AFarmTurret>(Shop.GetOwner());
	if (!Vendor && !Tower)
	{
		return false;
	}
	WeaponShop = CreateWidget<UFarmWeaponShop>(this, WeaponShopClass);
	if (!WeaponShop)
	{
		return false;
	}

	EndAttack();
	ActiveShop = &Shop;
	UFarmSoundManager::Cue(this, TEXT("Open"));
	Interaction->Reset();
	StopHarvestPresentation();
	if (FarmHUD)
	{
		FarmHUD->ShowInteraction(nullptr, 0.0f);
	}
	if (Vendor)
	{
		WeaponShop->ShowOffers(Vendor->GetOffers(), TowerScrollOffset, bReturnToTowers);
		bReturnToTowers = false;
	}
	else
	{
		WeaponShop->ShowUpgrades(*Tower);
	}
	WeaponShop->Refresh();
	WeaponShop->AddToPlayerScreen(30);

	bShowMouseCursor = true;
	SetIgnoreMoveInput(true);
	FInputModeUIOnly InputMode;
	InputMode.SetWidgetToFocus(WeaponShop->TakeWidget());
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
	return true;
}

void AFarmPlayerController::CloseWeaponShop()
{
	if (!WeaponShop)
	{
		return;
	}

	UFarmSoundManager::Cue(this, TEXT("Close"), .25f);
	if (ActiveShop.IsValid() && ActiveShop->IsA<UFarmWeaponShopTarget>())
	{
		TowerScrollOffset = WeaponShop->GetTowerScrollOffset();
		bReturnToTowers = IsPlacing();
	}
	WeaponShop->Dismiss();
	WeaponShop = nullptr;
	ActiveShop.Reset();
	SetIgnoreMoveInput(false);
	RestoreInput();
}

void AFarmPlayerController::RestoreInput()
{
	bShowMouseCursor = true;
	FInputModeGameAndUI InputMode;
	InputMode.SetHideCursorDuringCapture(false);
	InputMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
	SetInputMode(InputMode);
}

void AFarmPlayerController::RepairFence(int32 Index)
{
	const auto* Vendor = Cast<UFarmWeaponShopTarget>(ActiveShop.Get());
	auto* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
	if (!WeaponShop || !Vendor || !GetPawn() || !Interaction->CanInteract(*GetPawn(), *Vendor)
		|| !Raid || !Raid->RepairFence(Index))
	{
		return;
	}
	if (FarmHUD)
	{
		FarmHUD->ShowPotatoSpend(Raid->GetRepairPrice(), PotatoWallet->GetPotatoCount());
	}
	UFarmSoundManager::Cue(this, TEXT("Place"));
	WeaponShop->Refresh();
}

void AFarmPlayerController::DismantleTower()
{
	const auto* Target = Cast<UFarmTurretTarget>(ActiveShop.Get());
	if (!WeaponShop || !Target || !CanUseFarmMenu(*Target))
	{
		return;
	}
	auto* Tower = CastChecked<AFarmTurret>(Target->GetOwner());
	const FVector Position = Tower->GetActorLocation();
	const int32 Refund = Tower->GetDismantleRefund();
	if (Tower->Destroy())
	{
		CloseWeaponShop();
		PotatoWallet->StoreHarvest(Refund, Position);
	}
}

void AFarmPlayerController::BuyUpgrade(EFarmUpgrade Stat)
{
	const auto* Target = ActiveShop.Get();
	auto* Tower = Target ? Cast<AFarmTurret>(Target->GetOwner()) : nullptr;
	const bool bVendor = Cast<UFarmWeaponShopTarget>(Target) != nullptr;
	if (!WeaponShop || (!Tower && !bVendor) || !CanUseFarmMenu(*Target))
	{
		return;
	}
	const int32 Before = PotatoWallet->GetPotatoCount();
	if (bVendor ? WeaponInventory->Upgrade(Stat, *PotatoWallet) : Tower->Upgrade(Stat, *PotatoWallet))
	{
		UFarmSoundManager::Cue(this, TEXT("Upgrade"));
		const int32 Remaining = PotatoWallet->GetPotatoCount();
		if (FarmHUD)
		{
			FarmHUD->ShowPotatoSpend(Before - Remaining, Remaining);
		}
		WeaponShop->Refresh();
	}
}

void AFarmPlayerController::PurchaseOrEquipWeapon(UFarmWeaponDefinition& Weapon)
{
	const auto* Shop = Cast<UFarmWeaponShopTarget>(ActiveShop.Get());
	const APawn* ControlledPawn = GetPawn();
	if (!WeaponShop || !Shop || !ControlledPawn || !Shop->GetOffers().Contains(&Weapon) || !Interaction->CanInteract(*ControlledPawn, *Shop))
	{
		return;
	}

	if (auto* Offer = Cast<UFarmTurretDefinition>(&Weapon))
	{
		BeginPlacement(*Offer);
		return;
	}
	const int32 BeforePurchase = PotatoWallet->GetPotatoCount();
	if (!WeaponInventory->PurchaseOrEquip(Weapon, *PotatoWallet))
	{
		return;
	}

	const int32 Remaining = PotatoWallet->GetPotatoCount();
	UFarmSoundManager::Cue(this, Remaining < BeforePurchase ? TEXT("Buy") : TEXT("Click"));
	if (FarmHUD && BeforePurchase > Remaining)
	{
		FarmHUD->ShowPotatoSpend(BeforePurchase - Remaining, Remaining);
	}
	WeaponShop->Refresh();
	UpdateHeldWeapon();
}

void AFarmPlayerController::BeginAttack()
{
	if (Preview)
	{
		FinishPlacement(true);
		return;
	}
	bAttackHeld = !WeaponShop && !Interaction->GetHeldTarget();
}

void AFarmPlayerController::EndAttack()
{
	bAttackHeld = false;
}

void AFarmPlayerController::AttackWithWeapon()
{
	APawn* ControlledPawn = GetPawn();
	const UFarmWeaponDefinition* Weapon = WeaponInventory->EquippedStats();
	if (ControlledPawn && Weapon && !WeaponShop && !Interaction->GetHeldTarget()
		&& WeaponAttack->TryFire(*ControlledPawn, *Weapon, UFarmWeaponAttackComponent::GetCursorAim(*this, *ControlledPawn)))
	{
		LastShotTime = GetWorld()->GetTimeSeconds();
		UpdateWeaponPose();
	}
}

void AFarmPlayerController::HandlePawnChanged(APawn* PreviousPawn, APawn* NewPawn)
{
	EndAttack();
	FinishPlacement(false);
	ResetPlacementCamera();
	Interaction->Reset();
	StopHarvestPresentation();
	CloseWeaponShop();
	Attachments->ClearAttachments();
	PlayerMesh = NewPawn ? NewPawn->FindComponentByClass<USkeletalMeshComponent>() : nullptr;
	UpdateHeldWeapon();
}

void AFarmPlayerController::UpdateHeldWeapon()
{
	const UFarmWeaponDefinition* Weapon = WeaponInventory->GetEquippedWeapon();
	if (!Weapon || !Attachments->AttachMesh(WeaponSlot, PlayerMesh.Get(), Weapon->GripSocket, Weapon->HeldMesh,
		FTransform(Weapon->GripRotation, Weapon->GripOffset, FVector(Weapon->GripScale))))
	{
		Attachments->DetachMesh(WeaponSlot);
		return;
	}
	LastShotTime = -1.;
	if (Weapon->bAlignToFacing)
	{
		Attachments->GetAttachedMesh(WeaponSlot)->SetAbsolute(false, true, true);
		UpdateWeaponPose();
	}
	Attachments->SetSlotVisible(WeaponSlot, !Attachments->GetAttachedMesh(HoeSlot));
}

void AFarmPlayerController::UpdateWeaponPose()
{
	const UFarmWeaponDefinition* Weapon = WeaponInventory->GetEquippedWeapon();
	const APawn* Farmer = GetPawn();
	if (!Weapon || !Weapon->bAlignToFacing || !Farmer)
	{
		return;
	}
	UStaticMeshComponent* Part = Attachments->GetAttachedMesh(WeaponSlot);
	if (!Part || !Part->IsVisible())
	{
		return;
	}

	FRotator Pose = Weapon->GripRotation;
	const double Phase = (GetWorld()->GetTimeSeconds() - LastShotTime) / .18;
	if (Phase >= 0. && Phase < 1.)
	{
		Pose.Pitch += 10. * FMath::Sin(UE_PI * FMath::Sqrt(Phase));
	}
	const FQuat Rotation = Farmer->GetActorQuat() * Pose.Quaternion();
	if (!Part->GetComponentQuat().Equals(Rotation))
	{
		Part->SetWorldRotation(Rotation);
	}
}

void AFarmPlayerController::UpdateHarvestPresentation()
{
	const auto* Target = Cast<UPotatoPlantTarget>(Interaction->GetHeldTarget());
	APawn* ControlledPawn = GetPawn();
	USkeletalMeshComponent* Mesh = PlayerMesh.Get();
	UStaticMeshComponent* Hoe = Attachments->GetAttachedMesh(HoeSlot);
	if (!Target || !ControlledPawn || !Mesh)
	{
		if (Hoe)
		{
			StopHarvestPresentation();
		}
		return;
	}

	if (!Hoe)
	{
		UAnimInstance* Anim = Mesh->GetAnimInstance();
		if (!Anim || !HarvestMontage || !HarvestHoeMesh || Target->GetHoldDuration() <= 0.0f)
		{
			return;
		}

		Hoe = Attachments->AttachMesh(HoeSlot, Mesh, RightHand, HarvestHoeMesh,
			FTransform(FQuat::Identity, FVector(0, 0, .075), FVector(.62)));
		if (!Hoe)
		{
			return;
		}
		Hoe->SetAbsolute(false, true, true);
		const float PlayRate = HarvestMontage->GetPlayLength() / Target->GetHoldDuration();
		if (Anim->Montage_Play(HarvestMontage, PlayRate) <= 0.0f)
		{
			Attachments->DetachMesh(HoeSlot);
			return;
		}
		NextHarvestSound = 0;
		Attachments->SetSlotVisible(WeaponSlot, false);
		const FVector TowardCrop = (Target->GetComponentLocation() - ControlledPawn->GetActorLocation()).GetSafeNormal2D();
		if (!TowardCrop.IsNearlyZero())
		{
			ControlledPawn->SetActorRotation(FRotator(0, TowardCrop.Rotation().Yaw, 0));
		}
	}

	// AM_Farmer_Dig에서 잎을 헤치고 호미를 두 번 내리는 시점. 빠른 수확에도 같은 비율을 쓴다.
	static constexpr float Beats[] = { .035f, .36f, .655f };
	const float Progress = Interaction->GetHoldProgress();
	if (NextHarvestSound < UE_ARRAY_COUNT(Beats) && Progress >= Beats[NextHarvestSound])
	{
		const bool bLeaves = NextHarvestSound == 0;
		UFarmSoundManager::Cue(this, bLeaves ? TEXT("Rustle") : TEXT("Dig"), bLeaves ? .25f : .54f);
		++NextHarvestSound;
	}

	const FVector Grip = Mesh->GetSocketLocation(RightHand);
	const FVector Guide = Mesh->GetSocketLocation(LeftHand);
	const FVector Forward = ControlledPawn->GetActorForwardVector();
	const FVector AimDown = (Forward * .85f - FVector::UpVector).GetSafeNormal();
	const FVector GripAxis = (Guide - Grip).GetSafeNormal();
	const FVector HoeAxis = (AimDown + .55f * GripAxis).GetSafeNormal();
	Hoe->SetWorldRotation(FRotationMatrix::MakeFromZX(HoeAxis, Forward).Rotator());
}

void AFarmPlayerController::StopHarvestPresentation()
{
	if (!Attachments->GetAttachedMesh(HoeSlot))
	{
		return;
	}
	if (USkeletalMeshComponent* Mesh = PlayerMesh.Get())
	{
		if (UAnimInstance* Anim = Mesh->GetAnimInstance())
		{
			Anim->Montage_Stop(.12f, HarvestMontage);
		}
	}
	Attachments->DetachMesh(HoeSlot);
	Attachments->SetSlotVisible(WeaponSlot, true);
}
