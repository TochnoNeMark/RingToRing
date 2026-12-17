#pragma once

#include "GameFramework/Character.h"
#include "UnrealFinalEnemy.generated.h"

UCLASS(Abstract, Blueprintable)
class UNREALFINAL_API AUnrealFinalEnemy : public ACharacter
{
	GENERATED_BODY()

public:
	void SetRoomActive(bool bActive);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	/** Acquire a target and start this enemy's timer. BeginPlay loads stats only once. */
	UFUNCTION(BlueprintImplementableEvent, Category = "Room")
	void StartRoomAI();

private:
	void ApplyRoomState();

	/** Optional rail across this enemy's entrance. Leave it out of the navmesh build. */
	UPROPERTY(EditInstanceOnly, Category = "Navigation")
	TObjectPtr<AActor> EntranceRail;

	bool bRoomActive = false;
};
