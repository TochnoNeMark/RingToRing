#pragma once

#include "Components/SpotLightComponent.h"
#include "CharacterSpotlightComponent.generated.h"

UCLASS(ClassGroup = (Lights), Blueprintable, meta = (BlueprintSpawnableComponent, DisplayName = "Character Spotlight"))
class UNREALFINAL_API UCharacterSpotlightComponent : public USpotLightComponent
{
	GENERATED_BODY()

public:
	UCharacterSpotlightComponent();

	/** Returns the effective radius after limiting the light cone. */
	float SetGroundFootprintRadius(float GroundRadius, float HeightAboveGround);
};
