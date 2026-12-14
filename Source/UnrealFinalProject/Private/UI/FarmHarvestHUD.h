#pragma once

#include "UI/FarmMotionWidget.h"
#include "Styling/SlateBrush.h"
#include "FarmHarvestHUD.generated.h"

enum class EFarmIngredient : uint8;
class UCanvasPanel;
class AFarmTurret;
class UPotatoPlantTarget;
class UImage;
class UTextBlock;
class UFarmInteractableComponent;
class USizeBox;

UCLASS(Abstract)
class UFarmHarvestHUD : public UFarmMotionWidget
{
	GENERATED_BODY()

public:
	void ShowPlayHUD(bool bShow);
	void ShowPlacement(const AFarmTurret* Preview);
	void SetInitialCount(int32 Count);
	void ShowInteraction(const UFarmInteractableComponent* Target, float Progress, bool bCursorFocus = false);
	void ShowIngredient(EFarmIngredient Ingredient, int32 Count, const FVector* Drop);
	void PlayHarvest(int32 Amount, int32 Total, const FVector& Position);
	void ShowPotatoSpend(int32 Amount, int32 Total);

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual int32 NativePaint(const FPaintArgs& Args, const FGeometry& AllottedGeometry,
		const FSlateRect& MyCullingRect, FSlateWindowElementList& OutDrawElements, int32 LayerId,
		const FWidgetStyle& InWidgetStyle, bool bParentEnabled) const override;
	virtual void NativeDestruct() override;

private:
	struct FPotatoFlight
	{
		TWeakObjectPtr<UImage> Destination;
		TWeakObjectPtr<UImage> Icon;
		FVector Origin;
		FVector Drift;
		FVector2D ScreenStart;
		float Delay = 0.0f;
		float Age = 0.0f;
		int32 Order = 0;
		bool bStartedFlight = false;
	};

	friend class SFarmGroundLayer;
	int32 PaintGround(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const;
	int32 PaintTowerStars(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const;

	UPROPERTY(EditDefaultsOnly, Category = "Turrets", meta = (ToolTip = "강화 단계별 별 모양 (흰 사각별, 초록 오각별, 분홍 오각별)"))
	TArray<FSlateBrush> TowerStars;

	UPROPERTY(EditDefaultsOnly, Category = "Turrets", meta = (ClampMin = "42", ClampMax = "120", ToolTip = "별 세 개를 한 줄로 놓았을 때의 너비"))
	float TowerStarsWidth = 84.f;

	int32 PaintWarnings(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const;
	int32 PaintMonsterAlerts(const FGeometry& Geometry, FSlateWindowElementList& Elements, int32 Layer) const;

	UPROPERTY(EditDefaultsOnly, Category = "Monster Alerts")
	FSlateBrush MonsterBubble;

	UPROPERTY(EditDefaultsOnly, Category = "Monster Alerts")
	FSlateBrush MonsterIcon;

	UPROPERTY(EditDefaultsOnly, Category = "Monster Alerts")
	FSlateBrush BossArrow;

	UPROPERTY(EditDefaultsOnly, Category = "Monster Alerts")
	FSlateBrush BossBadge;

	UPROPERTY(EditDefaultsOnly, Category = "Monster Alerts", meta = (ClampMin = "24", ClampMax = "128", Tooltip = "꼬리 여백을 포함한 말풍선 크기"))
	float AlertSize = 80.0f;

	TWeakObjectPtr<const AFarmTurret> Placement;
	TWeakObjectPtr<const AFarmTurret> HoveredTower;
	TArray<TWeakObjectPtr<UPotatoPlantTarget>> CultivationTargets;
	UPROPERTY(Transient)
	FSlateBrush CultivationMarker;
	float DisplayedDuration = 0.f;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> PlacementHint;

	void UpdateWaveDisplay();
	void UpdateCounter(int32 Count);
	void TickFlights(float DeltaTime);
	void FinishFlight(const FPotatoFlight& Flight);
	void AnimateFlight(FPotatoFlight& Flight, UImage& Icon, float Age, const FVector2D& Destination);
	FVector2D GetCounterDestination(const UImage& Destination) const;
	void LaunchIcons(UImage& Destination, int32 Amount, const FVector& Position);

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> SproutGroup;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UWidget> CrystalGroup;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> SproutIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> CrystalIcon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SproutCount;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CrystalCount;
	bool Project(const FVector& WorldPosition, FVector2D& OutPosition) const;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> WaveClock;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PhaseName;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> PhaseTime;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UCanvasPanel> WaveBanner;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> BannerText;

	UPROPERTY(EditDefaultsOnly, Category = "Waves", meta = (Units = "s", ClampMin = "0.5", ToolTip = "단계가 시작될 때 중앙 제목을 보여 주는 시간"))
	float BannerDuration = 1.7f;

	bool bFinalAnnouncement = false;
	double AnnouncementStart = 0.;
	double DisplayedPhaseStart = -1.0;
	int32 DisplayedSeconds = -1;
	int32 DisplayedRemaining = 0;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UCanvasPanel> FlightLayer;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UImage> PotatoIcon;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> PotatoCountText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> InteractionPrompt;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> InteractionText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> HoldRing;

	UPROPERTY(EditDefaultsOnly, Category = "Harvest|Hold Ring", meta = (Tooltip = "누르기 전에도 보이는 진행 링의 색"))
	FLinearColor HoldTrackColor = FLinearColor::FromSRGBColor(FColor(171, 190, 146));

	UPROPERTY(EditDefaultsOnly, Category = "Harvest|Hold Ring", meta = (Tooltip = "버튼을 누른 시간만큼 차오르는 호의 색"))
	FLinearColor HoldFillColor = FLinearColor::FromSRGBColor(FColor(80, 113, 58));

	TArray<FPotatoFlight> Flights;
	TWeakObjectPtr<const UFarmInteractableComponent> DisplayedTarget;
	int32 VisibleCount = 0;
	int32 ReceivedTotal = 0;
	float PulseTime = 0.0f;
	float CounterWobblePhase = 0.0f;
	float HoldProgress = 0.0f;
	bool bPromptVisible = false;
};
