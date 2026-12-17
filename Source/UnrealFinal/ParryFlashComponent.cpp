#include "ParryFlashComponent.h"

#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "GameFramework/Actor.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr float FlashDuration = 0.28f;
	constexpr int32 SparkCount = 12;
}

UParryFlashComponent::UParryFlashComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
	bAutoActivate = false;
	SetMobility(EComponentMobility::Movable);
	SetAbsolute(false, true, false);
	SetVisibility(false);
	SetCastShadows(false);
	SetUseInverseSquaredFalloff(true);
	SetIntensityUnits(ELightUnits::Candelas);
	SetLightColor(FLinearColor(0.521569f, 0.360784f, 0.698039f), false);
	SetAttenuationRadius(195.0f);

	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Sphere(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Black(
		TEXT("/Game/Projectiles/Variants/MI_Bullet_Black.MI_Bullet_Black"));
	SparkMesh = Sphere.Object;
	SparkMaterial = Black.Object;
}

void UParryFlashComponent::PlayFlash()
{
	if (Sparks.IsEmpty())
	{
		for (int32 Index = 0; Index < SparkCount; ++Index)
		{
			UStaticMeshComponent* Spark = NewObject<UStaticMeshComponent>(GetOwner());
			Spark->SetupAttachment(this);
			Spark->SetMobility(EComponentMobility::Movable);
			Spark->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Spark->SetGenerateOverlapEvents(false);
			Spark->SetCanEverAffectNavigation(false);
			Spark->SetCastShadow(false);
			Spark->SetStaticMesh(SparkMesh);
			Spark->SetMaterial(0, SparkMaterial);
			Spark->SetRelativeRotation(FRotator(0.0, Index * 360.0 / SparkCount, 0.0));
			Spark->RegisterComponent();
			Sparks.Add(Spark);
		}
	}

	Elapsed = 0.0f;
	UpdateFlash(0.0f);
	SetVisibility(true, true);
	SetComponentTickEnabled(true);
}

void UParryFlashComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);
	Elapsed += DeltaTime;
	if (Elapsed >= FlashDuration)
	{
		SetVisibility(false, true);
		SetComponentTickEnabled(false);
		return;
	}
	UpdateFlash(Elapsed / FlashDuration);
}

void UParryFlashComponent::UpdateFlash(float Progress)
{
	const float Remaining = 1.0f - Progress;
	const float Expansion = 1.0f - FMath::Square(Remaining);
	SetIntensity(36.0f * FMath::Square(Remaining));

	for (int32 Index = 0; Index < Sparks.Num(); ++Index)
	{
		UStaticMeshComponent* Spark = Sparks[Index];
		const float Size = Index % 2 == 0 ? 1.0f : 0.72f;
		const float Radius = 43.0f + 92.0f * Expansion * Size;
		Spark->SetRelativeLocation(Spark->GetRelativeRotation().Vector() * Radius);
		Spark->SetRelativeScale3D(FVector(0.36, 0.18, 0.18) * (Size * Remaining));
	}
}
