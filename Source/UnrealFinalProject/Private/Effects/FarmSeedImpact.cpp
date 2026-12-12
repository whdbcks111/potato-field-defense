#include "Effects/FarmSeedImpact.h"

#include "Components/BillboardComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Item/FarmTurretDefinition.h"

namespace
{
	// PixelFX에서 내보낸 세 시트의 프레임 간격
	constexpr float FrameSeconds = 0.033f;
	// 작은 화면에서도 섬광과 눈 결정이 좀비의 몸 밖까지 보이도록 한다.
	constexpr float ImpactScale = 3.2f;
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

void AFarmSeedImpact::Play(UWorld& World, const UFarmTurretDefinition& Offer, const FVector& Location)
{
	if (!Offer.ImpactSheet || Offer.FrameCount <= 0 || Offer.FrameSize.X <= 0 || Offer.FrameSize.Y <= 0)
	{
		return;
	}
	if (auto* Effect = World.SpawnActor<AFarmSeedImpact>(Location + FVector(0, 0, ImpactHeight), FRotator::ZeroRotator))
	{
		Effect->Sprite->SetWorldScale3D(FVector(ImpactScale));
		Effect->Size = Offer.FrameSize;
		Effect->FrameCount = Offer.FrameCount;
		Effect->Columns = FMath::Max(1, Offer.ImpactSheet->GetSizeX() / Offer.FrameSize.X);
		Effect->Sprite->SetSpriteAndUV(Offer.ImpactSheet, 0, Offer.FrameSize.X, 0, Offer.FrameSize.Y);
		Effect->SetLifeSpan(Offer.FrameCount * FrameSeconds);
	}
}

void AFarmSeedImpact::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const int32 Next = FMath::Min(FrameCount - 1, FMath::FloorToInt(GetGameTimeSinceCreation() / FrameSeconds));
	if (Next != Frame)
	{
		Frame = Next;
		Sprite->SetUV(Frame % Columns * Size.X, Size.X, Frame / Columns * Size.Y, Size.Y);
	}
}
