#pragma once

#include "Character/FarmMonster.h"
#include "FarmVineMonster.generated.h"

class USplineMeshComponent;
class UStaticMeshComponent;
class UStaticMesh;

UCLASS()
class AFarmVineMonster : public AFarmMonster
{
	GENERATED_BODY()

public:
	AFarmVineMonster();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual UMeshComponent* BodyVisual() const override;
	virtual void OnImpact() override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Vines")
	TObjectPtr<UStaticMesh> Bulb;

	UPROPERTY(EditDefaultsOnly, Category = "Vines")
	TObjectPtr<UStaticMesh> Tendril;

	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Head;

	UPROPERTY()
	TArray<TObjectPtr<USplineMeshComponent>> Arms;

	TArray<FVector> Released;
	double RetractAt = -1.;
	void PoseVines(double Now);
};
