// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "MageVsZombiesCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UAnimSequence;
class UAnimSequenceBase;
class UAnimMontage;
class UMageHealthComponent;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AMageVsZombiesCharacter : public ACharacter
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;
	
protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> FireballAction;

	UPROPERTY(EditDefaultsOnly, Category="Input")
	TObjectPtr<UInputAction> FrostAction;

public:

	/** Constructor */
	AMageVsZombiesCharacter();	

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Combat")
	TObjectPtr<UMageHealthComponent> HealthComponent;
	void ReleaseSpell(UAnimSequenceBase* SourceAnimation);
	UFUNCTION(BlueprintCallable, Category="Spells")
	void CastFireball();
	UFUNCTION(BlueprintCallable, Category="Spells")
	void CastFrost();

	/** Direct fireball kills only. Splash leaves the zombie alive and does not score. */
	void RegisterZombieKill();

protected:

	UPROPERTY(EditDefaultsOnly, Category="Combat")
	TObjectPtr<UAnimSequence> DeathAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Spells")
	TObjectPtr<UAnimSequence> FireballAnimation;
	UPROPERTY(EditDefaultsOnly, Category="Spells")
	TObjectPtr<UAnimSequence> FrostAnimation;
	/** Splash size around impact (not flight range). Fireball already flies tens of meters. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spells", meta=(ClampMin="1", Units="cm"))
	float BlastRadius = 500.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spells", meta=(ClampMin="1"))
	float MaxSplashDamage = 45.f;
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Spells", meta=(ClampMin="1", Units="cm"))
	float FrostRadius = 450.f;
	UPROPERTY(EditDefaultsOnly, Category="Spells", meta=(ClampMin="0.05", Units="s"))
	float FreezeDuration = 1.5f;

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void FaceRotation(FRotator NewControlRotation, float DeltaTime) override;

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

private:
	void BeginCast(UAnimSequence* Animation);
	void CastEnded(UAnimMontage* Montage, bool bInterrupted);
	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> ActiveCast;
	UPROPERTY(Transient)
	TObjectPtr<UAnimSequence> PendingSpell;
	void HandleDeath();
	void RestartMatch();

	float SurvivalSeconds = 0.f;
	int32 ZombiesKilled = 0;
	int32 ZombiesInLevel = 0;
	bool bMatchOver = false;
	bool bRestartRequested = false;
};

