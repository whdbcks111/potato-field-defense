#pragma once

#include "GameFramework/Actor.h"
#include "FarmImpactBurst.generated.h"

class UFarmCombatEffects;
class UInstancedStaticMeshComponent;

enum class EFarmImpactKind : uint8
{
	Slingshot,
	Cannon,
	CropBreak,
	ZombieDefeat
};

UCLASS(NotBlueprintable)
class AFarmImpactBurst : public AActor
{
	GENERATED_BODY()

public:
	AFarmImpactBurst();
	static void Spawn(UWorld& World, const UFarmCombatEffects* Effects, EFarmImpactKind Kind, const FVector& Position);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FParticle
	{
		FVector Velocity;
		FVector Scale;
		FVector Spin;
		float Lifetime;
	};

	void Start(const UFarmCombatEffects& Effects, EFarmImpactKind Kind);
	void FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles, const UFarmCombatEffects& Effects,
		FRandomStream& Random, const FLinearColor& Color, int32 Count, float Speed, float Size, float HeightRatio, float Lifetime);
	void UpdateParticles(UInstancedStaticMeshComponent& Mesh, const TArray<FParticle>& Particles);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Fragments;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Puffs;

	TArray<FParticle> FragmentParticles;
	TArray<FParticle> PuffParticles;
	TArray<FTransform> Transforms;
	float Elapsed = 0.0f;
};
