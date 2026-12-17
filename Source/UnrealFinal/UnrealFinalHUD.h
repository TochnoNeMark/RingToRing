#pragma once

#include "GameFramework/HUD.h"
#include "UnrealFinalHUD.generated.h"

class UTexture2D;
class UUserWidget;
enum class ERunScreen : uint8;

UCLASS()
class UNREALFINAL_API AUnrealFinalHUD : public AHUD
{
	GENERATED_BODY()

public:
	AUnrealFinalHUD();
	void HideGameplayHUD();
	void ShowResult(bool bVictory);

protected:
	virtual void BeginPlay() override;
	virtual void DrawHUD() override;

private:
	void ShowScreen(ERunScreen Screen);
	void AddDebtDisplay();

	UFUNCTION()
	float GetSafeHealthPercent() const;

	UPROPERTY(Transient)
	TObjectPtr<UTexture2D> HitFlashMask;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> HealthBar;

	UPROPERTY()
	TSubclassOf<UUserWidget> HealthBarClass;

	UPROPERTY()
	TSubclassOf<UUserWidget> ResultWidgetClass;

	UPROPERTY()
	TObjectPtr<UTexture2D> VictorySign;
};
