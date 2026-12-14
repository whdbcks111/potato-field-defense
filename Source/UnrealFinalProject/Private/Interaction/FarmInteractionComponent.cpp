#include "Interaction/FarmInteractionComponent.h"

#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Gameplay/FarmTurret.h"
#include "Interaction/FarmInteractableComponent.h"

namespace
{
	constexpr float SearchRadius = 220.0f;
	constexpr double SearchPeriod = 0.075;
}

bool UFarmInteractionComponent::CanInteract(const APawn& Pawn, const UFarmInteractableComponent& Target) const
{
	if (!Target.IsAvailable())
	{
		return false;
	}

	const FVector Origin = Pawn.GetActorLocation();
	const FVector Goal = Target.GetInteractionPoint(Origin);
	const float Range = Target.GetInteractionRange();
	if (FVector::DistSquared2D(Origin, Goal) > FMath::Square(Range) || FMath::Abs(Origin.Z - Goal.Z) > Range)
	{
		return false;
	}

	const FCollisionQueryParams Params(SCENE_QUERY_STAT(FarmInteractionSight), false, &Pawn);
	return !GetWorld()->LineTraceTestByChannel(Origin, Goal + FVector(0, 0, 20), ECC_Visibility, Params);
}

void UFarmInteractionComponent::SetTarget(UFarmInteractableComponent* Target)
{
	if (FocusedTarget.Get() == Target)
	{
		return;
	}
	if (auto* Previous = FocusedTarget.Get())
	{
		Previous->SetInteractionFocus(false);
	}
	FocusedTarget = Target;
	if (Target)
	{
		Target->SetInteractionFocus(true);
	}
}

void UFarmInteractionComponent::FindTarget(const APlayerController& Player, const APawn& Pawn)
{
	NextScanAt = GetWorld()->GetTimeSeconds() + SearchPeriod;
	auto* Tower = AFarmTurret::FindUpgradeTargetAtCursor(Player);
	bCursorFocus = Tower != nullptr;
	if (Tower)
	{
		SetTarget(Tower);
		return;
	}

	TArray<FOverlapResult> Overlaps;
	FCollisionQueryParams Params(SCENE_QUERY_STAT(FarmInteractionSearch), false, &Pawn);
	Params.bIgnoreBlocks = false;
	GetWorld()->OverlapMultiByObjectType(Overlaps, Pawn.GetActorLocation(), FQuat::Identity,
		FCollisionObjectQueryParams(ECC_WorldDynamic), FCollisionShape::MakeSphere(SearchRadius), Params);

	UFarmInteractableComponent* Best = nullptr;
	float Distance = TNumericLimits<float>::Max();
	for (const FOverlapResult& Hit : Overlaps)
	{
		auto* Target = Cast<UFarmInteractableComponent>(Hit.GetComponent());
		if (!Target)
		{
			continue;
		}

		const FVector Origin = Pawn.GetActorLocation();
		const float Candidate = FVector::DistSquared2D(Origin, Target->GetInteractionPoint(Origin));
		if (Candidate < Distance && CanInteract(Pawn, *Target))
		{
			Best = Target;
			Distance = Candidate;
		}
	}
	SetTarget(Best);
}

void UFarmInteractionComponent::UpdateInteraction(APlayerController& Player)
{
	const APawn* Pawn = Player.GetPawn();
	if (Pawn != LastPawn.Get())
	{
		Reset();
		LastPawn = Pawn;
	}
	if (!Pawn)
	{
		return;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	if (UFarmInteractableComponent* Held = HeldTarget.Get())
	{
		if (!CanInteract(*Pawn, *Held))
		{
			CancelHold();
		}
		else if (Now - HoldStartedAt >= Held->GetHoldDuration())
		{
			CancelHold();
			Held->TryInteract(Player);
		}
		else
		{
			return;
		}
	}

	if (Now >= NextScanAt)
	{
		FindTarget(Player, *Pawn);
	}
}

void UFarmInteractionComponent::BeginHold(APlayerController& Player)
{
	const APawn* Pawn = Player.GetPawn();
	if (!Pawn || HeldTarget.IsValid())
	{
		return;
	}

	LastPawn = Pawn;
	FindTarget(Player, *Pawn);
	if (FocusedTarget.IsValid())
	{
		if (FocusedTarget->GetHoldDuration() <= 0.0f)
		{
			FocusedTarget->TryInteract(Player);
			return;
		}
		HeldTarget = FocusedTarget;
		HoldStartedAt = GetWorld()->GetTimeSeconds();
	}
}

void UFarmInteractionComponent::CancelHold()
{
	HeldTarget.Reset();
	HoldStartedAt = 0;
	NextScanAt = 0;
}

void UFarmInteractionComponent::Reset()
{
	CancelHold();
	bCursorFocus = false;
	SetTarget(nullptr);
	LastPawn.Reset();
}

float UFarmInteractionComponent::GetHoldProgress() const
{
	const UFarmInteractableComponent* Target = HeldTarget.Get();
	return Target ? FMath::Clamp((GetWorld()->GetTimeSeconds() - HoldStartedAt) / Target->GetHoldDuration(), 0.0, 1.0) : 0.0f;
}
