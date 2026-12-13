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
	const FVector2D Limit = Half - FVector2D(AlertSize * .5 + 4.0);
	if (Limit.GetMin() <= 0)
	{
		return Layer;
	}

	const FMatrix Projection = View.ComputeViewProjectionMatrix();
	TArray<FVector2D, TInlineAllocator<8>> Used;
	for (const TWeakObjectPtr<AFarmMonster>& Entry : Registry->GetMonsters())
	{
		const AFarmMonster* Monster = Entry.Get();
		if (!Monster || Monster->GetHealth() <= 0.0f)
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
		const double Radius = AlertSize * .34;
		// 상단의 감자 수, 웨이브 시계와 밭 상태 아래에 경고를 배치한다.
		if (Position.Y < 96.0 + Radius)
		{
			Position.Y = FMath::Min(96.0 + Radius, Half.Y + Limit.Y);
		}
		if (bPromptVisible && FMath::Abs(Position.X - Half.X) < 125.0 + Radius && Position.Y > Size.Y - 120.0)
		{
			Position.X = Half.X + FMath::Min(125.0 + Radius, Limit.X) * (Direction.X < 0 ? -1.0 : 1.0);
		}
		if (Used.ContainsByPredicate([&](const FVector2D& Other)
		{
			return FVector2D::DistSquared(Other, Position) < FMath::Square(Radius * 2.1);
		}))
		{
			continue;
		}
		Used.Add(Position);
		const FVector2f Offset = FVector2f(Position) - FVector2f(AlertSize * .5f);
		const FPaintGeometry Paint = Geometry.ToPaintGeometry(FVector2f(AlertSize), FSlateLayoutTransform(Offset));
		const float Angle = static_cast<float>(FMath::Atan2(Direction.Y, Direction.X));
		FSlateDrawElement::MakeRotatedBox(Elements, Layer + 1, Paint, &MonsterBubble, ESlateDrawEffect::None, Angle);
		FSlateDrawElement::MakeBox(Elements, Layer + 2, Paint, &MonsterIcon, ESlateDrawEffect::None);
	}
	return Used.IsEmpty() ? Layer : Layer + 2;
}
