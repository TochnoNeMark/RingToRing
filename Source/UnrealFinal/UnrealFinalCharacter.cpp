#include "UnrealFinalCharacter.h"

#include "Animation/AnimSequence.h"
#include "Animation/AnimSingleNodeInstance.h"
#include "Animation/BlendSpace.h"
#include "BulletContactSubsystem.h"
#include "Camera/CameraComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "CharacterSpotlightComponent.h"
#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/LocalPlayer.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputAction.h"
#include "InputMappingContext.h"
#include "InputModifiers.h"
#include "Kismet/GameplayStatics.h"
#include "LevelDoor.h"
#include "ParryFlashComponent.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UnrealFinalBullet.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float ResultZoomDuration = 0.48f;
	// Seconds from the start of SW_DefeatStage in the final pose.
	constexpr float LightSwitch = 0.39f;
	constexpr float LightsOut = 0.53f;
	constexpr float CurtainCue = 0.605f;

	// Change stance halfway through the turn, before the camera settles.
	float AnimationDelay(bool bVictory)
	{
		return bVictory ? ResultZoomDuration * 0.5f : ResultZoomDuration;
	}

	// AS_Jes_Death lands on its back, with the pelvis 49 cm behind the capsule.
	float FallProgress(float Elapsed)
	{
		return FMath::SmoothStep(ResultZoomDuration + 0.20f, ResultZoomDuration + 1.14f, Elapsed);
	}
}

AUnrealFinalCharacter::AUnrealFinalCharacter()
{
	PrimaryActorTick.bCanEverTick = true;
	JumpMaxCount = 0;
	GetCapsuleComponent()->InitCapsuleSize(42.0f, 92.0f);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0, 0, -92), FRotator(0, -90, 0));
	GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	bUseControllerRotationYaw = false;

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bOrientRotationToMovement = true;
	Movement->RotationRate = FRotator(0, 500, 0);
	Movement->AirControl = 0.35f;
	Movement->MaxWalkSpeed = FPlayerMovementSettings{}.MoveSpeed;

	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(GetRootComponent());
	CameraBoom->SetAbsolute(false, true, false);
	CameraBoom->SetRelativeRotation(FRotator(-55.0f, -45.0f, 0.0f));
	CameraBoom->bUsePawnControlRotation = false;
	CameraBoom->TargetArmLength = 1450.0f;
	CameraBoom->bDoCollisionTest = false;
	CameraBoom->bEnableCameraLag = true;
	CameraBoom->CameraLagSpeed = 6.0f;
	CameraBoom->CameraLagMaxDistance = 100.0f;

	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;
	FollowCamera->SetFieldOfView(45.0f);

	CharacterSpotlight = CreateDefaultSubobject<UCharacterSpotlightComponent>(TEXT("CharacterSpotlight"));
	CharacterSpotlight->SetupAttachment(GetCapsuleComponent());

	ParryFlash = CreateDefaultSubobject<UParryFlashComponent>(TEXT("ParryFlash"));
	ParryFlash->SetupAttachment(GetCapsuleComponent());

	static const ConstructorHelpers::FObjectFinder<USoundWave> Parry(
		TEXT("/Game/Audio/SW_Parry.SW_Parry"));
	static const ConstructorHelpers::FObjectFinder<USoundWave> ParrySuccess(
		TEXT("/Game/Audio/SW_ParrySuccess.SW_ParrySuccess"));
	ParrySound = Parry.Object;
	ParrySuccessSound = ParrySuccess.Object;

	static const ConstructorHelpers::FClassFinder<AUnrealFinalBullet> RedClass(
		TEXT("/Game/Projectiles/Variants/BP_Bullet_Red"));
	static const ConstructorHelpers::FClassFinder<AUnrealFinalBullet> BlueClass(
		TEXT("/Game/Projectiles/Variants/BP_Bullet_Blue"));
	static const ConstructorHelpers::FClassFinder<AUnrealFinalBullet> WhiteClass(
		TEXT("/Game/Projectiles/Variants/BP_Bullet_White"));
	static const ConstructorHelpers::FClassFinder<AUnrealFinalBullet> BlackClass(
		TEXT("/Game/Projectiles/Variants/BP_Bullet_Black"));
	RedBullet = RedClass.Class;
	BlueBullet = BlueClass.Class;
	WhiteBullet = WhiteClass.Class;
	BlackBullet = BlackClass.Class;

	static const ConstructorHelpers::FObjectFinder<USkeletalMesh> Jes(
		TEXT("/Game/Characters/Jes/SKM_Jes.SKM_Jes"));
	GetMesh()->SetSkeletalMesh(Jes.Object);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Mask(
		TEXT("/Game/Characters/Jes/Mask/SM_JesterMask.SM_JesterMask"));
	JesterMask = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("JesterMask"));
	JesterMask->SetupAttachment(GetMesh(), TEXT("head"));
	JesterMask->SetStaticMesh(Mask.Object);
	JesterMask->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	JesterMask->SetGenerateOverlapEvents(false);
	JesterMask->SetCanEverAffectNavigation(false);
	JesterMask->SetVisibility(false);

	static const ConstructorHelpers::FObjectFinder<USoundWave> Laugh(
		TEXT("/Game/Audio/SW_ClownLaugh.SW_ClownLaugh"));
	ClownLaugh = CreateDefaultSubobject<UAudioComponent>(TEXT("ClownLaugh"));
	ClownLaugh->SetupAttachment(GetRootComponent());
	ClownLaugh->SetAutoActivate(false);
	ClownLaugh->bAllowSpatialization = false;
	ClownLaugh->SetSound(Laugh.Object);

	static const ConstructorHelpers::FObjectFinder<UAnimSequence> Death(
		TEXT("/Game/Characters/Jes/AS_Jes_Death.AS_Jes_Death"));
	DeathAnimation = Death.Object;
	static const ConstructorHelpers::FObjectFinder<UAnimSequence> Bow(
		TEXT("/Game/Characters/Jes/AS_Jes_Bow.AS_Jes_Bow"));
	BowAnimation = Bow.Object;
	static const ConstructorHelpers::FObjectFinder<USoundWave> DefeatStage(
		TEXT("/Game/Audio/SW_DefeatStage.SW_DefeatStage"));
	StageSound = DefeatStage.Object;

	static const ConstructorHelpers::FObjectFinder<UBlendSpace> BlendSpace(
		TEXT("/Game/Characters/Mannequins/Anims/Unarmed/BS_Idle_Walk_Run.BS_Idle_Walk_Run"));
	LocomotionBlendSpace = BlendSpace.Object;

	static const ConstructorHelpers::FObjectFinder<UDataTable> MovementTable(
		TEXT("/Game/GameplayData/PlayerMovement.PlayerMovement"));
	PlayerSettings = MovementTable.Object;
}

void AUnrealFinalCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (const FPlayerMovementSettings* Settings = PlayerSettings
		? PlayerSettings->FindRow<FPlayerMovementSettings>(TEXT("Default"), TEXT("Player settings"))
		: nullptr)
	{
		if (FMath::IsFinite(Settings->MoveSpeed) && Settings->MoveSpeed > 0.0f)
		{
			GetCharacterMovement()->MaxWalkSpeed = Settings->MoveSpeed;
		}
		if (FMath::IsFinite(Settings->SlowedMoveSpeed) && Settings->SlowedMoveSpeed >= 0.0f)
		{
			SlowedMoveSpeed = Settings->SlowedMoveSpeed;
		}
		if (FMath::IsFinite(Settings->MaxHP) && Settings->MaxHP > 0.0f)
		{
			MaxHP = Settings->MaxHP;
		}
		if (FMath::IsFinite(Settings->HitInvulnerabilityDuration) && Settings->HitInvulnerabilityDuration >= 0.0f)
		{
			HitInvulnerabilityDuration = Settings->HitInvulnerabilityDuration;
		}

		if (FMath::IsFinite(Settings->ParryTargetRadius) && Settings->ParryTargetRadius >= 0.0f)
		{
			ParryTargetRadius = Settings->ParryTargetRadius;
		}
		if (FMath::IsFinite(Settings->ParryCooldown) && Settings->ParryCooldown >= 0.0f)
		{
			ParryCooldown = Settings->ParryCooldown;
		}
		BaseSpotlightRadius = Settings->SpotlightRadius;
	}
	UpdateParryRadius();
	CurrentHP = MaxHP;
	OnTakeAnyDamage.AddUniqueDynamic(this, &AUnrealFinalCharacter::HandleDamage);

	if (LocomotionBlendSpace)
	{
		GetMesh()->PlayAnimation(LocomotionBlendSpace, true);
	}
}

void AUnrealFinalCharacter::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelModeHold();
	ResetParryHold();
	GetWorldTimerManager().ClearTimer(ParryTimer);
	GetWorldTimerManager().ClearTimer(ParryLightTimer);
	Super::EndPlay(EndPlayReason);
}

void AUnrealFinalCharacter::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (ResultStartTime.IsSet())
	{
		UpdateEndSequence(GetWorld()->GetTimeSeconds() - ResultStartTime.GetValue());
		return;
	}
	if (CurrentHP <= 0.0f)
	{
		return;
	}
	CheckModeHold();

	if (UAnimSingleNodeInstance* Animation = GetMesh()->GetSingleNodeInstance())
	{
		// BS_Idle_Walk_Run: X is direction, Y is 0 for idle, 300 for walk and 600 for run.
		const float MaxSpeed = GetCharacterMovement()->MaxWalkSpeed;
		const float Fraction = MaxSpeed > 0.0f ? FMath::Min(GetVelocity().Size2D() / MaxSpeed, 1.0) : 0.0f;
		const float GaitSpeed = WalkSpeedBeforeHold.IsSet() ? 300.0f : 600.0f;
		Animation->SetBlendSpacePosition(FVector(0.0f, Fraction * GaitSpeed, 0.0f));
	}
}

void AUnrealFinalCharacter::SetCurrentHP(float Health)
{
	if (!FMath::IsFinite(Health) || CurrentHP <= 0.0f || ResultStartTime.IsSet())
	{
		return;
	}

	CurrentHP = FMath::Clamp(Health, 0.0f, MaxHP);
	if (CurrentHP <= 0.0f)
	{
		OnPlayerDied.Broadcast();
	}
}

float AUnrealFinalCharacter::BeginEndSequence(bool bVictory)
{
	ResultStartTime = GetWorld()->GetTimeSeconds();
	bVictorySequence = bVictory;
	CancelModeHold();
	ResetParryHold();
	GetWorldTimerManager().ClearTimer(ParryTimer);
	DisableInput(Cast<APlayerController>(GetController()));
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	SetCanBeDamaged(false);

	const UAnimSequence* Animation = bVictory ? BowAnimation : DeathAnimation;
	StageSoundTime = AnimationDelay(bVictory) + (Animation ? Animation->GetPlayLength() : 0.0f);
	// Come to a standstill during the turn. On defeat, hold the hit pose instead.
	StartFacing = GetActorRotation();
	if (bVictory && GetMesh()->GetSingleNodeInstance())
	{
		GetMesh()->GetSingleNodeInstance()->SetBlendSpacePosition(FVector::ZeroVector);
	}
	GetMesh()->bPauseAnims = !bVictory;
	ParryFlash->SetComponentTickEnabled(false);
	ParryFlash->SetVisibility(false, true);
	if (GetWorldTimerManager().IsTimerActive(ParryLightTimer))
	{
		GetWorldTimerManager().ClearTimer(ParryLightTimer);
		RestoreSpotlightColor();
	}
	SavedSpotlightColor = CharacterSpotlight->LightColor;
	StageLightIntensity = CharacterSpotlight->Intensity;
	return StageSoundTime + CurtainCue;
}

void AUnrealFinalCharacter::UpdateEndSequence(float Elapsed)
{
	const float Zoom = FMath::SmoothStep(0.0f, ResultZoomDuration, Elapsed);
	if (bVictorySequence)
	{
		// Turn slightly off centre so the hand on the heart remains visible.
		const FRotator Audience(0.0, CameraBoom->GetTargetRotation().Yaw + 165.0, 0.0);
		SetActorRotation(FMath::Lerp(StartFacing, Audience, Zoom));
	}
	if (!bResultAnimationStarted && Elapsed >= AnimationDelay(bVictorySequence))
	{
		bResultAnimationStarted = true;
		if (UAnimSequence* Animation = bVictorySequence ? BowAnimation : DeathAnimation)
		{
			GetMesh()->bPauseAnims = false;
			GetMesh()->PlayAnimation(Animation, false);
		}
	}

	const float Cue = Elapsed - StageSoundTime;
	if (Cue >= 0.0f && !bStageSoundStarted)
	{
		bStageSoundStarted = true;
		UGameplayStatics::PlaySound2D(this, StageSound, 1.0f, 1.0f, Cue, nullptr, this, /*bIsUISound=*/true);
	}

	// Follow the torso, then switch the actual light off under the recorded click.
	const float Blackout = FMath::SmoothStep(LightSwitch, LightsOut, Cue);
	const float Height = CharacterSpotlight->GetRelativeLocation().Z;
	const float LightOffset = bVictorySequence ? 230.0f * Zoom : -49.0f * FallProgress(Elapsed);
	CharacterSpotlight->SetRelativeLocation(FVector(LightOffset, 0, Height));
	if (bVictorySequence)
	{
		// Aim the light back at Jes from the audience side, below the brim of her cap.
		const FVector Aim = GetActorLocation() - CharacterSpotlight->GetComponentLocation();
		CharacterSpotlight->SetWorldRotation(Aim.Rotation());
	}
	CharacterSpotlight->SetGroundFootprintRadius(FMath::Lerp(ParryRadius, 148.0f, Zoom),
		Height + GetCapsuleComponent()->GetScaledCapsuleHalfHeight());
	CharacterSpotlight->SetLightColor(FMath::Lerp(FLinearColor::FromSRGBColor(SavedSpotlightColor),
		FLinearColor::FromSRGBColor(bVictorySequence ? FColor(255, 220, 166) : FColor(255, 170, 223)), Zoom));
	const float Brightness = bVictorySequence ? FMath::Lerp(1.0f, 3.4f, Zoom) : 1.0f;
	CharacterSpotlight->SetIntensity(StageLightIntensity * Brightness * (1.0f - Blackout));
	if (Blackout >= 1.0f)
	{
		CharacterSpotlight->SetVisibility(false);
	}
	if (Blackout > 0.0f)
	{
		if (APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
		{
			Camera->SetManualCameraFade(0.91f * Blackout, FLinearColor::FromSRGBColor(FColor(8, 5, 16)), false);
		}
	}
}

void AUnrealFinalCharacter::FrameEndShot(FMinimalViewInfo& View, float Elapsed) const
{
	const float Zoom = FMath::SmoothStep(0.0f, ResultZoomDuration, Elapsed);
	// Keep the full performance in frame on wide displays.
	int32 Width = 0, Height = 0;
	if (const APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->GetViewportSize(Width, Height);
	}
	const float Aspect = Height > 0 ? float(Width) / Height : View.AspectRatio;
	const float WideScale = FMath::Max(1.0f, Aspect / (16.0f / 9.0f));
	if (bVictorySequence)
	{
		// Lower the camera on an arc around Jes, keeping the focus on her as she bows.
		const FVector StartFocus = View.Location + View.Rotation.Vector() * CameraBoom->TargetArmLength;
		const FVector Focus = FMath::Lerp(StartFocus, GetActorLocation(), Zoom);
		View.Rotation.Pitch = FMath::Lerp(View.Rotation.Pitch, -21.0, Zoom);
		View.Location = Focus - View.Rotation.Vector() * FMath::Lerp(CameraBoom->TargetArmLength, 515.0f * WideScale, Zoom);
	}
	else
	{
		const float Fall = FallProgress(Elapsed);
		const FVector Focus = GetActorLocation() - (GetActorForwardVector() * 49.0 + FVector::UpVector * 77.0) * Fall;
		const float Distance = FMath::Lerp(630.0f, 565.0f, Fall) * WideScale;
		View.Location = FMath::Lerp(View.Location, Focus - View.Rotation.Vector() * Distance, Zoom);
	}
	View.PostProcessSettings.bOverride_VignetteIntensity = true;
	View.PostProcessSettings.VignetteIntensity = FMath::Lerp(0.4f, 1.0f, Zoom);
	View.PostProcessSettings.bOverride_MotionBlurAmount = true;
	View.PostProcessSettings.MotionBlurAmount = 0.0f;
}

bool AUnrealFinalCharacter::ShouldTakeDamage(float Damage, const FDamageEvent& DamageEvent,
	AController* EventInstigator, AActor* DamageCauser) const
{
	if (LastBulletHitTime.IsSet() && GetWorld()->GetTimeSeconds() - LastBulletHitTime.GetValue() < HitInvulnerabilityDuration)
	{
		return false;
	}

	const AUnrealFinalBullet* Bullet = Cast<AUnrealFinalBullet>(DamageCauser);
	return Bullet && Bullet->GetDamageTarget() == EBulletDamageTarget::Player
		&& CurrentHP > 0.0f && FMath::IsFinite(Damage) && Damage > 0.0f
		&& Super::ShouldTakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
}

void AUnrealFinalCharacter::HandleDamage(AActor*, float Damage, const UDamageType*, AController*, AActor*)
{
	LastBulletHitTime = GetWorld()->GetTimeSeconds();
	const float TotalDamage = Damage + GetDebtHP();
	DebtPercent = 0;
	SetCurrentHP(CurrentHP - TotalDamage);
}

float AUnrealFinalCharacter::GetHitFlashAlpha() const
{
	if (!LastBulletHitTime.IsSet())
	{
		return 0.0f;
	}

	constexpr double HitFlashDuration = 0.28;
	const double Elapsed = GetWorld()->GetTimeSeconds() - LastBulletHitTime.GetValue();
	return 1.0 - FMath::SmoothStep(0.0, HitFlashDuration, Elapsed);
}

void AUnrealFinalCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime, OutResult);
	if (ResultStartTime.IsSet())
	{
		FrameEndShot(OutResult, GetWorld()->GetTimeSeconds() - ResultStartTime.GetValue());
		return;
	}
	if (!LastBulletHitTime.IsSet())
	{
		return;
	}

	// Shake the final view in camera space, leaving the spring arm and movement axes untouched.
	constexpr double ShakeDuration = 0.18;
	const double Elapsed = GetWorld()->GetTimeSeconds() - LastBulletHitTime.GetValue();
	if (Elapsed < ShakeDuration)
	{
		const double Fade = 1.0 - Elapsed / ShakeDuration;
		const double Side = 5.0 * FMath::Sin(UE_TWO_PI * 11.0 * Elapsed);
		const double Up = 3.125 * FMath::Sin(UE_TWO_PI * 16.0 * Elapsed);
		OutResult.Location += OutResult.Rotation.RotateVector(FVector(0.0, Side, Up) * Fade);
	}
}

void AUnrealFinalCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

	UEnhancedInputComponent* Input = Cast<UEnhancedInputComponent>(PlayerInputComponent);
	const APlayerController* PlayerController = Cast<APlayerController>(GetController());
	if (!Input || !PlayerController)
	{
		return;
	}

	UEnhancedInputLocalPlayerSubsystem* Subsystem =
		ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(PlayerController->GetLocalPlayer());
	if (!Subsystem)
	{
		return;
	}

	MovementMapping = NewObject<UInputMappingContext>(this);
	UInputAction* MoveAction = NewObject<UInputAction>(MovementMapping);
	MoveAction->ValueType = EInputActionValueType::Axis2D;
	MoveAction->AccumulationBehavior = EInputActionAccumulationBehavior::Cumulative;

	UInputModifierNegate* Negate = NewObject<UInputModifierNegate>(MovementMapping);
	UInputModifierSwizzleAxis* ToYAxis = NewObject<UInputModifierSwizzleAxis>(MovementMapping);
	ToYAxis->Order = EInputAxisSwizzle::YXZ;

	MovementMapping->MapKey(MoveAction, EKeys::D);
	MovementMapping->MapKey(MoveAction, EKeys::A).Modifiers.Add(Negate);
	MovementMapping->MapKey(MoveAction, EKeys::W).Modifiers.Add(ToYAxis);
	MovementMapping->MapKey(MoveAction, EKeys::S).Modifiers = {Negate, ToYAxis};

	Input->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AUnrealFinalCharacter::Move);

	UInputAction* DoorAction = NewObject<UInputAction>(MovementMapping);
	DoorAction->ValueType = EInputActionValueType::Boolean;
	MovementMapping->MapKey(DoorAction, EKeys::E);
	Input->BindAction(DoorAction, ETriggerEvent::Started, this, &AUnrealFinalCharacter::UseDoor);

	UInputAction* ParryAction = NewObject<UInputAction>(MovementMapping);
	ParryAction->ValueType = EInputActionValueType::Boolean;
	MovementMapping->MapKey(ParryAction, EKeys::LeftMouseButton);
	Input->BindAction(ParryAction, ETriggerEvent::Started, this, &AUnrealFinalCharacter::PressParry);
	Input->BindAction(ParryAction, ETriggerEvent::Completed, this, &AUnrealFinalCharacter::ReleaseParry);
	Input->BindAction(ParryAction, ETriggerEvent::Canceled, this, &AUnrealFinalCharacter::ResetParryHold);

	UInputAction* ModeAction = NewObject<UInputAction>(MovementMapping);
	ModeAction->ValueType = EInputActionValueType::Boolean;
	MovementMapping->MapKey(ModeAction, EKeys::RightMouseButton);
	Input->BindAction(ModeAction, ETriggerEvent::Started, this, &AUnrealFinalCharacter::BeginModeHold);
	Input->BindAction(ModeAction, ETriggerEvent::Completed, this, &AUnrealFinalCharacter::ReleaseModeHold);
	Input->BindAction(ModeAction, ETriggerEvent::Canceled, this, &AUnrealFinalCharacter::CancelModeHold);

	InputSubsystem = Subsystem;
	FModifyContextOptions Options;
	Options.bIgnoreAllPressedKeysUntilRelease = true;
	Subsystem->AddMappingContext(MovementMapping, 0, Options);
}

void AUnrealFinalCharacter::DestroyPlayerInputComponent()
{
	CancelModeHold();
	ResetParryHold();
	if (UEnhancedInputLocalPlayerSubsystem* Subsystem = InputSubsystem.Get())
	{
		Subsystem->RemoveMappingContext(MovementMapping);
	}
	InputSubsystem.Reset();
	MovementMapping = nullptr;

	Super::DestroyPlayerInputComponent();
}

void AUnrealFinalCharacter::Move(const FInputActionValue& Value)
{
	const FVector2D Direction = Value.Get<FVector2D>().GetClampedToMaxSize(1.0f);
	const FRotator CameraYaw(0.0f, CameraBoom->GetTargetRotation().Yaw, 0.0f);
	const FRotationMatrix Axes(CameraYaw);
	AddMovementInput(Axes.GetUnitAxis(EAxis::X), Direction.Y);
	AddMovementInput(Axes.GetUnitAxis(EAxis::Y), Direction.X);
}

ALevelDoor* AUnrealFinalCharacter::FindNearbyDoor() const
{
	if (CurrentHP <= 0.0f || ResultStartTime.IsSet())
	{
		return nullptr;
	}

	TArray<AActor*> Candidates;
	GetCapsuleComponent()->GetOverlappingActors(Candidates, ALevelDoor::StaticClass());
	ALevelDoor* Nearest = nullptr;
	for (AActor* Candidate : Candidates)
	{
		ALevelDoor* Door = CastChecked<ALevelDoor>(Candidate);
		if (Door->IsAvailable() && (!Nearest || GetSquaredDistanceTo(Door) < GetSquaredDistanceTo(Nearest)))
		{
			Nearest = Door;
		}
	}
	return Nearest;
}

void AUnrealFinalCharacter::UseDoor()
{
	if (ALevelDoor* Door = FindNearbyDoor())
	{
		Door->Interact(*this);
	}
}

void AUnrealFinalCharacter::PressParry()
{
	if (CurrentHP <= 0.0f || ResultStartTime.IsSet() || !HasAuthority() || GetWorldTimerManager().IsTimerActive(ParryTimer)
		|| GetWorldTimerManager().IsTimerActive(ParryHoldTimer) || bBlueParryHeld)
	{
		return;
	}

	if (ParryBullets(EParryPhase::Red) && BlueBullet)
	{
		constexpr float HoldThreshold = 0.15f;
		GetWorldTimerManager().SetTimer(ParryHoldTimer, this, &AUnrealFinalCharacter::BeginBlueParryHold, HoldThreshold, false);
	}
	else
	{
		StartParryCooldown();
	}
}

void AUnrealFinalCharacter::BeginBlueParryHold()
{
	bBlueParryHeld = true;
	UpdateHoldSpeed();
}

void AUnrealFinalCharacter::ReleaseParry()
{
	if (GetWorldTimerManager().IsTimerActive(ParryHoldTimer))
	{
		// A tap keeps the original red parry cooldown, measured from the press.
		const float Elapsed = GetWorldTimerManager().GetTimerElapsed(ParryHoldTimer);
		ResetParryHold();
		StartParryCooldown(Elapsed);
		return;
	}
	if (!bBlueParryHeld)
	{
		return;
	}

	ResetParryHold();
	ParryBullets(EParryPhase::Blue);
	StartParryCooldown();
}

void AUnrealFinalCharacter::ResetParryHold()
{
	GetWorldTimerManager().ClearTimer(ParryHoldTimer);
	bBlueParryHeld = false;
	UpdateHoldSpeed();
}

void AUnrealFinalCharacter::BeginModeHold()
{
	if (HasAuthority() && CurrentHP > 0.0f && !ResultStartTime.IsSet())
	{
		ModeHoldStart = GetWorld()->GetTimeSeconds();
		UpdateHoldSpeed();
	}
}

void AUnrealFinalCharacter::ReleaseModeHold()
{
	// Input can be released on the frame that reaches the threshold, before Tick.
	CheckModeHold();
	CancelModeHold();
}

void AUnrealFinalCharacter::CancelModeHold()
{
	ModeHoldStart.Reset();
	UpdateHoldSpeed();
}

void AUnrealFinalCharacter::CheckModeHold()
{
	// Whole percentage points keep the 10% thresholds exact even for fractional HP.
	const int32 RequiredSeconds = 1 + DebtPercent / 10;
	if (!ModeHoldStart.IsSet() || GetWorld()->GetTimeSeconds() - *ModeHoldStart < RequiredSeconds)
	{
		return;
	}

	CancelModeHold();
	if (bEnhanced)
	{
		bEnhanced = false;
		JesterMask->SetVisibility(false);
		DebtPercent = 0;
		UpdateParryRadius();
		return;
	}

	RestoreEnhancedMode(10);
	// A door restores the mask silently. Only a completed mode hold starts the laugh.
	ClownLaugh->Play();
	// Nose's waiting volleys are visible before they register for movement and contacts.
	for (AUnrealFinalBullet* Bullet : TActorRange<AUnrealFinalBullet>(GetWorld()))
	{
		if (Bullet->GetDamageTarget() == EBulletDamageTarget::Player && !Bullet->IsRingBullet())
		{
			Bullet->Destroy();
		}
	}
}

void AUnrealFinalCharacter::RestoreEnhancedMode(int32 SavedDebtPercent)
{
	bEnhanced = true;
	JesterMask->SetVisibility(true);
	DebtPercent = FMath::Max(0, SavedDebtPercent);
	UpdateParryRadius();
}

void AUnrealFinalCharacter::UpdateParryRadius()
{
	const UCapsuleComponent* Capsule = GetCapsuleComponent();
	const double FeetHeight = Capsule->GetComponentLocation().Z - Capsule->GetScaledCapsuleHalfHeight();
	const float SpotlightHeight = CharacterSpotlight->GetComponentLocation().Z - FeetHeight;
	const float Radius = bEnhanced ? BaseSpotlightRadius * 2.0f : BaseSpotlightRadius;
	ParryRadius = CharacterSpotlight->SetGroundFootprintRadius(Radius, SpotlightHeight);
}

void AUnrealFinalCharacter::UpdateHoldSpeed()
{
	const bool bSlow = bBlueParryHeld || ModeHoldStart.IsSet();
	if (bSlow && !WalkSpeedBeforeHold.IsSet())
	{
		UCharacterMovementComponent* Movement = GetCharacterMovement();
		WalkSpeedBeforeHold = Movement->MaxWalkSpeed;
		Movement->MaxWalkSpeed = SlowedMoveSpeed;
		Movement->Velocity = Movement->Velocity.GetClampedToMaxSize2D(SlowedMoveSpeed);
	}
	else if (!bSlow && WalkSpeedBeforeHold.IsSet())
	{
		GetCharacterMovement()->MaxWalkSpeed = WalkSpeedBeforeHold.GetValue();
		WalkSpeedBeforeHold.Reset();
	}
}

bool AUnrealFinalCharacter::ParryBullets(EParryPhase Phase)
{
	const bool bBlueParry = Phase == EParryPhase::Blue;
	// A second pulse may arrive before the first one has faded.
	if (!GetWorldTimerManager().IsTimerActive(ParryLightTimer))
	{
		SavedSpotlightColor = CharacterSpotlight->LightColor;
	}
	CharacterSpotlight->SetLightFColor(bBlueParry ? FColor::Blue : FColor::Red);
	GetWorldTimerManager().SetTimer(ParryLightTimer, this, &AUnrealFinalCharacter::RestoreSpotlightColor, 0.18f, false);
	UGameplayStatics::PlaySound2D(this, ParrySound, 1.0f, 1.0f, 0.0f, nullptr, this, /*bIsUISound=*/false);

	UBulletContactSubsystem* Contacts = GetWorld()->GetSubsystem<UBulletContactSubsystem>();
	if (!Contacts)
	{
		return false;
	}
	const TSubclassOf<AUnrealFinalBullet> IncomingClasses[] = {
		RedBullet,
		bBlueParry ? BlueBullet.Get() : nullptr,
		bEnhanced ? WhiteBullet.Get() : nullptr
	};
	const int32 Count = Contacts->ParryBullets(*this, IncomingClasses, BlackBullet, ParryRadius, ParryTargetRadius);
	if (Count > 0)
	{
		UGameplayStatics::PlaySound2D(this, ParrySuccessSound, 1.0f, 1.0f, 0.0f, nullptr, this, /*bIsUISound=*/false);
	}
	if (bEnhanced)
	{
		DebtPercent += Count;
	}
	return Count > 0;
}

void AUnrealFinalCharacter::StartParryCooldown(float Elapsed)
{
	const float Remaining = ParryCooldown - Elapsed;
	if (Remaining > 0.0f)
	{
		GetWorldTimerManager().SetTimer(ParryTimer, ParryFlash.Get(), &UParryFlashComponent::PlayFlash, Remaining, false);
	}
	else
	{
		ParryFlash->PlayFlash();
	}
}

void AUnrealFinalCharacter::RestoreSpotlightColor()
{
	CharacterSpotlight->SetLightFColor(SavedSpotlightColor);
}
