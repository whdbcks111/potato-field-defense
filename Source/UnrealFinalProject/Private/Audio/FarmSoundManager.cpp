#include "Audio/FarmSoundManager.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"

void UFarmSoundManager::Cue(const UObject* Context, FName Name, float Gain, float Pitch)
{
	UWorld* World = Context ? Context->GetWorld() : nullptr;
	auto* Audio = World ? World->GetSubsystem<UFarmSoundManager>() : nullptr;
	if (!Audio || !Audio->Bank || !Audio->bEffects)
	{
		return;
	}
	const double Now = World->GetRealTimeSeconds();
	const double* Last = Audio->LastPlayed.Find(Name);
	const double Gap = Name == TEXT("Growl") ? 1.5 : .075;
	if (Last && Now - *Last < Gap)
	{
		return;
	}
	if (USoundBase* Sound = Audio->Bank->Clips.FindRef(Name))
	{
		Audio->LastPlayed.Add(Name, Now);
		UGameplayStatics::PlaySound2D(World, Sound, Gain, Pitch, 0.f, nullptr, nullptr, true);
	}
}

void UFarmSoundManager::Music(FName Name)
{
	if (Name == Current || !Bank)
	{
		return;
	}
	Current = Name;
	if (Track)
	{
		Track->FadeOut(.32f, 0.f);
		Track = nullptr;
	}
	if (USoundBase* Sound = Bank->Clips.FindRef(Name))
	{
		Track = UGameplayStatics::CreateSound2D(this, Sound);
		if (Track)
		{
			Track->bIsUISound = true;
			Track->FadeIn(.42f, bMusic ? .36f : .0001f);
		}
	}
}

bool UFarmSoundManager::ToggleMusic()
{
	bMusic = !bMusic;
	if (Track)
	{
		Track->AdjustVolume(.18f, bMusic ? .36f : .0001f);
	}
	return bMusic;
}

bool UFarmSoundManager::ToggleEffects()
{
	bEffects = !bEffects;
	return bEffects;
}

void UFarmSoundManager::Deinitialize()
{
	if (Track)
	{
		Track->Stop();
		Track = nullptr;
	}
	Bank = nullptr;
	LastPlayed.Reset();
	Super::Deinitialize();
}
