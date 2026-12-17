#pragma once

#include "Components/PointLightComponent.h"
#include "ParryFlashComponent.generated.h"

class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;

UCLASS()
class UNREALFINAL_API UParryFlashComponent : public UPointLightComponent
{
	GENERATED_BODY()

public:
	UParryFlashComponent();

	void PlayFlash();
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	void UpdateFlash(float Progress);

	UPROPERTY()
	TObjectPtr<UStaticMesh> SparkMesh;

	UPROPERTY()
	TObjectPtr<UMaterialInterface> SparkMaterial;

	UPROPERTY(Transient)
	TArray<TObjectPtr<UStaticMeshComponent>> Sparks;

	float Elapsed = 0.0f;
};
