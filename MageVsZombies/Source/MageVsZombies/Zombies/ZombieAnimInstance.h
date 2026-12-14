#pragma once

#include "CoreMinimal.h"
#include "Animation/AnimInstance.h"
#include "ZombieAnimInstance.generated.h"

UCLASS()
class UZombieAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Movement")
	float GroundSpeed = 0.f;

	virtual void NativeUpdateAnimation(float DeltaSeconds) override;
};
