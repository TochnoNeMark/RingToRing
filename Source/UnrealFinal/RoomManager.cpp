#include "RoomManager.h"

#include "BulletContactSubsystem.h"
#include "Components/BoxComponent.h"
#include "Engine/World.h"
#include "Kismet/GameplayStatics.h"
#include "UnrealFinalCharacter.h"
#include "UnrealFinalEnemy.h"
#include "UnrealFinalTurret.h"

ARoomManager::ARoomManager()
{
	PrimaryActorTick.bCanEverTick = false;
	bGenerateOverlapEventsDuringLevelStreaming = true;
	Hitbox = CreateDefaultSubobject<UBoxComponent>(TEXT("Hitbox"));
	SetRootComponent(Hitbox);
	Hitbox->InitBoxExtent(FVector(500, 500, 250));
	Hitbox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Hitbox->SetCollisionResponseToAllChannels(ECR_Ignore);
	Hitbox->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Hitbox->SetGenerateOverlapEvents(true);
	Hitbox->SetCanEverAffectNavigation(false);
}

bool ARoomManager::ContainsBullet(const FVector& WorldPosition, double OrbitRadius) const
{
	// Keep distances in world centimetres, even when the room has non-uniform scale.
	const FVector Local = Hitbox->GetComponentTransform().InverseTransformPositionNoScale(WorldPosition);
	const FVector Extent = Hitbox->GetScaledBoxExtent();
	return FMath::Abs(Local.X) + OrbitRadius < Extent.X
		&& FMath::Abs(Local.Y) + OrbitRadius < Extent.Y
		&& FMath::Abs(Local.Z) < Extent.Z;
}

void ARoomManager::BeginPlay()
{
	Super::BeginPlay();
	// Initial overlaps may already exist when the player starts inside this room.
	if (const auto* Player = Cast<AUnrealFinalCharacter>(UGameplayStatics::GetPlayerPawn(this, 0)))
	{
		SetRoomActive(Hitbox->IsOverlappingActor(Player));
	}
}

void ARoomManager::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	if (Cast<AUnrealFinalCharacter>(OtherActor))
	{
		SetRoomActive(true);
	}
}

void ARoomManager::NotifyActorEndOverlap(AActor* OtherActor)
{
	Super::NotifyActorEndOverlap(OtherActor);
	if (Cast<AUnrealFinalCharacter>(OtherActor))
	{
		SetRoomActive(false);
	}
}

void ARoomManager::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed || EndPlayReason == EEndPlayReason::RemovedFromWorld)
	{
		SetRoomActive(false);
	}
	Super::EndPlay(EndPlayReason);
}

void ARoomManager::SetRoomActive(bool bActive)
{
	if (!HasAuthority() || bRoomActive == bActive)
	{
		return;
	}
	// Victory and defeat keep the current scene frozen during the performance.
	const auto* Contacts = GetWorld()->GetSubsystem<UBulletContactSubsystem>();
	if (Contacts && Contacts->IsCombatFrozen())
	{
		return;
	}

	bRoomActive = bActive;
	for (AUnrealFinalTurret* Turret : Turrets)
	{
		if (IsValid(Turret) && !Turret->IsActorBeingDestroyed())
		{
			Turret->SetActiveRoom(bActive ? this : nullptr);
		}
	}
	for (AUnrealFinalEnemy* Enemy : Enemies)
	{
		if (IsValid(Enemy) && !Enemy->IsActorBeingDestroyed())
		{
			Enemy->SetRoomActive(bActive);
		}
	}
}
