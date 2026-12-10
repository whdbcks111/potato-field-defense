#include "Character/FarmPlayerController.h"

#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "InputAction.h"
#include "Interaction/FarmInteractableComponent.h"
#include "Interaction/FarmInteractionComponent.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Math/RotationMatrix.h"
#include "UI/FarmHarvestHUD.h"

namespace
{
	const FName RightHand(TEXT("hand_r"));
	const FName LeftHand(TEXT("hand_l"));
}

AFarmPlayerController::AFarmPlayerController()
{
	Interaction = CreateDefaultSubobject<UFarmInteractionComponent>(TEXT("FarmInteraction"));
	PotatoWallet = CreateDefaultSubobject<UPotatoWalletComponent>(TEXT("PotatoWallet"));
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

	Interaction->UpdateInteraction(*this);
	UpdateHarvestPresentation();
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
	}
}
