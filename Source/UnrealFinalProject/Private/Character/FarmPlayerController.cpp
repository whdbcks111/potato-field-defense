#include "Character/FarmPlayerController.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Gameplay/FarmWeaponShopTarget.h"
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

namespace
{
	const FName RightHand(TEXT("hand_r"));
	const FName LeftHand(TEXT("hand_l"));
}

AFarmPlayerController::AFarmPlayerController()
{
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

	if (auto* EnhancedInput = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetLocalPlayer()))
	{
		if (InteractionMapping)
		{
			EnhancedInput->AddMappingContext(InteractionMapping, 0);
		}
	}

	if (FarmHUDClass)
	{
		FarmHUD = CreateWidget<UFarmHarvestHUD>(this, FarmHUDClass);
		if (FarmHUD)
		{
			FarmHUD->SetInitialCount(PotatoWallet->GetPotatoCount());
			FarmHUD->AddToPlayerScreen();
			PotatoWallet->OnPotatoesHarvested.AddUObject(this, &AFarmPlayerController::DisplayHarvest);
		}
	}
}

void AFarmPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (auto* EnhancedInput = Cast<UEnhancedInputComponent>(InputComponent); EnhancedInput && InteractionAction)
	{
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Started, this, &AFarmPlayerController::StartInteraction);
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Completed, this, &AFarmPlayerController::StopInteraction);
		EnhancedInput->BindAction(InteractionAction, ETriggerEvent::Canceled, this, &AFarmPlayerController::StopInteraction);
	}
}

void AFarmPlayerController::PlayerTick(float DeltaTime)
{
	Super::PlayerTick(DeltaTime);
	if (!IsLocalController())
	{
		return;
	}

	if (WeaponShop)
	{
		const UFarmWeaponShopTarget* Shop = ActiveShop.Get();
		const APawn* ControlledPawn = GetPawn();
		if (Shop && ControlledPawn && Interaction->CanInteract(*ControlledPawn, *Shop))
		{
			return;
		}
		CloseWeaponShop();
	}

	Interaction->UpdateInteraction(*this);
	UpdateHarvestPresentation();
	if (WeaponPawn.Get() != GetPawn())
	{
		UpdateHeldWeapon();
	}
	if (FarmHUD)
	{
		const UFarmInteractableComponent* Target = Interaction->GetFocusedTarget();
		FarmHUD->ShowInteraction(Target, Interaction->GetHoldProgress());
	}
}

void AFarmPlayerController::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	Interaction->Reset();
	StopHarvestPresentation();
	CloseWeaponShop();
	ClearHeldWeapon();
	PotatoWallet->OnPotatoesHarvested.RemoveAll(this);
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

void AFarmPlayerController::DisplayHarvest(int32 Amount, int32 Total, const FVector& Position)
{
	FarmHUD->PlayHarvest(Amount, Total, Position);
	if (WeaponShop)
	{
		WeaponShop->Refresh(Total, *WeaponInventory);
	}
}

bool AFarmPlayerController::OpenWeaponShop(UFarmWeaponShopTarget& Shop)
{
	const APawn* ControlledPawn = GetPawn();
	if (!IsLocalController() || WeaponShop || !WeaponShopClass || !ControlledPawn || !Interaction->CanInteract(*ControlledPawn, Shop))
	{
		return false;
	}

	WeaponShop = CreateWidget<UFarmWeaponShop>(this, WeaponShopClass);
	if (!WeaponShop)
	{
		return false;
	}

	ActiveShop = &Shop;
	Interaction->Reset();
	StopHarvestPresentation();
	if (FarmHUD)
	{
		FarmHUD->ShowInteraction(nullptr, 0.0f);
	}
	WeaponShop->ShowOffers(Shop.GetOffers());
	WeaponShop->Refresh(PotatoWallet->GetPotatoCount(), *WeaponInventory);
	WeaponShop->AddToPlayerScreen(30);

	bCursorWasVisible = bShowMouseCursor;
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

	WeaponShop->RemoveFromParent();
	WeaponShop = nullptr;
	ActiveShop.Reset();
	bShowMouseCursor = bCursorWasVisible;
	SetIgnoreMoveInput(false);
	SetInputMode(FInputModeGameOnly());
}

void AFarmPlayerController::PurchaseOrEquipWeapon(UFarmWeaponDefinition& Weapon)
{
	const UFarmWeaponShopTarget* Shop = ActiveShop.Get();
	const APawn* ControlledPawn = GetPawn();
	if (!WeaponShop || !Shop || !ControlledPawn || !Shop->GetOffers().Contains(&Weapon) || !Interaction->CanInteract(*ControlledPawn, *Shop))
	{
		return;
	}

	const int32 BeforePurchase = PotatoWallet->GetPotatoCount();
	if (!WeaponInventory->PurchaseOrEquip(Weapon, *PotatoWallet))
	{
		return;
	}

	const int32 Remaining = PotatoWallet->GetPotatoCount();
	if (FarmHUD && BeforePurchase > Remaining)
	{
		FarmHUD->ShowPotatoSpend(BeforePurchase - Remaining, Remaining);
	}
	WeaponShop->Refresh(Remaining, *WeaponInventory);
	UpdateHeldWeapon();
}

void AFarmPlayerController::ClearHeldWeapon()
{
	if (HeldWeapon)
	{
		HeldWeapon->DestroyComponent();
		HeldWeapon = nullptr;
	}
	WeaponPawn.Reset();
}

void AFarmPlayerController::UpdateHeldWeapon()
{
	ClearHeldWeapon();
	APawn* ControlledPawn = GetPawn();
	WeaponPawn = ControlledPawn;
	const UFarmWeaponDefinition* Weapon = WeaponInventory->GetEquippedWeapon();
	if (!ControlledPawn || !Weapon || !Weapon->HeldMesh)
	{
		return;
	}

	USkeletalMeshComponent* Mesh = ControlledPawn->FindComponentByClass<USkeletalMeshComponent>();
	if (!Mesh || !Mesh->DoesSocketExist(RightHand))
	{
		return;
	}

	HeldWeapon = NewObject<UStaticMeshComponent>(ControlledPawn, NAME_None, RF_Transient);
	HeldWeapon->SetMobility(EComponentMobility::Movable);
	HeldWeapon->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeldWeapon->SetCanEverAffectNavigation(false);
	HeldWeapon->SetStaticMesh(Weapon->HeldMesh);
	HeldWeapon->SetupAttachment(Mesh, RightHand);
	// 손의 위치와 방향을 따르면서 무기의 월드 크기를 유지한다.
	HeldWeapon->SetAbsolute(false, false, true);
	HeldWeapon->SetRelativeRotation(Weapon->GripRotation);
	HeldWeapon->SetVisibility(!HarvestHoe);
	HeldWeapon->RegisterComponent();
}

void AFarmPlayerController::UpdateHarvestPresentation()
{
	const auto* Target = Cast<UPotatoPlantTarget>(Interaction->GetHeldTarget());
	APawn* ControlledPawn = GetPawn();
	if (!Target || !ControlledPawn)
	{
		if (HarvestingMesh.IsValid() || HarvestHoe)
		{
			StopHarvestPresentation();
		}
		return;
	}

	USkeletalMeshComponent* Mesh = HarvestingMesh.Get();
	if (!Mesh)
	{
		Mesh = ControlledPawn->FindComponentByClass<USkeletalMeshComponent>();
		if (!Mesh || !Mesh->GetAnimInstance() || !HarvestMontage || !HarvestHoeMesh)
		{
			return;
		}

		const FVector TowardCrop = (Target->GetComponentLocation() - ControlledPawn->GetActorLocation()).GetSafeNormal2D();
		if (!TowardCrop.IsNearlyZero())
		{
			ControlledPawn->SetActorRotation(FRotator(0, TowardCrop.Rotation().Yaw, 0));
		}

		UAnimInstance* Anim = Mesh->GetAnimInstance();
		const float PlayRate = HarvestMontage->GetPlayLength() / Target->GetHoldDuration();
		if (Anim->Montage_Play(HarvestMontage, PlayRate) <= 0.0f)
		{
			return;
		}

		HarvestingMesh = Mesh;
		HarvestHoe = NewObject<UStaticMeshComponent>(ControlledPawn, NAME_None, RF_Transient);
		HarvestHoe->SetMobility(EComponentMobility::Movable);
		HarvestHoe->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		HarvestHoe->SetCanEverAffectNavigation(false);
		HarvestHoe->SetStaticMesh(HarvestHoeMesh);
		HarvestHoe->SetupAttachment(Mesh, RightHand);
		// 손 본의 스케일을 상속하면 애니메이션 중 호미가 카메라 앞을 가릴 수 있다.
		HarvestHoe->SetAbsolute(false, false, true);
		HarvestHoe->SetRelativeScale3D(FVector(.62));
		HarvestHoe->RegisterComponent();
		if (HeldWeapon)
		{
			HeldWeapon->SetVisibility(false);
		}
	}

	if (HarvestHoe)
	{
		const FVector Grip = Mesh->GetSocketLocation(RightHand);
		const FVector Guide = Mesh->GetSocketLocation(LeftHand);
		const FVector Forward = ControlledPawn->GetActorForwardVector();
		const FVector AimDown = (Forward * .85f - FVector::UpVector).GetSafeNormal();
		const FVector GripAxis = (Guide - Grip).GetSafeNormal();
		const FVector HoeAxis = (AimDown + .55f * GripAxis).GetSafeNormal();
		HarvestHoe->SetWorldRotation(FRotationMatrix::MakeFromZX(HoeAxis, Forward).Rotator());
	}
}

void AFarmPlayerController::StopHarvestPresentation()
{
	if (USkeletalMeshComponent* Mesh = HarvestingMesh.Get())
	{
		if (UAnimInstance* Anim = Mesh->GetAnimInstance())
		{
			Anim->Montage_Stop(.12f, HarvestMontage);
		}
	}
	HarvestingMesh.Reset();
	if (HarvestHoe)
	{
		HarvestHoe->DestroyComponent();
		HarvestHoe = nullptr;
		if (HeldWeapon)
		{
			HeldWeapon->SetVisibility(true);
		}
	}
}
