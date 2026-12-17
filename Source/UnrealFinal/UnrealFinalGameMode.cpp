#include "UnrealFinalGameMode.h"

#include "BackgroundMusicSubsystem.h"
#include "CombatFreeze.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "UnrealFinalCharacter.h"
#include "UnrealFinalHUD.h"

AUnrealFinalGameMode::AUnrealFinalGameMode()
{
	DefaultPawnClass = AUnrealFinalCharacter::StaticClass();
	HUDClass = AUnrealFinalHUD::StaticClass();
}

void AUnrealFinalGameMode::SetPlayerDefaults(APawn* PlayerPawn)
{
	Super::SetPlayerDefaults(PlayerPawn);
	if (AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(PlayerPawn))
	{
		Player->OnPlayerDied.AddUniqueDynamic(this, &AUnrealFinalGameMode::HandlePlayerDied);
	}
}

void AUnrealFinalGameMode::StartPlay()
{
	Super::StartPlay();
	GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>()->PlayGameplay();

	// BeginPlay has now read the destination map's maximum HP.
	float ArrivalHP = 0.0f;
	if (LexTryParseString(ArrivalHP, *UGameplayStatics::ParseOption(OptionsString, TEXT("DoorHP"))) && ArrivalHP > 0.0f)
	{
		if (AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
		{
			Player->SetCurrentHP(ArrivalHP);
			// A zero debt still means the player crossed the door in enhanced mode.
			int32 ArrivalDebt = 0;
			if (LexTryParseString(ArrivalDebt, *UGameplayStatics::ParseOption(OptionsString, TEXT("DoorDebt")))
				&& ArrivalDebt >= 0)
			{
				Player->RestoreEnhancedMode(ArrivalDebt);
			}
		}
	}
}

void AUnrealFinalGameMode::GoToLevel(const TSoftObjectPtr<UWorld>& Destination)
{
	const AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(UGameplayStatics::GetPlayerPawn(this, 0));
	if (bLeavingLevel || !Player || Player->GetCurrentHP() <= 0.0f)
	{
		return;
	}

	FString Map = Destination.ToSoftObjectPath().GetLongPackageName();
	if (Map.IsEmpty() || !GEngine || !GEngine->MakeSureMapNameIsValid(Map))
	{
		UE_LOG(LogTemp, Warning, TEXT("Door destination '%s' is unavailable."), *Map);
		return;
	}

	bLeavingLevel = true;
	FString Options = FString::Printf(TEXT("DoorHP=%.9g"), Player->GetCurrentHP());
	if (Player->IsEnhanced())
	{
		Options += FString::Printf(TEXT("?DoorDebt=%d"), Player->GetDebtPercent());
	}
	UGameplayStatics::OpenLevel(this, FName(*Map), true, Options);
}

void AUnrealFinalGameMode::WinGame()
{
	EndRun(true);
}

void AUnrealFinalGameMode::HandlePlayerDied()
{
	EndRun(false);
}

void AUnrealFinalGameMode::EndRun(bool bVictory)
{
	if (bLeavingLevel)
	{
		return;
	}
	bLeavingLevel = true;
	GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>()->FadeOut();
	if (AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		// Leave world time running for the camera, Jes and the spotlight.
		FreezeCombat(*GetWorld(), *Player, bVictory);
		APlayerController* Controller = Cast<APlayerController>(Player->GetController());
		if (AUnrealFinalHUD* HUD = Controller ? Controller->GetHUD<AUnrealFinalHUD>() : nullptr)
		{
			HUD->HideGameplayHUD();
		}
		const float Duration = Player->BeginEndSequence(bVictory);
		FTimerHandle CurtainTimer;
		GetWorldTimerManager().SetTimer(CurtainTimer,
			FTimerDelegate::CreateUObject(this, &AUnrealFinalGameMode::ShowResult, bVictory), Duration, false);
		return;
	}
	ShowResult(bVictory);
}

void AUnrealFinalGameMode::ShowResult(bool bVictory)
{
	APlayerController* Controller = UGameplayStatics::GetPlayerController(this, 0);
	if (AUnrealFinalHUD* HUD = Controller ? Controller->GetHUD<AUnrealFinalHUD>() : nullptr)
	{
		Controller->SetPause(true);
		HUD->ShowResult(bVictory);
	}
}

AMainMenuGameMode::AMainMenuGameMode()
{
	DefaultPawnClass = nullptr;
	SpectatorClass = nullptr;
	bStartPlayersAsSpectators = true;
	HUDClass = AUnrealFinalHUD::StaticClass();
}

void AMainMenuGameMode::StartPlay()
{
	Super::StartPlay();
	GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>()->PlayMenu();
}
