#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MageSpellEffect.generated.h"

class AZombieCharacter;
class UMaterialInterface;
class UNiagaraComponent;
class UNiagaraSystem;
class UProjectileMovementComponent;
class USphereComponent;
class UStaticMeshComponent;

UCLASS()
class AMageSpellEffect : public AActor
{
	GENERATED_BODY()

public:
	AMageSpellEffect();
	void Launch(const FVector& Direction, float Radius, float Damage);
	void ReleaseFrost(float Radius, float Duration);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<USphereComponent> Collision;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Orb;
	UPROPERTY()
	TObjectPtr<UNiagaraComponent> FireFlight;
	UPROPERTY()
	TObjectPtr<UProjectileMovementComponent> Projectile;
	UPROPERTY()
	TObjectPtr<UMaterialInterface> Glow;
	UPROPERTY()
	TObjectPtr<UNiagaraSystem> FireBurst;

	float EffectRadius = 0.f;
	float SplashDamage = 0.f;
	float PulseAge = 0.f;
	bool bResolved = false;

	UFUNCTION()
	void Impact(const FHitResult& Hit);
	void BeginPulse(const FLinearColor& Color);
	void ColorOrb(const FLinearColor& Color);
	void AffectNearby(const FVector& Origin, float FreezeDuration, AActor* DirectHit);
	AZombieCharacter* FindDirectVictim(const FVector& ImpactPoint, AActor* HitActor) const;
	bool IsBlockedByWall(const FVector& From, const FVector& To, const FCollisionQueryParams& Query) const;
};
