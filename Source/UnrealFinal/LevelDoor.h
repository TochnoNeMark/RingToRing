#pragma once

#include "GameFramework/Actor.h"
#include "LevelDoor.generated.h"

class AUnrealFinalCharacter;
class AUnrealFinalGameMode;
class UBoxComponent;

UCLASS(Abstract)
class UNREALFINAL_API ALevelDoor : public AActor
{
	GENERATED_BODY()

public:
	ALevelDoor();
	virtual bool IsAvailable() const { return true; }
	void Interact(AUnrealFinalCharacter& Player);

protected:
	void BuildFrame(bool bVictory);

private:
	UPROPERTY(VisibleAnywhere, Category = "Door")
	TObjectPtr<UBoxComponent> Trigger;

	virtual void Activate(AUnrealFinalGameMode& GameMode) PURE_VIRTUAL(ALevelDoor::Activate, );
};

UCLASS()
class UNREALFINAL_API ANextLevelDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	ANextLevelDoor();
	virtual bool IsAvailable() const override { return !NextLevel.IsNull(); }

private:
	UPROPERTY(EditAnywhere, Category = "Door")
	TSoftObjectPtr<UWorld> NextLevel;

	virtual void Activate(AUnrealFinalGameMode& GameMode) override;
};

UCLASS()
class UNREALFINAL_API AVictoryDoor : public ALevelDoor
{
	GENERATED_BODY()

public:
	AVictoryDoor();

private:
	virtual void Activate(AUnrealFinalGameMode& GameMode) override;
};
