#include "UI/FarmHarvestHUD.h"

#include "Components/CanvasPanel.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Audio/FarmSoundManager.h"
#include "Gameplay/FarmMonsterRegistry.h"

#define LOCTEXT_NAMESPACE "FarmWaveDisplay"

void UFarmHarvestHUD::UpdateWaveDisplay()
{
	if (!WaveClock || !WaveBanner || !PhaseName || !PhaseTime || !BannerText)
	{
		return;
	}
	const UWorld* World = GetWorld();
	const AFarmRaidDirector* Raid = World->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
	if (!Raid || !Raid->HasStarted())
	{
		WaveClock->SetVisibility(ESlateVisibility::Collapsed);
		WaveBanner->SetVisibility(ESlateVisibility::Collapsed);
		DisplayedPhaseStart = -1.0;
		return;
	}

	const double Now = World->GetTimeSeconds();
	if (DisplayedPhaseStart != Raid->GetPhaseStart())
	{
		DisplayedPhaseStart = Raid->GetPhaseStart();
		const FText Title = Raid->IsPreparing()
			? LOCTEXT("Preparation", "준비 시간")
			: FText::Format(Raid->IsBossWave() ? LOCTEXT("Boss", "보스 {0}") : LOCTEXT("Wave", "웨이브 {0}"), Raid->GetWaveNumber());
		PhaseName->SetText(Title);
		BannerText->SetText(Title);
		WaveClock->SetVisibility(ESlateVisibility::HitTestInvisible);
		WaveBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
	}

	const int32 Seconds = FMath::Max(0, FMath::CeilToInt32(Raid->GetPhaseEnd() - Now));
	const int32 Remaining = Raid->GetRemainingAfterTimeout();
	if (DisplayedSeconds != Seconds || DisplayedRemaining != Remaining)
	{
		if (Seconds > 0 && Seconds <= 3 && Seconds != DisplayedSeconds)
		{
			UFarmSoundManager::Cue(this, TEXT("Tick"), .25f);
		}
		DisplayedSeconds = Seconds;
		DisplayedRemaining = Remaining;
		PhaseTime->SetText(Remaining > 0
			? FText::Format(LOCTEXT("Remaining", "{0}마리"), Remaining)
			: FText::AsCultureInvariant(FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60)));
	}

	if (WaveBanner->IsVisible())
	{
		const float Age = static_cast<float>(Now - DisplayedPhaseStart);
		const float Duration = FMath::Min(BannerDuration, static_cast<float>(Raid->GetPhaseEnd() - DisplayedPhaseStart));
		if (Age >= Duration)
		{
			WaveBanner->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}
		const float Enter = FMath::SmoothStep(0.0f, .18f, Age);
		const float Exit = FMath::SmoothStep(Duration - .28f, Duration, Age);
		WaveBanner->SetRenderOpacity(Enter * (1.0f - Exit));
		WaveBanner->SetRenderScale(FVector2D(.83f + .17f * Enter));
	}
}

#undef LOCTEXT_NAMESPACE
