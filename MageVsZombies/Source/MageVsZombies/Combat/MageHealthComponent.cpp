#include "Combat/MageHealthComponent.h"
#include "GameFramework/Actor.h"

void UMageHealthComponent::BeginPlay()
{
	Super::BeginPlay();
	Health = MaxHealth;
	GetOwner()->OnTakeAnyDamage.AddDynamic(this, &UMageHealthComponent::ReceiveDamage);
	OnHealthChanged.Broadcast(GetHealthFraction());
}

void UMageHealthComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetOwner()->OnTakeAnyDamage.RemoveDynamic(this, &UMageHealthComponent::ReceiveDamage);
	Super::EndPlay(EndPlayReason);
}

void UMageHealthComponent::ReceiveDamage(AActor* DamagedActor, float Damage, const UDamageType* DamageType,
	AController* Instigator, AActor* DamageCauser)
{
	if (Damage <= 0.f || !IsAlive())
	{
		return;
	}

	Health = FMath::Max(0.f, Health - Damage);
	const bool bDied = !IsAlive();
	if (bDied)
	{
		DamagedActor->SetCanBeDamaged(false);
	}
	OnHealthChanged.Broadcast(GetHealthFraction());
	if (bDied)
	{
		OnDeath.Broadcast();
	}
}
