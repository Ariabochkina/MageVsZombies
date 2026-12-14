#include "Zombies/ZombieAIController.h"
#include "Zombies/ZombieCharacter.h"
#include "BehaviorTree/BehaviorTree.h"

void AZombieAIController::OnPossess(APawn* InPawn)
{
	Super::OnPossess(InPawn);
	const AZombieCharacter* Zombie = Cast<AZombieCharacter>(InPawn);
	if (Zombie && Zombie->BehaviorTree)
	{
		RunBehaviorTree(Zombie->BehaviorTree);
	}
}
