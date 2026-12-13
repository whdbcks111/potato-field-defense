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
	if (DisplayedPhaseStart != Raid->GetPhaseStart() || bFinalAnnouncement != Raid->IsFinalBattle())
	{
		DisplayedPhaseStart = Raid->GetPhaseStart();
		AnnouncementStart = Now;
		bFinalAnnouncement = Raid->IsFinalBattle();
		const FText Title = Raid->IsPreparing()
			? LOCTEXT("Preparation", "준비 시간")
			: FText::Format(Raid->IsEndless() ? LOCTEXT("Endless", "무한 {0}") : Raid->IsBossWave() ? LOCTEXT("Boss", "보스 {0}") : LOCTEXT("Wave", "웨이브 {0}"), Raid->GetWaveNumber());
		PhaseName->SetText(bFinalAnnouncement ? LOCTEXT("Final", "최종전") : Title);
		const FText BossName = Raid->GetBossTitle();
		BannerText->SetText(BossName.IsEmpty() ? Title : BossName);
		WaveClock->SetVisibility(ESlateVisibility::HitTestInvisible);
		WaveBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
		Punch(WaveClock, .11f);
	}

	const int32 Seconds = FMath::Max(0, FMath::CeilToInt32(Raid->GetPhaseEnd() - Now));
	const int32 Remaining = Raid->GetRemainingAfterTimeout();
	if (DisplayedSeconds != Seconds || DisplayedRemaining != Remaining)
	{
		if (Seconds > 0 && Seconds <= 3 && Seconds != DisplayedSeconds)
		{
			Punch(PhaseTime, .19f);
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
		const float Age = static_cast<float>(Now - AnnouncementStart);
		const float Duration = bFinalAnnouncement ? BannerDuration : FMath::Min(BannerDuration, static_cast<float>(Raid->GetPhaseEnd() - DisplayedPhaseStart));
		if (Age >= Duration)
		{
			WaveBanner->SetVisibility(ESlateVisibility::Collapsed);
			return;
		}
		const float Enter = FMath::Clamp(Age / .34f, 0.f, 1.f);
		const float Ease = FMath::Square(1.f - Enter) * (1.f - 2.7f * Enter);
		const float Exit = FMath::SmoothStep(Duration - .28f, Duration, Age);
		WaveBanner->SetRenderOpacity(1.f - FMath::Square(Exit));
		WaveBanner->SetRenderTranslation(FVector2D(0, 78.f * Ease - Exit * 92.f));
		WaveBanner->SetRenderScale(FVector2D(1.f - .50f * Ease - .17f * Exit));
	}
}

#undef LOCTEXT_NAMESPACE
