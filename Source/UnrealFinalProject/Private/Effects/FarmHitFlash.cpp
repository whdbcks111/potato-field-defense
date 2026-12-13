#include "Effects/FarmHitFlash.h"

#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FName FlashColor(TEXT("FlashColor"));
	const FName FlashOpacity(TEXT("FlashOpacity"));
}

void FFarmHitFlash::Start(UMeshComponent& Target, UMaterialInterface* FlashMaterial, bool bLivingMonster)
{
	if (!FlashMaterial)
	{
		return;
	}
	if (Mesh.Get() != &Target || Target.GetOverlayMaterial() != FlashOverlay.Get() || !FlashOverlay.IsValid())
	{
		Stop();
		Mesh = &Target;
		PreviousOverlay = Target.GetOverlayMaterial();
		FlashOverlay = UMaterialInstanceDynamic::Create(FlashMaterial, &Target);
		Target.SetOverlayMaterial(FlashOverlay.Get());
	}
	// 같은 연타 구간에서는 색이 돌아올 때까지 다시 밝히지 않는다.
	if (bLivingMonster && Peak < 1.f && Elapsed < FadeSeconds)
	{
		return;
	}
	if (Peak < 1.f)
	{
		FlashOverlay->SetVectorParameterValue(FlashColor, FLinearColor(1.75f, 1.75f, 1.75f));
		bFrosted = false;
	}
	Peak = bLivingMonster ? .42f : 1.f;
	FadeSeconds = bLivingMonster ? .18f : Duration;
	Elapsed = 0.0f;
	FlashOverlay->SetScalarParameterValue(FlashOpacity, Peak);
}

void FFarmHitFlash::Update(float DeltaTime, bool bFrost)
{
	UMaterialInstanceDynamic* Overlay = FlashOverlay.Get();
	if (!Overlay)
	{
		return;
	}
	Elapsed += DeltaTime;
	if (bFrost && Peak < 1.f)
	{
		// 서리와 피격이 같은 오버레이를 공유해 얼굴을 가리지 않는다.
		if (Elapsed < FadeSeconds || !bFrosted)
		{
			const float Flash = FMath::Square(FMath::Max(0.f, 1.f - Elapsed / FadeSeconds));
			const FLinearColor Ice(.04f, .83f, 1.7f);
			Overlay->SetVectorParameterValue(FlashColor, FMath::Lerp(Ice, FLinearColor(1.75f, 1.75f, 1.75f), Flash));
			Overlay->SetScalarParameterValue(FlashOpacity, .235f + .185f * Flash);
		}
		bFrosted = Elapsed >= FadeSeconds;
		return;
	}
	if (Elapsed >= FadeSeconds)
	{
		Stop();
		return;
	}
	Overlay->SetScalarParameterValue(FlashOpacity, Peak < 1.f ? Peak * FMath::Square(1.f - Elapsed / FadeSeconds) : 1.f - FMath::SmoothStep(0.f, Duration, Elapsed));
}

void FFarmHitFlash::Stop()
{
	if (UMeshComponent* Target = Mesh.Get(); Target && Target->GetOverlayMaterial() == FlashOverlay.Get())
	{
		Target->SetOverlayMaterial(PreviousOverlay.Get());
	}
	Peak = 1.f;
	bFrosted = false;
	FlashOverlay.Reset();
	PreviousOverlay.Reset();
	Mesh.Reset();
}
