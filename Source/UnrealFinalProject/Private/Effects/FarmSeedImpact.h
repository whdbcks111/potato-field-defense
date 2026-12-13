#pragma once

#include "GameFramework/Actor.h"
#include "FarmSeedImpact.generated.h"

class UBillboardComponent;
class UTexture2D;
class UFarmWeaponDefinition;
struct FFarmBurstSprite;

UCLASS()
class AFarmSeedImpact : public AActor
{
	GENERATED_BODY()

public:
	AFarmSeedImpact();
	static void Play(UWorld& World, const UFarmWeaponDefinition& Offer, const FVector& Location, float Width = 140.f);
	static void Follow(TWeakObjectPtr<AFarmSeedImpact>& Slot, AActor& Parent, const FFarmBurstSprite& Burst, bool bActive, float Scale = 1.f);
	static void Play(UWorld& World, const FFarmBurstSprite& Burst, const FVector& Location, const FVector& Travel = FVector::ZeroVector);
	virtual void Tick(float DeltaSeconds) override;

private:
	static AFarmSeedImpact* Emit(UWorld& World, UTexture2D* Sheet, FIntPoint FrameSize, int32 Count, float Width, FVector Location);

	FVector Start = FVector::ZeroVector;
	FVector Span = FVector::ZeroVector;
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;

	FIntPoint Size;
	int32 Columns = 1;
	int32 Frame = 0;
	bool bLoop = false;
	int32 FrameCount = 0;
};
