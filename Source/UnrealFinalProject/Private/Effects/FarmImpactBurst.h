#pragma once

#include "GameFramework/Actor.h"
#include "FarmImpactBurst.generated.h"

class UFarmCombatEffects;
class UInstancedStaticMeshComponent;
class UStaticMeshComponent;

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

	struct FRadialAccent
	{
		int32 Count = 0;
		float Radius = 0.0f;
		float Width = 0.0f;
		float Duration = 0.0f;
		bool bSpokes = false;
	};

	struct FParticleSettings
	{
		FLinearColor Color;
		int32 Count;
		float Speed;
		FVector2f Lift;
		FVector Size;
		float Lifetime;
		float SpinSpeed;
	};

	struct FImpactPreset
	{
		FLinearColor FlashColor;
		float FlashDiameter;
		float FlashTime;
		FLinearColor AccentColor;
		FRadialAccent Shape;
		FParticleSettings Fragments;
		FParticleSettings Puffs;
		float Duration;
	};

	static FImpactPreset GetPreset(EFarmImpactKind Kind);
	void Start(const UFarmCombatEffects& Effects, EFarmImpactKind Kind);
	void FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles, const UFarmCombatEffects& Effects,
		FRandomStream& Random, const FParticleSettings& Settings);
	void UpdateParticles(UInstancedStaticMeshComponent& Mesh, const TArray<FParticle>& Particles);
	void ConfigureFlash(const UFarmCombatEffects& Effects, const FLinearColor& Color, float Diameter, float Duration);
	void ConfigureAccent(const UFarmCombatEffects& Effects, const FLinearColor& Color, const FRadialAccent& Shape, float Angle);
	void UpdateFlash();
	void UpdateAccent();

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Fragments;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Puffs;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInstancedStaticMeshComponent> Accent;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Flash;

	TArray<FParticle> FragmentParticles;
	TArray<FParticle> PuffParticles;
	TArray<FTransform> Transforms;
	FRadialAccent AccentShape;
	float AccentStartAngle = 0.0f;
	float FlashScale = 0.0f;
	float FlashDuration = 0.0f;
	float Elapsed = 0.0f;
};
