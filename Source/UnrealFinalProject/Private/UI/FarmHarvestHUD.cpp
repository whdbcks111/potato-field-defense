#include "UI/FarmHarvestHUD.h"

#include "Blueprint/WidgetLayoutLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/SizeBox.h"
#include "Components/TextBlock.h"
#include "Interaction/FarmInteractableComponent.h"
#include "Gameplay/FarmTurret.h"
#include "Item/FarmTurretDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/DrawElements.h"
#include "Sound/SoundBase.h"

namespace
{
	constexpr float EjectionDuration = 0.44f;
	constexpr float FlightDuration = 0.55f;
	constexpr float FlightStagger = 0.13f;
	constexpr float CountPulseDuration = 0.24f;
	constexpr float EjectionEndScale = 1.06f;
	constexpr float FlightPeakAt = .32f;
	constexpr float FlightPeakScale = 1.55f;
	constexpr float ArrivalScale = .55f;

	void PaintArc(FSlateWindowElementList& Elements, int32 Layer, const FGeometry& Geometry,
		const FVector2D& Center, float Radius, float Fraction, FLinearColor Color)
	{
		const int32 Steps = FMath::Max(2, FMath::CeilToInt(36 * Fraction));
		TArray<FVector2D, TInlineAllocator<40>> Arc;
		for (int32 Index = 0; Index <= Steps; ++Index)
		{
			const float Angle = -UE_HALF_PI + UE_TWO_PI * Fraction * Index / Steps;
			Arc.Emplace(Center + FVector2D(FMath::Cos(Angle), FMath::Sin(Angle)) * Radius);
		}
		FSlateDrawElement::MakeLines(Elements, Layer, Geometry.ToPaintGeometry(),
			TArray<FVector2D>(Arc), ESlateDrawEffect::None, Color, true, 2.8f);
	}
}

void UFarmHarvestHUD::SetInitialCount(int32 Count)
{
	ReceivedTotal = Count;
	UpdateCounter(Count);
}

void UFarmHarvestHUD::UpdateCounter(int32 Count)
{
	VisibleCount = Count;
	PotatoCountText->SetText(FText::AsNumber(VisibleCount));
}

bool UFarmHarvestHUD::Project(const FVector& WorldPosition, FVector2D& OutPosition) const
{
	return UWidgetLayoutLibrary::ProjectWorldLocationToWidgetPosition(
		GetOwningPlayer(), WorldPosition, OutPosition, true);
}

void UFarmHarvestHUD::ShowInteraction(const UFarmInteractableComponent* Target, float Progress)
{
	const bool bShowPrompt = Target != nullptr;
	if (bShowPrompt != bPromptVisible)
	{
		bPromptVisible = bShowPrompt;
		InteractionPrompt->SetVisibility(bPromptVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (!bShowPrompt)
	{
		DisplayedTarget.Reset();
		HoldProgress = 0.0f;
		return;
	}

	if (Target != DisplayedTarget.Get())
	{
		DisplayedTarget = Target;
		InteractionText->SetText(Target->GetInteractionText());
		HoldRing->SetVisibility(Target->GetHoldDuration() > 0.0f
			? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}

	HoldProgress = Progress;
}

void UFarmHarvestHUD::ShowPotatoSpend(int32 Amount, int32 Total)
{
	ReceivedTotal = Total;
	UpdateCounter(FMath::Clamp(VisibleCount - Amount, 0, Total));
}

void UFarmHarvestHUD::PlayHarvest(int32 Amount, int32 Total, const FVector& Position)
{
	ReceivedTotal = Total;
	for (int32 Index = 0; Index < Amount; ++Index)
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetBrush(PotatoIcon->GetBrush());
		Icon->SetVisibility(ESlateVisibility::Hidden);
		Icon->SetRenderTransformPivot(FVector2D(.5, .5));
		UCanvasPanelSlot* FlightSlot = FlightLayer->AddChildToCanvas(Icon);
		FlightSlot->SetAlignment(FVector2D(.5, .5));
		FlightSlot->SetSize(FVector2D(44, 44));
		FlightSlot->SetZOrder(Index);

		FPotatoFlight& Flight = Flights.AddDefaulted_GetRef();
		Flight.Icon = Icon;
		Flight.Origin = Position + FVector(0, 0, 15);
		Flight.Drift = FVector(35.0f - Index * 23.0f, (Index - (Amount - 1) * .5f) * 56.0f, 0.0f);
		Flight.Delay = Index * FlightStagger;
		Flight.Order = Index;
	}
}

FVector2D UFarmHarvestHUD::GetCounterDestination() const
{
	const FGeometry& IconGeometry = PotatoIcon->GetCachedGeometry();
	return FlightLayer->GetCachedGeometry().AbsoluteToLocal(
		IconGeometry.LocalToAbsolute(IconGeometry.GetLocalSize() * 0.5));
}

void UFarmHarvestHUD::TickFlights(float DeltaTime)
{
	if (Flights.IsEmpty())
	{
		return;
	}
	const FVector2D Destination = GetCounterDestination();
	for (int32 Index = 0; Index < Flights.Num();)
	{
		FPotatoFlight& Flight = Flights[Index];
		Flight.Age += DeltaTime;
		const float Age = Flight.Age - Flight.Delay;
		if (Age >= 0.0f)
		{
			UImage* Icon = Flight.Icon.Get();
			if (!Icon || Age >= EjectionDuration + FlightDuration)
			{
				FinishFlight(Flight);
				Flights.RemoveAt(Index, EAllowShrinking::No);
				continue;
			}
			AnimateFlight(Flight, *Icon, Age, Destination);
		}
		++Index;
	}
}

void UFarmHarvestHUD::FinishFlight(const FPotatoFlight& Flight)
{
	if (UImage* Icon = Flight.Icon.Get())
	{
		Icon->RemoveFromParent();
	}
	UpdateCounter(FMath::Min(ReceivedTotal, VisibleCount + 1));
	PulseTime = CountPulseDuration;
	if (CountChime)
	{
		UGameplayStatics::PlaySound2D(this, CountChime, .30f, 1.0f + Flight.Order * .105f);
	}
}

void UFarmHarvestHUD::AnimateFlight(FPotatoFlight& Flight, UImage& Icon, float Age, const FVector2D& Destination)
{
	auto EjectionPosition = [&Flight](float Alpha)
	{
		return Flight.Origin + Flight.Drift * Alpha
			+ FVector(0, 0, 68.0f * FMath::Sin(UE_PI * Alpha) + 34.0f * Alpha);
	};
	FVector2D ScreenPosition;
	if (Age < EjectionDuration)
	{
		const float Alpha = Age / EjectionDuration;
		const bool bVisible = Project(EjectionPosition(Alpha), ScreenPosition);
		Icon.SetVisibility(bVisible ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Hidden);
		if (bVisible)
		{
			CastChecked<UCanvasPanelSlot>(Icon.Slot)->SetPosition(ScreenPosition);
		}
		Icon.SetRenderScale(FVector2D(FMath::Lerp(.65f, EjectionEndScale, Alpha)));
		Icon.SetRenderTransformAngle(FMath::Lerp(-24.0f + Flight.Order * 18.0f, 12.0f, Alpha));
	}
	else
	{
		if (!Flight.bStartedFlight)
		{
			Flight.bStartedFlight = true;
			if (!Project(EjectionPosition(1.0f), Flight.ScreenStart))
			{
				Flight.ScreenStart = Destination + FVector2D(55, 45);
			}
		}
		const float Alpha = (Age - EjectionDuration) / FlightDuration;
		const float Travel = FMath::InterpEaseInOut(0.0f, 1.0f, Alpha, 1.65f);
		ScreenPosition = FMath::Lerp(Flight.ScreenStart, Destination, Travel)
			+ FVector2D(0, -57.0f * FMath::Sin(UE_PI * Travel));
		Icon.SetVisibility(ESlateVisibility::HitTestInvisible);
		CastChecked<UCanvasPanelSlot>(Icon.Slot)->SetPosition(ScreenPosition);
		const float Scale = Alpha < FlightPeakAt
			? FMath::InterpEaseOut(EjectionEndScale, FlightPeakScale, Alpha / FlightPeakAt, 2.0f)
			: FMath::InterpEaseInOut(FlightPeakScale, ArrivalScale, (Alpha - FlightPeakAt) / (1.0f - FlightPeakAt), 2.0f);
		Icon.SetRenderScale(FVector2D(Scale));
		Icon.SetRenderTransformAngle(FMath::Lerp(12.0f, 0.0f, Travel));
	}
}

void UFarmHarvestHUD::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	UpdateWaveDisplay();
	TickFlights(InDeltaTime);
	if (PulseTime > 0.0f)
	{
		PulseTime = FMath::Max(0.0f, PulseTime - InDeltaTime);
		const float Pulse = FMath::Sin(UE_PI * PulseTime / CountPulseDuration);
		CounterWobblePhase = PulseTime > 0.0f ? CounterWobblePhase + InDeltaTime * UE_TWO_PI * 10.0f : 0.0f;
		const float Shake = FMath::Sin(CounterWobblePhase) * FMath::Min(1.0f, PulseTime / .16f);
		PotatoCountText->SetRenderTransformAngle(8.0f * Shake);
		PotatoCountText->SetRenderTranslation(FVector2D(2.5f * Shake, 0.0f));
		PotatoCountText->SetRenderScale(FVector2D(1.0f + .24f * Pulse));
		PotatoIcon->SetRenderScale(FVector2D(1.0f + .12f * Pulse));
	}
}

int32 UFarmHarvestHUD::NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
	const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements,
	int32 LayerId, const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const
{
	const int32 BaseLayer = Super::NativePaint(Args, AllottedGeometry, MyCullingRect, OutDrawElements,
		LayerId, InWidgetStyle, bParentEnabled);
	const int32 LastLayer = PaintMonsterAlerts(AllottedGeometry, OutDrawElements, BaseLayer);
	if (!bPromptVisible || HoldRing->GetVisibility() == ESlateVisibility::Collapsed)
	{
		return LastLayer;
	}

	const FGeometry& Ring = HoldRing->GetCachedGeometry();
	const FVector2D LocalSize = Ring.GetLocalSize();
	if (LocalSize.X < 2.0 || LocalSize.Y < 2.0)
	{
		return LastLayer;
	}
	const FVector2D Center = AllottedGeometry.AbsoluteToLocal(Ring.LocalToAbsolute(LocalSize * .5));
	const float Radius = FMath::Min(LocalSize.X, LocalSize.Y) * .37f;
	PaintArc(OutDrawElements, LastLayer + 1, AllottedGeometry, Center, Radius, 1.0f, HoldTrackColor);
	if (HoldProgress > 0.0f)
	{
		PaintArc(OutDrawElements, LastLayer + 2, AllottedGeometry, Center, Radius, HoldProgress, HoldFillColor);
	}
	return LastLayer + 2;
}

void UFarmHarvestHUD::NativeDestruct()
{
	for (FPotatoFlight& Flight : Flights)
	{
		if (UImage* Icon = Flight.Icon.Get())
		{
			Icon->RemoveFromParent();
		}
	}
	Flights.Reset();
	Super::NativeDestruct();
}

void UFarmHarvestHUD::ShowPlacement(const AFarmTurret* Preview)
{
	if (!RangeDisc || !PlacementHint || !PlacementIcon)
	{
		return;
	}
	PlacementHint->SetVisibility(Preview ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	FVector2D Center, Edge;
	if (!Preview || !Preview->HasCursor() || !Project(Preview->GetPreviewPosition(), Center)
		|| !Project(Preview->GetPreviewPosition() + FVector(Preview->GetOffer().ProjectileRange, 0, 0), Edge))
	{
		RangeDisc->SetVisibility(ESlateVisibility::Collapsed);
		PlacementIcon->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}
	UCanvasPanelSlot* DiscSlot = CastChecked<UCanvasPanelSlot>(RangeDisc->Slot);
	DiscSlot->SetSize(FVector2D(2.0 * (Edge - Center).Size()));
	DiscSlot->SetPosition(Center);
	RangeDisc->SetColorAndOpacity(Preview->CanInstall() ? FLinearColor::White : FLinearColor(1, .045f, .065f, 1));
	RangeDisc->SetVisibility(ESlateVisibility::HitTestInvisible);
	if (PlacementIcon->GetVisibility() == ESlateVisibility::Collapsed)
	{
		PlacementIcon->SetBrushFromTexture(Preview->GetOffer().Icon, false);
		PlacementIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
	CastChecked<UCanvasPanelSlot>(PlacementIcon->Slot)->SetPosition(Center + FVector2D(0, -14));
	PlacementIcon->SetColorAndOpacity(Preview->CanInstall()
		? FLinearColor(1, 1, 1, .73f) : FLinearColor(1, .035f, .055f, .94f));
}
