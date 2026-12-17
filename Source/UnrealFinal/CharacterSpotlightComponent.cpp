#include "CharacterSpotlightComponent.h"

namespace
{
	constexpr float DefaultInnerConeAngle = 16.0f;
	constexpr float DefaultOuterConeAngle = 30.0f;
	constexpr float MaxOuterConeAngle = 88.9f;
	constexpr float DefaultAttenuationRadius = 650.0f;
	constexpr float AttenuationHeadroom = 1.35f;
}

UCharacterSpotlightComponent::UCharacterSpotlightComponent()
{
	SetMobility(EComponentMobility::Movable);
	SetAbsolute(false, true, false);
	SetRelativeLocation(FVector(0, 0, 320));
	SetRelativeRotation(FRotator(-90, 0, 0));

	SetUseInverseSquaredFalloff(true);
	SetIntensityUnits(ELightUnits::Candelas);
	SetIntensity(60.0f);
	SetLightFColor(FColor(255, 235, 211));
	SetAttenuationRadius(DefaultAttenuationRadius);
	SetInnerConeAngle(DefaultInnerConeAngle);
	SetOuterConeAngle(DefaultOuterConeAngle);
	SetSpecularScale(0.2f);
	SetCastShadows(false);
	SetIndirectLightingIntensity(0.0f);
	SetVolumetricScatteringIntensity(0.0f);
}

float UCharacterSpotlightComponent::SetGroundFootprintRadius(float GroundRadius, float HeightAboveGround)
{
	if (!FMath::IsFinite(GroundRadius) || GroundRadius <= 0.0f
		|| !FMath::IsFinite(HeightAboveGround) || HeightAboveGround <= 0.0f)
	{
		return 0.0f;
	}

	const float InnerRadiusRatio = FMath::Tan(FMath::DegreesToRadians(DefaultInnerConeAngle))
		/ FMath::Tan(FMath::DegreesToRadians(DefaultOuterConeAngle));
	const float MaxGroundRadius = HeightAboveGround * FMath::Tan(FMath::DegreesToRadians(MaxOuterConeAngle));
	const float EffectiveRadius = FMath::Min(GroundRadius, MaxGroundRadius);
	SetInnerConeAngle(FMath::RadiansToDegrees(FMath::Atan2(EffectiveRadius * InnerRadiusRatio, HeightAboveGround)));
	SetOuterConeAngle(FMath::RadiansToDegrees(FMath::Atan2(EffectiveRadius, HeightAboveGround)));

	const float DistanceToRim = FVector2f(EffectiveRadius, HeightAboveGround).Size();
	SetAttenuationRadius(FMath::Max(DefaultAttenuationRadius, DistanceToRim * AttenuationHeadroom));
	return EffectiveRadius;
}
