#include "BackgroundMusicSubsystem.h"

#include "Components/AudioComponent.h"
#include "Engine/GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/AudioSettings.h"
#include "Sound/SoundMix.h"
#include "Sound/SoundWave.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FString VolumeSlot = TEXT("RingToRingAudio");
}

UBackgroundMusicSubsystem::UBackgroundMusicSubsystem()
{
	static const ConstructorHelpers::FObjectFinder<USoundWave> Menu(
		TEXT("/Game/Audio/SW_SilentShadows.SW_SilentShadows"));
	static const ConstructorHelpers::FObjectFinder<USoundWave> Gameplay(
		TEXT("/Game/Audio/SW_FrolicsomeCarnival.SW_FrolicsomeCarnival"));
	MenuMusic = Menu.Object;
	GameplayMusic = Gameplay.Object;
}

void UBackgroundMusicSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	if (UGameplayStatics::DoesSaveGameExist(VolumeSlot, 0))
	{
		Volumes = Cast<URingVolumeSave>(UGameplayStatics::LoadGameFromSlot(VolumeSlot, 0));
	}
	if (!Volumes)
	{
		Volumes = NewObject<URingVolumeSave>(this);
	}
	for (int32& Percent : Volumes->Levels)
	{
		Percent = FMath::Clamp(Percent, 0, 100);
	}
}

int32 UBackgroundMusicSubsystem::GetVolume(EVolumeChannel Channel) const
{
	return Volumes->Levels[static_cast<int32>(Channel)];
}

void UBackgroundMusicSubsystem::SetVolume(EVolumeChannel Channel, int32 Percent)
{
	Volumes->Levels[static_cast<int32>(Channel)] = FMath::Clamp(Percent, 0, 100);
	bVolumesChanged = true;
	ApplyVolumes();
}

void UBackgroundMusicSubsystem::SaveVolumes()
{
	if (!bVolumesChanged)
	{
		return;
	}
	bVolumesChanged = !UGameplayStatics::SaveGameToSlot(Volumes, VolumeSlot, 0);
	if (bVolumesChanged)
	{
		UE_LOG(LogTemp, Warning, TEXT("Failed to save audio levels to %s"), *VolumeSlot);
	}
}

void UBackgroundMusicSubsystem::ApplyVolumes()
{
	// All effects (including BP_Enemy) use the default class. Music is its child,
	// so applying the effects gain recursively would also turn down the tracks.
	const float Master = GetVolume(EVolumeChannel::Master) / 100.0f;
	UGameplayStatics::SetSoundMixClassOverride(GetGameInstance(), VolumeMix,
		GetDefault<UAudioSettings>()->GetDefaultSoundClass(), Master * GetVolume(EVolumeChannel::Effects) / 100.0f,
		1.0f, 0.0f, /*bApplyToChildren=*/false);
	if (MenuMusic)
	{
		UGameplayStatics::SetSoundMixClassOverride(GetGameInstance(), VolumeMix,
			MenuMusic->GetSoundClass(), Master * GetVolume(EVolumeChannel::Music) / 100.0f,
			1.0f, 0.0f, /*bApplyToChildren=*/false);
	}
}

void UBackgroundMusicSubsystem::PlayMenu()
{
	Play(MenuMusic);
}

void UBackgroundMusicSubsystem::PlayGameplay()
{
	Play(GameplayMusic);
}

void UBackgroundMusicSubsystem::Play(USoundWave* Track)
{
	// The audio device is ready now. Push once, even when starting on a gameplay map.
	if (!VolumeMix)
	{
		VolumeMix = NewObject<USoundMix>(this);
		VolumeMix->FadeInTime = 0.0f;
		VolumeMix->FadeOutTime = 0.0f;
		ApplyVolumes();
		UGameplayStatics::PushSoundMixModifier(GetGameInstance(), VolumeMix);
	}

	if (IsValid(Current) && Current->IsPlaying())
	{
		// Walking through a door keeps the same playback position.
		if (Current->GetSound() == Track && Current->GetPlayState() != EAudioComponentPlayState::FadingOut)
		{
			return;
		}
		Current->FadeOut(0.3f, 0.0f);
	}

	Current = UGameplayStatics::CreateSound2D(GetGameInstance(), Track, 1.0f, 1.0f, 0.0f, nullptr,
		/*bPersistAcrossLevelTransition=*/true, /*bAutoDestroy=*/true);
	if (Current)
	{
		Current->bIsMusic = true;
		Current->bAlwaysPlay = true;
		Current->FadeIn(0.45f);
	}
}

void UBackgroundMusicSubsystem::FadeOut()
{
	if (IsValid(Current))
	{
		Current->FadeOut(0.85f, 0.0f);
	}
}

void UBackgroundMusicSubsystem::Deinitialize()
{
	SaveVolumes();
	if (IsValid(Current))
	{
		Current->Stop();
	}
	Current = nullptr;
	if (VolumeMix)
	{
		UGameplayStatics::PopSoundMixModifier(GetGameInstance(), VolumeMix);
		VolumeMix = nullptr;
	}
	Super::Deinitialize();
}
