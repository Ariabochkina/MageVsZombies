#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_ReleaseMageSpell.generated.h"

UCLASS(meta=(DisplayName="Release Mage Spell"))
class UAnimNotify_ReleaseMageSpell : public UAnimNotify
{
	GENERATED_BODY()
	virtual void Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference) override;
};
