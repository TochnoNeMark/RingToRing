#include "LevelDoor.h"

#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "UnrealFinalCharacter.h"
#include "UnrealFinalGameMode.h"
#include "UObject/ConstructorHelpers.h"

ALevelDoor::ALevelDoor()
{
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("DoorRoot")));

	UBoxComponent* Body = CreateDefaultSubobject<UBoxComponent>(TEXT("Body"));
	Body->SetupAttachment(GetRootComponent());
	Body->SetRelativeLocation(FVector(0, 0, 105));
	Body->InitBoxExtent(FVector(18, 110, 105));
	Body->SetCollisionProfileName(TEXT("BlockAllDynamic"));
	Body->SetGenerateOverlapEvents(false);

	Trigger = CreateDefaultSubobject<UBoxComponent>(TEXT("Trigger"));
	Trigger->SetupAttachment(GetRootComponent());
	Trigger->SetRelativeLocation(FVector(0, 0, 100));
	Trigger->InitBoxExtent(FVector(160, 160, 75));
	Trigger->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	Trigger->SetCollisionResponseToAllChannels(ECR_Ignore);
	Trigger->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
	Trigger->SetGenerateOverlapEvents(true);
	Trigger->SetCanEverAffectNavigation(false);
}

void ALevelDoor::Interact(AUnrealFinalCharacter& Player)
{
	if (!Player.IsPlayerControlled() || Player.GetCurrentHP() <= 0.0f || !Trigger->IsOverlappingActor(&Player))
	{
		return;
	}

	if (AUnrealFinalGameMode* GameMode = GetWorld()->GetAuthGameMode<AUnrealFinalGameMode>())
	{
		Activate(*GameMode);
	}
}

ANextLevelDoor::ANextLevelDoor()
{
	BuildFrame(false);
}

void ANextLevelDoor::Activate(AUnrealFinalGameMode& GameMode)
{
	GameMode.GoToLevel(NextLevel);
}

AVictoryDoor::AVictoryDoor()
{
	BuildFrame(true);
}

void AVictoryDoor::Activate(AUnrealFinalGameMode& GameMode)
{
	GameMode.WinGame();
}

void ALevelDoor::BuildFrame(bool bVictory)
{
	static const ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Graphite(
		TEXT("/Game/Enemies/Turret/MI_TurretGraphite.MI_TurretGraphite"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Ceramic(
		TEXT("/Game/Enemies/Turret/MI_TurretCeramic.MI_TurretCeramic"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Blue(
		TEXT("/Game/Projectiles/Variants/MI_Bullet_Blue.MI_Bullet_Blue"));
	static const ConstructorHelpers::FObjectFinder<UMaterialInterface> Gold(
		TEXT("/Game/Enemies/Turret/MI_TurretGlow.MI_TurretGlow"));
	UMaterialInterface* Trim = bVictory ? Gold.Object : Blue.Object;

	auto AddBlock = [this](USceneComponent* Parent, FName Name, UMaterialInterface* Material,
		FVector Center, FVector Size, float Roll = 0.0f)
	{
		UStaticMeshComponent* Block = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Block->SetupAttachment(Parent);
		Block->SetStaticMesh(Cube.Object);
		Block->SetMaterial(0, Material);
		Block->SetRelativeLocationAndRotation(Center, FRotator(0, 0, Roll));
		Block->SetRelativeScale3D(Size / 100.0);
		Block->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Block->SetGenerateOverlapEvents(false);
		Block->SetCanEverAffectNavigation(false);
	};

	USceneComponent* Frame = GetRootComponent();
	AddBlock(Frame, TEXT("Panel"), Graphite.Object, {0, 0, 106}, {24, 164, 212});
	AddBlock(Frame, TEXT("CenterLine"), Trim, {0, 0, 106}, {26, 3, 212});
	AddBlock(Frame, TEXT("LeftPost"), Ceramic.Object, {0, -96, 100}, {42, 28, 200});
	AddBlock(Frame, TEXT("RightPost"), Ceramic.Object, {0, 96, 100}, {42, 28, 200});
	AddBlock(Frame, TEXT("LeftStrip"), Trim, {0, -78, 100}, {40, 8, 200});
	AddBlock(Frame, TEXT("RightStrip"), Trim, {0, 78, 100}, {40, 8, 200});
	AddBlock(Frame, TEXT("Sill"), Graphite.Object, {0, 0, 4}, {60, 220, 8});
	AddBlock(Frame, TEXT("Threshold"), Trim, {22, 0, 9}, {12, 148, 2});

	// Tilt the sign towards the overhead camera.
	USceneComponent* Sign = CreateDefaultSubobject<USceneComponent>(TEXT("Sign"));
	Sign->SetupAttachment(Frame);
	Sign->SetRelativeLocationAndRotation(FVector(4, 0, 217), FRotator(52, 0, 0));
	AddBlock(Sign, TEXT("Lintel"), Graphite.Object, {0, 0, 0}, {18, 220, 60});
	if (bVictory)
	{
		AddBlock(Sign, TEXT("Diamond"), Trim, {10, 0, 0}, {3, 34, 34}, 45);
		AddBlock(Sign, TEXT("Inset"), Graphite.Object, {12, 0, 0}, {2, 19, 19}, 45);
		AddBlock(Sign, TEXT("Gem"), Trim, {14, 0, 0}, {3, 9, 9}, 45);
	}
	else
	{
		AddBlock(Sign, TEXT("UpperLeft"), Trim, {10, -13, 9}, {3, 32, 7}, -27);
		AddBlock(Sign, TEXT("UpperRight"), Trim, {10, 13, 9}, {3, 32, 7}, 27);
		AddBlock(Sign, TEXT("LowerLeft"), Trim, {10, -13, -9}, {3, 32, 7}, -27);
		AddBlock(Sign, TEXT("LowerRight"), Trim, {10, 13, -9}, {3, 32, 7}, 27);
	}

	UPointLightComponent* Glow = CreateDefaultSubobject<UPointLightComponent>(TEXT("DoorGlow"));
	Glow->SetupAttachment(Frame);
	Glow->SetRelativeLocation(FVector(55, 0, 105));
	Glow->SetLightColor(bVictory ? FLinearColor(1.0f, 0.48f, 0.08f) : FLinearColor(0.06f, 0.42f, 1.0f));
	Glow->SetIntensity(320.0f);
	Glow->SetAttenuationRadius(270.0f);
	Glow->SetCastShadows(false);
}
