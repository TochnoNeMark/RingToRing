#pragma once

#include "Engine/DataTable.h"
#include "PlayerMovementSettings.generated.h"

USTRUCT(BlueprintType)
struct FPlayerMovementSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.01", ForceUnits = "cm/s"))
	float MoveSpeed = 180.0f;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float SlowedMoveSpeed = 175.0f;

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0.01"))
	float MaxHP = 100.0f;

	/** Seconds of protection after a damaging bullet hit. Zero disables protection. */
	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float HitInvulnerabilityDuration = 1.0f;

	/** Radius of the spotlight on flat ground at the player's feet. */
	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (ClampMin = "0.01", UIMax = "2000.0", ForceUnits = "cm"))
	float SpotlightRadius = 238.0f;

	/** Search for the nearest enemy within this distance of the player in XY. */
	UPROPERTY(EditAnywhere, Category = "Parry", meta = (ClampMin = "0.0", ForceUnits = "cm"))
	float ParryTargetRadius = 1000.0f;

	UPROPERTY(EditAnywhere, Category = "Parry", meta = (ClampMin = "0.0", ForceUnits = "s"))
	float ParryCooldown = 1.0f;
};
