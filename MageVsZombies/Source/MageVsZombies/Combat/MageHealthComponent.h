#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "MageHealthComponent.generated.h"

DECLARE_MULTICAST_DELEGATE(FMageOnDeath);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FMageHealthChanged, float, HealthFraction);

UCLASS(ClassGroup=(Combat), meta=(BlueprintSpawnableComponent))
class UMageHealthComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category="Health", meta=(ClampMin="1"))
	float MaxHealth = 100.f;

	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category="Health")
	float Health = 100.f;

	/** Player: left HUD. Zombie: yellow number above the head. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category="Health", meta=(DisplayName="Show HP Numbers"))
	bool bShowHPNumbers = true;

	UFUNCTION(BlueprintPure, Category="Health")
	bool IsAlive() const { return Health > 0.f; }

	UFUNCTION(BlueprintPure, Category="Health")
	float GetHealthFraction() const
	{
		return MaxHealth > 0.f ? FMath::Clamp(Health / MaxHealth, 0.f, 1.f) : 0.f;
	}

	UPROPERTY(BlueprintAssignable, Category="Health")
	FMageHealthChanged OnHealthChanged;

	FMageOnDeath OnDeath;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
		AController* Instigator, AActor* DamageCauser);
};
