#pragma once

#include "Blueprint/UserWidget.h"
#include "FarmCropHealthBar.generated.h"

class UProgressBar;

UCLASS(Abstract)
class UFarmCropHealthBar : public UUserWidget
{
	GENERATED_BODY()

public:
	void ShowHealth(float Fraction);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> CropHealth;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health")
	FLinearColor FullHealthColor = FLinearColor::White;

	UPROPERTY(EditDefaultsOnly, Category = "Crop Health")
	FLinearColor LowHealthColor = FLinearColor::FromSRGBColor(FColor(230, 53, 52));
};
