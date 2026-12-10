#include "Effects/FarmHitFlash.h"

#include "Components/MeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace
{
	const FName FlashOpacity(TEXT("FlashOpacity"));
}

void FFarmHitFlash::Start(UMeshComponent& Target, UMaterialInterface* FlashMaterial)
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
	Elapsed = 0.0f;
	FlashOverlay->SetScalarParameterValue(FlashOpacity, 1.0f);
}

void FFarmHitFlash::Update(float DeltaTime)
{
	UMaterialInstanceDynamic* Overlay = FlashOverlay.Get();
	if (!Overlay)
	{
		return;
	}
	Elapsed += DeltaTime;
	if (Elapsed >= Duration)
	{
		Stop();
		return;
	}
	Overlay->SetScalarParameterValue(FlashOpacity, 1.0f - FMath::SmoothStep(0.0f, Duration, Elapsed));
}

void FFarmHitFlash::Stop()
{
	if (UMeshComponent* Target = Mesh.Get(); Target && Target->GetOverlayMaterial() == FlashOverlay.Get())
	{
		Target->SetOverlayMaterial(PreviousOverlay.Get());
	}
	FlashOverlay.Reset();
	PreviousOverlay.Reset();
	Mesh.Reset();
}
