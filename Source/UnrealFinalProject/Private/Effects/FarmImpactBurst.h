#pragma once

#include "GameFramework/Actor.h"
#include "FarmImpactBurst.generated.h"

class UFarmCombatEffects;
class UInstancedStaticMeshComponent;
class UStaticMesh;

enum class EFarmImpactKind : uint8
{
	Slingshot,
	Cannon,
	CropBreak,
	ZombieDefeat,
	BossDefeat
};

UCLASS(NotBlueprintable)
class AFarmImpactBurst : public AActor
{
	GENERATED_BODY()

public:
	AFarmImpactBurst();
	static void Arc(UWorld& World, const UFarmCombatEffects* Effects, FVector Start, FVector End);
	static void Spawn(UWorld& World, const UFarmCombatEffects* Effects, EFarmImpactKind Kind, const FVector& Position);

protected:
	virtual void Tick(float DeltaSeconds) override;

private:
	struct FParticle
	{
		FVector Origin;
		FVector Velocity;
		FVector Scale;
		FVector Spin;
		float Lifetime;
	};

	struct FParticleSettings
	{
		UStaticMesh* Shape;
		int32 Count;
		float Speed;
		FVector2f Lift;
		float Size;
		float Lifetime;
		float SpinSpeed;
	};

	void Start(const UFarmCombatEffects& Effects, EFarmImpactKind Kind);
	void FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles, FRandomStream& Random, const FParticleSettings& Settings);
	void UpdateParticles(UInstancedStaticMeshComponent& Mesh, const TArray<FParticle>& Particles);

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Fragments;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Debris;

	TArray<FParticle> FragmentParticles;
	TArray<FParticle> DebrisParticles;
	TArray<FTransform> Transforms;
	float Elapsed = 0.0f;
};
