#include "RunScreen.h"

#include "BackgroundMusicSubsystem.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Brushes/SlateNoResource.h"
#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameInstance.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Sound/SoundWave.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SSlider.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	constexpr float OpeningDuration = 1.05f;
	constexpr float LiftDuration = 0.4f;
	constexpr float ButtonStart = 1.54f;
	constexpr float ButtonDuration = 0.32f;
	constexpr float ResultIntro = ButtonStart + ButtonDuration;
	constexpr float ResultReturnTime = ResultIntro + 4.0f;
	const FLinearColor PaperInk = FLinearColor::FromSRGBColor(FColor(32, 20, 37));
	const FLinearColor PaperGold = FLinearColor::FromSRGBColor(FColor(250, 204, 107));
	const FLinearColor Ivory = FLinearColor::FromSRGBColor(FColor(255, 239, 196));
	const FLinearColor Stitch = FLinearColor::FromSRGBColor(FColor(63, 36, 73));

	// Both paper buttons and the settings panel use the same ink, edge and stitching.
	struct FStagePaper
	{
		static void Paint(const FGeometry& Geometry, FSlateWindowElementList& Out, int32 Layer,
			const FLinearColor& Tint, const FLinearColor& Fill, bool bSecondary, bool bPanel = false)
		{
			static const FVector2f ButtonCorners[] = {
				{-241, -45}, {-112, -51}, {229, -48}, {253, -3},
				{233, 47}, {104, 51}, {-234, 47}, {-254, 4}
			};
			static const FVector2f PanelCorners[] = {
				{-480, -175}, {-132, -180}, {485, -176}, {514, -128},
				{508, 145}, {475, 178}, {-486, 174}, {-515, 124}
			};
			const FVector2f Center = FVector2f(Geometry.GetLocalSize()) * 0.5f;
			const FPaintGeometry Canvas = Geometry.ToPaintGeometry();
			const FVector2f Extent = bPanel ? FVector2f(530, 192) : FVector2f(266, 68);
			const FVector2f Inset = bPanel ? FVector2f(0.974f, 0.924f) : FVector2f(0.963f, 0.824f);
			const FColor Color = (Fill * Tint).ToFColorSRGB();
			TArray<FSlateVertex> Vertices;
			TArray<FVector2f> Outline, Shadow, Stitches;
			for (const FVector2f& Corner : (bPanel ? PanelCorners : ButtonCorners))
			{
				const FVector2f Point = Corner * Center / Extent;
				Outline.Add(Center + Point);
				Shadow.Add(Center + Point + FVector2f(3, 10));
				Stitches.Add(Center + Point * Inset);
				Vertices.Add(FSlateVertex::Make(Geometry.GetAccumulatedRenderTransform(),
					Center + Point, FVector2f(0.5f), Color));
			}
			Outline.Add(FVector2f(Outline[0]));
			Shadow.Add(FVector2f(Shadow[0]));
			Stitches.Add(FVector2f(Stitches[0]));
			constexpr ESlateDrawEffect Effect = ESlateDrawEffect::None;
			FSlateDrawElement::MakeLines(Out, Layer, Canvas, MoveTemp(Shadow), Effect, PaperInk * Tint, true, 12);
			FSlateDrawElement::MakeLines(Out, Layer + 1, Canvas, TArray<FVector2f>(Outline), Effect, PaperInk * Tint, true, 14);
			FSlateDrawElement::MakeLines(Out, Layer + 2, Canvas, MoveTemp(Outline), Effect, (bSecondary ? PaperGold : Ivory) * Tint, true, 6);
			static const TArray<SlateIndex> Indices = {0,1,2, 0,2,3, 0,3,4, 0,4,5, 0,5,6, 0,6,7};
			const FSlateBrush* White = FCoreStyle::Get().GetBrush("WhiteBrush");
			const auto Handle = FSlateApplication::Get().GetRenderer()->GetResourceHandle(*White);
			FSlateDrawElement::MakeCustomVerts(Out, Layer + 3, Handle, Vertices, Indices, nullptr, 0, 0);
			FSlateDrawElement::MakeDashedLines(Out, Layer + 4, Canvas, MoveTemp(Stitches), Effect, (bSecondary ? Ivory : Stitch) * Tint, 2.4f, 9.0f);
		}
	};

	class SStageButton final : public SButton
	{
		bool bSecondary = false;

	public:
		void Construct(const FArguments& Args, bool bInSecondary)
		{
			bSecondary = bInSecondary;
			SButton::Construct(Args);
		}

		virtual const FSlateBrush* GetFocusBrush() const override { return nullptr; }

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
			FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& InStyle, bool bParentEnabled) const override
		{
			const FLinearColor Base = bSecondary ? Stitch : PaperGold;
			const bool bActive = IsHovered() || HasUserFocus(0) == EFocusCause::Navigation;
			const FLinearColor Fill = IsPressed() ? Base * 0.8f :
				(bActive ? FMath::Lerp(Base, Ivory, bSecondary ? 0.09f : 0.42f) : Base);
			FStagePaper::Paint(Geometry, Out, Layer, InStyle.GetColorAndOpacityTint(), Fill, bSecondary);
			return SButton::OnPaint(Args, Geometry, Cull, Out, Layer + 5, InStyle, bParentEnabled);
		}
	};

	class SStagePanel final : public SBorder
	{
	public:
		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
			FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& InStyle, bool bParentEnabled) const override
		{
			FStagePaper::Paint(Geometry, Out, Layer, InStyle.GetColorAndOpacityTint(), Stitch, true, true);
			return SBorder::OnPaint(Args, Geometry, Cull, Out, Layer + 5, InStyle, bParentEnabled);
		}
	};

	class SStageSlider final : public SSlider
	{
	public:
		virtual const FSlateBrush* GetFocusBrush() const override { return nullptr; }

		virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override
		{
			// A fast drag can end before Slate has delivered its last mouse move.
			if (Event.GetEffectingButton() == EKeys::LeftMouseButton && !IsLocked() &&
				HasMouseCaptureByUser(Event.GetUserIndex(), Event.GetPointerIndex()))
			{
				CommitValue(PositionToValue(Geometry, Event.GetScreenSpacePosition()));
			}
			return SSlider::OnMouseButtonUp(Geometry, Event);
		}

		virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& Cull,
			FSlateWindowElementList& Out, int32 Layer, const FWidgetStyle& InStyle, bool bParentEnabled) const override
		{
			const FLinearColor Tint = InStyle.GetColorAndOpacityTint();
			const bool bActive = IsHovered() || HasKeyboardFocus() || HasMouseCapture();
			const FVector2f Size(Geometry.GetLocalSize());
			// Match SSlider's indented hit area at both ends of the track.
			const float Pad = GetThumbImage()->ImageSize.X;
			const float Length = Size.X - 2 * Pad;
			const float Filled = GetNormalizedValue() * Length;
			const float Y = Size.Y * 0.5f;
			const FLinearColor Accent = bActive ? Ivory : PaperGold;
			static const FSlateRoundedBoxBrush Rail(PaperInk, 10.0f, PaperGold, 2.0f);
			static const FSlateRoundedBoxBrush Bar(FLinearColor::White, 5.0f);
			FSlateDrawElement::MakeBox(Out, Layer, Geometry.ToPaintGeometry(FVector2f(Length + 18, 20),
				FSlateLayoutTransform(FVector2f(Pad - 9, Y - 10))), &Rail, ESlateDrawEffect::None, Rail.GetTint(InStyle) * Tint);
			if (Filled > 0.0f)
			{
				FSlateDrawElement::MakeBox(Out, Layer + 1, Geometry.ToPaintGeometry(FVector2f(Filled + 5, 10),
					FSlateLayoutTransform(FVector2f(Pad - 5, Y - 5))), &Bar, ESlateDrawEffect::None, Accent * Tint);
			}
			const auto Diamond = [&](float Side, const FLinearColor& Color)
			{
				const FVector2f Origin(Pad + Filled - Side * 0.5f, Y - Side * 0.5f);
				FSlateDrawElement::MakeRotatedBox(Out, ++Layer,
					Geometry.ToPaintGeometry(FVector2f(Side, Side), FSlateLayoutTransform(Origin)),
					FCoreStyle::Get().GetBrush("WhiteBrush"), ESlateDrawEffect::None, UE_PI * 0.25f,
					TOptional<FVector2f>(), FSlateDrawElement::RelativeToElement, Color * Tint);
			};
			++Layer;
			Diamond(bActive ? 36 : 32, PaperInk);
			Diamond(bActive ? 29 : 25, Accent);
			Diamond(14, Stitch);
			Diamond(7, PaperGold);
			return Layer;
		}
	};

	TSharedRef<SButton> StageButton(const TCHAR* Label, bool bSecondary, float Angle, FOnClicked Action)
	{
		return SNew(SStageButton, bSecondary).ButtonStyle(FCoreStyle::Get(), "NoBorder")
			.HAlign(HAlign_Center).VAlign(VAlign_Center)
			.RenderTransformPivot(FVector2D(0.5, 0.5))
			.RenderTransform(FSlateRenderTransform(FQuat2f(FMath::DegreesToRadians(Angle))))
			.OnClicked(Action)
			[
				SNew(STextBlock).Text(FText::FromString(Label))
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), bSecondary ? 28 : 32))
				.ColorAndOpacity(bSecondary ? Ivory : PaperInk)
			];
	}

	TSharedRef<SWidget> KeyHint(const TCHAR* Key, const TCHAR* Action)
	{
		static const FSlateRoundedBoxBrush Keycap = []
		{
			FSlateRoundedBoxBrush Brush(PaperInk, 7.0f, PaperGold, 2.0f);
			Brush.OutlineSettings.bUseBrushTransparency = true;
			return Brush;
		}();
		return SNew(SHorizontalBox)
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
			[
				SNew(SBorder).BorderImage(&Keycap).Padding(12, 4)
				[
					SNew(STextBlock).Text(FText::FromString(Key)).ColorAndOpacity(PaperGold)
					.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 21))
				]
			]
			+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center).Padding(12, 0, 0, 0)
			[
				SNew(STextBlock).Text(FText::FromString(Action)).ColorAndOpacity(Ivory)
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 22))
				.ShadowOffset(FVector2D(2, 3)).ShadowColorAndOpacity(PaperInk)
			];
	}
}

URunScreen::URunScreen(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Left(TEXT("/Game/UI/MI_Curtain_L.MI_Curtain_L"));
	static ConstructorHelpers::FObjectFinder<UMaterialInterface> Right(TEXT("/Game/UI/MI_Curtain_R.MI_Curtain_R"));
	static ConstructorHelpers::FObjectFinder<UTexture2D> Title(TEXT("/Game/UI/T_RingToRing.T_RingToRing"));
	static ConstructorHelpers::FObjectFinder<USoundWave> Parry(TEXT("/Game/Audio/SW_Parry.SW_Parry"));
	EffectPreview = Parry.Object;
	LeftCurtain.SetResourceObject(Left.Object);
	RightCurtain.SetResourceObject(Right.Object);
	TitleSign.SetResourceObject(Title.Object);
}

void URunScreen::Show(ERunScreen InScreen, UUserWidget* InResultWidget)
{
	Screen = InScreen;
	ResultWidget = InResultWidget;
	if (Screen == ERunScreen::Opening && (!LeftCurtain.GetResourceObject() || !RightCurtain.GetResourceObject()))
	{
		return;
	}

	StartTime = (Screen == ERunScreen::Opening || Screen == ERunScreen::MainMenu)
		? -1.0 : GetWorld()->GetRealTimeSeconds();
	// The full viewport is already laid out on the first frame of a new map.
	AddToViewport(100);
	if (!IsInViewport())
	{
		return;
	}
	if (Screen == ERunScreen::MainMenu)
	{
		UpdateMenu(0.0f);
		FocusPrimary();
		return;
	}
	APlayerController* Controller = GetOwningPlayer();
	Controller->bShowMouseCursor = false;
	Controller->SetInputMode(FInputModeUIOnly().SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

void URunScreen::FocusPrimary()
{
	APlayerController* Controller = GetOwningPlayer();
	Controller->bShowMouseCursor = true;
	Controller->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(Primary)
		.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
}

TSharedRef<SWidget> URunScreen::RebuildWidget()
{
	// WBP_Defeat starts closing automatically on Construct. The menu and opening
	// use the same material instances independently, without firing its end events.
	TSharedRef<SOverlay> Stage = SNew(SOverlay);
	if (ResultWidget)
	{
		ResultWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
		Stage->AddSlot()[ ResultWidget->TakeWidget() ];
	}
	else
	{
		Stage->AddSlot()[ SAssignNew(LeftPanel, SImage).Image(&LeftCurtain) ];
		Stage->AddSlot()[ SAssignNew(RightPanel, SImage).Image(&RightCurtain) ];
	}
	if (Screen == ERunScreen::MainMenu)
	{
		Stage->AddSlot()[ BuildMenu() ];
	}
	else if (Screen != ERunScreen::Opening)
	{
		Stage->AddSlot()[ BuildResultScreen() ];
	}

	return SNew(SOverlay)
		+ SOverlay::Slot()
		[
			SNew(SImage).Image(FCoreStyle::Get().GetBrush("WhiteBrush"))
			.ColorAndOpacity_Lambda([this]
			{
				// Mask the letterbox bars only while the stage is closed.
				FLinearColor Shade = FLinearColor::FromSRGBColor(FColor(8, 5, 16));
				if (Screen == ERunScreen::Opening && StartTime >= 0.0)
				{
					Shade.A = 1.0f - FMath::SmoothStep(0.0f, 0.13f, OpeningTime);
				}
				else if (ResultWidget)
				{
					Shade.A = FMath::SmoothStep(0.92f, 1.05f, ResultReturnTime - ReturnDelay);
				}
				return FSlateColor(Shade);
			})
		]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFit).HAlign(HAlign_Center).VAlign(VAlign_Center)
			[
				SNew(SBox).WidthOverride(1920).HeightOverride(1080)
				.Clipping(EWidgetClipping::ClipToBounds)[ Stage ]
			]
		];
}

TSharedRef<SWidget> URunScreen::BuildPrimary(const TCHAR* Label)
{
	Primary = StageButton(Label, false, -0.8f, FOnClicked::CreateLambda([this]
	{
		ContinueGame();
		return FReply::Handled();
	}));
	return SNew(SBox).WidthOverride(532).HeightOverride(136)[ Primary.ToSharedRef() ];
}

TSharedRef<SWidget> URunScreen::BuildMenu()
{
	if (TitleSign.GetResourceObject())
	{
		Sign = SNew(SBox).WidthOverride(1400).HeightOverride(680)[ SNew(SImage).Image(&TitleSign) ];
	}
	else
	{
		Sign = SNew(STextBlock).Text(FText::FromString(TEXT("Ring to Ring")))
			.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 110)).ColorAndOpacity(Ivory);
	}

	SettingsButton = StageButton(TEXT("Настройки звука"), true, 0.7f,
		FOnClicked::CreateUObject(this, &URunScreen::ShowAudioSettings, true));
	MenuButtons = SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center)
		[
			BuildPrimary(TEXT("Начать игру"))
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 0)
		[
			SNew(SBox).WidthOverride(478).HeightOverride(114)[ SettingsButton.ToSharedRef() ]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 8, 0, 0)
		[
			SNew(SBox).WidthOverride(384).HeightOverride(114)
			[
				StageButton(TEXT("Выход"), true, -0.6f, FOnClicked::CreateLambda([this]
				{
					if (!bLiftingSign)
					{
						UKismetSystemLibrary::QuitGame(this, GetOwningPlayer(), EQuitPreference::Quit, false);
					}
					return FReply::Handled();
				}))
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 62, 0, 0)
		[
			SNew(SHorizontalBox).Visibility(EVisibility::HitTestInvisible)
			+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("WASD"), TEXT("Движение")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(44, 0)[ KeyHint(TEXT("ЛКМ"), TEXT("Парирование")) ]
			+ SHorizontalBox::Slot().AutoWidth().Padding(0, 0, 44, 0)[ KeyHint(TEXT("ПКМ"), TEXT("Усиление")) ]
			+ SHorizontalBox::Slot().AutoWidth()[ KeyHint(TEXT("E"), TEXT("Дверь")) ]
		];

	AudioSettings = BuildAudioSettings();
	AudioSettings->SetVisibility(EVisibility::Collapsed);
	MenuControls = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center)[ MenuButtons.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Center)[ AudioSettings.ToSharedRef() ];

	return SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top)
			.Padding(0, TitleSign.GetResourceObject() ? -204 : 242, 0, 0)[ Sign.ToSharedRef() ]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 496, 0, 0)
		[ MenuControls.ToSharedRef() ];
}

TSharedRef<SWidget> URunScreen::BuildAudioSettings()
{
	return SNew(SVerticalBox)
		+ SVerticalBox::Slot().AutoHeight()
		[
			SNew(SBox).WidthOverride(1060).HeightOverride(384)
			[
				SNew(SStagePanel).BorderImage(FCoreStyle::Get().GetBrush("NoBrush"))
				.Padding(88, 0).VAlign(VAlign_Center)
				[
					SNew(SVerticalBox)
					+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 0, 0, 9)
					[
						SNew(STextBlock).Text(FText::FromString(TEXT("Громкость")))
						.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 34)).ColorAndOpacity(PaperGold)
						.ShadowOffset(FVector2D(2, 4)).ShadowColorAndOpacity(PaperInk)
					]
					+ SVerticalBox::Slot().AutoHeight()[ BuildVolumeRow(TEXT("Общая"), EVolumeChannel::Master) ]
					+ SVerticalBox::Slot().AutoHeight()[ BuildVolumeRow(TEXT("Музыка"), EVolumeChannel::Music) ]
					+ SVerticalBox::Slot().AutoHeight()[ BuildVolumeRow(TEXT("Звуки"), EVolumeChannel::Effects) ]
				]
			]
		]
		+ SVerticalBox::Slot().AutoHeight().HAlign(HAlign_Center).Padding(0, 14, 0, 0)
		[
			SNew(SBox).WidthOverride(384).HeightOverride(114)
			[
				StageButton(TEXT("Назад"), false, -0.8f,
					FOnClicked::CreateUObject(this, &URunScreen::ShowAudioSettings, false))
			]
		];
}

TSharedRef<SWidget> URunScreen::BuildVolumeRow(const TCHAR* Label, EVolumeChannel Channel)
{
	static const FSlateNoResource Thumb(FVector2f(26, 52));
	static const FSliderStyle Style = FSliderStyle().SetNormalThumbImage(Thumb)
		.SetHoveredThumbImage(Thumb).SetDisabledThumbImage(Thumb);
	const auto* Audio = GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>();
	TSharedRef<SStageSlider> Slider = SNew(SStageSlider).Style(&Style)
		.MaxValue(100.0f).StepSize(1.0f).MouseUsesStep(true).RequiresControllerLock(false)
		.PreventThrottling(true).Value(Audio->GetVolume(Channel))
		.OnValueChanged_Lambda([this, Channel](float Value)
		{
			GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>()->SetVolume(Channel, FMath::RoundToInt(Value));
			if (Channel == EVolumeChannel::Effects)
			{
				// Play one sample when dragging or repeated key presses settle.
				GetWorld()->GetTimerManager().SetTimer(PreviewTimer, this, &URunScreen::PreviewEffect, 0.2f);
			}
		});
	if (Channel == EVolumeChannel::Master)
	{
		MasterSlider = Slider;
	}

	return SNew(SBox).HeightOverride(72)
	[
		SNew(SHorizontalBox)
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(190)
			[
				SNew(STextBlock).Text(FText::FromString(Label)).ColorAndOpacity(Ivory)
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 27))
			]
		]
		+ SHorizontalBox::Slot().FillWidth(1)[ Slider ]
		+ SHorizontalBox::Slot().AutoWidth().VAlign(VAlign_Center)
		[
			SNew(SBox).WidthOverride(132).HAlign(HAlign_Right)
			[
				SNew(STextBlock).ColorAndOpacity(PaperGold).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 26))
				.Text_Lambda([Slider] { return FText::FromString(FString::Printf(
					TEXT("%d%%"), FMath::RoundToInt(Slider->GetValue()))); })
			]
		]
	];
}

void URunScreen::PreviewEffect()
{
	UGameplayStatics::PlaySound2D(this, EffectPreview);
}

FReply URunScreen::ShowAudioSettings(bool bShow)
{
	if (bLiftingSign)
	{
		return FReply::Handled();
	}
	MenuButtons->SetVisibility(bShow ? EVisibility::Collapsed : EVisibility::Visible);
	AudioSettings->SetVisibility(bShow ? EVisibility::Visible : EVisibility::Collapsed);
	if (!bShow)
	{
		GetWorld()->GetTimerManager().ClearTimer(PreviewTimer);
		GetGameInstance()->GetSubsystem<UBackgroundMusicSubsystem>()->SaveVolumes();
	}
	return FReply::Handled().ReleaseMouseCapture().SetUserFocus(
		(bShow ? MasterSlider : SettingsButton).ToSharedRef(), EFocusCause::Navigation);
}

FReply URunScreen::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	if (AudioSettings && AudioSettings->GetVisibility().IsVisible() &&
		(InKeyEvent.GetKey() == EKeys::Escape || InKeyEvent.GetKey() == EKeys::Gamepad_FaceButton_Right))
	{
		return ShowAudioSettings(false);
	}
	return Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

TSharedRef<SWidget> URunScreen::BuildResultScreen()
{
	TSharedRef<SOverlay> Controls = SNew(SOverlay)
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 583, 0, 0)
		[
			BuildPrimary(TEXT("В главное меню"))
		]
		+ SOverlay::Slot().HAlign(HAlign_Center).VAlign(VAlign_Center).Padding(0, 227, 0, 0)
		[
			SAssignNew(Countdown, STextBlock).Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 23))
			.ColorAndOpacity(Ivory).ShadowOffset(FVector2D(2, 3)).ShadowColorAndOpacity(PaperInk)
			.RenderOpacity(0.0f).Visibility(EVisibility::HitTestInvisible)
			.Text_Lambda([this] { return FText::FromString(FString::Printf(
				TEXT("Возврат через %d с"), FMath::Clamp(FMath::CeilToInt(ReturnDelay), 1, 4))); })
		];
	Primary->SetVisibility(EVisibility::Hidden);
	if (!ResultWidget)
	{
		Controls->AddSlot().HAlign(HAlign_Center).VAlign(VAlign_Top).Padding(0, 325, 0, 0)
		[
			SNew(STextBlock).Text(FText::FromString(Screen == ERunScreen::Victory ? TEXT("ПОБЕДА") : TEXT("ПОРАЖЕНИЕ")))
			.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 90)).ColorAndOpacity(Ivory)
		];
	}
	return Controls;
}

void URunScreen::UpdateMenu(float Time)
{
	if (bLiftingSign)
	{
		const float Lift = FMath::SmoothStep(0.0f, LiftDuration, Time);
		Sign->SetRenderTransform(FSlateRenderTransform(FVector2f(0, FMath::Lerp(SignOffset, -510.0f, Lift))));
		MenuControls->SetRenderOpacity(FMath::Min(MenuControls->GetRenderOpacity(),
			1.0f - FMath::SmoothStep(0.0f, 0.19f, Time)));
		if (Time >= LiftDuration)
		{
			// Keep the closed curtains on screen through the last frame before travel.
			bTravelRequested = true;
			// Skip the engine's loading redraw after it removes the old world's widgets.
			UGameplayStatics::OpenLevel(this, TEXT("/Game/ThirdPerson/L_RingToRing"), true,
				FString(OpeningOption) + TEXT("?quiet"));
		}
		return;
	}

	// Let the ropes catch the falling sign, then settle it above the buttons.
	if (Time >= 1.6f)
	{
		SignOffset = 0.0f;
		Sign->SetRenderTransform(FSlateRenderTransform());
		MenuControls->SetRenderOpacity(1.0f);
		return;
	}
	const float Drop = FMath::SmoothStep(0.0f, 0.42f, Time);
	const float Bounce = FMath::Max(Time - 0.42f, 0.0f);
	SignOffset = -510.0f * (1.0f - Drop) + 32.0f * FMath::Sin(Bounce * 20.0f) * FMath::Exp(-6.5f * Bounce);
	Sign->SetRenderTransform(FSlateRenderTransform(FVector2f(0, SignOffset)));
	MenuControls->SetRenderOpacity(FMath::SmoothStep(0.23f, 0.52f, Time));
}

void URunScreen::UpdateOpening()
{
	UWorld* World = GetWorld();
	APlayerController* Controller = GetOwningPlayer();
	if (StartTime < 0.0)
	{
		// Let the first world update position the camera before pausing combat.
		if (World->GetTimeSeconds() <= 0.0)
		{
			return;
		}
		StartTime = World->GetRealTimeSeconds();
		bPausedForOpening = Controller->SetPause(true);
	}

	// Reverse the two cubic tracks of Anim_CloseCurtains (21 frames at 20 fps).
	OpeningTime = World->GetRealTimeSeconds() - StartTime;
	const float Right = FMath::SmoothStep(0.05f, 1.0f, OpeningTime);
	const float Left = FMath::SmoothStep(0.10f, OpeningDuration, OpeningTime);
	RightPanel->SetRenderTransform(FSlateRenderTransform(FVector2f(981.0f * Right, 0)));
	LeftPanel->SetRenderTransform(FSlateRenderTransform(FVector2f(-981.0f * Left, 0)));
	if (OpeningTime >= OpeningDuration)
	{
		if (bPausedForOpening)
		{
			Controller->SetPause(false);
		}
		UWidgetBlueprintLibrary::SetInputMode_GameOnly(Controller, true);
		RemoveFromParent();
	}
}

void URunScreen::UpdateResultControls(float Time)
{
	if (Time <= ButtonStart)
	{
		return;
	}
	const float Phase = (Time - ButtonStart) / ButtonDuration;
	const float Scale = Phase <= 1.0f ? FMath::SmoothStep(0.0f, 1.0f, Phase) :
		1.0f + 0.085f * FMath::Sin((Phase - 1.0f) * 7.0f) * FMath::Exp(-3.4f * (Phase - 1.0f));
	Primary->SetRenderTransform(FSlateRenderTransform(
		Concatenate(FScale2f(FMath::Max(Scale, 0.001f)), FQuat2f(FMath::DegreesToRadians(-0.8f)))));
	if (Primary->GetVisibility() == EVisibility::Hidden)
	{
		Primary->SetVisibility(EVisibility::Visible);
		FocusPrimary();
	}
	Countdown->SetRenderOpacity(FMath::SmoothStep(ResultIntro - 0.10f, ResultIntro + 0.06f, Time));
}

void URunScreen::NativeTick(const FGeometry& MyGeometry, float InDeltaTime)
{
	Super::NativeTick(MyGeometry, InDeltaTime);
	// Real time continues while gameplay is paused.
	if (bTravelRequested)
	{
		return;
	}
	if (Screen == ERunScreen::Opening)
	{
		UpdateOpening();
		return;
	}
	if (StartTime < 0.0)
	{
		StartTime = GetWorld()->GetRealTimeSeconds();
	}
	const float Time = GetWorld()->GetRealTimeSeconds() - StartTime;
	if (Screen == ERunScreen::MainMenu)
	{
		UpdateMenu(Time);
		return;
	}

	ReturnDelay = ResultReturnTime - Time;
	UpdateResultControls(Time);
	if (ReturnDelay <= 0.0f)
	{
		ContinueGame();
	}
}

void URunScreen::ContinueGame()
{
	if (bTravelRequested || bLiftingSign || Screen == ERunScreen::Opening ||
		(AudioSettings && AudioSettings->GetVisibility().IsVisible()))
	{
		return;
	}
	if (Screen == ERunScreen::MainMenu)
	{
		bLiftingSign = true;
		StartTime = GetWorld()->GetRealTimeSeconds();
		GetOwningPlayer()->bShowMouseCursor = false;
		MenuControls->SetVisibility(EVisibility::HitTestInvisible);
		return;
	}
	bTravelRequested = true;
	UGameplayStatics::OpenLevel(this, TEXT("/Game/L_MainMenu"), true, TEXT("quiet"));
}

void URunScreen::ReleaseSlateResources(bool bReleaseChildren)
{
	Super::ReleaseSlateResources(bReleaseChildren);
	LeftPanel.Reset();
	RightPanel.Reset();
	Sign.Reset();
	MenuControls.Reset();
	MenuButtons.Reset();
	AudioSettings.Reset();
	SettingsButton.Reset();
	MasterSlider.Reset();
	Primary.Reset();
	Countdown.Reset();
}
