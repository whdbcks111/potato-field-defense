#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;

struct FFarmHitFlash
{
	static constexpr float Duration = .5f;

	void Start(UMeshComponent& Target, UMaterialInterface* FlashMaterial, bool bLivingMonster = false);
	void Update(float DeltaTime, bool bFrost = false);
	void Stop();

private:
	TWeakObjectPtr<UMeshComponent> Mesh;
	TWeakObjectPtr<UMaterialInterface> PreviousOverlay;
	TWeakObjectPtr<UMaterialInstanceDynamic> FlashOverlay;
	bool bFrosted = false;
	float Peak = 1.f;
	float FadeSeconds = Duration;
	float Elapsed = 0.0f;
};
