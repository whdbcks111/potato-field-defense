#include "Character/FarmVineMonster.h"

#include "Components/CapsuleComponent.h"
#include "Components/SplineMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"

AFarmVineMonster::AFarmVineMonster()
{
	GetCapsuleComponent()->InitCapsuleSize(98.f, 137.f);
	Head = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Bulb"));
	Head->SetupAttachment(RootComponent);
	Head->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Head->SetCanEverAffectNavigation(false);
	GetCharacterMovement()->MaxWalkSpeed = 98.f;
}

void AFarmVineMonster::BeginPlay()
{
	Super::BeginPlay();
	Head->SetStaticMesh(Bulb);
	for (int32 Index = 0; Index < 5; ++Index)
	{
		auto* Part = NewObject<USplineMeshComponent>(this);
		Part->SetupAttachment(RootComponent);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetStaticMesh(Tendril);
		Part->SetForwardAxis(ESplineMeshAxis::X, false);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCanEverAffectNavigation(false);
		Part->RegisterComponent();
		Arms.Add(Part);
	}
	PoseVines(GetWorld()->GetTimeSeconds());
}

UMeshComponent* AFarmVineMonster::BodyVisual() const
{
	return Head;
}

void AFarmVineMonster::OnImpact()
{
	Super::OnImpact();
	RetractAt = GetWorld()->GetTimeSeconds();
	Released.Reset();
	for (const FFarmWarning& Area : GetWarnings())
	{
		Released.Add(Area.Center);
	}
}

void AFarmVineMonster::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (GetHealth() > 0.f)
	{
		PoseVines(GetWorld()->GetTimeSeconds());
	}
	else
	{
		for (auto& Arm : Arms)
		{
			Arm->SetOverlayMaterial(Head->GetOverlayMaterial());
		}
	}
}

void AFarmVineMonster::PoseVines(double Now)
{
	const float Phase = GetWindupProgress();
	const float Rise = FMath::SmoothStep(0.f, .65f, Phase);
	const float Strike = FMath::SmoothStep(.7f, 1.f, Phase);
	const float Return = 1.f - FMath::SmoothStep(0.f, .58f, float(Now - RetractAt));
	const double Lift = 10. * FMath::Sin(Now * 3.8) + Rise * 32. - Strike * 49.;
	Head->SetRelativeLocationAndRotation(FVector(0., 0., Lift - 98.), FRotator(12. - Strike * 20., 0., 4. * FMath::Sin(Now * 2.)));
	for (int32 Index = 0; Index < Arms.Num(); ++Index)
	{
		// 세 줄기는 몸 옆에서 지면으로 뻗고 체력이 절반 아래가 되면 뒤쪽 두 줄기도 합류한다.
		constexpr double Angles[] = {72., -72., 155., 116., -114.};
		const double A = FMath::DegreesToRadians(Angles[Index]);
		const FVector Out(FMath::Cos(A), FMath::Sin(A), 0.);
		const FVector Start = Out * 78. + FVector(0, 0, (Index < 2 ? -25. : 14.) + Lift);
		const double Swing = FMath::Sin(Now * 2.3 + Index * 2.5);
		FVector End = Out * (237. + 48. * Swing) + FVector(0, 0, 48. + 61. * Swing);
		float Reach = 0.f;
		if (GetWarnings().IsValidIndex(Index))
		{
			const FVector Target = GetActorTransform().InverseTransformPosition(GetWarnings()[Index].Center);
			Reach = Strike;
			End = FMath::Lerp(End + FVector(0., 0., Rise * 125.), Target, double(Strike));
		}
		else if (Return > 0.f && Released.IsValidIndex(Index))
		{
			Reach = Return;
			End = FMath::Lerp(End, GetActorTransform().InverseTransformPosition(Released[Index]), double(Return));
		}
		const double Height = 207. + 310. * Reach;
		const FVector Outward = Out * (310. + Swing * 91.) + FVector(0., 0., Height);
		const FVector Inward = -Out * 170. + FVector(0., 0., 205. - Reach * 860.);
		Arms[Index]->SetStartAndEnd(Start, Outward, End, Inward);
	}
}
