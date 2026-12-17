#include "UnrealFinalBullet.h"

#include "BulletContactSubsystem.h"
#include "BulletSettings.h"
#include "Components/PointLightComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RotationMatrix.h"
#include "RoomManager.h"
#include "TimerManager.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	const FName DamagesEnemiesTag(TEXT("DamagesEnemies"));
	const FName ReflectableTag(TEXT("Reflectable"));
	constexpr double HomingAngleTolerance = 0.0001;

	FVector NormalizedDirectionXY(const FVector& Candidate, const FVector& Fallback)
	{
		const FVector Horizontal(Candidate.X, Candidate.Y, 0.0);
		const FVector Normal = Horizontal.ContainsNaN() ? FVector::ZeroVector : Horizontal.GetSafeNormal2D();
		return Normal.IsNearlyZero() ? Fallback : Normal;
	}

	FVector DirectionToTargetXY(const AActor* Target, const FVector& From)
	{
		return IsValid(Target) && !Target->IsActorBeingDestroyed()
			? NormalizedDirectionXY(Target->GetActorLocation() - From, FVector::ZeroVector)
			: FVector::ZeroVector;
	}

	double ShortestAngleDegreesXY(const FVector& A, const FVector& B)
	{
		const double Cross = A.X * B.Y - A.Y * B.X;
		return FMath::RadiansToDegrees(FMath::Atan2(FMath::Abs(Cross), FVector::DotProduct(A, B)));
	}
}

AUnrealFinalBullet::AUnrealFinalBullet()
{
	static const ConstructorHelpers::FObjectFinder<UDataTable> Table(
		TEXT("/Game/GameplayData/BulletSettings.BulletSettings"));
	SharedBulletSettings = Table.Object;
}

float AUnrealFinalBullet::GetSpeedMagnitude() const
{
	const FBulletSettings* Settings = SharedBulletSettings
		? SharedBulletSettings->FindRow<FBulletSettings>(TEXT("Default"), TEXT("Shared bullet speed"))
		: nullptr;
	if (Settings && FMath::IsFinite(Settings->SpeedMagnitude) && Settings->SpeedMagnitude >= 0.0f)
	{
		return Settings->SpeedMagnitude * GetSpeedMultiplier();
	}

	return FBulletSettings{}.SpeedMagnitude * GetSpeedMultiplier();
}

EBulletDamageTarget AUnrealFinalBullet::GetDamageTarget() const
{
	if (ActorHasTag(DamagesEnemiesTag))
	{
		return EBulletDamageTarget::Enemies;
	}
	return ActorHasTag(ReflectableTag) ? EBulletDamageTarget::Player : EBulletDamageTarget::None;
}

float AUnrealFinalBullet::GetDamage() const
{
	const FBulletSettings* Settings = FindBulletSettings();
	if (Settings && FMath::IsFinite(Settings->Damage) && Settings->Damage >= 0.0f)
	{
		return Settings->Damage;
	}

	return FBulletSettings{}.Damage;
}

void AUnrealFinalBullet::SetBulletDirection(FVector NewDirection)
{
	NewDirection = NormalizedDirectionXY(NewDirection, FVector::ZeroVector);
	if (NewDirection.IsZero())
	{
		return;
	}

	Direction = NewDirection;
	CurrentDirection = NewDirection;
	if (MovementType == EBulletMovementType::Trajectory)
	{
		ResetTrajectory();
	}
}

void AUnrealFinalBullet::SetBulletMovementType(EBulletMovementType NewMovementType)
{
	if (MovementType == NewMovementType)
	{
		return;
	}

	MovementType = NewMovementType;
	if (MovementType == EBulletMovementType::Trajectory)
	{
		ResetTrajectory();
	}
}

void AUnrealFinalBullet::MoveAlongDirection(FVector NewDirection, float Distance)
{
	if (!FMath::IsFinite(Distance) || Distance < 0.0f)
	{
		return;
	}

	CurrentDirection = NormalizedDirectionXY(NewDirection, CurrentDirection);
	if (Distance > 0.0f)
	{
		SetActorLocation(GetActorLocation() + CurrentDirection * Distance, false);
	}
}

FVector AUnrealFinalBullet::GetAimDirection(const AActor* Target) const
{
	const FVector TowardTarget = DirectionToTargetXY(Target, GetActorLocation());
	if (TowardTarget.IsZero())
	{
		return CurrentDirection;
	}

	float AimSine;
	float AimCosine;
	FMath::SinCos(&AimSine, &AimCosine, FMath::DegreesToRadians(GetAimAngle()));

	if (FVector::DotProduct(Direction, TowardTarget) >= AimCosine)
	{
		return TowardTarget;
	}

	FVector AlongCone = FVector::VectorPlaneProject(TowardTarget, Direction).GetSafeNormal();
	if (AlongCone.IsNearlyZero())
	{
		AlongCone = FVector::VectorPlaneProject(CurrentDirection, Direction).GetSafeNormal();
		if (AlongCone.IsNearlyZero())
		{
			AlongCone = FVector::CrossProduct(FVector::UpVector, Direction).GetSafeNormal2D();
		}
	}

	return (Direction * AimCosine + AlongCone * AimSine).GetSafeNormal2D();
}

void AUnrealFinalBullet::AdvanceTrajectory(float Distance)
{
	if (MovementType != EBulletMovementType::Trajectory || !FMath::IsFinite(Distance) || Distance <= 0.0f)
	{
		return;
	}

	const double Radius = FMath::IsFinite(TrajectoryRadius) ? FMath::Max(1.0f, TrajectoryRadius) : 240.0f;
	const double ArcAngle = FMath::IsFinite(TrajectoryArcAngle)
		? FMath::Clamp(TrajectoryArcAngle, 0.0f, 360.0f)
		: 360.0f;
	const bool bLoop = ArcAngle >= 360.0;
	const double ArcLength = Radius * FMath::DegreesToRadians(ArcAngle);
	const double NextDistance = TrajectoryDistance + Distance;
	TrajectoryDistance = bLoop ? FMath::Fmod(NextDistance, ArcLength) : FMath::Min(NextDistance, ArcLength);
	const float AngleDegrees = static_cast<float>(FMath::RadiansToDegrees(TrajectoryDistance / Radius));

	FVector LocalOffset = FVector::ZeroVector;
	FVector LocalDirection = FVector::ForwardVector;
	SampleTrajectory(AngleDegrees, static_cast<float>(Radius), LocalOffset, LocalDirection);
	if (IsActorBeingDestroyed())
	{
		return;
	}
	LocalOffset.Z = 0.0;
	LocalDirection.Z = 0.0;
	if (LocalOffset.ContainsNaN() || LocalDirection.ContainsNaN() || LocalDirection.IsNearlyZero())
	{
		SampleTrajectory_Implementation(AngleDegrees, static_cast<float>(Radius), LocalOffset, LocalDirection);
	}

	CurrentDirection = NormalizedDirectionXY(TrajectoryBasis.RotateVector(LocalDirection), CurrentDirection);
	FVector NewLocation = TrajectoryOrigin + TrajectoryBasis.RotateVector(LocalOffset);
	if (!bLoop && NextDistance >= ArcLength)
	{
		NewLocation += CurrentDirection * (NextDistance - ArcLength);
		MovementType = EBulletMovementType::Straight;
	}

	NewLocation.Z = GetActorLocation().Z;
	SetActorLocation(NewLocation, false);
}

void AUnrealFinalBullet::SampleTrajectory_Implementation(
	float AngleDegrees, float Radius, FVector& LocalOffset, FVector& LocalDirection) const
{
	float Sine;
	float Cosine;
	FMath::SinCos(&Sine, &Cosine, FMath::DegreesToRadians(AngleDegrees));
	LocalOffset = FVector(Radius * Sine, Radius * (1.0f - Cosine), 0.0);
	LocalDirection = FVector(Cosine, Sine, 0.0);
}

void AUnrealFinalBullet::SetRoom(ARoomManager* Room)
{
	SourceRoom = Room;
}

bool AUnrealFinalBullet::IsInsideRoom(const FVector& Position) const
{
	const ARoomManager* Room = SourceRoom.Get();
	return Room ? Room->ContainsBullet(Position) : SourceRoom.IsExplicitlyNull();
}

void AUnrealFinalBullet::InitializePlayerParry(const FVector& ShotDirection, const AUnrealFinalBullet& Incoming)
{
	SourceRoom = Incoming.SourceRoom;
	SpeedMultiplier = 4.0f / 3.0f;
	SetBulletMovementType(EBulletMovementType::Straight);
	SetBulletDirection(ShotDirection);
}

void AUnrealFinalBullet::PrepareMouthShot(double ShotTime)
{
	SpeedMultiplier = 4.0f;
	ScheduledShotTime = ShotTime;
}

float AUnrealFinalBullet::GetMovementSeconds(float DeltaSeconds) const
{
	// Several rows can launch within one frame. Sweep from the muzzle for just their time in flight.
	if (ScheduledShotTime >= 0.0)
	{
		return FMath::Clamp(float(GetWorld()->GetTimeSeconds() - ScheduledShotTime), 0.0f, DeltaSeconds);
	}
	return DeltaSeconds;
}

void AUnrealFinalBullet::AdvanceBulletMovement(float DeltaSeconds, float Speed, AActor* Target)
{
	if (!FMath::IsFinite(DeltaSeconds) || DeltaSeconds <= 0.0f || !FMath::IsFinite(Speed) || Speed < 0.0f)
	{
		return;
	}

	const TWeakObjectPtr<AActor> HomingTarget = MovementType == EBulletMovementType::Homing ? Target : nullptr;
	const FVector AimBeforeMovement = DirectionToTargetXY(HomingTarget.Get(), GetActorLocation());
	UpdateBulletMovement(DeltaSeconds, Speed, Target);

	if (IsActorBeingDestroyed() || MovementType != EBulletMovementType::Homing
		|| AimBeforeMovement.IsZero() || !HomingTarget.IsValid())
	{
		return;
	}

	const double AimAngle = GetAimAngle();
	if (AimAngle < 180.0
		&& FMath::IsNearlyEqual(ShortestAngleDegreesXY(Direction, CurrentDirection), AimAngle, HomingAngleTolerance)
		&& ShortestAngleDegreesXY(Direction, AimBeforeMovement) > AimAngle + HomingAngleTolerance
		&& ShortestAngleDegreesXY(CurrentDirection, AimBeforeMovement) > AimAngle * 0.5 + HomingAngleTolerance)
	{
		SetBulletDirection(CurrentDirection);
		SetBulletMovementType(EBulletMovementType::Straight);
	}
}

void AUnrealFinalBullet::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Direction = NormalizedDirectionXY(Direction, FVector::ForwardVector);
	CurrentDirection = Direction;
	ApplyLightRadius();
}

void AUnrealFinalBullet::PrepareHomingLaunch(float Delay)
{
	SetBulletMovementType(EBulletMovementType::Homing);
	HomingLaunchDelay = Delay;
}

void AUnrealFinalBullet::PrepareEyeOrbit(const FVector& RadialDirection, float Radius)
{
	// Each spawn point and its tangent define the same fixed circle in world space.
	TrajectoryRadius = Radius;
	TrajectoryArcAngle = 360.0f;
	SetBulletDirection(FVector::CrossProduct(FVector::UpVector, RadialDirection));
	SetBulletMovementType(EBulletMovementType::Trajectory);
}

void AUnrealFinalBullet::ReleaseEyeOrbit()
{
	OnRingBulletRemoved.Unbind();
	// Keep the tangent from the last trajectory sample as the straight heading.
	SetBulletMovementType(EBulletMovementType::Straight);
	SetBulletDirection(CurrentDirection);
	SetLifeSpan(15.0f);
	SetActorEnableCollision(true);
}

void AUnrealFinalBullet::BeginPlay()
{
	Direction = NormalizedDirectionXY(Direction, FVector::ForwardVector);
	CurrentDirection = Direction;
	if (MovementType == EBulletMovementType::Trajectory)
	{
		ResetTrajectory();
	}

	Super::BeginPlay();
	ApplyLightRadius();

	if (HasAuthority() && !IsActorBeingDestroyed())
	{
		// Only standalone bullets placed on a map need to look up a room at startup.
		if (!GetOwner() && SourceRoom.IsExplicitlyNull())
		{
			for (ARoomManager* Room : TActorRange<ARoomManager>(GetWorld()))
			{
				if (Room->ContainsBullet(GetActorLocation()))
				{
					SetRoom(Room);
					break;
				}
			}
		}

		// Each Nose shot finishes its own windup before it can move or be parried.
		if (HomingLaunchDelay > 0.0f)
		{
			GetWorldTimerManager().SetTimer(LaunchTimer, this, &AUnrealFinalBullet::Launch, HomingLaunchDelay, false);
		}
		else
		{
			Launch();
		}
	}
}

void AUnrealFinalBullet::Launch()
{
	if (HomingLaunchDelay > 0.0f)
	{
		SetBulletDirection(DirectionToTargetXY(UGameplayStatics::GetPlayerPawn(this, 0), GetActorLocation()));
	}
	if (UBulletContactSubsystem* Contacts = GetWorld()->GetSubsystem<UBulletContactSubsystem>())
	{
		Contacts->RegisterBullet(*this);
	}
}

void AUnrealFinalBullet::ResetTrajectory()
{
	TrajectoryOrigin = GetActorLocation();
	TrajectoryBasis = FRotationMatrix::MakeFromXZ(CurrentDirection, FVector::UpVector).ToQuat();
	TrajectoryDistance = 0.0;
}

void AUnrealFinalBullet::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(LaunchTimer);
	if (UBulletContactSubsystem* Contacts = UWorld::GetSubsystem<UBulletContactSubsystem>(GetWorld()))
	{
		Contacts->UnregisterBullet(*this);
	}

	Super::EndPlay(EndPlayReason);
}

const FBulletSettings* AUnrealFinalBullet::FindBulletSettings() const
{
	return BulletSettings.GetRow<FBulletSettings>(TEXT("Bullet settings"));
}

float AUnrealFinalBullet::GetAimAngle() const
{
	const FBulletSettings* Settings = FindBulletSettings();
	return Settings && FMath::IsFinite(Settings->AimAngle)
		? FMath::Clamp(Settings->AimAngle, 0.0f, 180.0f)
		: FBulletSettings{}.AimAngle;
}

void AUnrealFinalBullet::ApplyLightRadius()
{
	const FBulletSettings* Settings = FindBulletSettings();
	if (!Settings || !FMath::IsFinite(Settings->LightRadius) || Settings->LightRadius < 1.0f)
	{
		return;
	}

	if (UPointLightComponent* GlowLight = FindComponentByClass<UPointLightComponent>())
	{
		GlowLight->SetAttenuationRadius(Settings->LightRadius);
	}
}
