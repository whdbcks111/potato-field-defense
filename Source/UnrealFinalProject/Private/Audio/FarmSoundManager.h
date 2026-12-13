#pragma once

#include "Engine/DataAsset.h"
#include "Subsystems/WorldSubsystem.h"
#include "FarmSoundManager.generated.h"

class USoundBase;
class UAudioComponent;

USTRUCT(BlueprintType)
struct FFarmSoundVariations
{
	GENERATED_BODY()

	/** 같은 효과를 연달아 낼 때 기본 소리 다음으로 재생할 녹음. */
	UPROPERTY(EditAnywhere, Category = "Audio")
	TArray<TObjectPtr<USoundBase>> Alternates;
};

UCLASS(BlueprintType)
class UFarmSoundBank : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TMap<FName, TObjectPtr<USoundBase>> Clips;

	UPROPERTY(EditDefaultsOnly, Category = "Audio")
	TMap<FName, FFarmSoundVariations> Variations;
};

/** PIE 월드별 음악과 효과음. 같은 프레임의 연속 타격은 한 번만 재생한다. */
UCLASS()
class UFarmSoundManager : public UWorldSubsystem
{
	GENERATED_BODY()

public:
	void SetBank(UFarmSoundBank* Sounds) { Bank = Sounds; }
	static void Cue(const UObject* Context, FName Name, float Gain = .55f, float Pitch = 1.f);
	void Music(FName Name);
	bool ToggleMusic();
	bool ToggleEffects();
	virtual void Deinitialize() override;

private:
	UPROPERTY(Transient)
	TObjectPtr<UFarmSoundBank> Bank;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Track;

	struct FPlayback
	{
		double LastTime = -TNumericLimits<double>::Max();
		int32 NextIndex = 0;
	};

	TMap<FName, FPlayback> Playback;
	FName Current;
	bool bMusic = true;
	bool bEffects = true;
};
