#pragma once

#include "Blueprint/UserWidget.h"
#include "FarmMotionWidget.generated.h"

class UButton;

// 시뮬레이션이 멈춘 보상창과 결과창도 Slate 시간으로 움직인다.
UCLASS(Abstract)
class UFarmMotionWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
	virtual void NativeDestruct() override;

	void Arrive(UWidget* Target, FVector2D From = FVector2D(0, 52), float Delay = 0.f,
		float StartScale = .83f, float Duration = .32f);
	void Depart(UWidget* Target, FVector2D To = FVector2D(0, 52), float Duration = .16f);
	void Punch(UWidget* Target, float Amount = .14f);
	bool IsMoving(const UWidget* Target) const;

private:
	enum class EMode : uint8 { Arrive, Depart, Punch };
	struct FTween
	{
		TWeakObjectPtr<UWidget> Target;
		EMode Mode;
		FVector2D Shift;
		float Scale;
		float Age;
		float Duration;
	};

	struct FButtonState
	{
		TWeakObjectPtr<UButton> Target;
		float Hover = 0.f;
		float Press = 0.f;
		float Bounce = 0.f;
		bool bHeld = false;
	};

	void Start(FTween Tween);
	static bool Apply(const FTween& Tween);
	void UpdateButtons(float Delta);

	TArray<FTween> Tweens;
	TArray<FButtonState> Buttons;
};
