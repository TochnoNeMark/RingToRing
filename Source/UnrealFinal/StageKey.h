#pragma once

#include "GameFramework/Actor.h"
#include "StageKey.generated.h"

/** Covers one 400 cm square. The pivot is at floor level. */
UCLASS()
class UNREALFINAL_API ALockedPassage : public AActor
{
	GENERATED_BODY()

public:
	ALockedPassage();
};

UCLASS()
class UNREALFINAL_API AStageKey : public AActor
{
	GENERATED_BODY()

public:
	AStageKey();

protected:
	virtual void NotifyActorBeginOverlap(AActor* OtherActor) override;

private:
	/** Assign the barrier this key opens on the same level. */
	UPROPERTY(EditInstanceOnly, Category = "Key")
	TObjectPtr<ALockedPassage> LockedPassage;
};
