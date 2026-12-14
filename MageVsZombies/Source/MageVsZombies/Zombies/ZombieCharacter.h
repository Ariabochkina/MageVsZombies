#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "ZombieCharacter.generated.h"

class AMageVsZombiesCharacter;
class UAnimMontage;
class UAnimSequence;
class UBehaviorTree;
class UMageHealthComponent;
class USphereComponent;
class UTextRenderComponent;

UENUM()
enum class EZombiePursuitState : uint8 { Walking, Roaring, Staggered, Frozen, Running };

UCLASS()
class AZombieCharacter : public ACharacter
{
	GENERATED_BODY()

public:
	AZombieCharacter();

	UPROPERTY(EditDefaultsOnly, Category="Zombie|AI")
	TObjectPtr<UBehaviorTree> BehaviorTree;

	/** Starts walking chase. Keep larger than RoarRadius so the mage has a fireball window. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zombie|AI", meta=(ClampMin="0", Units="cm"))
	float DetectionRadius = 1800.f;

	/** Roar then sprint. Closer than comfortable fireball range so mid-range shots stay on walking zombies. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zombie|Pursuit", meta=(ClampMin="0", Units="cm"))
	float RoarRadius = 500.f;

	/** Faster than walk, slower than the mage (500) so kiting after a roar is still possible. */
	UPROPERTY(EditDefaultsOnly, Category="Zombie|Pursuit", meta=(ClampMin="1", Units="cm/s"))
	float RunSpeed = 380.f;

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Pursuit", meta=(ClampMin="0.05", Units="s"))
	float BlastStaggerDuration = 0.75f;

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Animation")
	TObjectPtr<UAnimSequence> RoarAnimation;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Zombie|Melee", meta=(ClampMin="1", Units="cm"))
	float AttackRange = 130.f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Zombie")
	TObjectPtr<UMageHealthComponent> HealthComponent;

	/** Yellow HP number above the head, same style as FirstGame state marks. */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Zombie")
	TObjectPtr<UTextRenderComponent> HealthText;

	bool UpdatePursuit(AMageVsZombiesCharacter* Hero);
	void ReceiveBlast(float Damage, AActor* Caster);
	void Freeze(float Duration);

	bool StartAttack(AMageVsZombiesCharacter* Target);
	bool IsAttacking() const { return AttackMontage != nullptr; }
	void StopAttack();
	void OpenHitWindow();
	void CloseHitWindow();

protected:
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

private:
	using EPursuitState = EZombiePursuitState;
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Zombie|Pursuit")
	EZombiePursuitState PursuitState = EZombiePursuitState::Walking;
	UPROPERTY(VisibleInstanceOnly, Transient, Category="Zombie|Pursuit")
	TWeakObjectPtr<AMageVsZombiesCharacter> TrackedHero;
	FTimerHandle RecoveryTimer;
	bool bAlertedBySpell = false;
	bool bRoarSpent = false;
	float WalkingSpeed = 0.f;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> RoarMontage;

	void PausePursuit(EPursuitState NewState);
	void StartRunning();
	void ResumeWalking();
	void InterruptActions();
	void RoarEnded(UAnimMontage* Montage, bool bInterrupted);

	UPROPERTY(VisibleAnywhere, Category="Zombie|Melee")
	TObjectPtr<USphereComponent> HandCollision;

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Melee")
	FName AttackSocket = TEXT("RightHand");

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Melee", meta=(ClampMin="0"))
	float HitDamage = 25.f;

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Animation")
	TObjectPtr<UAnimSequence> AttackAnimation;

	UPROPERTY(EditDefaultsOnly, Category="Zombie|Animation")
	TObjectPtr<UAnimSequence> DeathAnimation;

	UPROPERTY(Transient)
	TObjectPtr<UAnimMontage> AttackMontage;

	bool bDealtDamage = false;

	void AttackEnded(UAnimMontage* Montage, bool bInterrupted);
	void HandleDeath();
	void RefreshHealthText();

	UFUNCTION()
	void OnHealthChanged(float HealthFraction);

	UFUNCTION()
	void OnHandOverlap(UPrimitiveComponent* OverlappedComponent, AActor* OtherActor,
		UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);
};
