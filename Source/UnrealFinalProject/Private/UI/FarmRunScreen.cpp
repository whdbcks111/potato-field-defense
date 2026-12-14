#include "UI/FarmRunScreen.h"

#include "Audio/FarmSoundManager.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Character/FarmPlayerController.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/CanvasPanelSlot.h"
#include "Gameplay/FarmPerks.h"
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
	if (GiftLeftButton && GiftMiddleButton && GiftRightButton && EndlessButton)
	{
		GiftLeftButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnGiftLeft);
		GiftMiddleButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnGiftMiddle);
		GiftRightButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnGiftRight);
		EndlessButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnEndless);
	}
	BeginButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnBegin);
	HelpButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnHelp);
	ExitButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnExit);
	PhaseActionButton->OnClicked.AddDynamic(this, &UFarmRunScreen::OnPhaseAction);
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
	Best->SetText(Progress->BestWave ? FText::Format(Progress->bCleared ? LOCTEXT("Cleared", "게임 클리어   최고 {0}웨이브") : LOCTEXT("Best", "최고 기록   {0} 웨이브"), Progress->BestWave) :
		LOCTEXT("Welcome", "감자를 캐서 밭을 지켜요"));
	ShowPage(EPage::Title);
}

void UFarmRunScreen::ShowPage(EPage NewPage)
{
	const bool bReturn = bHelp;
	Page = NewPage;
	bHelp = false;
	const bool bPlay = Page == EPage::Playing;
	const bool bEnd = Page == EPage::Lost;
	const bool bWon = Page == EPage::Victory;
	const bool bMenu = bEnd || bWon || Page == EPage::Paused;
	if (GiftsPane && EndlessButton && VictorySeal && Collected)
	{
		Display(GiftsPane, Page == EPage::Gifts);
		Display(VictorySeal, bWon);
		Display(Collected, Page == EPage::Paused);
		EndlessButton->SetVisibility(bWon ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (Page == EPage::Gifts)
		{
			ShowGifts();
		}
		else if (Page == EPage::Paused)
		{
			ShowCollection();
		}
	}
	Display(TitlePane, Page == EPage::Title);
	bShowingTools = bPlay;
	Display(GamePane, bPlay);
	if (bPlay)
	{
		Arrive(GamePane, FVector2D(0, -48), .02f, .98f);
	}
	else if (Page == EPage::Title)
	{
		Arrive(TitlePane, FVector2D(-120, 10), 0.f, .91f, .45f);
		Arrive(BeginButton, FVector2D(0, 34), .06f, .90f);
		Arrive(HelpButton, FVector2D(0, 32), .09f, .90f);
		Arrive(ExitButton, FVector2D(0, 28), .12f, .90f);
	}
	if (!bPlay && !bReturn)
	{
		Arrive(Settings, FVector2D(0, 28), .1f, .97f);
	}
	Display(Lesson, bPlay && !Progress->bTrained);
	Display(Modal, bMenu);
	Display(HelpCard, false);
	Display(EndCard, bMenu);
	Display(Settings, !bPlay);
	ResumeButton->SetVisibility(Page == EPage::Paused ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	AgainButton->SetVisibility(bEnd ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (bMenu)
	{
		Heading->SetText(bWon ? LOCTEXT("Winner", "게임 클리어") : bEnd ? LOCTEXT("Lost","게임 오버") : LOCTEXT("Pause","일시 정지"));
		Summary->SetText(FText::Format(LOCTEXT("Survivors","남은 작물  {0} / {1}"), FMath::Max(0, Remaining), InitialPlants));
		Record->SetText(FText::Format(LOCTEXT("High","최고 기록   {0} 웨이브"), Progress->BestWave));
		Arrive(EndCard, FVector2D(0, 94), 0.f, .72f, .38f);
		Arrive(Heading, FVector2D(0, -22), .1f, .75f);
		if (bWon)
		{
			Arrive(VictorySeal, FVector2D(0, -52), .18f, .45f);
		}
		StartRoute(!bReturn && (bEnd || bWon));
	}
}

void UFarmRunScreen::StartRoute(bool bAnimate)
{
	if (!RouteProgress || !RouteHat || !RouteValue || !Director.IsValid())
	{
		return;
	}
	const auto* Season = Director->GetSeason();
	const int32 LastStage = Season ? FMath::Max(1, Season->Waves.Num()) : 30;
	// 무한 도전에서는 다음 구간까지 선을 늘려 실제 도달 지점을 유지한다.
	RouteLimit = FMath::Max(1, FMath::DivideAndRoundUp(LastWave, LastStage)) * LastStage;
	RouteFirst->SetText(FText::AsNumber(RouteLimit / 3));
	RouteSecond->SetText(FText::AsNumber(2 * RouteLimit / 3));
	RouteLast->SetText(FText::AsNumber(RouteLimit));
	RouteStep = -1;
	RouteTime = bAnimate ? -.36f : 3.f;
	bRunningRoute = true;
	UpdateRoute(0.f);
}

void UFarmRunScreen::UpdateRoute(float Delta)
{
	if (!bRunningRoute)
	{
		return;
	}
	RouteTime += FMath::Min(.05f, Delta);
	const float End = static_cast<float>(LastWave) / RouteLimit;
	const float Duration = .49f + 1.17f * FMath::Sqrt(End);
	const float T = FMath::Clamp(RouteTime / Duration, 0.f, 1.f);
	const float Percent = End * FMath::SmoothStep(0.f, 1.f, T);
	const float Stop = FMath::Clamp((RouteTime - Duration) / .31f, 0.f, 1.f);
	const float Travel = UE_PI * Percent * 15.f;
	const float Hop = FMath::Abs(FMath::Sin(Travel)) * FMath::Sin(T * UE_PI);
	const float Bounce = FMath::Sin(UE_PI * Stop) * (1.f - Stop);
	const float Width = CastChecked<UCanvasPanelSlot>(RouteProgress->Slot)->GetSize().X;
	const float X = Width * Percent;
	RouteProgress->SetPercent(Percent);
	RouteHat->SetRenderTranslation(FVector2D(X, -Hop * 13.f - Bounce * 24.f));
	RouteHat->SetRenderTransformAngle(6.5f * FMath::Sin(2.f * Travel) * FMath::Sin(UE_PI * T) + 9.f * Bounce);
	RouteHat->SetRenderScale(FVector2D(1.f + Bounce * .22f, 1.f + .08f * Hop + Bounce * .18f));
	RouteValue->SetRenderTranslation(FVector2D(FMath::Clamp(X, 19.f, Width - 19.f), -Bounce * 7.f));
	const int32 StepNow = T >= 1.f ? LastWave : FMath::FloorToInt(Percent * RouteLimit);
	if (RouteStep != StepNow)
	{
		if (RouteStep >= 0 && (StepNow == LastWave || StepNow % 3 == 0))
		{
			UFarmSoundManager::Cue(this, TEXT("Coin"), .17f, .86f + Percent * .50f);
		}
		RouteStep = StepNow;
		RouteValue->SetText(FText::Format(LOCTEXT("Reached", "{0} 웨이브"), RouteStep));
	}
	bRunningRoute = Stop < 1.f;
}

void UFarmRunScreen::NativeTick(const FGeometry& Geometry, float Delta)
{
	Super::NativeTick(Geometry, Delta);
	if (!Player.IsValid() || !Player->GetPawn() || bLeaving)
	{
		return;
	}
	if (Pending != EAction::None)
	{
		ContinueNavigation();
		return;
	}
	if (Page == EPage::Lost || Page == EPage::Victory)
	{
		UpdateRoute(Delta);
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
			ShowPage(EPage::Playing);
			Player->StartFarm();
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
			RefreshPhaseAction();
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
	const FRotator Facing(-6.0 + .25 * Sway, 17.0 + 2.0 * Sway, 0);
	const FVector Aim = Origin + FVector(0, 0, 3) - Facing.RotateVector(FVector::RightVector) * 90.0;
	Camera->SetActorLocationAndRotation(Aim - Facing.Vector() * 501., Facing);
	if (APawn* Farmer = Player->GetPawn())
	{
		const FVector ToCamera = Camera->GetActorLocation() - Farmer->GetActorLocation();
		Farmer->SetActorRotation(FRotator(0, ToCamera.Rotation().Yaw, 0));
	}
	if (FarmLogo)
	{
		FarmLogo->SetRenderTranslation(FVector2D(0, 6 * FMath::Sin(Age * 1.65f)));
	}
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
	if (Count > 0 && (Director->IsVictory() || Director->IsChoosing()))
	{
		Remaining = Count;
		Field->SetText(FText::Format(LOCTEXT("Field", "밭  {0} / {1}"), Count, InitialPlants));
		Player->SetMenuOpen(true);
		if (Director->IsVictory())
		{
			Progress->bCleared = true;
			SaveRecord();
			ShowPage(EPage::Victory);
			GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(TEXT("Victory"));
			UFarmSoundManager::Cue(this, TEXT("Fanfare"));
		}
		else
		{
			ShowPage(EPage::Gifts);
			UFarmSoundManager::Cue(this, TEXT("Gifts"));
		}
		Player->SetPause(true);
		return;
	}
	if (Count == Remaining)
	{
		return;
	}
	Remaining = Count;
	Field->SetText(FText::Format(LOCTEXT("Field", "밭  {0} / {1}"), Count, InitialPlants));
	if (Count == 0)
	{
		Director->ResetSpeed();
		Player->SetMenuOpen(true);
		ShowPage(EPage::Lost);
		GetWorld()->GetSubsystem<UFarmSoundManager>()->Music(NAME_None);
		UFarmSoundManager::Cue(this, TEXT("Lost"));
		Player->SetPause(true);
	}
}

void UFarmRunScreen::ShowGifts()
{
	const UFarmSeason* Season = Director->GetSeason();
	const auto& Offered = GetWorld()->GetSubsystem<UFarmPerks>()->GetChoices();
	Display(GiftTable, true);
	Arrive(GiftTable, FVector2D(0, 60), 0.f, .92f);
	GiftsHeading->SetText(FText::Format(LOCTEXT("Gift", "웨이브 {0} 클리어"), LastWave));
	UButton* GiftButtons[] = {GiftLeftButton, GiftMiddleButton, GiftRightButton};
	UTextBlock* Names[] = {GiftNameLeft, GiftNameMiddle, GiftNameRight};
	UTextBlock* Details[] = {GiftBodyLeft, GiftBodyMiddle, GiftBodyRight};
	UImage* Icons[] = {GiftIconLeft, GiftIconMiddle, GiftIconRight};
	for (int32 Index = 0; Index < 3; ++Index)
	{
		const bool bShow = Offered.IsValidIndex(Index) && Season && Season->Gifts.IsValidIndex(Offered[Index]);
		GiftButtons[Index]->SetVisibility(bShow ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (bShow)
		{
			// 무한 도전에서 후보가 두 개나 한 개만 남아도 가운데로 모은다.
			auto* GiftSlot = CastChecked<UCanvasPanelSlot>(GiftButtons[Index]->Slot);
			const double Center = CastChecked<UCanvasPanelSlot>(GiftTable->Slot)->GetSize().X * .5;
			const double StepX = GiftSlot->GetSize().X + 22.;
			GiftSlot->SetPosition(FVector2D(Center - GiftSlot->GetSize().X * .5 + (Index - (Offered.Num() - 1) * .5) * StepX, GiftSlot->GetPosition().Y));
			Arrive(GiftButtons[Index], FVector2D(0, 112), Index * .065f, .66f, .38f);
			const auto& Gift = Season->Gifts[Offered[Index]];
			Names[Index]->SetText(Gift.Title);
			Details[Index]->SetText(Gift.Detail);
			Icons[Index]->SetBrushFromTexture(Gift.Icon);
		}
	}
}

void UFarmRunScreen::ShowCollection()
{
	const auto* Season = Director->GetSeason();
	const auto* Perks = GetWorld()->GetSubsystem<UFarmPerks>();
	TArray<FText> Titles;
	if (Season)
	{
		for (const auto& Gift : Season->Gifts)
		{
			if (Perks->Has(Gift.Perk))
			{
				Titles.Add(Gift.Title);
			}
		}
	}
	Collected->SetText(Titles.IsEmpty() ? LOCTEXT("NoGift", "3웨이브 클리어 시 첫 증강 획득") :
		FText::Join(LOCTEXT("Join", ", "), Titles));
}

void UFarmRunScreen::Choose(int32 Index)
{
	if (Pending == EAction::None && Page == EPage::Gifts && Director.IsValid() && Director->TakeGift(Index))
	{
		UFarmSoundManager::Cue(this, TEXT("Select"));
		OnResume();
	}
}

void UFarmRunScreen::OnGiftLeft()
{
	Choose(0);
}

void UFarmRunScreen::OnGiftMiddle()
{
	Choose(1);
}

void UFarmRunScreen::OnGiftRight()
{
	Choose(2);
}

void UFarmRunScreen::OnEndless()
{
	if (Pending == EAction::None && Page == EPage::Victory && Director.IsValid() && Director->ContinueEndless())
	{
		OnResume();
	}
}

void UFarmRunScreen::UpdateLesson()
{
	const bool bBusy = Player->IsShopping() || Player->IsPlacing();
	if (bShowingTools == bBusy)
	{
		bShowingTools = !bBusy;
		if (bBusy)
		{
			Depart(GamePane, FVector2D(0, -40));
		}
		else
		{
			Display(GamePane, true);
			Arrive(GamePane, FVector2D(0, -48), .04f, .97f);
		}
	}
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
		if (Step == 0)
		{
			Display(MoveKeys, true);
			Arrive(MoveKeys, FVector2D(0, 42));
		}
		else
		{
			Depart(MoveKeys, FVector2D(0, -26));
		}
		Arrive(LessonCard, FVector2D(-76, 0), 0.f, .96f);
		Goal->SetText(Step == 0 ? LOCTEXT("Move","농부 움직이기") : Step == 1 ?
			LOCTEXT("Gather","감자 3개 모으기") : LOCTEXT("Visit","제작소에서 새총 만들기"));
		Tip->SetText(Step == 0 ? LOCTEXT("First","W A S D 로 감자에 다가가요") : Step == 1 ?
			LOCTEXT("Hold","감자 옆에서 우클릭을 2초 동안 눌러요") : LOCTEXT("Buy","토끼 옆에서 우클릭해 새총을 만들어요"));
	}
}

void UFarmRunScreen::CompleteLesson()
{
	Progress->bTrained = true;
	Depart(Lesson, FVector2D(-140, 0));
	SaveRecord();
}

void UFarmRunScreen::RefreshPhaseAction()
{
	const EPhaseAction Action = Director->IsPreparing() ? EPhaseAction::Skip :
		Director->IsFastForward() ? EPhaseAction::Fast : EPhaseAction::Normal;
	if (Action == DisplayedAction)
	{
		return;
	}
	DisplayedAction = Action;
	const bool bSkip = Action == EPhaseAction::Skip;
	const bool bFast = Action == EPhaseAction::Fast;
	const UButton* StyleSource = bSkip ? SkipButton.Get() : bFast ? BeginButton.Get() : PauseButton.Get();
	PhaseActionButton->SetStyle(StyleSource->GetStyle());
	PhaseActionText->SetText(bSkip ? LOCTEXT("SkipPrep", "준비 끝내기") :
		bFast ? LOCTEXT("DoubleSpeed", "2배속") : LOCTEXT("NormalSpeed", "1배속"));
	Punch(PhaseActionButton, .09f);
}

void UFarmRunScreen::OnPhaseAction()
{
	if (Page != EPage::Playing || Pending != EAction::None || !Director.IsValid() || !Player.IsValid()
		|| Player->IsShopping() || Player->IsPlacing())
	{
		return;
	}
	const bool bSkip = DisplayedAction == EPhaseAction::Skip;
	if (bSkip ? Director->SkipPreparation() : Director->ToggleFastForward())
	{
		UFarmSoundManager::Cue(this, TEXT("Click"));
		RefreshPhaseAction();
	}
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
		Navigate(EAction::Begin);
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

void UFarmRunScreen::Navigate(EAction Action)
{
	if (Pending != EAction::None)
	{
		return;
	}
	Pending = Action;
	if (bHelp)
	{
		Depart(HelpCard, FVector2D(80, 0));
	}
	else if (Page == EPage::Title)
	{
		Depart(TitlePane, FVector2D(-180, 0));
	}
	else if (Page == EPage::Gifts)
	{
		Depart(GiftTable, FVector2D(0, -126));
	}
	else
	{
		Depart(EndCard, FVector2D(0, 120));
	}
	if (Action != EAction::Help && Action != EAction::Return)
	{
		Depart(Settings, FVector2D(0, 44));
	}
	UFarmSoundManager::Cue(this, Action == EAction::Help ? TEXT("Open") : TEXT("Close"));
}

void UFarmRunScreen::ContinueNavigation()
{
	if (IsMoving(TitlePane) || IsMoving(HelpCard) || IsMoving(EndCard) || IsMoving(GiftTable))
	{
		return;
	}
	const EAction Action = Pending;
	Pending = EAction::None;
	switch (Action)
	{
	case EAction::Begin:
		ShowPage(EPage::Playing);
		Player->StartFarm();
		if (Camera.IsValid())
		{
			Camera->SetLifeSpan(.75f);
		}
		break;
	case EAction::Resume:
		Player->SetPause(false);
		ShowPage(EPage::Playing);
		Player->SetMenuOpen(false);
		break;
	case EAction::Home:
	case EAction::Retry:
		bLeaving = true;
		Player->SetPause(false);
		UGameplayStatics::OpenLevel(this, FName(*UGameplayStatics::GetCurrentLevelName(this)),
			true, Action == EAction::Retry ? TEXT("Retry") : TEXT(""));
		break;
	case EAction::Quit:
		UKismetSystemLibrary::QuitGame(this, Player.Get(), EQuitPreference::Quit, false);
		break;
	case EAction::Help:
		bHelp = true;
		Display(Modal, true);
		Display(HelpCard, true);
		Arrive(HelpCard, FVector2D(-124, 0), 0.f, .91f);
		break;
	case EAction::Return:
		ShowPage(Page);
		break;
	default:
		break;
	}
}

void UFarmRunScreen::OnResume()
{
	Navigate(EAction::Resume);
}

void UFarmRunScreen::OnAgain()
{
	Navigate(EAction::Retry);
}

void UFarmRunScreen::OnHome()
{
	Navigate(EAction::Home);
}

void UFarmRunScreen::OnExit()
{
	Navigate(EAction::Quit);
}

void UFarmRunScreen::OnHelp()
{
	Navigate(EAction::Help);
}

void UFarmRunScreen::OnRules()
{
	OnHelp();
}

void UFarmRunScreen::OnReturn()
{
	Navigate(EAction::Return);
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
