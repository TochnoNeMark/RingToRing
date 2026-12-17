#pragma once

#include "GameFramework/Actor.h"
#include "RoomManager.generated.h"

class AUnrealFinalEnemy;
class AUnrealFinalTurret;
class UBoxComponent;

/** Place one per room and assign its combatants in the level. */
UCLASS()
class UNREALFINAL_API ARoomManager : public AActor
{
	GENERATED_BODY()

public:
	ARoomManager();
	/** A nonzero radius checks a whole horizontal orbit around WorldPosition, in centimetres. */
	bool ContainsBullet(const FVector& WorldPosition, double OrbitRadius = 0.0) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;
	virtual void NotifyActorEndOverlap(AActor* OtherActor) override;

private:
	void SetRoomActive(bool bActive);

	UPROPERTY(VisibleAnywhere, Category = "Room")
	TObjectPtr<UBoxComponent> Hitbox;

	/** Assign each turret to one room. Unassigned turrets stay off. */
	UPROPERTY(EditInstanceOnly, Category = "Room")
	TArray<TObjectPtr<AUnrealFinalTurret>> Turrets;

	/** Assign each enemy to one room. Unassigned enemies stay off. */
	UPROPERTY(EditInstanceOnly, Category = "Room")
	TArray<TObjectPtr<AUnrealFinalEnemy>> Enemies;

	bool bRoomActive = false;
};
