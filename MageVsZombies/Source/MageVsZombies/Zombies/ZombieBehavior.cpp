#include "Zombies/ZombieBehavior.h"
#include "Zombies/ZombieCharacter.h"
#include "MageVsZombiesCharacter.h"
#include "AIController.h"
#include "BehaviorTree/BehaviorTreeComponent.h"
#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"

namespace
{
	const FName TargetActorKey(TEXT("TargetActor"));
	const FName InMeleeRangeKey(TEXT("InMeleeRange"));

	AZombieCharacter* GetZombie(const UBehaviorTreeComponent& Tree)
	{
		const AAIController* Controller = Tree.GetAIOwner();
		return Controller ? Cast<AZombieCharacter>(Controller->GetPawn()) : nullptr;
	}
}

UBTService_ZombieTarget::UBTService_ZombieTarget(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NodeName = TEXT("Update Zombie Target");
	Interval = 0.15f;
	RandomDeviation = 0.02f;
	bCallTickOnSearchStart = true;
	INIT_SERVICE_NODE_NOTIFY_FLAGS();
}

void UBTService_ZombieTarget::TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	Super::TickNode(OwnerComp, NodeMemory, DeltaSeconds);
	AZombieCharacter* Zombie = GetZombie(OwnerComp);
	UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	if (!Zombie || !Blackboard)
	{
		return;
	}

	AMageVsZombiesCharacter* Hero = Cast<AMageVsZombiesCharacter>(UGameplayStatics::GetPlayerPawn(Zombie, 0));
	const bool bChasing = Zombie->UpdatePursuit(Hero);
	Blackboard->SetValueAsObject(TargetActorKey, bChasing ? Hero : nullptr);
	Blackboard->SetValueAsBool(InMeleeRangeKey, bChasing && Zombie->GetSquaredDistanceTo(Hero) <= FMath::Square(Zombie->AttackRange));
}

UBTTask_ZombieMelee::UBTTask_ZombieMelee(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	NodeName = TEXT("Zombie Melee Attack");
	INIT_TASK_NODE_NOTIFY_FLAGS();
}

EBTNodeResult::Type UBTTask_ZombieMelee::ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	AZombieCharacter* Zombie = GetZombie(OwnerComp);
	const UBlackboardComponent* Blackboard = OwnerComp.GetBlackboardComponent();
	AMageVsZombiesCharacter* Hero = Blackboard ? Cast<AMageVsZombiesCharacter>(Blackboard->GetValueAsObject(TargetActorKey)) : nullptr;
	return Zombie && Zombie->StartAttack(Hero) ? EBTNodeResult::InProgress : EBTNodeResult::Failed;
}

void UBTTask_ZombieMelee::TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds)
{
	const AZombieCharacter* Zombie = GetZombie(OwnerComp);
	if (!Zombie || !Zombie->IsAttacking())
	{
		FinishLatentTask(OwnerComp, Zombie ? EBTNodeResult::Succeeded : EBTNodeResult::Failed);
	}
}

EBTNodeResult::Type UBTTask_ZombieMelee::AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory)
{
	if (AZombieCharacter* Zombie = GetZombie(OwnerComp))
	{
		Zombie->StopAttack();
	}
	return EBTNodeResult::Aborted;
}
