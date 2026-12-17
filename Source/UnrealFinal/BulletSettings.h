#pragma once

#include "Engine/DataTable.h"
#include "BulletSettings.generated.h"

USTRUCT(BlueprintType)
struct FBulletSettings : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, Category = "Lighting", meta = (ClampMin = "1.0", ForceUnits = "cm"))
	float LightRadius = 180.0f;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.0", ForceUnits = "cm/s"))
	float SpeedMagnitude = 1200.0f;

	UPROPERTY(EditAnywhere, Category = "Movement", meta = (ClampMin = "0.0", ClampMax = "180.0", ForceUnits = "deg"))
	float AimAngle = 45.0f;

	UPROPERTY(EditAnywhere, Category = "Health", meta = (ClampMin = "0.0"))
	float Damage = 10.0f;
};
