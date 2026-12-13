#include "UI/FarmRunScreen.h"

#include "Audio/FarmSoundManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/PointLightComponent.h"
#include "Components/TextBlock.h"
#include "Engine/World.h"
#include "Gameplay/FarmMonsterRegistry.h"
#include "Inventory/PotatoWalletComponent.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"

#define LOCTEXT_NAMESPACE "FarmRun"

namespace
{
	const FString RecordSlot(TEXT("PotatoRun_1"));

	void Display(UWidget* Widget, bool bShow)
	{
		Widget->SetVisibility(bShow ? ESlateVisibility::SelfHitTestInvisible : ESlateVisibility::Collapsed);
	}
}

void UFarmRunScreen::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	SetIsFocusable(true);
	Player = GetOwningPlayer<AFarmPlayerController>();
	Wallet = Player->FindComponentByClass<UPotatoWalletComponent>();
	if (UGameplayStatics::DoesSaveGameExist(RecordSlot, 0))
	{
		Progress = Cast<UFarmRecord>(UGameplayStatics::LoadGameFromSlot(RecordSlot, 0));
	}
	if (!Progress)
	{
		Progress = NewObject<UFarmRecord>(this);
	}
	BeginButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnBegin);
	HelpButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnHelp);
	ExitButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnExit);
	PauseButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnPause);
	SkipButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnSkip);
	ResumeButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnResume);
	AgainButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnAgain);
	HomeButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnHome);
	RulesButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnRules);
	ReturnButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnReturn);
	MusicButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnMusic);
	EffectsButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnEffects);
	auto* Audio = GetWorld()->GetSubsystem<UFarmSoundManager>();
	if (!Progress->bMusic)
	{
		Audio->ToggleMusic();
	}
	if (!Progress->bEffects)
	{
		Audio->ToggleEffects();
	}
	UpdateSoundLabels();
	Best->SetText(Progress->BestWave ? FText::Format(LOCTEXT("Best", "최고 기록   {0} 웨이브"), Progress->BestWave) :
		LOCTEXT("Welcome", "감자를 캐서 밭을 지켜요"));
	ShowPage(EPage::Title);
}

void UFarmRunScreen::ShowPage(EPage NewPage)
{
	Page = NewPage;
	bHelp = false;
	const bool bPlay = Page == EPage::Playing;
	const bool bEnd = Page == EPage::Lost;
	const bool bMenu = bEnd || Page == EPage::Paused;
	Display(TitlePane, Page == EPage::Title);
	Display(GamePane, bPlay);
	Display(Lesson, bPlay && !Progress->bTrained);
	Display(Modal, bMenu);
	Display(HelpCard, false);
	Display(EndCard, bMenu);
	Display(Settings, !bPlay);
	ResumeButton->SetVisibility(Page == EPage::Paused ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	AgainButton->SetVisibility(bEnd ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bMenu)
	{
		Heading->SetText(bEnd ? LOCTEXT("Lost","밭을 모두 잃었어요") : LOCTEXT("Pause","잠시 쉬어 가요"));
		Summary->SetText(FText::Format(LOCTEXT("Stats","도달 웨이브  {0}     남은 감자밭  {1}/{2}"), LastWave, FMath::Max(0, Remaining), InitialPlants));
		Record->SetText(FText::Format(LOCTEXT("High","최고 기록   {0} 웨이브"), Progress->BestWave));
	}
}

void UFarmRunScreen::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	if (!Player.IsValid() || !Player->GetPawn() || bLeaving)
	{
		return;
	}
	if (!bReady)
	{
		Director = GetWorld()->GetSubsystem<UFarmMonsterRegistry>()->GetDirector();
		if (!Director.IsValid() || Director->GetPlantCount() == 0)
		{
			return;
		}
		bReady = true;
		InitialPlants = Director->GetPlantCount();
		Origin = Player->GetPawn()->GetActorLocation();
		if (GetWorld()->URL.HasOption(TEXT("Retry")))
		{
			OnBegin();
		}
		else
		{
			Camera = GetWorld()->SpawnActor<ACameraActor>();
			if (Camera.IsValid())
			{
				Camera->GetCameraComponent()->bConstrainAspectRatio = false;
				Camera->GetCameraComponent()->SetFieldOfView(45.f);
				UpdateTitle(0.f);
				// 밀짚모자 아래 얼굴에만 부드러운 빛을 더하고 타이틀 카메라와 함께 정리한다.
				auto* Fill = NewObject<UPointLightComponent>(Camera.Get());
				Fill->SetupAttachment(Camera->GetRootComponent());
				Fill->SetMobility(EComponentMobility::Movable);
				Fill->SetCastShadows(false);
				Fill->SetAttenuationRadius(156.f);
				Fill->SetLightColor(FLinearColor(1.f, .87f, .74f));
				Fill->SetIntensityUnits(ELightUnits::Candelas);
				Fill->SetIntensity(7.f);
				Fill->SetRelativeLocation(FVector(401., 90., 28.));
				Fill->RegisterComponent();
				Player->SetViewTarget(Camera.Get());
			}
			GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(TEXT("Orchard"));
		}
	}
	if (Page == EPage::Title)
	{
		UpdateTitle(Delta);
	}
	else if (Page == EPage::Playing && Director.IsValid())
	{
		CheckField();
		if (Page == EPage::Playing)
		{
			UpdateLesson();
		}
	}
}

void UFarmRunScreen::UpdateTitle(float Delta)
{
	if (!Camera.IsValid())
	{
		return;
	}
	Age += Delta;
	const double Sway = FMath::Sin(Age * .27);
	const FRotator Facing(-15.5 + .4 * Sway, 17.0 + 2.0 * Sway, 0);
	const FVector Aim = Origin + FVector(0, 0, 3) - Facing.RotateVector(FVector::RightVector) * 90.0;
	Camera->SetActorLocationAndRotation(Aim - Facing.Vector() * 501., Facing);
	Player->GetPawn()->SetActorRotation(FRotator(0, 193, 0));
	TitlePane->SetRenderTranslation(FVector2D(0, 5 * FMath::Sin(Age * 1.65f)));
}

void UFarmRunScreen::CheckField()
{
	const int32 Count = Director->GetPlantCount();
	const int32 Wave = Director->GetWaveNumber();
	if (Wave != LastWave)
	{
		LastWave = Wave;
		if (Wave > Progress->BestWave)
		{
			Progress->BestWave = Wave;
			SaveRecord();
		}
	}
	if (Count == Remaining)
	{
		return;
	}
	Remaining = Count;
	Field->SetText(FText::Format(LOCTEXT("Field", "밭  {0} / {1}"), Count, InitialPlants));
	if (Count == 0)
	{
		Player->SetMenuOpen(true);
		ShowPage(EPage::Lost);
		GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(NAME_None);
		UFarmSoundManager::Cue(this, TEXT("Lost"));
		Player->SetPause(true);
	}
}

void UFarmRunScreen::UpdateLesson()
{
	const bool bBusy = Player->IsShopping() || Player->IsPlacing();
	Display(GamePane, !bBusy);
	if (Progress->bTrained)
	{
		return;
	}
	if (Player->IsArmed() || Player->IsPlacing())
	{
		CompleteLesson();
		return;
	}
	const int32 Amount = Wallet.IsValid() ? Wallet->GetPotatoCount() : 0;
	const bool bMoved = Step > 0 || FVector::DistSquared2D(Origin, Player->GetPawn()->GetActorLocation()) > 55 * 55;
	const int32 Next = bBusy ? 3 : Amount >= 3 ? 2 : bMoved || Amount > 0 ? 1 : 0;
	if (Next != Step)
	{
		Step = Next;
		Display(MoveKeys, Step == 0);
		Goal->SetText(Step == 0 ? LOCTEXT("Move","농부 움직이기") : Step == 1 ?
			LOCTEXT("Gather","감자 3개 모으기") : LOCTEXT("Visit","상점에서 첫 장비 사기"));
		Tip->SetText(Step == 0 ? LOCTEXT("First","W A S D 로 감자에 다가가요") : Step == 1 ?
			LOCTEXT("Hold","감자 옆에서 우클릭을 2초 동안 눌러요") : LOCTEXT("Buy","토끼 옆에서 우클릭해 새총을 사요"));
	}
}

void UFarmRunScreen::CompleteLesson()
{
	Progress->bTrained = true;
	Display(Lesson, false);
	SaveRecord();
}

void UFarmRunScreen::OnSkip()
{
	CompleteLesson();
	UFarmSoundManager::Cue(this, TEXT("Click"));
}

void UFarmRunScreen::OnBegin()
{
	if (bReady && Page == EPage::Title)
	{
		ShowPage(EPage::Playing);
		Player->StartFarm();
		if (Camera.IsValid())
		{
			Camera->SetLifeSpan(.75f);
		}
	}
}

void UFarmRunScreen::PauseRun()
{
	if (Page == EPage::Playing && !Player->IsShopping() && !Player->IsPlacing())
	{
		Player->SetMenuOpen(true);
		ShowPage(EPage::Paused);
		Player->SetPause(true);
		UFarmSoundManager::Cue(this, TEXT("Open"));
	}
}

void UFarmRunScreen::OnPause()
{
	PauseRun();
}

void UFarmRunScreen::OnResume()
{
	Player->SetPause(false);
	ShowPage(EPage::Playing);
	Player->SetMenuOpen(false);
	UFarmSoundManager::Cue(this, TEXT("Close"));
}

void UFarmRunScreen::OnAgain()
{
	bLeaving = true;
	Player->SetPause(false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)), true, TEXT("Retry"));
}

void UFarmRunScreen::OnHome()
{
	bLeaving = true;
	Player->SetPause(false);
	UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)));
}

void UFarmRunScreen::OnExit()
{
	UKismetSystemLibrary::QuitGame(this, Player.Get(), EQuitPreference::Quit, false);
}

void UFarmRunScreen::OnHelp()
{
	bHelp = true;
	Display(TitlePane, false);
	Display(Modal, true);
	Display(EndCard, false);
	Display(HelpCard, true);
	UFarmSoundManager::Cue(this, TEXT("Open"));
}

void UFarmRunScreen::OnRules()
{
	OnHelp();
}

void UFarmRunScreen::OnReturn()
{
	ShowPage(Page);
	UFarmSoundManager::Cue(this, TEXT("Close"));
}

FReply UFarmRunScreen::NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	if (Event.GetKey() == EKeys::Escape || Event.GetKey() == EKeys::P)
	{
		if (bHelp)
		{
			OnReturn();
		}
		else if (Page == EPage::Paused)
		{
			OnResume();
		}
		return FReply::Handled();
	}
	return Super::NativeOnPreviewKeyDown(Geometry, Event);
}

void UFarmRunScreen::SaveRecord()
{
	UGameplayStatics::SaveGameToSlot(Progress, RecordSlot, 0);
}

void UFarmRunScreen::OnMusic()
{
	Progress->bMusic = GetWorld()->GetSubsystem<UFarmSoundManager>()->ToggleMusic();
	UpdateSoundLabels();
	SaveRecord();
}

void UFarmRunScreen::OnEffects()
{
	Progress->bEffects = GetWorld()->GetSubsystem<UFarmSoundManager>()->ToggleEffects();
	UFarmSoundManager::Cue(this, TEXT("Click"));
	UpdateSoundLabels();
	SaveRecord();
}

void UFarmRunScreen::UpdateSoundLabels()
{
	MusicText->SetText(Progress->bMusic ? LOCTEXT("MusicOn","음악 켜짐") : LOCTEXT("MusicOff","음악 꺼짐"));
	EffectsText->SetText(Progress->bEffects ? LOCTEXT("SoundOn","효과음 켜짐") : LOCTEXT("SoundOff","효과음 꺼짐"));
}

void UFarmRunScreen::NativeDestruct()
{
	if (Camera.IsValid())
	{
		Camera->Destroy();
	}
	Super::NativeDestruct();
}

#undef LOCTEXT_NAMESPACE
