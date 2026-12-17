#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "PlayerMovementSettings.h"
#include "UnrealFinalCharacter.generated.h"

class ALevelDoor;
class AUnrealFinalBullet;
class UAnimSequence;
class UAudioComponent;
class UBlendSpace;
class UCameraComponent;
class UCharacterSpotlightComponent;
class UDamageType;
class UDataTable;
class UEnhancedInputLocalPlayerSubsystem;
class UInputMappingContext;
class UParryFlashComponent;
class USoundWave;
class USpringArmComponent;
class UStaticMeshComponent;
struct FInputActionValue;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FUnrealFinalPlayerDied);

UCLASS()
class UNREALFINAL_API AUnrealFinalCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AUnrealFinalCharacter();

	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual bool ShouldTakeDamage(float Damage, const FDamageEvent& DamageEvent,
		AController* EventInstigator, AActor* DamageCauser) const override;

	UPROPERTY(BlueprintAssignable, Category = "Health")
	FUnrealFinalPlayerDied OnPlayerDied;

	ALevelDoor* FindNearbyDoor() const;
	float GetHitFlashAlpha() const;

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetHealthPercent() const { return CurrentHP / MaxHP; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetCurrentHP() const { return CurrentHP; }

	UFUNCTION(BlueprintPure, Category = "Health")
	float GetMaxHP() const { return MaxHP; }

	UFUNCTION(BlueprintCallable, Category = "Health")
	void SetCurrentHP(float Health);

	// Starts the shot and returns the delay until the curtain cue.
	float BeginEndSequence(bool bVictory);

	UFUNCTION(BlueprintPure, Category = "Enhanced Mode")
	bool IsEnhanced() const { return bEnhanced; }

	UFUNCTION(BlueprintPure, Category = "Enhanced Mode")
	int32 GetDebtPercent() const { return DebtPercent; }

	float GetDebtHP() const { return MaxHP * DebtPercent / 100.0f; }
	void RestoreEnhancedMode(int32 SavedDebtPercent);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;
	virtual void DestroyPlayerInputComponent() override;

private:
	enum class EParryPhase : uint8 { Red, Blue };

	void Move(const FInputActionValue& Value);
	void UseDoor();
	void PressParry();
	void BeginBlueParryHold();
	void ReleaseParry();
	void ResetParryHold();
	void BeginModeHold();
	void ReleaseModeHold();
	void CancelModeHold();
	void CheckModeHold();
	void UpdateHoldSpeed();
	void UpdateParryRadius();
	bool ParryBullets(EParryPhase Phase);
	void StartParryCooldown(float Elapsed = 0.0f);
	void RestoreSpotlightColor();
	void UpdateEndSequence(float Elapsed);
	void FrameEndShot(FMinimalViewInfo& View, float Elapsed) const;

	UFUNCTION()
	void HandleDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* InstigatedBy, AActor* DamageCauser);

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<USpringArmComponent> CameraBoom;

	UPROPERTY(VisibleAnywhere, Category = "Camera")
	TObjectPtr<UCameraComponent> FollowCamera;

	UPROPERTY(VisibleAnywhere, Category = "Lighting")
	TObjectPtr<UCharacterSpotlightComponent> CharacterSpotlight;

	UPROPERTY(VisibleAnywhere, Category = "Parry")
	TObjectPtr<UParryFlashComponent> ParryFlash;

	UPROPERTY(VisibleAnywhere, Category = "Enhanced Mode")
	TObjectPtr<UStaticMeshComponent> JesterMask;

	UPROPERTY(VisibleAnywhere, Category = "Enhanced Mode")
	TObjectPtr<UAudioComponent> ClownLaugh;

	UPROPERTY()
	TObjectPtr<USoundWave> ParrySound;

	UPROPERTY()
	TObjectPtr<USoundWave> ParrySuccessSound;

	UPROPERTY()
	TSubclassOf<AUnrealFinalBullet> RedBullet;

	UPROPERTY()
	TSubclassOf<AUnrealFinalBullet> BlueBullet;

	UPROPERTY()
	TSubclassOf<AUnrealFinalBullet> WhiteBullet;

	UPROPERTY()
	TSubclassOf<AUnrealFinalBullet> BlackBullet;

	UPROPERTY()
	TObjectPtr<UDataTable> PlayerSettings;

	UPROPERTY()
	TObjectPtr<UBlendSpace> LocomotionBlendSpace;

	UPROPERTY()
	TObjectPtr<UAnimSequence> DeathAnimation;

	UPROPERTY()
	TObjectPtr<UAnimSequence> BowAnimation;

	UPROPERTY()
	TObjectPtr<USoundWave> StageSound;

	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> MovementMapping;

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
	FTimerHandle ParryTimer;
	FTimerHandle ParryHoldTimer;
	FTimerHandle ParryLightTimer;
	bool bBlueParryHeld = false;
	TOptional<double> ModeHoldStart;
	TOptional<float> WalkSpeedBeforeHold;
	float SlowedMoveSpeed = FPlayerMovementSettings{}.SlowedMoveSpeed;
	bool bEnhanced = false;
	int32 DebtPercent = 0;
	FColor SavedSpotlightColor = FColor::White;
	float BaseSpotlightRadius = FPlayerMovementSettings{}.SpotlightRadius;
	float ParryRadius = 0.0f;
	float ParryTargetRadius = FPlayerMovementSettings{}.ParryTargetRadius;
	float ParryCooldown = FPlayerMovementSettings{}.ParryCooldown;
	float HitInvulnerabilityDuration = FPlayerMovementSettings{}.HitInvulnerabilityDuration;
	TOptional<double> LastBulletHitTime;
	TOptional<double> ResultStartTime;
	bool bVictorySequence = false;
	bool bResultAnimationStarted = false;
	FRotator StartFacing = FRotator::ZeroRotator;
	float StageSoundTime = 0.0f;
	float StageLightIntensity = 0.0f;
	bool bStageSoundStarted = false;
	float CurrentHP = 100.0f;
	float MaxHP = 100.0f;
};
