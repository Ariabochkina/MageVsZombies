#include "Zombies/AnimNotifyState_ZombieMelee.h"
#include "Zombies/ZombieCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotifyState_ZombieMelee::NotifyBegin(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	float TotalDuration, const FAnimNotifyEventReference& EventReference)
{
	if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(MeshComp->GetOwner()))
	{
		Zombie->OpenHitWindow();
	}
}

void UAnimNotifyState_ZombieMelee::NotifyEnd(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	if (AZombieCharacter* Zombie = Cast<AZombieCharacter>(MeshComp->GetOwner()))
	{
		Zombie->CloseHitWindow();
	}
}
