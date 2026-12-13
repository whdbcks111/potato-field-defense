#include "Effects/FarmSeedImpact.h"

#include "Components/BillboardComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Item/FarmWeaponDefinition.h"

namespace
{
	// PixelFX에서 내보낸 시트의 프레임 간격
	constexpr float FrameSeconds = 1.f / 30.f;
	// 작은 화면에서도 섬광과 눈 결정이 좀비의 몸 밖까지 보이도록 한다.
	constexpr float ImpactWidth = 76.8f;
	constexpr float ImpactHeight = 36.0f;
}

AFarmSeedImpact::AFarmSeedImpact()
{
	PrimaryActorTick.bCanEverTick = true;
	Sprite = CreateDefaultSubobject<UBillboardComponent>(TEXT("Impact"));
	SetRootComponent(Sprite);
	Sprite->SetHiddenInGame(false);
	Sprite->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AFarmSeedImpact::Play(UWorld& World, const UFarmWeaponDefinition& Offer, const FVector& Location)
{
	Emit(World, Offer.ImpactSheet, Offer.FrameSize, Offer.FrameCount, ImpactWidth, Location + FVector(0, 0, ImpactHeight));
}

void AFarmSeedImpact::Play(UWorld& World, const FFarmBurstSprite& Burst, const FVector& Location, const FVector& Travel)
{
	const FVector Origin = Location + FVector(0, 0, Burst.HeightOffset);
	if (AFarmSeedImpact* Effect = Emit(World, Burst.Sheet, Burst.FrameSize, Burst.FrameCount, Burst.Width, Origin))
	{
		Effect->Start = Origin;
		Effect->Span = Travel;
	}
}

AFarmSeedImpact* AFarmSeedImpact::Emit(UWorld& World, UTexture2D* Sheet, FIntPoint FrameSize, int32 Count, float Width, FVector Location)
{
	if (!Sheet || FrameSize.X <= 0 || FrameSize.Y <= 0 || Count <= 0 || World.GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	auto* Effect = World.SpawnActor<AFarmSeedImpact>(Location, FRotator::ZeroRotator, Params);
	if (Effect)
	{
		// 빌보드의 반폭은 프레임 픽셀 수에 배율의 1/4을 곱한 값이다.
		Effect->Sprite->SetWorldScale3D(FVector(Width * 2.f / FMath::Max(FrameSize.X, FrameSize.Y)));
		Effect->Size = FrameSize;
		Effect->FrameCount = Count;
		Effect->Columns = FMath::Max(1, Sheet->GetSizeX() / FrameSize.X);
		Effect->Sprite->SetSpriteAndUV(Sheet, 0, FrameSize.X, 0, FrameSize.Y);
		Effect->SetLifeSpan(Count * FrameSeconds);
	}
	return Effect;
}

void AFarmSeedImpact::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const float Age = GetGameTimeSinceCreation();
	if (!Span.IsZero())
	{
		const float T = FMath::Min(Age / .15f, 1.f);
		SetActorLocation(Start + Span * T + FVector(0, 0, 96.f * T * (1.f - T)));
		if (T >= 1.f)
		{
			Span = FVector::ZeroVector;
		}
	}
	const int32 Next = FMath::Min(FrameCount - 1, FMath::FloorToInt(Age / FrameSeconds));
	if (Next != Frame)
	{
		Frame = Next;
		Sprite->SetUV(Frame % Columns * Size.X, Size.X, Frame / Columns * Size.Y, Size.Y);
	}
}
