#include "UnrealFinalTurret.h"

#include "Components/AudioComponent.h"
#include "Components/CapsuleComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "RoomManager.h"
#include "Sound/SoundWave.h"
#include "TimerManager.h"
#include "UnrealFinalBullet.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	bool IsPositive(float Value)
	{
		return FMath::IsFinite(Value) && Value > 0.0f;
	}
}

AUnrealFinalTurret::AUnrealFinalTurret()
{
	BaseMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("BaseMesh"));
	SetRootComponent(BaseMesh);
	BaseMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	BaseMesh->SetCanEverAffectNavigation(false);

	UCapsuleComponent* Body = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Body"));
	Body->SetupAttachment(BaseMesh);
	Body->InitCapsuleSize(44.0f, 59.0f);
	Body->SetRelativeLocation(FVector(0, 0, 59));
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetGenerateOverlapEvents(false);

	HeadMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("HeadMesh"));
	HeadMesh->SetupAttachment(BaseMesh);
	HeadMesh->SetRelativeLocation(FVector(0, 0, 84));
	HeadMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	HeadMesh->SetCanEverAffectNavigation(false);

	ShotOrigin = CreateDefaultSubobject<USceneComponent>(TEXT("ShotOrigin"));
	ShotOrigin->SetupAttachment(HeadMesh);
	ShotOrigin->SetRelativeLocation(FVector(55, 0, 0));

	AttackAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("AttackAudio"));
	AttackAudio->SetupAttachment(HeadMesh);
	AttackAudio->SetAutoActivate(false);
	static const ConstructorHelpers::FObjectFinder<USoundWave> Attack(
		TEXT("/Game/Audio/SW_TurretAttack.SW_TurretAttack"));
	static const ConstructorHelpers::FObjectFinder<USoundWave> MouthAttack(
		TEXT("/Game/Audio/SW_MouthAttack.SW_MouthAttack"));
	AttackAudio->SetSound(Attack.Object);
	MouthAttackSound = MouthAttack.Object;

	UPointLightComponent* Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("Glow"));
	Glow->SetupAttachment(BaseMesh);
	Glow->SetRelativeLocation(FVector(0, 0, 110));
	Glow->SetLightColor(FLinearColor(1.0f, 0.48f, 0.15f));
	Glow->SetIntensity(260.0f);
	Glow->SetAttenuationRadius(190.0f);
	Glow->SetCastShadows(false);
}

void AUnrealFinalTurret::BeginPlay()
{
	Super::BeginPlay();
	bSettingsLoaded = HasAuthority() && LoadSettings();
	ApplyRoomState();
}

void AUnrealFinalTurret::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetActiveRoom(nullptr);
	bSettingsLoaded = false;
	Super::EndPlay(EndPlayReason);
}

void AUnrealFinalTurret::SetActiveRoom(ARoomManager* Room)
{
	if (ActiveRoom == Room)
	{
		return;
	}

	// The room can begin play before its turrets.
	ActiveRoom = Room;
	if (bSettingsLoaded)
	{
		ApplyRoomState();
	}
}

void AUnrealFinalTurret::ApplyRoomState()
{
	const bool bActive = bSettingsLoaded && IsValid(ActiveRoom);
	SetLightsEnabled(bActive);
	bWaitingForEyeEntry = bActive && TurretType == ETurretType::Eye && IsPositive(EyeEntryDelay);
	if (bActive)
	{
		ScheduleShot(bWaitingForEyeEntry ? EyeEntryDelay : 0.0f);
		return;
	}

	GetWorldTimerManager().ClearTimer(ShotTimer);
	AttackAudio->Stop();
	ShotsFired = 0;
	NoseBurstBullet = nullptr;
	MouthFireStart.Reset();
	RingBullets.Reset();

	// Both spawn paths set this turret as Owner. Destroy removes the bullet
	// from Children, including Nose shots that haven't launched yet.
	for (int32 Index = Children.Num() - 1; Index >= 0; --Index)
	{
		if (AUnrealFinalBullet* Bullet = Cast<AUnrealFinalBullet>(Children[Index]))
		{
			Bullet->Destroy();
		}
	}
}

bool AUnrealFinalTurret::LoadSettings()
{
	// Several turrets can start their first attack on the same frame.
	if (TurretType != ETurretType::Mouth)
	{
		AttackAudio->SetVolumeMultiplier(0.5f);
	}

	if (TurretType == ETurretType::Eye)
	{
		const FEyeSettings* Row = EyeSettings.GetRow<FEyeSettings>(TEXT("Eye settings"));
		if (!BlueBullet || !Row || !IsPositive(Row->RingRadius) || !IsPositive(Row->AttackPeriod))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s needs a blue bullet and positive Eye radius and cooldown."), *GetName());
			return false;
		}
		RingRadius = Row->RingRadius;
		AttackPeriod = Row->AttackPeriod;
		return true;
	}

	if (TurretType == ETurretType::Mouth)
	{
		const FMouthSettings* Row = MouthSettings.GetRow<FMouthSettings>(TEXT("Mouth settings"));
		if (!WhiteBullet || !Row || !IsPositive(Row->AttackDuration) || Row->BulletsPerSecond <= 0
			|| !FMath::IsFinite(Row->AimDuration) || Row->AimDuration < 0.0f
			|| !FMath::IsFinite(Row->AttackCooldown) || Row->AttackCooldown < 0.0f)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s needs a white bullet and valid Mouth settings."), *GetName());
			return false;
		}
		Mouth = *Row;
		AttackAudio->SetSound(MouthAttackSound);
		return true;
	}

	if (!RedBullet || !BlueBullet || !WhiteBullet)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s needs all three bullet classes."), *GetName());
		return false;
	}

	if (TurretType == ETurretType::Foot)
	{
		const FFootSettings* Row = FootSettings.GetRow<FFootSettings>(TEXT("Foot settings"));
		if (!Row || !IsPositive(Row->RingRadius) || !IsPositive(Row->AttackPeriod)
			|| !FMath::IsFinite(Row->CenterDistance) || Row->CenterDistance < 0.0f)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s needs a positive Foot radius and period, and a nonnegative center distance."), *GetName());
			return false;
		}
		RingRadius = Row->RingRadius;
		CenterDistance = Row->CenterDistance;
		AttackPeriod = Row->AttackPeriod;
		return true;
	}

	if (TurretType == ETurretType::Nose)
	{
		const FNoseSettings* Row = NoseSettings.GetRow<FNoseSettings>(TEXT("Nose settings"));
		if (!Row || !IsPositive(Row->AttackPeriod) || !IsPositive(Row->ShotInterval))
		{
			UE_LOG(LogTemp, Warning, TEXT("%s needs a positive Nose attack period and shot interval."), *GetName());
			return false;
		}
		AttackPeriod = Row->AttackPeriod;
		Settings.MinBullets = Row->MinBullets;
		Settings.MaxBullets = Row->MaxBullets;
		Settings.ShotInterval = Row->ShotInterval;
		Settings.RedChance = Row->RedChance;
		Settings.BlueChance = Row->BlueChance;
		Settings.WhiteChance = Row->WhiteChance;
	}
	else
	{
		const FTurretSettings* Row = TurretSettings.GetRow<FTurretSettings>(TEXT("Hand settings"));
		if (!Row)
		{
			UE_LOG(LogTemp, Warning, TEXT("%s needs a Hand settings row."), *GetName());
			return false;
		}
		Settings = *Row;
	}
	Settings.MinBullets = FMath::Max(1, Settings.MinBullets);
	Settings.MaxBullets = FMath::Max(Settings.MinBullets, Settings.MaxBullets);
	Settings.SpreadAngle = FMath::Clamp(Settings.SpreadAngle, 0.0f, 360.0f);
	Settings.RedChance = FMath::Clamp(Settings.RedChance, 0, 100);
	Settings.BlueChance = FMath::Clamp(Settings.BlueChance, 0, 100);
	Settings.WhiteChance = FMath::Clamp(Settings.WhiteChance, 0, 100);
	if (Settings.RedChance + Settings.BlueChance + Settings.WhiteChance == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s has no enabled bullet colors."), *GetName());
		return false;
	}

	return true;
}

void AUnrealFinalTurret::ScheduleShot(float Delay)
{
	if (Delay > 0.0f)
	{
		GetWorldTimerManager().SetTimer(ShotTimer, this, &AUnrealFinalTurret::FireShot, Delay, false);
	}
	else
	{
		ShotTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AUnrealFinalTurret::FireShot);
	}
}

TSubclassOf<AUnrealFinalBullet> AUnrealFinalTurret::PickBulletClass() const
{
	const int32 RedAndBlue = Settings.RedChance + Settings.BlueChance;
	const int32 Roll = FMath::RandRange(1, RedAndBlue + Settings.WhiteChance);
	if (Roll <= Settings.RedChance)
	{
		return RedBullet;
	}
	return Roll <= RedAndBlue ? BlueBullet : WhiteBullet;
}

void AUnrealFinalTurret::FireShot()
{
	const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
	if (!IsValid(Player) || Player->IsActorBeingDestroyed())
	{
		MouthFireStart.Reset();
		if (NoseBurstBullet)
		{
			FinishNoseBurst();
		}
		else
		{
			ScheduleShot(0.1f);
		}
		return;
	}

	const FVector Target = Player->GetActorLocation();
	const bool bFixedAim = TurretType == ETurretType::Mouth && bFixedMouthDirection;
	const FVector Facing = bFixedAim
		? GetActorForwardVector().GetSafeNormal2D()
		: (Target - HeadMesh->GetComponentLocation()).GetSafeNormal2D();
	if (!Facing.IsNearlyZero())
	{
		HeadMesh->SetWorldRotation(Facing.Rotation());
	}
	if (TurretType == ETurretType::Foot)
	{
		AttackAudio->Play();
		SpawnFootRing(Target);
		ScheduleShot(AttackPeriod);
		return;
	}
	if (TurretType == ETurretType::Eye)
	{
		// The capsule may still straddle the doorway when the entry delay expires.
		if (bWaitingForEyeEntry && !ActiveRoom->ContainsBullet(Target, RingRadius))
		{
			ScheduleShot(0.1f);
			return;
		}
		bWaitingForEyeEntry = false;
		SpawnEyeRing(Target);
		return;
	}
	if (Facing.IsNearlyZero())
	{
		MouthFireStart.Reset();
		ScheduleShot(0.1f);
		return;
	}
	if (TurretType == ETurretType::Mouth)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		if (!MouthFireStart.IsSet())
		{
			MouthFireStart = Now + Mouth.AimDuration;
		}
		if (Now < MouthFireStart.GetValue())
		{
			// Only a tracking Mouth needs to update its aim during the charge.
			ScheduleShot(bFixedAim ? static_cast<float>(MouthFireStart.GetValue() - Now) : 0.0f);
			return;
		}

		MouthDirection = Facing;
		MouthRowsFired = 0;
		// The voice loops for custom attack lengths. Skip any time lost to a late frame.
		const float Elapsed = static_cast<float>(Now - MouthFireStart.GetValue());
		if (Elapsed < Mouth.AttackDuration)
		{
			AttackAudio->Play(Elapsed);
			AttackAudio->StopDelayed(Mouth.AttackDuration - Elapsed);
		}
		FireMouthRows();
		return;
	}
	const FVector Origin = ShotOrigin->GetComponentLocation();
	if (TurretType == ETurretType::Nose)
	{
		FireNoseShot(Origin, Facing);
		return;
	}

	FVector Direction = (Target - Origin).GetSafeNormal2D();
	if (Direction.IsNearlyZero())
	{
		Direction = Facing;
	}

	if (ShotsFired == 0)
	{
		BurstSize = FMath::RandRange(Settings.MinBullets, Settings.MaxBullets);
	}
	if ((ShotsFired + 1) % 3 != 0)
	{
		const float HalfAngle = Settings.SpreadAngle * 0.5f;
		Direction = Direction.RotateAngleAxis(FMath::FRandRange(-HalfAngle, HalfAngle), FVector::UpVector);
	}

	if (!SpawnBullet(PickBulletClass(), Origin, Direction))
	{
		ScheduleShot(0.1f);
		return;
	}

	if (ShotsFired == 0)
	{
		AttackAudio->Play();
	}
	++ShotsFired;
	if (ShotsFired == BurstSize)
	{
		ShotsFired = 0;
		ScheduleShot(Settings.AttackCooldown);
	}
	else
	{
		ScheduleShot(Settings.ShotInterval);
	}
}

void AUnrealFinalTurret::FireMouthRows()
{
	constexpr int32 RowSize = 4;
	constexpr double Spacing = 16.0;
	const double Start = MouthFireStart.GetValue();
	const double Now = GetWorld()->GetTimeSeconds();
	const double RowInterval = double(RowSize) / Mouth.BulletsPerSecond;
	const int32 RowCount = FMath::CeilToInt(Mouth.AttackDuration * Mouth.BulletsPerSecond / RowSize);
	const FVector Origin = ShotOrigin->GetComponentLocation();
	const FVector Right = FVector::CrossProduct(FVector::UpVector, MouthDirection);

	// Anchor every row to the same start time, including rows due during a long frame.
	while (MouthRowsFired < RowCount)
	{
		const double ShotTime = Start + MouthRowsFired * RowInterval;
		if (ShotTime > Now)
		{
			break;
		}
		for (int32 Index = 0; Index < RowSize; ++Index)
		{
			const double Offset = (Index - (RowSize - 1) * 0.5) * Spacing;
			SpawnBullet(WhiteBullet, Origin + Right * Offset, MouthDirection, 0.0f, ShotTime);
		}
		++MouthRowsFired;
	}

	const double End = Start + Mouth.AttackDuration;
	if (Now < End)
	{
		ShotTimer = GetWorldTimerManager().SetTimerForNextTick(this, &AUnrealFinalTurret::FireMouthRows);
		return;
	}
	AttackAudio->Stop();
	MouthFireStart.Reset();
	ScheduleShot(static_cast<float>(End + Mouth.AttackCooldown - Now));
}

void AUnrealFinalTurret::SpawnFootRing(const FVector& PlayerLocation)
{
	constexpr int32 Count = 32;
	const TSubclassOf<AUnrealFinalBullet> Pattern[] = {
		RedBullet, RedBullet, BlueBullet, RedBullet, RedBullet, WhiteBullet
	};
	const TSubclassOf<AUnrealFinalBullet> RingBullet = Pattern[FootPatternIndex];
	const float Angle = FMath::FRandRange(0.0f, 360.0f);
	const FVector Center = PlayerLocation + FRotator(0.0, Angle, 0.0).Vector() * CenterDistance;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FVector Outward = FRotator(0.0, Index * (360.0 / Count), 0.0).Vector();
		SpawnBullet(RingBullet, Center + Outward * RingRadius, Outward);
	}
	FootPatternIndex = (FootPatternIndex + 1) % UE_ARRAY_COUNT(Pattern);
}

void AUnrealFinalTurret::SpawnEyeRing(const FVector& Center)
{
	constexpr int32 Count = 16;
	RingBullets.Reserve(Count);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const FRotator Rotation(0.0, Index * (360.0 / Count), 0.0);
		const FTransform Transform(Rotation, Center + Rotation.Vector() * RingRadius);
		if (!ActiveRoom->ContainsBullet(Transform.GetLocation()))
		{
			continue;
		}
		AUnrealFinalBullet* Bullet = GetWorld()->SpawnActorDeferred<AUnrealFinalBullet>(
			BlueBullet, Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Bullet)
		{
			Bullet->SetRoom(ActiveRoom);
			Bullet->PrepareEyeOrbit(Rotation.Vector(), RingRadius);
			Bullet->OnRingBulletRemoved.BindUObject(this, &AUnrealFinalTurret::OnRingBulletRemoved);
			Bullet->FinishSpawning(Transform);
			Bullet->SetLifeSpan(0.0f);
			// Seekers use overlaps. Player parries and damage use the contact subsystem.
			Bullet->SetActorEnableCollision(false);
			RingBullets.Add(Bullet);
		}
	}
	if (RingBullets.IsEmpty())
	{
		// The entire ring can be clipped when the player is at a doorway.
		StartEyeCooldown();
	}
	else
	{
		AttackAudio->Play();
	}
}

void AUnrealFinalTurret::OnRingBulletRemoved(AUnrealFinalBullet* Bullet, bool bParried)
{
	if (!RingBullets.RemoveSingleSwap(Bullet))
	{
		return;
	}
	// A player or wall hit consumes just this bullet. Only a parry releases the rest.
	if (!bParried && !RingBullets.IsEmpty())
	{
		return;
	}
	for (const TWeakObjectPtr<AUnrealFinalBullet>& Entry : RingBullets)
	{
		if (AUnrealFinalBullet* Remaining = Entry.Get())
		{
			Remaining->ReleaseEyeOrbit();
		}
	}
	RingBullets.Reset();
	StartEyeCooldown();
}

void AUnrealFinalTurret::StartEyeCooldown()
{
	SetLightsEnabled(false);
	GetWorldTimerManager().SetTimer(ShotTimer, this, &AUnrealFinalTurret::ReactivateEye, AttackPeriod, false);
}

void AUnrealFinalTurret::ReactivateEye()
{
	SetLightsEnabled(true);
	FireShot();
}

void AUnrealFinalTurret::SetLightsEnabled(bool bEnabled)
{
	for (ULightComponent* Light : TInlineComponentArray<ULightComponent*>(this))
	{
		Light->SetVisibility(bEnabled);
	}
}

void AUnrealFinalTurret::FireNoseShot(const FVector& Origin, const FVector& Facing)
{
	if (!NoseBurstBullet)
	{
		BurstSize = FMath::RandRange(Settings.MinBullets, Settings.MaxBullets);
		NoseBurstBullet = PickBulletClass();
		NoseBurstStartTime = GetWorld()->GetTimeSeconds();
	}

	// ShotOrigin is the midpoint of the near edge of a horizontal square.
	constexpr double Side = 50.0;
	constexpr float LaunchDelay = 1.0f;
	const FVector Right = FVector::CrossProduct(FVector::UpVector, Facing);
	const FVector Position = Origin + Facing * FMath::FRandRange(0.0, Side)
		+ Right * FMath::FRandRange(-Side * 0.5, Side * 0.5);
	if (SpawnBullet(NoseBurstBullet, Position, Facing, LaunchDelay))
	{
		if (ShotsFired == 0)
		{
			AttackAudio->Play();
		}
		++ShotsFired;
	}

	if (ShotsFired == BurstSize)
	{
		FinishNoseBurst();
	}
	else
	{
		ScheduleShot(Settings.ShotInterval);
	}
}

void AUnrealFinalTurret::FinishNoseBurst()
{
	NoseBurstBullet = nullptr;
	ShotsFired = 0;
	const float Elapsed = static_cast<float>(GetWorld()->GetTimeSeconds() - NoseBurstStartTime);
	ScheduleShot(FMath::Max(Settings.ShotInterval, AttackPeriod - Elapsed));
}

bool AUnrealFinalTurret::SpawnBullet(TSubclassOf<AUnrealFinalBullet> BulletClass, const FVector& Origin,
	const FVector& Direction, float HomingDelay, double ShotTime)
{
	if (!ActiveRoom->ContainsBullet(Origin))
	{
		// Count a blocked shot as fired so Hand and Nose never retry it indefinitely.
		return true;
	}
	const FTransform Transform(Direction.Rotation(), Origin);
	AUnrealFinalBullet* Bullet = GetWorld()->SpawnActorDeferred<AUnrealFinalBullet>(
		BulletClass, Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Bullet)
	{
		return false;
	}
	Bullet->SetRoom(ActiveRoom);
	Bullet->SetBulletDirection(Direction);
	if (HomingDelay > 0.0f)
	{
		Bullet->PrepareHomingLaunch(HomingDelay);
	}
	else
	{
		Bullet->SetBulletMovementType(EBulletMovementType::Straight);
		if (TurretType == ETurretType::Mouth)
		{
			Bullet->PrepareMouthShot(ShotTime);
		}
	}
	Bullet->FinishSpawning(Transform);
	Bullet->SetLifeSpan(15.0f + HomingDelay);
	return true;
}
