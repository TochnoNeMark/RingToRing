#include "UnrealFinalHUD.h"

#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "CanvasItem.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/Font.h"
#include "Engine/Texture2D.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "LevelDoor.h"
#include "RunScreen.h"
#include "UnrealFinalCharacter.h"
#include "UnrealFinalGameMode.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UTexture2D* CreateHitFlashMask()
	{
		// Blend the four edges into brighter corners, leaving the play area transparent.
		constexpr int32 Size = 128;
		auto Edge = [](int32 Pixel, float Width)
		{
			const float Distance = FMath::Min(Pixel, Size - 1 - Pixel) / float(Size - 1);
			return FMath::Square(FMath::Max(0.0f, 1.0f - Distance / Width));
		};

		TArray64<uint8> Pixels;
		Pixels.Reserve(Size * Size * 4);
		for (int32 Y = 0; Y < Size; ++Y)
		{
			for (int32 X = 0; X < Size; ++X)
			{
				const float Alpha = 0.5f * (Edge(X, 0.14f) + Edge(Y, 0.23f));
				Pixels.Append({255, 255, 255, static_cast<uint8>(FMath::RoundToInt(255.0f * Alpha))});
			}
		}
		return UTexture2D::CreateTransient(Size, Size, PF_B8G8R8A8, NAME_None, Pixels);
	}
}

AUnrealFinalHUD::AUnrealFinalHUD()
{
	static const ConstructorHelpers::FClassFinder<UUserWidget> HealthBarAsset(TEXT("/Game/UI/HelthsBar"));
	HealthBarClass = HealthBarAsset.Class;
	static const ConstructorHelpers::FClassFinder<UUserWidget> ResultAsset(TEXT("/Game/UI/WBP_Defeat"));
	ResultWidgetClass = ResultAsset.Class;
	static const ConstructorHelpers::FObjectFinder<UTexture2D> VictoryAsset(TEXT("/Game/UI/T_VictorySign.T_VictorySign"));
	VictorySign = VictoryAsset.Object;
}

void AUnrealFinalHUD::BeginPlay()
{
	Super::BeginPlay();

	APlayerController* Controller = GetOwningPlayerController();
	if (!Controller || !Controller->IsLocalController())
	{
		return;
	}
	if (GetWorld()->GetAuthGameMode<AMainMenuGameMode>())
	{
		ShowScreen(ERunScreen::MainMenu);
		return;
	}

	Controller->bShowMouseCursor = false;
	UWidgetBlueprintLibrary::SetInputMode_GameOnly(Controller, true);
	HitFlashMask = CreateHitFlashMask();
	if (HealthBarClass)
	{
		HealthBar = CreateWidget<UUserWidget>(Controller, HealthBarClass);
		if (HealthBar)
		{
			AddDebtDisplay();
			HealthBar->AddToPlayerScreen();
		}
	}
	if (GetWorld()->URL.HasOption(URunScreen::OpeningOption))
	{
		// Only a new run from the menu opens the curtain. Keep the HUD underneath it.
		if (URunScreen* Opening = CreateWidget<URunScreen>(Controller, URunScreen::StaticClass()))
		{
			Opening->Show(ERunScreen::Opening);
		}
	}
}

void AUnrealFinalHUD::AddDebtDisplay()
{
	UProgressBar* Health = Cast<UProgressBar>(HealthBar->GetWidgetFromName(TEXT("ProgressBar_0")));
	UCanvasPanelSlot* Slot = Health ? Cast<UCanvasPanelSlot>(Health->Slot) : nullptr;
	UCanvasPanel* Panel = Health ? Cast<UCanvasPanel>(Health->GetParent()) : nullptr;
	if (!Slot || !Panel)
	{
		return;
	}

	// Keep the widget's full HP binding. Cover the safe part with its original blue fill.
	UProgressBar* SafeHealth = HealthBar->WidgetTree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(), TEXT("SafeHealth"));
	FProgressBarStyle Style = Health->GetWidgetStyle();
	Style.BackgroundImage.DrawAs = ESlateBrushDrawType::NoDrawType;
	SafeHealth->SetWidgetStyle(Style);
	SafeHealth->SetFillColorAndOpacity(Health->GetFillColorAndOpacity());
	SafeHealth->SetBarFillType(Health->GetBarFillType());
	SafeHealth->SetBarFillStyle(Health->GetBarFillStyle());
	SafeHealth->SetBorderPadding(Health->GetBorderPadding());
	SafeHealth->SetVisibility(ESlateVisibility::HitTestInvisible);
	SafeHealth->PercentDelegate.BindDynamic(this, &AUnrealFinalHUD::GetSafeHealthPercent);
	UCanvasPanelSlot* SafeSlot = Panel->AddChildToCanvas(SafeHealth);
	SafeSlot->SetLayout(Slot->GetLayout());
	SafeSlot->SetZOrder(Slot->GetZOrder() + 1);
	Health->SetFillColorAndOpacity(FLinearColor(1.0f, 0.28f, 0.035f));
}

float AUnrealFinalHUD::GetSafeHealthPercent() const
{
	const AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(GetOwningPawn());
	return Player ? FMath::Max(0.0f, Player->GetCurrentHP() - Player->GetDebtHP()) / Player->GetMaxHP() : 0.0f;
}

void AUnrealFinalHUD::HideGameplayHUD()
{
	bShowHUD = false;
	if (HealthBar)
	{
		HealthBar->RemoveFromParent();
		HealthBar = nullptr;
	}
}

void AUnrealFinalHUD::ShowResult(bool bVictory)
{
	HideGameplayHUD();
	ShowScreen(bVictory ? ERunScreen::Victory : ERunScreen::Defeat);
}

void AUnrealFinalHUD::ShowScreen(ERunScreen Screen)
{
	bShowHUD = false;
	URunScreen* Widget = CreateWidget<URunScreen>(PlayerOwner, URunScreen::StaticClass());
	UUserWidget* Stage = Screen != ERunScreen::MainMenu && ResultWidgetClass
		? CreateWidget<UUserWidget>(PlayerOwner, ResultWidgetClass) : nullptr;
	if (Stage && Screen == ERunScreen::Victory)
	{
		// Keep the original animation bindings and change only this instance's sign.
		UImage* Sign = Cast<UImage>(Stage->GetWidgetFromName(TEXT("IMG_Defeat")));
		if (Sign && VictorySign)
		{
			Sign->SetBrushFromTexture(VictorySign);
		}
		else
		{
			// Fall back to the text result rather than showing the wrong outcome.
			Stage = nullptr;
		}
	}
	Widget->Show(Screen, Stage);
}

void AUnrealFinalHUD::DrawHUD()
{
	Super::DrawHUD();
	const AUnrealFinalCharacter* Player = Cast<AUnrealFinalCharacter>(GetOwningPawn());
	if (!Player || !Canvas)
	{
		return;
	}

	const float Flash = Player->GetHitFlashAlpha();
	if (Flash > 0.0f && HitFlashMask)
	{
		DrawTexture(HitFlashMask, 0, 0, Canvas->ClipX, Canvas->ClipY, 0, 0, 1, 1,
			FLinearColor(1.0f, 0.005f, 0.01f, 0.8f * Flash));
	}

	const ALevelDoor* Door = Player->FindNearbyDoor();
	if (!Door || !GEngine || !PlayerOwner)
	{
		return;
	}

	FVector2D Center;
	// Anchor the prompt on the panel, below the sign and the health bar.
	const FVector Panel = Door->GetActorTransform().TransformPosition(FVector(0, 0, 115));
	if (!PlayerOwner->ProjectWorldLocationToScreen(Panel, Center, true))
	{
		return;
	}

	const float Size = FMath::Clamp(Canvas->ClipY * 0.065f, 30.0f, 84.0f);
	const float Half = Size * 0.5f;
	Center.Y = FMath::Max(Center.Y, Canvas->ClipY * 0.12 + Half);
	const FLinearColor Accent = Door->IsA<AVictoryDoor>() ? FLinearColor(1.0f, 0.64f, 0.14f)
		: FLinearColor(0.24f, 0.75f, 1.0f);
	DrawRect(Accent, Center.X - Half, Center.Y - Half, Size, Size);
	DrawRect(FLinearColor(0.008f, 0.015f, 0.036f), Center.X - Half + 2, Center.Y - Half + 2, Size - 4, Size - 4);
	FSlateFontInfo Font = GEngine->GetMediumFont()->GetLegacySlateFontInfo();
	Font.Size = FMath::RoundToFloat(Size * 0.51f);
	FCanvasTextItem Key(Center, FText::FromString(TEXT("E")), Font, FLinearColor::White);
	Key.bCentreX = Key.bCentreY = true;
	Canvas->DrawItem(Key);
}
