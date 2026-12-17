#include "CombatFreeze.h"

#include "BulletContactSubsystem.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/ActorComponent.h"
#include "Components/AudioComponent.h"
#include "Engine/LatentActionManager.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Actor.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "UnrealFinalBullet.h"
#include "UnrealFinalTurret.h"

void FreezeCombat(UWorld& World, ACharacter& Player, bool bVictory)
{
	if (UBulletContactSubsystem* Contacts = World.GetSubsystem<UBulletContactSubsystem>())
	{
		Contacts->FreezeCombat();
	}

	auto FreezeActor = [&World](AActor& Actor)
	{
		// Target refresh, firing, delayed launches and projectile lifespans run independently of Tick.
		World.GetTimerManager().ClearAllTimersForObject(&Actor);
		World.GetLatentActionManager().RemoveActionsForObject(&Actor);
		Actor.SetActorTickEnabled(false);
		for (UActorComponent* Component : TInlineComponentArray<UActorComponent*>(&Actor))
		{
			Component->SetComponentTickEnabled(false);
			if (UAudioComponent* Audio = Cast<UAudioComponent>(Component))
			{
				Audio->Stop();
			}
		}
	};

	for (AUnrealFinalTurret* Turret : TActorRange<AUnrealFinalTurret>(&World))
	{
		FreezeActor(*Turret);
	}
	// Keep the frozen ring visible, hiding only shots in front of the performance.
	APlayerController* PC = Cast<APlayerController>(Player.GetController());
	const FVector View = PC && PC->PlayerCameraManager
		? PC->PlayerCameraManager->GetCameraRotation().Vector() : FVector::DownVector;
	const FVector FloorView = View.GetSafeNormal2D();
	const FVector LastPose = bVictory ? -FloorView * 300.0 :
		-Player.GetActorForwardVector() * 138.0 - FVector::UpVector * 77.0;
	const FVector ProjectionAxis = bVictory ? FVector::UpVector : View;
	const FVector End = FVector::VectorPlaneProject(LastPose, ProjectionAxis);
	// Nose shots in their windup have not yet registered with the contact subsystem.
	for (AUnrealFinalBullet* Bullet : TActorRange<AUnrealFinalBullet>(&World))
	{
		FreezeActor(*Bullet);
		const FVector Projected = FVector::VectorPlaneProject(Bullet->GetActorLocation() - Player.GetActorLocation(), ProjectionAxis);
		if (PC && FMath::PointDistToSegmentSquared(Projected, FVector::ZeroVector, End) < FMath::Square(36.0))
		{
			PC->HiddenActors.Add(Bullet);
		}
	}
	for (ACharacter* Enemy : TActorRange<ACharacter>(&World))
	{
		if (Enemy == &Player || !Enemy->ActorHasTag(TEXT("Enemy")))
		{
			continue;
		}
		if (AController* Controller = Enemy->GetController())
		{
			Controller->StopMovement();
			FreezeActor(*Controller);
		}
		Enemy->GetCharacterMovement()->DisableMovement();
		FreezeActor(*Enemy);
	}
}
