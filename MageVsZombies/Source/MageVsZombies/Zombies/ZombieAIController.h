#pragma once

#include "CoreMinimal.h"
#include "AIController.h"
#include "ZombieAIController.generated.h"

UCLASS()
class AZombieAIController : public AAIController
{
	GENERATED_BODY()

	virtual void OnPossess(APawn* InPawn) override;
};
