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
#include "Gameplay/FarmMonsterRegistry.h"
#include "Gameplay/PotatoHarvestComponent.h"
#include "Engine/Texture2D.h"
#include "Item/FarmTurretDefinition.h"
#include "Kismet/GameplayStatics.h"
#include "Rendering/DrawElements.h"
#include "Widgets/SLeafWidget.h"
#include "Widgets/SOverlay.h"
#include "Audio/FarmSoundManager.h"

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

void UFarmHarvestHUD::ShowPlayHUD(bool bShow)
{
	if (bShow)
	{
		SetVisibility(ESlateVisibility::SelfHitTestInvisible);
		Arrive(this, FVector2D(0, -55), 0.f, .98f);
	}
	else if (GetCachedGeometry().GetLocalSize().IsNearlyZero())
	{
		SetVisibility(ESlateVisibility::Collapsed);
	}
	else
	{
		Depart(this, FVector2D(0, -80));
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

void UFarmHarvestHUD::ShowInteraction(const UFarmInteractableComponent* Target, float Progress, bool bCursorFocus)
{
	HoveredTower = bCursorFocus && Target ? Cast<AFarmTurret>(Target->GetOwner()) : nullptr;
	const bool bShowPrompt = Target != nullptr;
	if (bShowPrompt != bPromptVisible)
	{
		bPromptVisible = bShowPrompt;
		if (bShowPrompt)
		{
			InteractionPrompt->SetVisibility(ESlateVisibility::HitTestInvisible);
			Arrive(InteractionPrompt, FVector2D(0, 35), 0.f, .77f, .22f);
		}
		else
		{
			Depart(InteractionPrompt, FVector2D(0, 50), .12f);
		}
	}
	if (!bShowPrompt)
	{
		DisplayedTarget.Reset();
		HoldProgress = 0.0f;
		return;
	}

	if (Target != DisplayedTarget.Get() || Target->GetHoldDuration() != DisplayedDuration)
	{
		DisplayedTarget = Target;
		DisplayedDuration = Target->GetHoldDuration();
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
	LaunchIcons(*PotatoIcon, Amount, Position);
}

void UFarmHarvestHUD::ShowIngredient(EFarmIngredient Ingredient, int32 Count, const FVector* Drop)
{
	const bool bSprout = Ingredient == EFarmIngredient::Sprout;
	UWidget* Group = bSprout ? SproutGroup : CrystalGroup;
	UTextBlock* Label = bSprout ? SproutCount : CrystalCount;
	UImage* Icon = bSprout ? SproutIcon : CrystalIcon;
	if (Group && Label && Icon)
	{
		if (!Group->IsVisible())
		{
			Group->SetVisibility(ESlateVisibility::HitTestInvisible);
			Arrive(Group, FVector2D(-48, 0));
		}
		Label->SetText(FText::AsNumber(Count));
		if (Drop)
		{
			LaunchIcons(*Icon, 1, *Drop);
		}
	}
}

void UFarmHarvestHUD::LaunchIcons(UImage& Destination, int32 Amount, const FVector& Position)
{
	for (int32 Index = 0; Index < Amount; ++Index)
	{
		UImage* Icon = WidgetTree->ConstructWidget<UImage>();
		Icon->SetBrush(Destination.GetBrush());
		Icon->SetVisibility(ESlateVisibility::Hidden);
		Icon->SetRenderTransformPivot(FVector2D(.5, .5));
		UCanvasPanelSlot* FlightSlot = FlightLayer->AddChildToCanvas(Icon);
		FlightSlot->SetAlignment(FVector2D(.5, .5));
		FlightSlot->SetSize(FVector2D(44, 44));
		FlightSlot->SetZOrder(Index);

		FPotatoFlight& Flight = Flights.AddDefaulted_GetRef();
		Flight.Icon = Icon;
		Flight.Destination = &Destination;
		Flight.Origin = Position + FVector(0, 0, 15);
		Flight.Drift = FVector(35.0f - Index * 23.0f, (Index - (Amount - 1) * .5f) * 56.0f, 0.0f);
		Flight.Delay = Index * FlightStagger;
		Flight.Order = Index;
	}
}

FVector2D UFarmHarvestHUD::GetCounterDestination(const UImage& Destination) const
{
	const FGeometry& IconGeometry = Destination.GetCachedGeometry();
	return FlightLayer->GetCachedGeometry().AbsoluteToLocal(
		IconGeometry.LocalToAbsolute(IconGeometry.GetLocalSize() * 0.5));
}

void UFarmHarvestHUD::TickFlights(float DeltaTime)
{
	if (Flights.IsEmpty())
	{
		return;
	}
	for (int32 Index = 0; Index < Flights.Num();)
	{
		FPotatoFlight& Flight = Flights[Index];
		Flight.Age += DeltaTime;
		const float Age = Flight.Age - Flight.Delay;
		if (Age >= 0.0f)
		{
			UImage* Icon = Flight.Icon.Get();
			if (!Icon || !Flight.Destination.IsValid() || Age >= EjectionDuration + FlightDuration)
			{
				FinishFlight(Flight);
				Flights.RemoveAt(Index, EAllowShrinking::No);
				continue;
			}
			AnimateFlight(Flight, *Icon, Age, GetCounterDestination(*Flight.Destination.Get()));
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
	if (Flight.Destination.Get() != PotatoIcon)
	{
		Punch(Flight.Destination.Get(), .25f);
		UFarmSoundManager::Cue(this, TEXT("Drop"), .36f);
		return;
	}
	UpdateCounter(FMath::Min(ReceivedTotal, VisibleCount + 1));
	PulseTime = CountPulseDuration;
	UFarmSoundManager::Cue(this, TEXT("Coin"), .26f, 1.0f + Flight.Order * .105f);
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
		// 긴 숫자도 좌우로 최대 10 정도만 늘어나도록 흔들림 폭을 제한한다.
		const float WidthFactor = FMath::Min(1.f, 79.f / FMath::Max(1.f, float(PotatoCountText->GetDesiredSize().X)));
		const float Shake = WidthFactor * FMath::Sin(CounterWobblePhase) * FMath::Min(1.0f, PulseTime / .16f);
		PotatoCountText->SetRenderTransformAngle(8.0f * Shake);
		PotatoCountText->SetRenderTranslation(FVector2D(2.5f * Shake, 0.0f));
		PotatoCountText->SetRenderScale(FVector2D(1.0f + .24f * Pulse * WidthFactor, 1.0f + .17f * Pulse));
		PotatoIcon->SetRenderScale(FVector2D(1.0f + .12f * Pulse));
	}
}

// 지면의 사거리와 예고는 시계, 재료 수, 조작 안내보다 먼저 그린다.
class SFarmGroundLayer final : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SFarmGroundLayer) {}
	SLATE_END_ARGS()

	void Construct(const FArguments&, UFarmHarvestHUD* InHUD)
	{
		HUD = InHUD;
		SetVisibility(EVisibility::HitTestInvisible);
		SetCanTick(false);
	}

	virtual FVector2D ComputeDesiredSize(float) const override { return FVector2D::ZeroVector; }
	virtual bool ComputeVolatility() const override { return true; }
	virtual int32 OnPaint(const FPaintArgs&, const FGeometry& Geometry, const FSlateRect&,
		FSlateWindowElementList& Elements, int32 Layer, const FWidgetStyle&, bool) const override
	{
		return HUD.IsValid() ? HUD->PaintGround(Geometry, Elements, Layer) : Layer;
	}

private:
	TWeakObjectPtr<UFarmHarvestHUD> HUD;
};

TSharedRef<SWidget> UFarmHarvestHUD::RebuildWidget()
{
	TSharedRef<SWidget> Content = Super::RebuildWidget();
	if (IsDesignTime())
	{
		return Content;
	}
	return SNew(SOverlay)
		+ SOverlay::Slot()[SNew(SFarmGroundLayer, this)]
		+ SOverlay::Slot()[Content];
}

int32 UFarmHarvestHUD::PaintTowerStars(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const
{
	const UWorld* World = GetWorld();
	const auto* Registry = World ? World->GetSubsystem<UFarmMonsterRegistry>() : nullptr;
	if (!Registry || TowerStars.IsEmpty())
	{
		return Layer;
	}

	const FVector2D View = Geometry.GetLocalSize();
	for (const auto& WeakTower : Registry->GetTowers())
	{
		const AFarmTurret* Tower = WeakTower.Get();
		const int32 Upgrades = Tower ? Tower->GetUpgradeCount() : 0;
		if (Upgrades == 0)
		{
			continue;
		}

		constexpr int32 StarsPerTier = 3;
		const int32 Tier = (Upgrades - 1) / StarsPerTier;
		const int32 StarCount = (Upgrades - 1) % StarsPerTier + 1;
		if (!TowerStars.IsValidIndex(Tier))
		{
			continue;
		}

		FVector2D Point;
		if (!Project(Tower->GetStarAnchor(), Point) || Point.X < 0 || Point.X > View.X || Point.Y < 0 || Point.Y > View.Y)
		{
			continue;
		}

		const float Age = World->GetTimeSeconds() - Tower->GetLevelChangedAt();
		const float Pop = Age < .3f ? FMath::Sin(UE_PI * Age / .3f) : 0.f;
		const float Size = TowerStarsWidth / StarsPerTier * (1.f + .18f * Pop);
		FVector2f Offset = FVector2f(Point) - FVector2f(.5f * Size * StarCount, Size + 18.f + 5.f * Pop);
		for (int32 Index = 0; Index < StarCount; ++Index)
		{
			const FPaintGeometry Paint = Geometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(Offset));
			FSlateDrawElement::MakeBox(Elements, Layer, Paint, &TowerStars[Tier], ESlateDrawEffect::None);
			Offset.X += Size;
		}
	}
	return Layer + 1;
}

int32 UFarmHarvestHUD::PaintGround(const FGeometry& AllottedGeometry, FSlateWindowElementList& OutDrawElements, int32 LayerId) const
{
	LayerId = PaintWarnings(AllottedGeometry, OutDrawElements, LayerId);
	LayerId = PaintTowerStars(AllottedGeometry, OutDrawElements, LayerId);
	const AFarmTurret* Ghost = Placement.Get();
	const AFarmTurret* Tower = Ghost ? Ghost : HoveredTower.Get();
	if (Tower && (!Ghost || Ghost->HasCursor()))
	{
		// 쿼터뷰 원근을 반영해 지면의 사거리 경계를 직접 투영한다.
		const FVector Center = Ghost ? Ghost->GetPreviewPosition() : Tower->GetActorLocation();
		TArray<FVector2D> RingPoints;
		constexpr int32 Steps = 72;
		RingPoints.Reserve(Steps + 1);
		for (int32 Index = 0; Index <= Steps; ++Index)
		{
			const float Angle = Index * UE_TWO_PI / Steps;
			const FVector Radius = FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * Tower->GetOffer().ProjectileRange;
			FVector2D Point;
			if (Project(Center + Radius, Point))
			{
				RingPoints.Add(Point);
			}
		}
		if (Ghost && Ghost->CanInstall() && !CultivationTargets.IsEmpty())
		{
			const float Age = Ghost->GetGameTimeSinceCreation();
			const float Size = 36.f * FMath::SmoothStep(0.f, .18f, Age);
			for (const auto& Ref : CultivationTargets)
			{
				const UPotatoPlantTarget* Plant = Ref.Get();
				if (!Plant || !Plant->IsPlantAlive() || !Ghost->GetOffer().Covers(Center, Plant->GetComponentLocation()))
				{
					continue;
				}

				const FVector Position = Plant->GetComponentLocation();
				const float Lift = 106.f + 6.f * FMath::Sin(4.f * Age + .006f * Position.X);
				FVector2D Point;
				if (Project(Position + FVector(0, 0, Lift), Point))
				{
					const FVector2f Offset = FVector2f(Point) - FVector2f(Size * .5f);
					const FPaintGeometry Paint = AllottedGeometry.ToPaintGeometry(FVector2f(Size), FSlateLayoutTransform(Offset));
					FSlateDrawElement::MakeBox(OutDrawElements, LayerId, Paint, &CultivationMarker, ESlateDrawEffect::None);
				}
			}
			++LayerId;
		}
		if (RingPoints.Num() == Steps + 1)
		{
			const FLinearColor Color = !Ghost || Ghost->CanInstall() ? FLinearColor(.9f, 1, .52f) : FLinearColor(1, .035f, .055f);
			FSlateDrawElement::MakeLines(OutDrawElements, LayerId++, AllottedGeometry.ToPaintGeometry(),
				RingPoints, ESlateDrawEffect::None, Color, true, 3.5f);
		}
	}
	return LayerId;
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

	// 다른 모니터에서 창의 바탕화면 위치가 한 번 더 더해지지 않도록 링의 그리기 좌표를 쓴다.
	const FGeometry& Ring = HoldRing->GetPaintSpaceGeometry();
	const FVector2D LocalSize = Ring.GetLocalSize();
	if (LocalSize.X < 2.0 || LocalSize.Y < 2.0)
	{
		return LastLayer;
	}
	const FVector2D Center = LocalSize * .5;
	const float Radius = FMath::Min(LocalSize.X, LocalSize.Y) * .37f;
	PaintArc(OutDrawElements, LastLayer + 1, Ring, Center, Radius, 1.0f, HoldTrackColor);
	if (HoldProgress > 0.0f)
	{
		PaintArc(OutDrawElements, LastLayer + 2, Ring, Center, Radius, HoldProgress, HoldFillColor);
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
	if (Placement.Get() != Preview || !Preview)
	{
		CultivationTargets.Reset();
		CultivationMarker.SetResourceObject(nullptr);
		if (Preview && Preview->GetOffer().CultivationIcon)
		{
			CultivationMarker.SetResourceObject(Preview->GetOffer().CultivationIcon);
			if (auto* Raid = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector())
			{
				for (const auto& Plot : Raid->GetPlots())
				{
					if (Plot.IsValid())
					{
						Plot->CollectBeneficiaries(Preview->GetOffer().Cultivation, CultivationTargets);
					}
				}
			}
		}
	}
	if (Preview && !Placement.IsValid())
	{
		PlacementHint->SetVisibility(ESlateVisibility::HitTestInvisible);
		Arrive(PlacementHint, FVector2D(0, 68));
	}
	else if (!Preview && PlacementHint->IsVisible())
	{
		Depart(PlacementHint);
	}
	Placement = Preview;
}
