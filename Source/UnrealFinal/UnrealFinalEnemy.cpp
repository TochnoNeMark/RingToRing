#include "UnrealFinalEnemy.h"

#include "BulletContactSubsystem.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/Controller.h"
#include "TimerManager.h"

void AUnrealFinalEnemy::BeginPlay()
{
	Super::BeginPlay();
	if (IsValid(EntranceRail))
	{
		MoveIgnoreActorAdd(EntranceRail);
	}
	ApplyRoomState();
}

void AUnrealFinalEnemy::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (auto* Contacts = GetWorld()->GetSubsystem<UBulletContactSubsystem>())
	{
		Contacts->UnregisterEnemy(*this);
	}
	Super::EndPlay(EndPlayReason);
}

void AUnrealFinalEnemy::SetRoomActive(bool bActive)
{
	if (bRoomActive == bActive)
	{
		return;
	}
	bRoomActive = bActive;
	// If the room starts first, wait for the Blueprint to load health and movement.
	if (HasActorBegunPlay())
	{
		ApplyRoomState();
	}
}

void AUnrealFinalEnemy::ApplyRoomState()
{
	auto* Contacts = GetWorld()->GetSubsystem<UBulletContactSubsystem>();
	if (!bRoomActive)
	{
		// Blueprint timers and path following are independent of the character's Tick.
		GetWorldTimerManager().ClearAllTimersForObject(this);
		if (AController* AI = GetController())
		{
			AI->StopMovement();
		}
		GetCharacterMovement()->StopMovementImmediately();
		if (Contacts)
		{
			Contacts->UnregisterEnemy(*this);
		}
	}

	SetActorTickEnabled(bRoomActive);
	GetCharacterMovement()->SetComponentTickEnabled(bRoomActive);
	GetMesh()->SetComponentTickEnabled(bRoomActive);
	if (AController* AI = GetController())
	{
		AI->SetActorTickEnabled(bRoomActive);
	}
	SetActorHiddenInGame(!bRoomActive);
	SetActorEnableCollision(bRoomActive);
	SetCanBeDamaged(bRoomActive);

	if (bRoomActive)
	{
		if (Contacts)
		{
			Contacts->RegisterEnemy(*this);
		}
		StartRoomAI();
	}
}
