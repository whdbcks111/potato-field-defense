#pragma once

#include "Blueprint/UserWidget.h"
#include "GameFramework/SaveGame.h"
#include "FarmRunScreen.generated.h"

class UPotatoWalletComponent;
class UButton;
class UTextBlock;
class ACameraActor;
class AFarmRaidDirector;
class AFarmPlayerController;

UCLASS()
class UFarmRecord : public USaveGame
{
	GENERATED_BODY()

public:
	UPROPERTY()
	int32 BestWave = 0;

	UPROPERTY()
	bool bTrained = false;

	UPROPERTY()
	bool bMusic = true;

	UPROPERTY()
	bool bEffects = true;
};

UCLASS(Abstract)
class UFarmRunScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	void PauseRun();

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& Geometry, float Delta) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual void NativeDestruct() override;

private:
	enum class EPage : uint8 { Title, Playing, Paused, Lost };
	EPage Page = EPage::Title;
	void ShowPage(EPage NewPage);
	void UpdateLesson();
	void UpdateSoundLabels();
	void SaveRecord();
	void CompleteLesson();
	void UpdateTitle(float Delta);
	void CheckField();
	TWeakObjectPtr<AFarmPlayerController> Player;
	TWeakObjectPtr<AFarmRaidDirector> Director;
	TWeakObjectPtr<ACameraActor> Camera;
	TWeakObjectPtr<UPotatoWalletComponent> Wallet;
	FVector Origin;
	float Age = 0;
	int32 InitialPlants = 0;
	int32 Remaining = -1;
	int32 LastWave = 0;
	int32 Step = -1;
	bool bHelp = false;
	bool bReady = false;
	bool bLeaving = false;

	UPROPERTY(Transient)
	TObjectPtr<UFarmRecord> Progress;

	UFUNCTION()
	void OnBegin();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> BeginButton;

	UFUNCTION()
	void OnHelp();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> HelpButton;

	UFUNCTION()
	void OnExit();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ExitButton;

	UFUNCTION()
	void OnPause();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> PauseButton;

	UFUNCTION()
	void OnSkip();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SkipButton;

	UFUNCTION()
	void OnResume();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ResumeButton;

	UFUNCTION()
	void OnAgain();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> AgainButton;

	UFUNCTION()
	void OnHome();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> HomeButton;

	UFUNCTION()
	void OnRules();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> RulesButton;

	UFUNCTION()
	void OnReturn();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> ReturnButton;

	UFUNCTION()
	void OnMusic();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> MusicButton;

	UFUNCTION()
	void OnEffects();

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> EffectsButton;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> TitlePane;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> GamePane;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Lesson;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> MoveKeys;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Modal;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> HelpCard;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> EndCard;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UWidget> Settings;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Best;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Field;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Tip;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Goal;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Summary;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Heading;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> MusicText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> EffectsText;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Record;
};
