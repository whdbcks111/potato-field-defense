#include "UI/FarmHarvestHUD.h"

#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Rendering/DrawElements.h"
#include "SceneView.h"

int32 UFarmHarvestHUD::PaintMonsterAlerts(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const
{
	const ULocalPlayer* Player = GetOwningLocalPlayer();
	const UFarmMonsterRegistry* Registry = GetWorld() ? GetWorld()->GetSubsystem<UFarmMonsterRegistry>() : nullptr;
	if (!Registry || Registry->GetMonsters().IsEmpty() || !Player || !Player->ViewportClient
		|| !MonsterBubble.GetResourceObject() || !MonsterIcon.GetResourceObject())
	{
		return Layer;
	}

	FSceneViewProjectionData View;
	FViewport* Viewport = Player->ViewportClient->Viewport;
	if (!Viewport || !Player->GetProjectionData(Viewport, View))
	{
		return Layer;
	}

	// AddToPlayerScreen이 이미 검은 여백을 제외한 플레이어 영역을 제공한다.
	const FVector2D Size = Geometry.GetLocalSize();
	const FVector2D Half = Size * .5;

	const FMatrix Projection = View.ComputeViewProjectionMatrix();
	struct FMarker
	{
		FVector2D Position;
		double Radius;
	};
	TArray<FMarker, TInlineAllocator<8>> Used;
	// 같은 방향의 잡몹이 먼저 등록돼도 보스 표식이 가려지지 않게 한다.
	for (bool bBoss : { true, false })
	{
		const bool bRoyal = bBoss && BossArrow.GetResourceObject() && BossBadge.GetResourceObject();
		const float BadgeSize = AlertSize * (bRoyal ? 1.6f : 1.f);
		const float ArrowScale = bRoyal ? 1.22f : 1.f;
		const double Radius = BadgeSize * (bRoyal ? .48 : .34);
		const double Inset = BadgeSize * ArrowScale * .53 + 4.0;
		const FVector2D Limit = Half - FVector2D(Inset);
		if (Limit.GetMin() <= 0)
		{
			continue;
		}
		for (const TWeakObjectPtr<AFarmMonster>& Entry : Registry->GetMonsters())
		{
			const AFarmMonster* Monster = Entry.Get();
			if (!Monster || Monster->IsBoss() != bBoss || Monster->GetHealth() <= 0.0f)
			{
				continue;
			}

			// W로 나누기 전의 방향을 사용하면 카메라 뒤에서도 꼬리가 반대로 뒤집히지 않는다.
			const FVector4 Clip = Projection.TransformFVector4(FVector4(Monster->GetActorLocation(), 1.0));
			if (Clip.W > 0 && FMath::Abs(Clip.X) <= Clip.W && FMath::Abs(Clip.Y) <= Clip.W)
			{
				continue;
			}
			FVector2D Direction(Clip.X * Half.X, -Clip.Y * Half.Y);
			if (Direction.IsNearlyZero())
			{
				Direction = FVector2D(0, 1);
			}
			const double Ratio = FMath::Max(FMath::Abs(Direction.X) / Limit.X, FMath::Abs(Direction.Y) / Limit.Y);
			FVector2D Position = Half + Direction / Ratio;
			// 상단의 감자 수, 웨이브 시계와 밭 상태 아래에 경고를 배치한다.
			if (Position.Y < 96.0 + Inset)
			{
				Position.Y = FMath::Min(96.0 + Inset, Half.Y + Limit.Y);
			}
			if (bPromptVisible && FMath::Abs(Position.X - Half.X) < 125.0 + Radius && Position.Y > Size.Y - 120.0)
			{
				Position.X = Half.X + FMath::Min(125.0 + Radius, Limit.X) * (Direction.X < 0 ? -1.0 : 1.0);
			}
			if (Used.ContainsByPredicate([&](const FMarker& Other)
			{
				return FVector2D::DistSquared(Other.Position, Position) < FMath::Square((Other.Radius + Radius) * 1.05);
			}))
			{
				continue;
			}
			Used.Add(FMarker{ Position, Radius });
			const float Pulse = FMath::Sin(Monster->GetGameTimeSinceCreation() * 5.f);
			const float Extent = BadgeSize * (1.f + .042f * Pulse) * FMath::SmoothStep(0.f, .20f, Monster->GetGameTimeSinceCreation());
			auto PaintAt = [&](float Width)
			{
				const FVector2f Offset = FVector2f(Position) - FVector2f(Width * .5f);
				return Geometry.ToPaintGeometry(FVector2f(Width), FSlateLayoutTransform(Offset));
			};
			const float Angle = static_cast<float>(FMath::Atan2(Direction.Y, Direction.X));
			FSlateDrawElement::MakeRotatedBox(Elements, Layer + 1, PaintAt(Extent * ArrowScale),
				bRoyal ? &BossArrow : &MonsterBubble, ESlateDrawEffect::None, Angle);
			FSlateDrawElement::MakeBox(Elements, Layer + 2, PaintAt(Extent),
				bRoyal ? &BossBadge : &MonsterIcon, ESlateDrawEffect::None);
		}
	}
	return Used.IsEmpty() ? Layer : Layer + 2;
}

int32 UFarmHarvestHUD::PaintWarnings(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const
{
	const auto* Registry = GetWorld() ? GetWorld()->GetSubsystem<UFarmMonsterRegistry>() : nullptr;
	if (!Registry)
	{
		return Layer;
	}
	TArray<FVector2D> Ring;
	for (const auto& Entry : Registry->GetMonsters())
	{
		const AFarmMonster* Threat = Entry.Get();
		if (!Threat || Threat->GetWarnings().IsEmpty())
		{
			continue;
		}
		const float Age = Threat->GetWindupProgress();
		for (const FFarmWarning& Area : Threat->GetWarnings())
		{
			for (int32 Pass = 0; Pass < 3; ++Pass)
			{
				Ring.Reset(49);
				const double Radius = Area.Radius * (Pass == 2 ? Age : 1.f);
				for (int32 Step = 0; Step <= 48; ++Step)
				{
					const double Angle = UE_TWO_PI * Step / 48.;
					FVector2D Point;
					if (Project(Area.Center + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.) * Radius, Point))
					{
						Ring.Add(Point);
					}
				}
				if (Ring.Num() == 49)
				{
					const FLinearColor Colors[] = {{.36f, .013f, .03f, .86f}, {1.f, .21f, .055f}, {1.f, .8f, .21f}};
					FSlateDrawElement::MakeLines(Elements, Layer + Pass, Geometry.ToPaintGeometry(),
						Ring, ESlateDrawEffect::None, Colors[Pass], true, Pass == 0 ? 9.f : 4.f);
				}
			}
		}
	}
	return Layer + 3;
}
