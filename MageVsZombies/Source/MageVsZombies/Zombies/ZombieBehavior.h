#pragma once

#include "CoreMinimal.h"
#include "BehaviorTree/BTService.h"
#include "BehaviorTree/BTTaskNode.h"
#include "ZombieBehavior.generated.h"

/** Publishes TargetActor (Object: Actor) and InMeleeRange (Bool) to the zombie blackboard. */
UCLASS()
class UBTService_ZombieTarget : public UBTService
{
	GENERATED_BODY()

public:
	UBTService_ZombieTarget(const FObjectInitializer& ObjectInitializer);

private:
	virtual void TickNode(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
};

UCLASS()
class UBTTask_ZombieMelee : public UBTTaskNode
{
	GENERATED_BODY()

public:
	UBTTask_ZombieMelee(const FObjectInitializer& ObjectInitializer);

private:
	virtual EBTNodeResult::Type ExecuteTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
	virtual void TickTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory, float DeltaSeconds) override;
	virtual EBTNodeResult::Type AbortTask(UBehaviorTreeComponent& OwnerComp, uint8* NodeMemory) override;
};
