#pragma once

#include "Blueprint/UserWidget.h"
#include "RunScreen.generated.h"

enum class EVolumeChannel : uint8;

enum class ERunScreen : uint8
{
	MainMenu,
	Opening,
	Victory,
	Defeat
};

UCLASS()
class URunScreen : public UUserWidget
{
	GENERATED_BODY()

public:
	URunScreen(const FObjectInitializer& ObjectInitializer);
	static constexpr const TCHAR* OpeningOption = TEXT("OpenCurtains");

	void Show(ERunScreen InScreen, UUserWidget* InResultWidget = nullptr);

	UFUNCTION(BlueprintCallable, Category = "Menu")
	void ContinueGame();

protected:
	virtual TSharedRef<SWidget> RebuildWidget() override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent) override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
	virtual void ReleaseSlateResources(bool bReleaseChildren) override;

private:
	TSharedRef<SWidget> BuildMenu();
	TSharedRef<SWidget> BuildAudioSettings();
	TSharedRef<SWidget> BuildVolumeRow(const TCHAR* Label, EVolumeChannel Channel);
	FReply ShowAudioSettings(bool bShow);
	void PreviewEffect();
	TSharedRef<SWidget> BuildResultScreen();
	TSharedRef<SWidget> BuildPrimary(const TCHAR* Label);
	void FocusPrimary();
	void UpdateMenu(float Time);
	void UpdateOpening();
	void UpdateResultControls(float Time);

	UPROPERTY()
	FSlateBrush LeftCurtain;

	UPROPERTY()
	FSlateBrush RightCurtain;

	UPROPERTY()
	FSlateBrush TitleSign;

	UPROPERTY(Transient)
	TObjectPtr<UUserWidget> ResultWidget;

	UPROPERTY()
	TObjectPtr<class USoundWave> EffectPreview;

	FTimerHandle PreviewTimer;
	ERunScreen Screen = ERunScreen::MainMenu;
	double StartTime = 0.0;
	float OpeningTime = 0.0f;
	float SignOffset = 0.0f;
	float ReturnDelay = 4.0f;
	bool bTravelRequested = false;
	bool bLiftingSign = false;
	bool bPausedForOpening = false;
	TSharedPtr<class SImage> LeftPanel;
	TSharedPtr<class SImage> RightPanel;
	TSharedPtr<SWidget> Sign;
	TSharedPtr<SWidget> MenuControls;
	TSharedPtr<SWidget> MenuButtons;
	TSharedPtr<SWidget> AudioSettings;
	TSharedPtr<SWidget> SettingsButton;
	TSharedPtr<SWidget> MasterSlider;
	TSharedPtr<class SButton> Primary;
	TSharedPtr<class STextBlock> Countdown;
};
