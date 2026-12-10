#include "Effects/FarmImpactBurst.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName ParticleColor(TEXT("ParticleColor"));
}

AFarmImpactBurst::AFarmImpactBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
	Fragments = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Fragments"));
	Puffs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Puffs"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Fragments->SetStaticMesh(Cube.Object);
	Puffs->SetStaticMesh(Sphere.Object);
	for (UInstancedStaticMeshComponent* Mesh : {Fragments.Get(), Puffs.Get()})
	{
		Mesh->SetupAttachment(GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
	}
}

void AFarmImpactBurst::Spawn(UWorld& World, const UFarmCombatEffects* Effects, EFarmImpactKind Kind, const FVector& Position)
{
	if (!Effects || !Effects->ParticleMaterial || World.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags |= RF_Transient;
	if (AFarmImpactBurst* Burst = World.SpawnActor<AFarmImpactBurst>(Position, FRotator::ZeroRotator, Params))
	{
		Burst->Start(*Effects, Kind);
	}
}

void AFarmImpactBurst::Start(const UFarmCombatEffects& Effects, EFarmImpactKind Kind)
{
	FRandomStream Random(GetUniqueID());
	switch (Kind)
	{
	case EFarmImpactKind::Slingshot:
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(1.0f, .63f, .16f), 9, 115.0f, 5.0f, 1.7f, .32f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.0f, .89f, .60f), 4, 67.0f, 8.0f, 1.0f, .28f);
		SetLifeSpan(.45f);
		break;
	case EFarmImpactKind::Cannon:
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(1.0f, .37f, .06f), 17, 245.0f, 8.0f, 1.6f, .46f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.0f, .76f, .38f), 12, 170.0f, 20.0f, .72f, .57f);
		SetLifeSpan(.70f);
		break;
	case EFarmImpactKind::CropBreak:
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(.39f, .67f, .15f), 13, 155.0f, 10.0f, .36f, .53f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(.62f, .32f, .13f), 11, 122.0f, 13.0f, .83f, .46f);
		SetLifeSpan(.66f);
		break;
	case EFarmImpactKind::ZombieDefeat:
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(.65f, .23f, .79f), 21, 220.0f, 12.0f, .52f, .56f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.0f, .91f, .82f), 9, 126.0f, 21.0f, .87f, .42f);
		SetLifeSpan(.65f);
		break;
	}
}

void AFarmImpactBurst::FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles,
	const UFarmCombatEffects& Effects, FRandomStream& Random, const FLinearColor& Color, int32 Count, float Speed,
	float Size, float HeightRatio, float Lifetime)
{
	UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Effects.ParticleMaterial, &Mesh);
	Material->SetVectorParameterValue(ParticleColor, Color);
	Mesh.SetMaterial(0, Material);
	Particles.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = UE_TWO_PI * (Index + Random.FRand()) / Count;
		const float TravelSpeed = Random.FRandRange(.52f, 1.15f) * Speed;
		const FVector Velocity(FMath::Cos(Angle) * TravelSpeed, FMath::Sin(Angle) * TravelSpeed, Random.FRandRange(42.0f, 120.0f));
		const float Scale = Random.FRandRange(.60f, 1.18f) * Size / 100.0f;
		Particles.Add({Velocity, FVector(Scale, Scale, Scale * HeightRatio), Random.VRand() * 540.0, Lifetime * static_cast<float>(Random.FRandRange(.65f, 1.10f))});
		Mesh.AddInstance(FTransform(FRotator(Velocity.Rotation()), FVector::ZeroVector, Particles.Last().Scale));
	}
}

void AFarmImpactBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	UpdateParticles(*Fragments, FragmentParticles);
	UpdateParticles(*Puffs, PuffParticles);
}

void AFarmImpactBurst::UpdateParticles(UInstancedStaticMeshComponent& Mesh, const TArray<FParticle>& Particles)
{
	if (Particles.IsEmpty())
	{
		return;
	}
	Transforms.Reset(Particles.Num());
	for (const FParticle& Particle : Particles)
	{
		const float Age = FMath::Min(Particle.Lifetime, Elapsed);
		const float Fade = 1.0f - FMath::SmoothStep(Particle.Lifetime * .27f, Particle.Lifetime, Age);
		const FVector Location = Particle.Velocity * Age + FVector(0, 0, -180.0f * Age * Age);
		const FRotator Direction = Particle.Velocity.Rotation();
		const FRotator Rotation = Direction + FRotator(Particle.Spin.X, Particle.Spin.Y, Particle.Spin.Z) * Age;
		Transforms.Emplace(Rotation, Location, Particle.Scale * Fade);
	}
	Mesh.BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}
