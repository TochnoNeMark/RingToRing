#pragma once

#include "GameFramework/GameModeBase.h"
#include "UnrealFinalGameMode.generated.h"

UCLASS()
class UNREALFINAL_API AUnrealFinalGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AUnrealFinalGameMode();
	virtual void SetPlayerDefaults(APawn* PlayerPawn) override;
	virtual void StartPlay() override;

	void GoToLevel(const TSoftObjectPtr<UWorld>& Destination);
	void WinGame();

private:
	UFUNCTION()
	void HandlePlayerDied();

	void EndRun(bool bVictory);
	void ShowResult(bool bVictory);
	bool bLeavingLevel = false;
};

UCLASS()
class UNREALFINAL_API AMainMenuGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AMainMenuGameMode();
	virtual void StartPlay() override;
};
