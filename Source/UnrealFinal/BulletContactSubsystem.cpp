#include "BulletContactSubsystem.h"

#include "Components/CapsuleComponent.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealFinalBullet.h"
#include "UnrealFinalCharacter.h"

namespace
{
	const FName ReflectStraightTag(TEXT("ReflectStraight"));
	const FName ReflectHomingTag(TEXT("ReflectHoming"));

	struct FTargetCapsule
	{
		ACharacter* Character;
		FVector Center;
		FVector Translation;
		FVector AxisStart;
		FVector AxisEnd;
		double RadiusSquared;
		bool bHasPrevious;
		TOptional<EBulletMovementType> ReflectionMode;

		bool Sweep(const FVector& Start, const FVector& End, double& HitTime) const
		{
			FVector ClosestOnSweep;
			FVector ClosestOnAxis;
			FMath::SegmentDistToSegmentSafe(Start, End, AxisStart, AxisEnd, ClosestOnSweep, ClosestOnAxis);
			if (FVector::DistSquared(ClosestOnSweep, ClosestOnAxis) > RadiusSquared)
			{
				return false;
			}

			// Compare entry times, not distances to the axes. Each target has its own relative motion.
			const FVector Delta = End - Start;
			if (Delta.IsNearlyZero() || FMath::PointDistToSegmentSquared(Start, AxisStart, AxisEnd) <= RadiusSquared)
			{
				HitTime = 0.0;
				return true;
			}

			// The closest point is inside the capsule. Bisect only confirmed hits.
			double Outside = 0.0;
			double Inside = FVector::DotProduct(ClosestOnSweep - Start, Delta) / Delta.SizeSquared();
			for (int32 Step = 0; Step < 20; ++Step)
			{
				const double Mid = (Outside + Inside) * 0.5;
				if (FMath::PointDistToSegmentSquared(Start + Delta * Mid, AxisStart, AxisEnd) <= RadiusSquared)
				{
					Inside = Mid;
				}
				else
				{
					Outside = Mid;
				}
			}
			HitTime = Inside;
			return true;
		}
	};

	struct FBulletHit
	{
		TWeakObjectPtr<AUnrealFinalBullet> Bullet;
		TWeakObjectPtr<ACharacter> Target;
	};

	struct FReflection
	{
		TWeakObjectPtr<AUnrealFinalBullet> Bullet;
		EBulletMovementType Mode;
		FVector Direction;
		FVector End;
	};

	// Each leg uses the same frame clock, including the motion of the player and enemies.
	struct FBulletPath
	{
		FVector Start;
		FVector End;
		bool bHasTickSample;
		double TimeLeft = 1.0;
		const FTargetCapsule* Reflector = nullptr;
		FVector Direction = FVector::ZeroVector;

		const FTargetCapsule* FirstContact(TConstArrayView<FTargetCapsule> Targets,
			const FTargetCapsule* AimTarget, double& Time) const
		{
			const FTargetCapsule* First = nullptr;
			Time = TNumericLimits<double>::Max();
			for (const FTargetCapsule& Target : Targets)
			{
				const bool bParry = AimTarget && AimTarget != &Target;
				if (bParry && (!Target.ReflectionMode.IsSet() || &Target == Reflector))
				{
					continue;
				}

				// Express the start of this leg in the capsule's end-of-frame reference frame.
				const FVector RelativeStart = bHasTickSample ? Start + Target.Translation * TimeLeft : Start;
				double Entry;
				if (!Target.Sweep(RelativeStart, End, Entry) || Entry >= Time)
				{
					continue;
				}

				// A parry is an entry, not every frame spent crossing the same capsule.
				if (bParry && Entry == 0.0 && (Reflector || (bHasTickSample && Target.bHasPrevious)))
				{
					continue;
				}
				First = &Target;
				Time = Entry;
			}
			return First;
		}

		ACharacter* Resolve(const AUnrealFinalBullet& Bullet, TConstArrayView<FTargetCapsule> Targets,
			const FTargetCapsule* AimTarget, double FrameDistance)
		{
			// Allow one leg per enemy plus the final approach to the player. Bound overlapping contacts.
			for (int32 Leg = 0; Leg < Targets.Num(); ++Leg)
			{
				double Entry;
				const FTargetCapsule* Contact = FirstContact(Targets, AimTarget, Entry);
				if (!Contact)
				{
					break;
				}

				// Entry is a fraction of this leg. Reconstruct the world-space contact before redirecting.
				Start = FMath::Lerp(Start, End, Entry);
				// Each leg starts inside a convex box. A contact outside it is behind the wall.
				if (!Bullet.IsInsideRoom(Start))
				{
					End = Start;
					break;
				}
				if (!AimTarget || Contact == AimTarget)
				{
					End = Start;
					return Contact->Character;
				}

				TimeLeft *= 1.0 - Entry;
				const FVector AimPoint = bHasTickSample
					? AimTarget->Center - AimTarget->Translation * TimeLeft
					: AimTarget->Center;
				Direction = (AimPoint - Start).GetSafeNormal2D();
				End = Start + Direction * (FrameDistance * TimeLeft);
				Reflector = Contact;
			}
			return nullptr;
		}
	};
}

void UBulletContactSubsystem::RegisterBullet(AUnrealFinalBullet& Bullet)
{
	if (GetWorldRef().GetNetMode() != NM_Client)
	{
		Bullets.FindOrAdd(&Bullet, FBulletSample{Bullet.GetActorLocation()});
	}
}

void UBulletContactSubsystem::UnregisterBullet(AUnrealFinalBullet& Bullet)
{
	Bullets.Remove(&Bullet);
}

void UBulletContactSubsystem::RegisterEnemy(ACharacter& Enemy)
{
	ActiveEnemies.Add(&Enemy);
}

void UBulletContactSubsystem::UnregisterEnemy(ACharacter& Enemy)
{
	ActiveEnemies.Remove(&Enemy);
	// Re-entry must not sweep from a position sampled before the room switched off.
	PreviousCapsuleCenters.Remove(&Enemy);
}

int32 UBulletContactSubsystem::ParryBullets(AUnrealFinalCharacter& Player,
	TConstArrayView<TSubclassOf<AUnrealFinalBullet>> IncomingClasses, TSubclassOf<AUnrealFinalBullet> BlackClass,
	float BulletRadius, float TargetRadius)
{
	if (bCombatFrozen || IncomingClasses.IsEmpty() || !BlackClass)
	{
		return 0;
	}

	const FVector Center = Player.GetActorLocation();
	const double RadiusSquared = FMath::Square(double(BulletRadius));
	// Spawning and destroying bullets both modify the registry.
	TArray<TWeakObjectPtr<AUnrealFinalBullet>, TInlineAllocator<8>> InRange;
	for (const auto& Entry : Bullets)
	{
		const AUnrealFinalBullet* Bullet = Entry.Key.Get();
		if (!Bullet || FVector::DistSquaredXY(Center, Bullet->GetActorLocation()) > RadiusSquared)
		{
			continue;
		}
		for (const TSubclassOf<AUnrealFinalBullet>& IncomingClass : IncomingClasses)
		{
			if (IncomingClass && Bullet->IsA(IncomingClass))
			{
				InRange.Add(Entry.Key);
				break;
			}
		}
	}
	if (InRange.IsEmpty())
	{
		return 0;
	}

	TOptional<FVector> AimPoint;
	double NearestSquared = FMath::Square(double(TargetRadius));
	for (const TWeakObjectPtr<ACharacter>& Entry : ActiveEnemies)
	{
		const ACharacter* Enemy = Entry.Get();
		if (!Enemy || Enemy->IsActorBeingDestroyed())
		{
			continue;
		}
		const double DistanceSquared = FVector::DistSquaredXY(Center, Enemy->GetActorLocation());
		if (DistanceSquared <= NearestSquared)
		{
			NearestSquared = DistanceSquared;
			AimPoint = Enemy->GetActorLocation();
		}
	}

	int32 ParriedCount = 0;
	for (const TWeakObjectPtr<AUnrealFinalBullet>& Entry : InRange)
	{
		AUnrealFinalBullet* Incoming = Entry.Get();
		if (!Incoming || Incoming->IsActorBeingDestroyed())
		{
			continue;
		}
		const FVector Origin = Incoming->GetActorLocation();
		FVector Direction = AimPoint.IsSet() ? (*AimPoint - Origin).GetSafeNormal2D() : FVector::ZeroVector;
		if (Direction.IsNearlyZero())
		{
			Direction = FRotator(0.0, FMath::FRandRange(0.0f, 360.0f), 0.0).Vector();
		}

		const FTransform Transform(Direction.Rotation(), Origin);
		AUnrealFinalBullet* Black = GetWorld()->SpawnActorDeferred<AUnrealFinalBullet>(
			BlackClass, Transform, &Player, &Player, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Black)
		{
			Black->InitializePlayerParry(Direction, *Incoming);
			Black->FinishSpawning(Transform);
			Black->SetLifeSpan(15.0f);
			Incoming->OnRingBulletRemoved.ExecuteIfBound(Incoming, /*bParried=*/true);
			Incoming->Destroy();
			++ParriedCount;
		}
	}
	return ParriedCount;
}

bool UBulletContactSubsystem::IsTickable() const
{
	return !bCombatFrozen && !Bullets.IsEmpty();
}

bool UBulletContactSubsystem::DoesSupportWorldType(EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE || WorldType == EWorldType::GamePreview;
}

TStatId UBulletContactSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBulletContactSubsystem, STATGROUP_Tickables);
}

void UBulletContactSubsystem::AdvanceBullets(float DeltaTime, float SharedSpeed, const TWeakObjectPtr<AUnrealFinalCharacter>& Player)
{
	// The Blueprint step can spawn or destroy registered bullets.
	MovementSnapshot.Reset();
	MovementSnapshot.Reserve(Bullets.Num());
	for (const auto& Entry : Bullets)
	{
		MovementSnapshot.Add(Entry.Key);
	}

	for (const TWeakObjectPtr<AUnrealFinalBullet>& Entry : MovementSnapshot)
	{
		if (AUnrealFinalBullet* Bullet = Entry.Get();
			Bullet && Bullet->HasActorBegunPlay() && !Bullet->IsActorBeingDestroyed())
		{
			Bullet->AdvanceBulletMovement(Bullet->GetMovementSeconds(DeltaTime),
				SharedSpeed * Bullet->GetSpeedMultiplier(), Player.Get());
		}
	}
}

void UBulletContactSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	const TWeakObjectPtr<AUnrealFinalCharacter> PlayerReference(
		Cast<AUnrealFinalCharacter>(UGameplayStatics::GetPlayerPawn(GetWorld(), 0)));
	const float SharedSpeed = GetDefault<AUnrealFinalBullet>()->GetSpeedMagnitude();
	AdvanceBullets(DeltaTime, SharedSpeed, PlayerReference);

	TArray<FTargetCapsule, TInlineAllocator<8>> Targets;
	auto AddTarget = [this, &Targets](ACharacter* Character)
	{
		if (!IsValid(Character) || Character->IsActorBeingDestroyed() || !Character->GetCapsuleComponent())
		{
			return;
		}

		const UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
		const FVector Center = Capsule->GetComponentLocation();
		const FVector* Previous = PreviousCapsuleCenters.Find(Character);
		const FVector Translation = Previous ? Center - *Previous : FVector::ZeroVector;
		float Radius = 0.0f;
		float AxisHalfLength = 0.0f;
		Capsule->GetScaledCapsuleSize_WithoutHemisphere(Radius, AxisHalfLength);
		const FVector Axis = Capsule->GetUpVector() * FMath::Max(0.0f, AxisHalfLength);
		TOptional<EBulletMovementType> ReflectionMode;
		if (Character->ActorHasTag(ReflectStraightTag))
		{
			ReflectionMode = EBulletMovementType::Straight;
		}
		else if (Character->ActorHasTag(ReflectHomingTag))
		{
			ReflectionMode = EBulletMovementType::Homing;
		}
		Targets.Add({Character, Center, Translation, Center - Axis, Center + Axis,
			FMath::Square(Radius + 4.0), Previous != nullptr, ReflectionMode});
	};

	AUnrealFinalCharacter* Player = PlayerReference.Get();
	AddTarget(Player);
	const int32 PlayerCount = Targets.Num();
	bool bGatheredEnemies = false;
	TArray<FBulletHit, TInlineAllocator<8>> Hits;
	TArray<FReflection, TInlineAllocator<8>> Reflections;

	for (auto It = Bullets.CreateIterator(); It; ++It)
	{
		const AUnrealFinalBullet* Bullet = It.Key().Get();
		if (!Bullet || Bullet->IsActorBeingDestroyed())
		{
			It.RemoveCurrent();
			continue;
		}

		FBulletSample& Sample = It.Value();
		const EBulletDamageTarget DamageTarget = Bullet->GetDamageTarget();
		const FVector Position = Bullet->GetActorLocation();
		const bool bOrbit = Bullet->IsRingBullet();
		if (bOrbit || DamageTarget == EBulletDamageTarget::None || (DamageTarget == EBulletDamageTarget::Player && !PlayerCount))
		{
			// A straight chord across a long arc could falsely hit a player inside the ring.
			const bool bWall = !Bullet->IsInsideRoom(Position);
			if (bWall || (bOrbit && PlayerCount && FMath::PointDistToSegmentSquared(
				Position, Targets[0].AxisStart, Targets[0].AxisEnd) <= Targets[0].RadiusSquared))
			{
				Hits.Add({It.Key(), bWall ? nullptr : Player});
				It.RemoveCurrent();
			}
			else
			{
				Sample = {Position, true};
			}
			continue;
		}

		if (!bGatheredEnemies)
		{
			for (const TWeakObjectPtr<ACharacter>& Entry : ActiveEnemies)
			{
				AddTarget(Entry.Get());
			}
			bGatheredEnemies = true;
		}

		FBulletPath Path{Sample.PreviousCenter, Position, Sample.bHasTickSample};
		TConstArrayView<FTargetCapsule> Candidates(Targets);
		const FTargetCapsule* AimTarget = nullptr;
		if (DamageTarget == EBulletDamageTarget::Enemies)
		{
			// All black bullets pass through the player, regardless of who spawned them.
			Candidates.RightChopInline(PlayerCount);
		}
		else
		{
			AimTarget = &Targets[0];
		}
		const float TravelDistance = SharedSpeed * Bullet->GetSpeedMultiplier() * Bullet->GetMovementSeconds(DeltaTime);
		ACharacter* Hit = Path.Resolve(*Bullet, Candidates, AimTarget, TravelDistance);
		// Resolve in-room hits and redirects first, even on a frame that crossed the wall.
		const bool bWall = !Hit && !Bullet->IsInsideRoom(Path.End);
		// Apply the new heading even if the player takes damage in the very same frame.
		if (Path.Reflector && !bWall)
		{
			Reflections.Add({It.Key(), Path.Reflector->ReflectionMode.GetValue(), Path.Direction, Path.End});
		}
		if (Hit || bWall)
		{
			Hits.Add({It.Key(), Hit});
			It.RemoveCurrent();
			continue;
		}
		Sample = {Path.End, true};
	}

	PreviousCapsuleCenters.Reset();
	for (const FTargetCapsule& Target : Targets)
	{
		PreviousCapsuleCenters.Add(Target.Character, Target.Center);
	}

	// Moving an actor or dispatching damage can change the registry. Finish iterating it first.
	for (const FReflection& Reflection : Reflections)
	{
		if (AUnrealFinalBullet* Bullet = Reflection.Bullet.Get(); Bullet && !Bullet->IsActorBeingDestroyed())
		{
			Bullet->SetBulletMovementType(Reflection.Mode);
			Bullet->SetBulletDirection(Reflection.Direction);
			Bullet->SetActorLocation(Reflection.End, false);
		}
	}

	for (const FBulletHit& Hit : Hits)
	{
		AUnrealFinalBullet* Bullet = Hit.Bullet.Get();
		if (!Bullet || Bullet->IsActorBeingDestroyed())
		{
			continue;
		}

		Bullet->OnRingBulletRemoved.ExecuteIfBound(Bullet, /*bParried=*/false);
		if (ACharacter* Target = Hit.Target.Get(); Target && !Target->IsActorBeingDestroyed())
		{
			UGameplayStatics::ApplyDamage(
				Target, Bullet->GetDamage(), Bullet->GetInstigatorController(), Bullet, UDamageType::StaticClass());
		}

		if (AUnrealFinalBullet* SurvivingBullet = Hit.Bullet.Get();
			SurvivingBullet && !SurvivingBullet->IsActorBeingDestroyed())
		{
			SurvivingBullet->Destroy();
		}

		// ApplyDamage can synchronously start the death sequence. Discard later hits in this frame.
		if (bCombatFrozen)
		{
			break;
		}
	}
}
