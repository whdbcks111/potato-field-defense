#pragma once

#include "UI/FarmMotionWidget.h"
#include "FarmCropHealthBar.generated.h"

class UProgressBar;
class UWidgetComponent;
class USceneComponent;

UCLASS(Abstract)
class UFarmCropHealthBar : public UFarmMotionWidget
{
	GENERATED_BODY()

public:
	static UWidgetComponent* CreateIndicator(USceneComponent& Parent, TSubclassOf<UFarmCropHealthBar> WidgetClass, float Height);
	void ShowHealth(float Fraction);
	float GetTrailTime() const { return TrailDelay + FMath::Max(.01f, TrailDuration); }

protected:
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> CropHealth;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> DamageTrail;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health", meta = (Units = "s", ClampMin = "0"))
	float TrailDelay = .12f;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health", meta = (Units = "s", ClampMin = "0.01"))
	float TrailDuration = .35f;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health")
	FLinearColor FullHealthColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health")
	FLinearColor LowHealthColor = FLinearColor::FromSRGBColor(FColor(230, 53, 52));

	float TrailStart = 1.0f;
	float TrailElapsed = 0.0f;
	bool bAnimatingTrail = false;
	bool bInitialized = false;
};
