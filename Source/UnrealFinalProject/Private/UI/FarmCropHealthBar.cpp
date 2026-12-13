#include "UI/FarmCropHealthBar.h"

#include "Components/ProgressBar.h"
#include "Components/WidgetComponent.h"

UWidgetComponent* UFarmCropHealthBar::CreateIndicator(USceneComponent& Parent,
	TSubclassOf<UFarmCropHealthBar> WidgetClass, float Height)
{
	if (!WidgetClass)
	{
		return nullptr;
	}
	UWidgetComponent* HealthBar = NewObject<UWidgetComponent>(Parent.GetOwner(), NAME_None, RF_Transient);
	HealthBar->SetupAttachment(&Parent);
	HealthBar->SetRelativeLocation(FVector(0, 0, Height));
	HealthBar->SetWidgetSpace(EWidgetSpace::Screen);
	HealthBar->SetDrawSize(FVector2D(88, 14));
	HealthBar->SetPivot(FVector2D(.5, 1.0));
	HealthBar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HealthBar->SetCanEverAffectNavigation(false);
	HealthBar->SetWidgetClass(WidgetClass);
	HealthBar->RegisterComponent();
	HealthBar->InitWidget();
	return HealthBar;
}

void UFarmCropHealthBar::ShowHealth(float Fraction)
{
	const float Health = FMath::Clamp(Fraction, 0.0f, 1.0f);
	const float Previous = CropHealth->GetPercent();
	if (!bInitialized || Health > Previous)
	{
		Arrive(this, FVector2D(0, 9), 0.f, .38f, .21f);
		bInitialized = true;
		bAnimatingTrail = false;
		DamageTrail->SetPercent(Health);
	}
	else if (Health < Previous)
	{
		Punch(this, .13f);
		TrailStart = FMath::Max(DamageTrail->GetPercent(), Previous);
		TrailElapsed = 0.0f;
		bAnimatingTrail = true;
	}
	CropHealth->SetPercent(Health);
	CropHealth->SetFillColorAndOpacity(FMath::Lerp(LowHealthColor, FullHealthColor, FMath::Square(Health)));
}

void UFarmCropHealthBar::NativeTick(const FGeometry& Geometry, float DeltaTime)
{
	Super::NativeTick(Geometry, DeltaTime);
	if (!bAnimatingTrail)
	{
		return;
	}
	TrailElapsed += DeltaTime;
	const float Progress = FMath::Clamp((TrailElapsed - TrailDelay) / FMath::Max(.01f, TrailDuration), 0.0f, 1.0f);
	DamageTrail->SetPercent(FMath::InterpEaseInOut(TrailStart, CropHealth->GetPercent(), Progress, 2.0f));
	bAnimatingTrail = Progress < 1.0f;
	if (CropHealth->GetPercent() <= 0.f && Progress >= .66f && !IsMoving(this))
	{
		Depart(this, FVector2D(0, -10), .11f);
	}
}
