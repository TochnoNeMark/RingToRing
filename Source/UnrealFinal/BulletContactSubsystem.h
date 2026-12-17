#pragma once

#include "CoreMinimal.h"
#include "Subsystems/WorldSubsystem.h"
#include "BulletContactSubsystem.generated.h"

class ACharacter;
class AUnrealFinalBullet;
class AUnrealFinalCharacter;

UCLASS()
class UNREALFINAL_API UBulletContactSubsystem : public UTickableWorldSubsystem
{
	GENERATED_BODY()

public:
	void RegisterBullet(AUnrealFinalBullet& Bullet);
	void UnregisterBullet(AUnrealFinalBullet& Bullet);
	void RegisterEnemy(ACharacter& Enemy);
	void UnregisterEnemy(ACharacter& Enemy);
	void FreezeCombat() { bCombatFrozen = true; }
	bool IsCombatFrozen() const { return bCombatFrozen; }

	/** Number of incoming bullets successfully replaced by black shots. */
	int32 ParryBullets(AUnrealFinalCharacter& Player, TConstArrayView<TSubclassOf<AUnrealFinalBullet>> IncomingClasses,
		TSubclassOf<AUnrealFinalBullet> BlackClass, float BulletRadius, float TargetRadius);

	virtual bool IsTickable() const override;
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;

protected:
	virtual bool DoesSupportWorldType(EWorldType::Type WorldType) const override;

private:
	void AdvanceBullets(float DeltaTime, float SharedSpeed, const TWeakObjectPtr<AUnrealFinalCharacter>& Player);

	struct FBulletSample
	{
		FVector PreviousCenter;
		bool bHasTickSample = false;
	};

	bool bCombatFrozen = false;
	TMap<TWeakObjectPtr<AUnrealFinalBullet>, FBulletSample> Bullets;
	TArray<TWeakObjectPtr<AUnrealFinalBullet>> MovementSnapshot;
	TSet<TWeakObjectPtr<ACharacter>> ActiveEnemies;
	TMap<TWeakObjectPtr<ACharacter>, FVector> PreviousCapsuleCenters;
};
