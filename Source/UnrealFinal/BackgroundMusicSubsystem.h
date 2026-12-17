#pragma once

#include "GameFramework/SaveGame.h"
#include "Subsystems/GameInstanceSubsystem.h"
#include "BackgroundMusicSubsystem.generated.h"

class UAudioComponent;
class USoundMix;
class USoundWave;

enum class EVolumeChannel : uint8
{
	Master,
	Music,
	Effects
};

UCLASS()
class URingVolumeSave : public USaveGame
{
	GENERATED_BODY()

public:
	// Indexed by EVolumeChannel. Keep the order stable across saves.
	UPROPERTY()
	int32 Levels[3] = {100, 100, 100};
};

/** Keeps the current track and the player's mix across map changes. */
UCLASS()
class UNREALFINAL_API UBackgroundMusicSubsystem : public UGameInstanceSubsystem
{
	GENERATED_BODY()

public:
	UBackgroundMusicSubsystem();
	virtual void Initialize(FSubsystemCollectionBase& Collection) override;
	virtual void Deinitialize() override;

	int32 GetVolume(EVolumeChannel Channel) const;
	void SetVolume(EVolumeChannel Channel, int32 Percent);
	void SaveVolumes();

	void PlayMenu();
	void PlayGameplay();
	void FadeOut();

private:
	void Play(USoundWave* Track);
	void ApplyVolumes();

	UPROPERTY(Transient)
	TObjectPtr<URingVolumeSave> Volumes;

	bool bVolumesChanged = false;

	UPROPERTY(Transient)
	TObjectPtr<USoundMix> VolumeMix;

	UPROPERTY()
	TObjectPtr<USoundWave> MenuMusic;

	UPROPERTY()
	TObjectPtr<USoundWave> GameplayMusic;

	UPROPERTY(Transient)
	TObjectPtr<UAudioComponent> Current;
};
