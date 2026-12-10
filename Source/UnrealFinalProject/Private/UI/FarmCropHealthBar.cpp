#include "UI/FarmCropHealthBar.h"

#include "Components/ProgressBar.h"

void UFarmCropHealthBar::ShowHealth(float Fraction)
{
	const float Health = FMath::Clamp(Fraction, 0.0f, 1.0f);
	CropHealth->SetPercent(Health);
	CropHealth->SetFillColorAndOpacity(FMath::Lerp(LowHealthColor, FullHealthColor, FMath::Square(Health)));
}
