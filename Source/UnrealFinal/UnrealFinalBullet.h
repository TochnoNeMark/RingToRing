#pragma once

#include "Engine/DataTable.h"
#include "GameFramework/Actor.h"
#include "UnrealFinalBullet.generated.h"

class ARoomManager;
struct FBulletSettings;

enum class EBulletDamageTarget : uint8
{
	None,
	Player,
	Enemies
};

UENUM(BlueprintType)
enum class EBulletMovementType : uint8
{
	Straight,
	Homing,
	Trajectory
};

UCLASS(Blueprintable)
class UNREALFINAL_API AUnrealFinalBullet : public AActor
{
	GENERATED_BODY()

public:
	AUnrealFinalBullet();

	UFUNCTION(BlueprintPure, Category = "Bullet")
	float GetSpeedMagnitude() const;

	UFUNCTION(BlueprintPure, Category = "Bullet")
	float GetDamage() const;

	UFUNCTION(BlueprintCallable, Category = "Bullet|Movement")
	void SetBulletDirection(FVector NewDirection);

	UFUNCTION(BlueprintCallable, Category = "Bullet|Movement")
	void SetBulletMovementType(EBulletMovementType NewMovementType);

	UFUNCTION(BlueprintCallable, Category = "Bullet|Movement")
	void MoveAlongDirection(FVector NewDirection, float Distance);

	UFUNCTION(BlueprintPure, Category = "Bullet|Movement")
	FVector GetAimDirection(const AActor* Target) const;

	UFUNCTION(BlueprintCallable, Category = "Bullet|Movement")
	void AdvanceTrajectory(float Distance);

	UFUNCTION(BlueprintNativeEvent, Category = "Bullet|Movement")
	void SampleTrajectory(float AngleDegrees, float Radius, FVector& LocalOffset, FVector& LocalDirection) const;
	virtual void SampleTrajectory_Implementation(
		float AngleDegrees, float Radius, FVector& LocalOffset, FVector& LocalDirection) const;

	void SetRoom(ARoomManager* Room);
	bool IsInsideRoom(const FVector& Position) const;
	void InitializePlayerParry(const FVector& ShotDirection, const AUnrealFinalBullet& Incoming);
	void PrepareMouthShot(double ShotTime);
	void PrepareHomingLaunch(float Delay);
	void PrepareEyeOrbit(const FVector& RadialDirection, float Radius);
	void ReleaseEyeOrbit();

	/** The Eye binds only its own orbiting shots, before FinishSpawning. */
	DECLARE_DELEGATE_TwoParams(FOnRingBulletRemoved, AUnrealFinalBullet*, bool /*bParried*/);
	FOnRingBulletRemoved OnRingBulletRemoved;
	bool IsRingBullet() const { return OnRingBulletRemoved.IsBound(); }
	EBulletDamageTarget GetDamageTarget() const;
	float GetSpeedMultiplier() const { return SpeedMultiplier; }
	float GetMovementSeconds(float DeltaSeconds) const;
	void AdvanceBulletMovement(float DeltaSeconds, float Speed, AActor* Target);

protected:
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Bullet|Movement")
	void UpdateBulletMovement(float DeltaSeconds, float SpeedMagnitude, AActor* Target);

private:
	void Launch();
	const FBulletSettings* FindBulletSettings() const;
	float GetAimAngle() const;
	void ApplyLightRadius();
	void ResetTrajectory();

	UPROPERTY(EditDefaultsOnly, Category = "Bullet", meta = (RowType = "/Script/UnrealFinal.BulletSettings"))
	FDataTableRowHandle BulletSettings;

	UPROPERTY()
	TObjectPtr<UDataTable> SharedBulletSettings;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Movement", meta = (AllowPrivateAccess = "true"))
	EBulletMovementType MovementType = EBulletMovementType::Straight;

	/** Initial heading in the XY plane. The Z component is ignored. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Movement", meta = (AllowPrivateAccess = "true"))
	FVector Direction = FVector::ForwardVector;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Bullet|Movement", meta = (AllowPrivateAccess = "true"))
	FVector CurrentDirection = FVector::ForwardVector;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Movement",
		meta = (AllowPrivateAccess = "true", ClampMin = "1.0", ForceUnits = "cm"))
	float TrajectoryRadius = 240.0f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Bullet|Movement",
		meta = (AllowPrivateAccess = "true", ClampMin = "0.0", ClampMax = "360.0", ForceUnits = "deg"))
	float TrajectoryArcAngle = 360.0f;

	TWeakObjectPtr<ARoomManager> SourceRoom;
	float SpeedMultiplier = 1.0f;
	double ScheduledShotTime = -1.0;
	float HomingLaunchDelay = 0.0f;
	FTimerHandle LaunchTimer;
	FVector TrajectoryOrigin = FVector::ZeroVector;
	FQuat TrajectoryBasis = FQuat::Identity;
	double TrajectoryDistance = 0.0;
};
