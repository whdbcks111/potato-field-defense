#include "UI/FarmMotionWidget.h"

#include "Blueprint/WidgetTree.h"
#include "Components/Button.h"

void UFarmMotionWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		if (auto* Button = Cast<UButton>(Widget))
		{
			Buttons.AddDefaulted_GetRef().Target = Button;
		}
	});
}

void UFarmMotionWidget::NativeDestruct()
{
	for (const auto& Tween : Tweens)
	{
		if (UWidget* Target = Tween.Target.Get())
		{
			Target->SetRenderScale(FVector2D::UnitVector);
			Target->SetRenderTranslation(FVector2D::ZeroVector);
		}
	}
	Tweens.Reset();
	Super::NativeDestruct();
}

bool UFarmMotionWidget::IsMoving(const UWidget* Target) const
{
	return Tweens.ContainsByPredicate([Target](const FTween& Item) { return Item.Target == Target; });
}

void UFarmMotionWidget::Arrive(UWidget* Target, FVector2D From, float Delay, float StartScale, float Duration)
{
	Start({ Target, EMode::Arrive, From, StartScale, -Delay, Duration });
}

void UFarmMotionWidget::Depart(UWidget* Target, FVector2D To, float Duration)
{
	if (!Target || !Target->IsVisible())
	{
		return;
	}
	Target->SetVisibility(ESlateVisibility::HitTestInvisible);
	Start({ Target, EMode::Depart, To, .77f, 0.f, Duration });
}

void UFarmMotionWidget::Punch(UWidget* Target, float Amount)
{
	Start({ Target, EMode::Punch, FVector2D(0, -5), 1.f + Amount, 0.f, .26f });
}

void UFarmMotionWidget::Start(FTween Tween)
{
	if (!Tween.Target.IsValid())
	{
		return;
	}
	Tweens.RemoveAllSwap([&Tween](const FTween& Item) { return Item.Target == Tween.Target; },
		EAllowShrinking::No);
	Apply(Tween);
	Tweens.Add(Tween);
}

bool UFarmMotionWidget::Apply(const FTween& Tween)
{
	UWidget* Target = Tween.Target.Get();
	if (!Target)
	{
		return true;
	}
	const float T = FMath::Clamp(Tween.Age / Tween.Duration, 0.f, 1.f);
	const bool bDone = T >= 1.f;
	float Weight = 0.f;
	if (Tween.Mode == EMode::Depart)
	{
		if (bDone)
		{
			Target->SetVisibility(ESlateVisibility::Collapsed);
		}
		else
		{
			Weight = T*T*(1.8f*T - .8f);
		}
	}
	else if (!bDone && Tween.Mode == EMode::Arrive)
	{
		Weight = FMath::Square(1.f - T) * (1.f - 2.46f * T);
	}
	else if (!bDone)
	{
		Weight = FMath::Sin(T * UE_PI * 1.7f) * FMath::Square(1.f - T) * 1.72f;
	}
	Target->SetRenderScale(FVector2D(1.f + Weight * (Tween.Scale - 1.f)));
	Target->SetRenderTranslation(Tween.Shift * Weight);
	return bDone;
}

void UFarmMotionWidget::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	const float Step = FMath::Min(Delta, .05f);
	for (int32 Index = Tweens.Num() - 1; Index >= 0; --Index)
	{
		FTween& Tween = Tweens[Index];
		Tween.Age += Step;
		if (Apply(Tween))
		{
			Tweens.RemoveAtSwap(Index, 1, EAllowShrinking::No);
		}
	}
	UpdateButtons(Step);
}

void UFarmMotionWidget::UpdateButtons(float Delta)
{
	for (FButtonState& State : Buttons)
	{
		UButton* Button = State.Target.Get();
		if (!Button || !Button->IsVisible() || IsMoving(Button))
		{
			continue;
		}
		const bool bHover = Button->GetIsEnabled() && (Button->IsHovered() || Button->HasKeyboardFocus());
		const bool bDown = Button->GetIsEnabled() && Button->IsPressed();
		if (!bHover && !bDown && !State.bHeld && State.Hover == 0 && State.Press == 0 && State.Bounce == 0)
		{
			continue;
		}
		State.Hover = FMath::FInterpConstantTo(State.Hover, bHover ? 1.f : 0.f, Delta, 9.f);
		State.Press = FMath::FInterpConstantTo(State.Press, bDown ? 1.f : 0.f, Delta, 21.f);
		State.Bounce = State.bHeld && !bDown ? 1.f : FMath::Max(0.f, State.Bounce - Delta * 5.6f);
		State.bHeld = bDown;
		const float Lift = FMath::Sin(State.Bounce * UE_PI) * State.Bounce;
		const float Size = 1.f + .032f * State.Hover - .089f * State.Press + .063f * Lift;
		Button->SetRenderScale(FVector2D(Size, Size - State.Press * .031f));
		Button->SetRenderTranslation(FVector2D(0, 5.f * State.Press - 3.f * State.Hover - Lift * 4.f));
	}
}
