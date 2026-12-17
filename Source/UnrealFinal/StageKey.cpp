#include "StageKey.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Materials/MaterialInterface.h"
#include "UnrealFinalCharacter.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	UMaterialInterface* StageGold()
	{
		static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(
			TEXT("/Game/Enemies/Turret/MI_TurretGlow.MI_TurretGlow"));
		return Gold.Object;
	}

	void AddStageBlock(AActor& Owner, USceneComponent* Parent, FName Name, UMaterialInterface* Material,
		FVector Center, FVector Size, FRotator Rotation = FRotator::ZeroRotator)
	{
		static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
		auto* Block = Owner.CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Block->SetupAttachment(Parent);
		Block->SetStaticMesh(Cube.Object);
		Block->SetMaterial(0, Material);
		Block->SetRelativeLocationAndRotation(Center, Rotation);
		Block->SetRelativeScale3D(Size / 100.0);
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Block->SetGenerateOverlapEvents(false);
		Block->SetCanEverAffectNavigation(false);
	}
}

ALockedPassage::ALockedPassage()
{
	auto* Frame = CreateDefaultSubobject<USceneComponent>(TEXT("PassageRoot"));
	SetRootComponent(Frame);

	// Both the front and the side of this cell are accessible from the room.
	auto* Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Barrier"));
	Body->SetupAttachment(Frame);
	Body->SetRelativeLocation(FVector(0, 0, 48));
	Body->InitBoxExtent(FVector(200, 200, 48));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Body->SetCollisionResponseToAllChannels(ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
	Body->SetGenerateOverlapEvents(false);
	Body->CanCharacterStepUpOn = ECB_No;

	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Graphite(
		TEXT("/Game/Enemies/Turret/MI_TurretGraphite.MI_TurretGraphite"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Ceramic(
		TEXT("/Game/Enemies/Turret/MI_TurretCeramic.MI_TurretCeramic"));
	AddStageBlock(*this, Frame, TEXT("Base"), Graphite.Object, {0, 0, 30}, {398, 398, 60});
	AddStageBlock(*this, Frame, TEXT("Rim"), Ceramic.Object, {0, 0, 62}, {394, 394, 12});
	AddStageBlock(*this, Frame, TEXT("Plate"), Graphite.Object, {0, 0, 68}, {368, 368, 8});

	// The lock faces up so it remains visible from the overhead camera.
	AddStageBlock(*this, Frame, TEXT("Shackle"), StageGold(), {-45, 0, 78}, {120, 116, 10});
	AddStageBlock(*this, Frame, TEXT("Cutout"), Graphite.Object, {-43, 0, 83}, {82, 78, 4});
	AddStageBlock(*this, Frame, TEXT("Lock"), StageGold(), {46, 0, 84}, {118, 166, 16});
	AddStageBlock(*this, Frame, TEXT("Keyhole"), Graphite.Object, {32, 0, 92}, {32, 32, 5}, {0, 45, 0});
	AddStageBlock(*this, Frame, TEXT("Slot"), Graphite.Object, {60, 0, 92}, {42, 16, 4});
}

AStageKey::AStageKey()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("KeyRoot")));
	auto* Trigger = CreateDefaultSubobject<USphereComponent>(TEXT("Pickup"));
	Trigger->SetupAttachment(GetRootComponent());
	Trigger->SetRelativeLocation(FVector(0, 0, 92));
	Trigger->InitSphereRadius(74.0f);
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);

	auto* Key = CreateDefaultSubobject<USceneComponent>(TEXT("Key"));
	Key->SetupAttachment(GetRootComponent());
	Key->SetRelativeLocationAndRotation(FVector(0, 0, 98), FRotator(55, 0, -30));

	// Draw the bow as a hollow five-pointed star in the key's local YZ plane.
	auto StarPoint = [](int32 Index)
	{
		const double Angle = Index * UE_DOUBLE_PI / 5.0;
		const double Radius = Index % 2 == 0 ? 50.0 : 25.0;
		return FVector(0, Radius * FMath::Sin(Angle), 41.0 + Radius * FMath::Cos(Angle));
	};
	for (int32 Index = 0; Index < 10; ++Index)
	{
		const FVector Start = StarPoint(Index);
		const FVector End = StarPoint(Index + 1);
		const FVector Edge = End - Start;
		const double Roll = FMath::RadiansToDegrees(FMath::Atan2(-Edge.Z, Edge.Y));
		AddStageBlock(*this, Key, FName(*FString::Printf(TEXT("StarEdge%d"), Index)), StageGold(),
			(Start + End) * 0.5, {10, Edge.Length() + 6, 10}, {0, 0, Roll});
	}
	AddStageBlock(*this, Key, TEXT("Shaft"), StageGold(), {0, 0, -32}, {14, 14, 98});
	AddStageBlock(*this, Key, TEXT("Tooth"), StageGold(), {0, 15, -73}, {12, 32, 14});
	AddStageBlock(*this, Key, TEXT("SecondTooth"), StageGold(), {0, 12, -48}, {12, 24, 12});

	auto* Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("KeyGlow"));
	Glow->SetupAttachment(GetRootComponent());
	Glow->SetRelativeLocation(FVector(0, 0, 96));
	Glow->SetLightColor(FLinearColor(1.0f, 0.55f, 0.08f));
	Glow->SetIntensity(320.0f);
	Glow->SetAttenuationRadius(260.0f);
	Glow->SetCastShadows(false);
}

void AStageKey::NotifyActorBeginOverlap(AActor* OtherActor)
{
	Super::NotifyActorBeginOverlap(OtherActor);
	const auto* Player = Cast<AUnrealFinalCharacter>(OtherActor);
	if (HasAuthority() && Player && Player->IsPlayerControlled() && Player->GetCurrentHP() > 0.0f
		&& IsValid(LockedPassage) && LockedPassage->Destroy())
	{
		Destroy();
	}
}
