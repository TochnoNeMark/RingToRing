#pragma once

#include "Engine/DataTable.h"
#include "TurretSettings.generated.h"

UENUM(BlueprintType)
enum class ETurretType : uint8
{
	Hand,
	Nose,
	Eye,
	Foot,
	Mouth
};

USTRUCT(BlueprintType)
struct FMouthSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float AimDuration = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float AttackDuration = 5.0f;

	/** Total across all four lanes. Each row is fired together. */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1"))
	int32 BulletsPerSecond = 60;

	/** Time between the end of firing and the start of the next aim. */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float AttackCooldown = 5.0f;
};

USTRUCT(BlueprintType)
struct FFootSettings : public FTableRowBase
{
	GENERATED_BODY()

	/** Initial distance from the ring center to each bullet (r). */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float RingRadius = 100.0f;

	/** Horizontal distance from the player to the random ring center (R). */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float CenterDistance = 400.0f;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float AttackPeriod = 3.0f;
};

USTRUCT(BlueprintType)
struct FEyeSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float RingRadius = 150.0f;

	/** Cooldown starts on the first parry or when the last orbiting bullet hits the player or room boundary. */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float AttackPeriod = 60.0f;
};

USTRUCT(BlueprintType)
struct FNoseSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1"))
	int32 MinBullets = 6;

	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "1"))
	int32 MaxBullets = 10;

	/** Time between consecutive shots of one single-color burst. */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float ShotInterval = 0.25f;

	/** Minimum time between the starts of two bursts. */
	UPROPERTY(EditAnywhere, Category = "Attack", meta = (ClampMin = "0.01", ForceUnits = "s"))
	float AttackPeriod = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 RedChance = 70;

	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 BlueChance = 25;

	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 WhiteChance = 5;
};

USTRUCT(BlueprintType)
struct FTurretSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Burst", meta = (ClampMin = "1"))
	int32 MinBullets = 3;

	UPROPERTY(EditAnywhere, Category = "Burst", meta = (ClampMin = "1"))
	int32 MaxBullets = 10;

	/** Time from the last shot to the first shot of the next burst. */
	UPROPERTY(EditAnywhere, Category = "Burst", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float AttackCooldown = 3.0f;

	UPROPERTY(EditAnywhere, Category = "Burst", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float ShotInterval = 0.25f;

	/** Relative color weights. Values summing to 100 are percentages. */
	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 RedChance = 70;

	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 BlueChance = 25;

	UPROPERTY(EditAnywhere, Category = "Color", meta = (ClampMin = "0", ClampMax = "100"))
	int32 WhiteChance = 5;

	/** Full opening angle in the XY plane. Every third shot ignores spread. */
	UPROPERTY(EditAnywhere, Category = "Aim", meta = (ClampMin = "0.0", ClampMax = "360.0", ForceUnits = "deg"))
	float SpreadAngle = 60.0f;
};
