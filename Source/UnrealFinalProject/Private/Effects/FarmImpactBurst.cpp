#include "Effects/FarmImpactBurst.h"

#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Effects/FarmSeedImpact.h"
#include "Effects/FarmCombatEffects.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

AFarmImpactBurst::AFarmImpactBurst()
{
	PrimaryActorTick.bCanEverTick = true;
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Origin")));
	Fragments = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Fragments"));
	Debris = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("Debris"));
	for (UInstancedStaticMeshComponent* Mesh : {Fragments.Get(), Debris.Get()})
	{
		Mesh->SetupAttachment(GetRootComponent());
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetCastShadow(false);
	}
}

void AFarmImpactBurst::Arc(UWorld& World, const UFarmCombatEffects* Effects, FVector Start, FVector End)
{
	if (!Effects || World.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const FVector Span = End - Start;
	AFarmSeedImpact::Play(World, Effects->Chain, Start, Span);
	if (Span.SizeSquared() > FMath::Square(130.))
	{
		AFarmSeedImpact::Play(World, Effects->Chain, Start, Span * .5 + FVector(0, 0, 24));
	}
}

void AFarmImpactBurst::Spawn(UWorld& World, const UFarmCombatEffects* Effects, EFarmImpactKind Kind, const FVector& Position)
{
	if (!Effects || World.GetNetMode() == NM_DedicatedServer)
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
	auto Emit = [&](const FFarmBurstSprite& Flash, const FParticleSettings& Pieces, const FParticleSettings& Dust)
	{
		AFarmSeedImpact::Play(*GetWorld(), Flash, GetActorLocation());
		FillParticles(*Fragments, FragmentParticles, Random, Pieces);
		FillParticles(*Debris, DebrisParticles, Random, Dust);
		SetLifeSpan(1.12f * FMath::Max(Pieces.Lifetime, Dust.Lifetime));
	};

	switch (Kind)
	{
	case EFarmImpactKind::Slingshot:
		Emit(Effects.PeelHit, {Effects.Peel, 6, 252.f, {25, 120}, 18.f, .34f, 720.f},
			{Effects.Clod, 3, 122.f, {85, 175}, 9.f, .28f, 430.f});
		break;
	case EFarmImpactKind::Cannon:
		Emit(Effects.SpudHit, {Effects.Peel, 14, 374.f, {95, 245}, 28.f, .51f, 780.f},
			{Effects.Clod, 9, 223.f, {30, 130}, 17.f, .46f, 510.f});
		break;
	case EFarmImpactKind::CropBreak:
		Emit(Effects.Uproot, {Effects.Leaf, 9, 173.f, {185, 355}, 38.f, .68f, 790.f},
			{Effects.Clod, 11, 207.f, {78, 145}, 23.f, .50f, 380.f});
		break;
	case EFarmImpactKind::BossDefeat:
		{
			FFarmBurstSprite Flash = Effects.Defeat;
			Flash.Width = 640.f;
			Emit(Flash, {Effects.Yam, 38, 420.f, {85, 450}, 54.f, 1.06f, 720.f},
				{Effects.Leaf, 24, 315.f, {170, 510}, 45.f, 1.22f, 475.f});
			FFarmBurstSprite Wave = Effects.Shock;
			Wave.Width = 840.f;
			AFarmSeedImpact::Play(*GetWorld(), Wave, GetActorLocation());
		}
		break;
	case EFarmImpactKind::ZombieDefeat:
		Emit(Effects.Defeat, {Effects.Yam, 15, 337.f, {-40, 241}, 30.f, .61f, 750.f},
			{Effects.Leaf, 6, 212.f, {80, 240}, 25.f, .56f, 630.f});
		break;
	}
}

void AFarmImpactBurst::FillParticles(UInstancedStaticMeshComponent& Mesh, TArray<FParticle>& Particles,
	FRandomStream& Random, const FParticleSettings& Settings)
{
	if (!Settings.Shape)
	{
		return;
	}
	Mesh.SetStaticMesh(Settings.Shape);
	const double Extent = FMath::Max(1., Settings.Shape->GetBoundingBox().GetSize().GetMax());
	Particles.Reserve(Settings.Count);
	for (int32 Index = 0; Index < Settings.Count; ++Index)
	{
		const float Angle = UE_TWO_PI * (Index + Random.FRand()) / Settings.Count;
		const float TravelSpeed = Random.FRandRange(.55f, 1.2f) * Settings.Speed;
		const FVector Velocity(FMath::Cos(Angle) * TravelSpeed, FMath::Sin(Angle) * TravelSpeed, Random.FRandRange(Settings.Lift.X, Settings.Lift.Y));
		const FVector Scale(Settings.Size * Random.FRandRange(.68f, 1.17f) / Extent);
		const FVector Origin = Velocity.GetSafeNormal() * Random.FRandRange(5.0f, 18.0f);
		const float ParticleLifetime = Settings.Lifetime * static_cast<float>(Random.FRandRange(.72f, 1.12f));
		Particles.Add({Origin, Velocity, Scale, Random.VRand() * Settings.SpinSpeed, ParticleLifetime});
		Mesh.AddInstance(FTransform(Velocity.Rotation(), Origin, Scale));
	}
}

void AFarmImpactBurst::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Elapsed += DeltaSeconds;
	UpdateParticles(*Fragments, FragmentParticles);
	UpdateParticles(*Debris, DebrisParticles);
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
		const float Fade = 1.0f - FMath::SmoothStep(Particle.Lifetime * .49f, Particle.Lifetime, Age);
		const FVector Location = Particle.Origin + Particle.Velocity * Age + FVector(0, 0, -360.0f * Age * Age);
		const FRotator Direction = Particle.Velocity.Rotation();
		const FRotator Rotation = Direction + FRotator(Particle.Spin.X, Particle.Spin.Y, Particle.Spin.Z) * Age;
		Transforms.Emplace(Rotation, Location, Particle.Scale * Fade);
	}
	Mesh.BatchUpdateInstancesTransforms(0, Transforms, false, true, true);
}
