#pragma once

#include "GameFramework/Actor.h"
#include "TurretSettings.h"
#include "UnrealFinalTurret.generated.h"

class ARoomManager;
class AUnrealFinalBullet;
class UAudioComponent;
class USoundWave;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class UNREALFINAL_API AUnrealFinalTurret : public AActor
{
	GENERATED_BODY()

public:
	AUnrealFinalTurret();

	void SetActiveRoom(ARoomManager* Room);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	bool LoadSettings();
	void ApplyRoomState();
	void ScheduleShot(float Delay);
	void FireShot();
	void FireMouthRows();
	void SpawnFootRing(const FVector& PlayerLocation);
	void SpawnEyeRing(const FVector& Center);
	void OnRingBulletRemoved(AUnrealFinalBullet* Bullet, bool bParried);
	void StartEyeCooldown();
	void ReactivateEye();
	void SetLightsEnabled(bool bEnabled);
	void FireNoseShot(const FVector& Origin, const FVector& Facing);
	void FinishNoseBurst();
	bool SpawnBullet(TSubclassOf<AUnrealFinalBullet> BulletClass, const FVector& Origin,
		const FVector& Direction, float HomingDelay = 0.0f, double ShotTime = -1.0);
	TSubclassOf<AUnrealFinalBullet> PickBulletClass() const;

	UPROPERTY(VisibleAnywhere, Category = "Turret")
	TObjectPtr<UStaticMeshComponent> BaseMesh;

	UPROPERTY(VisibleAnywhere, Category = "Turret")
	TObjectPtr<UStaticMeshComponent> HeadMesh;

	UPROPERTY(VisibleAnywhere, Category = "Turret")
	TObjectPtr<USceneComponent> ShotOrigin;

	UPROPERTY(VisibleAnywhere, Category = "Turret")
	TObjectPtr<UAudioComponent> AttackAudio;

	UPROPERTY()
	TObjectPtr<USoundWave> MouthAttackSound;

	UPROPERTY(EditDefaultsOnly, Category = "Turret")
	ETurretType TurretType = ETurretType::Hand;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (RowType = "/Script/UnrealFinal.TurretSettings",
		EditCondition = "TurretType == ETurretType::Hand", EditConditionHides))
	FDataTableRowHandle TurretSettings;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (RowType = "/Script/UnrealFinal.NoseSettings",
		EditCondition = "TurretType == ETurretType::Nose", EditConditionHides))
	FDataTableRowHandle NoseSettings;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (RowType = "/Script/UnrealFinal.EyeSettings",
		EditCondition = "TurretType == ETurretType::Eye", EditConditionHides))
	FDataTableRowHandle EyeSettings;

	/** Seconds after room entry before the first ring. A positive delay also waits for the full ring to fit. */
	UPROPERTY(EditInstanceOnly, Category = "Turret", meta = (ClampMin = "0.0", ForceUnits = "s",
		EditCondition = "TurretType == ETurretType::Eye", EditConditionHides))
	float EyeEntryDelay = 0.0f;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (RowType = "/Script/UnrealFinal.FootSettings",
		EditCondition = "TurretType == ETurretType::Foot", EditConditionHides))
	FDataTableRowHandle FootSettings;

	UPROPERTY(EditAnywhere, Category = "Turret", meta = (RowType = "/Script/UnrealFinal.MouthSettings",
		EditCondition = "TurretType == ETurretType::Mouth", EditConditionHides))
	FDataTableRowHandle MouthSettings;

	/** Charge in place and fire along the actor's local +X axis. */
	UPROPERTY(EditInstanceOnly, Category = "Turret", meta = (
		EditCondition = "TurretType == ETurretType::Mouth", EditConditionHides))
	bool bFixedMouthDirection = false;

	UPROPERTY(EditDefaultsOnly, Category = "Turret|Bullets")
	TSubclassOf<AUnrealFinalBullet> RedBullet;

	UPROPERTY(EditDefaultsOnly, Category = "Turret|Bullets")
	TSubclassOf<AUnrealFinalBullet> BlueBullet;

	UPROPERTY(EditDefaultsOnly, Category = "Turret|Bullets")
	TSubclassOf<AUnrealFinalBullet> WhiteBullet;

	UPROPERTY(Transient)
	TSubclassOf<AUnrealFinalBullet> NoseBurstBullet;

	UPROPERTY(Transient)
	TObjectPtr<ARoomManager> ActiveRoom;

	bool bSettingsLoaded = false;
	double NoseBurstStartTime = 0.0;
	FMouthSettings Mouth;
	TOptional<double> MouthFireStart;
	FVector MouthDirection = FVector::ZeroVector;
	int32 MouthRowsFired = 0;
	FTurretSettings Settings;
	float AttackPeriod = 0.0f;
	float RingRadius = 0.0f;
	float CenterDistance = 0.0f;
	int32 FootPatternIndex = 0;
	bool bWaitingForEyeEntry = false;
	TArray<TWeakObjectPtr<AUnrealFinalBullet>> RingBullets;
	FTimerHandle ShotTimer;
	int32 BurstSize = 0;
	int32 ShotsFired = 0;
};
