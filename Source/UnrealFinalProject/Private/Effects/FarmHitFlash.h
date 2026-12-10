#pragma once

#include "CoreMinimal.h"

class UMaterialInstanceDynamic;
class UMaterialInterface;
class UMeshComponent;

struct FFarmHitFlash
{
	static constexpr float Duration = .5f;

	void Start(UMeshComponent& Target, UMaterialInterface* FlashMaterial);
	void Update(float DeltaTime);
	void Stop();

private:
	TWeakObjectPtr<UMeshComponent> Mesh;
	TWeakObjectPtr<UMaterialInterface> PreviousOverlay;
	TWeakObjectPtr<UMaterialInstanceDynamic> FlashOverlay;
	float Elapsed = 0.0f;
};
