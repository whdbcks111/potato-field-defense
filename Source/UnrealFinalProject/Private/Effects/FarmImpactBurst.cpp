#include "Effects/FarmImpactBurst.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Effects/FarmCombatEffects.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName ParticleColor(TEXT("ParticleColor"));

	void TintMesh(UMeshComponent& Mesh, const UFarmCombatEffects& Effects, const FLinearColor& Color)
	{
		UMaterialInstanceDynamic* Material = UMaterialInstanceDynamic::Create(Effects.ParticleMaterial, &Mesh);
		Material->SetVectorParameterValue(ParticleColor, Color);
		Mesh.SetMaterial(0, Material);
	}
}

AFarmImpactBurst::AFarmImpactBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
	Fragments = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Fragments"));
	Puffs = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Puffs"));
	Accent = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Accent"));
	Flash = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Flash"));

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	Fragments->SetStaticMesh(Cube.Object);
	Puffs->SetStaticMesh(Sphere.Object);
	Accent->SetStaticMesh(Cube.Object);
	Flash->SetStaticMesh(Sphere.Object);
	Flash->SetVisibility(false);
	UStaticMeshComponent* Meshes[] = {Fragments.Get(), Puffs.Get(), Accent.Get(), Flash.Get()};
	for (UStaticMeshComponent* Mesh : Meshes)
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
	const float AccentAngle = static_cast<float>(Random.FRandRange(0.0f, UE_TWO_PI));
	switch (Kind)
	{
	case EFarmImpactKind::Slingshot:
		ConfigureFlash(Effects, FLinearColor(2.5f, 1.85f, .72f), 29.0f, .13f);
		ConfigureAccent(Effects, FLinearColor(2.7f, 1.26f, .19f), {7, 67.0f, 5.0f, .26f, true}, AccentAngle);
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(1.7f, .52f, .08f),
			9, 295.0f, {25.0f, 120.0f}, {20.0f, 4.0f, 4.0f}, .31f, 80.0f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.65f, 1.31f, .42f),
			4, 115.0f, {90.0f, 180.0f}, {10.0f, 10.0f, 10.0f}, .25f, 0.0f);
		SetLifeSpan(.45f);
		break;
	case EFarmImpactKind::Cannon:
		ConfigureFlash(Effects, FLinearColor(3.5f, 2.2f, .88f), 56.0f, .17f);
		ConfigureAccent(Effects, FLinearColor(2.5f, .80f, .16f), {26, 154.0f, 11.0f, .40f, false}, AccentAngle);
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(2.20f, .39f, .045f),
			17, 370.0f, {95.0f, 242.0f}, {29.0f, 6.0f, 7.0f}, .42f, 170.0f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.23f, .61f, .19f),
			12, 224.0f, {30.0f, 136.0f}, {25.0f, 25.0f, 17.0f}, .49f, 180.0f);
		SetLifeSpan(.70f);
		break;
	case EFarmImpactKind::CropBreak:
		ConfigureFlash(Effects, FLinearColor(1.32f, 1.10f, .48f), 41.0f, .17f);
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(.27f, .86f, .08f),
			13, 171.0f, {185.0f, 355.0f}, {25.0f, 12.0f, 4.0f}, .59f, 780.0f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(.54f, .22f, .065f),
			11, 210.0f, {73.0f, 148.0f}, {23.0f, 21.0f, 13.0f}, .51f, 380.0f);
		SetLifeSpan(.66f);
		break;
	case EFarmImpactKind::ZombieDefeat:
		ConfigureFlash(Effects, FLinearColor(2.10f, 1.78f, 3.0f), 68.0f, .16f);
		ConfigureAccent(Effects, FLinearColor(1.61f, .68f, 2.5f), {16, 128.0f, 8.0f, .36f, false}, AccentAngle);
		FillParticles(*Fragments, FragmentParticles, Effects, Random, FLinearColor(.76f, .10f, 1.12f),
			21, 355.0f, {-70.0f, 245.0f}, {23.0f, 13.0f, 8.0f}, .57f, 750.0f);
		FillParticles(*Puffs, PuffParticles, Effects, Random, FLinearColor(1.25f, .97f, 1.47f),
			9, 163.0f, {40.0f, 130.0f}, {30.0f, 26.0f, 24.0f}, .44f, 280.0f);
		SetLifeSpan(.67f);
		break;
	}
}

void AFarmImpactBurst::FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles,
	const UFarmCombatEffects& Effects, FRandomStream& Random, const FLinearColor& Color, int32 Count, float Speed,
	const FVector2f& Lift, const FVector& Size, float Lifetime, float SpinSpeed)
{
	TintMesh(Mesh, Effects, Color);
	Particles.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const float Angle = UE_TWO_PI * (Index + Random.FRand()) / Count;
		const float TravelSpeed = Random.FRandRange(.55f, 1.2f) * Speed;
		const FVector Velocity(FMath::Cos(Angle) * TravelSpeed, FMath::Sin(Angle) * TravelSpeed, Random.FRandRange(Lift.X, Lift.Y));
		const FVector Scale = Size * (Random.FRandRange(.62f, 1.22f) / 100.0f);
		const FVector Origin = Velocity.GetSafeNormal() * Random.FRandRange(5.0f, 18.0f);
		const float ParticleLifetime = Lifetime * static_cast<float>(Random.FRandRange(.72f, 1.12f));
		Particles.Add({Origin, Velocity, Scale, Random.VRand() * SpinSpeed, ParticleLifetime});
		Mesh.AddInstance(FTransform(Velocity.Rotation(), Origin, Scale));
	}
}

void AFarmImpactBurst::ConfigureFlash(const UFarmCombatEffects& Effects, const FLinearColor& Color, float Diameter, float Duration)
{
	TintMesh(*Flash, Effects, Color);
	FlashScale = Diameter / 100.0f;
	FlashDuration = Duration;
	UpdateFlash();
}

void AFarmImpactBurst::ConfigureAccent(const UFarmCombatEffects& Effects, const FLinearColor& Color,
	const FRadialAccent& Shape, float Angle)
{
	TintMesh(*Accent, Effects, Color);
	AccentShape = Shape;
	AccentStartAngle = Angle;
	for (int32 Index = 0; Index < Shape.Count; ++Index)
	{
		Accent->AddInstance(FTransform::Identity);
	}
	UpdateAccent();
}

void AFarmImpactBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	UpdateParticles(*Fragments, FragmentParticles);
	UpdateParticles(*Puffs, PuffParticles);
	UpdateFlash();
	UpdateAccent();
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
		const FVector Location = Particle.Origin + Particle.Velocity * Age + FVector(0, 0, -360.0f * Age * Age);
		const FRotator Direction = Particle.Velocity.Rotation();
		const FRotator Rotation = Direction + FRotator(Particle.Spin.X, Particle.Spin.Y, Particle.Spin.Z) * Age;
		Transforms.Emplace(Rotation, Location, Particle.Scale * Fade);
	}
	Mesh.BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}

void AFarmImpactBurst::UpdateFlash()
{
	if (Elapsed >= FlashDuration)
	{
		if (Flash->IsVisible())
		{
			Flash->SetVisibility(false);
		}
		return;
	}

	const float Progress = Elapsed / FlashDuration;
	const float Rise = FMath::SmoothStep(0.0f, .22f, Progress);
	const float Fall = 1.0f - FMath::SmoothStep(.22f, 1.0f, Progress);
	const float Scale = FlashScale * FMath::Lerp(.36f, 1.0f, Rise) * Fall;
	Flash->SetRelativeScale3D(FVector(Scale, Scale, Scale * .72f));
	Flash->SetVisibility(true);
}

void AFarmImpactBurst::UpdateAccent()
{
	if (Elapsed >= AccentShape.Duration)
	{
		if (Accent->IsVisible() && AccentShape.Count > 0)
		{
			Accent->SetVisibility(false);
		}
		return;
	}

	const float Progress = Elapsed / AccentShape.Duration;
	const float Radius = FMath::InterpEaseOut(AccentShape.Radius * .22f, AccentShape.Radius, Progress, 2.4f);
	const float Fade = 1.0f - FMath::SmoothStep(.20f, 1.0f, Progress);
	const float Width = AccentShape.Width * Fade;
	const float ArcLength = UE_TWO_PI * Radius / AccentShape.Count;
	Transforms.Reset(AccentShape.Count);
	for (int32 Index = 0; Index < AccentShape.Count; ++Index)
	{
		const float Angle = AccentStartAngle + UE_TWO_PI * Index / AccentShape.Count;
		const FVector Direction(FMath::Cos(Angle), FMath::Sin(Angle), 0);
		const float Length = AccentShape.bSpokes
			? FMath::Lerp(20.0f, 49.0f, Fade) * Fade
			: ArcLength * FMath::Lerp(.62f, .95f, Fade);
		const FRotator Rotation(0, FMath::RadiansToDegrees(Angle) + (AccentShape.bSpokes ? 0.0f : 90.0f), 0);
		const FVector Location = Direction * Radius + FVector(0, 0, 7.0f * Fade);
		Transforms.Emplace(Rotation, Location, FVector(Length, Width, Width * .55f) / 100.0f);
	}
	Accent->BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}
