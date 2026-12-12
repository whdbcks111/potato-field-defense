#pragma once

#include "GameFramework/Actor.h"
#include "FarmSeedImpact.generated.h"

class UBillboardComponent;
class UFarmTurretDefinition;

UCLASS()
class AFarmSeedImpact : public AActor
{
	GENERATED_BODY()

public:
	AFarmSeedImpact();
	static void Play(UWorld& World, const UFarmTurretDefinition& Offer, const FVector& Location);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UBillboardComponent> Sprite;

	FIntPoint Size;
	int32 Columns = 1;
	int32 Frame = 0;
	int32 FrameCount = 0;
};
