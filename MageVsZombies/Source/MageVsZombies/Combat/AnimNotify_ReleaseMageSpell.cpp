#include "Combat/AnimNotify_ReleaseMageSpell.h"
#include "MageVsZombiesCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_ReleaseMageSpell::Notify(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, const FAnimNotifyEventReference& EventReference)
{
	Super::Notify(Mesh, Animation, EventReference);
	if (AMageVsZombiesCharacter* Hero = Mesh ? Cast<AMageVsZombiesCharacter>(Mesh->GetOwner()) : nullptr)
	{
		Hero->ReleaseSpell(Animation);
	}
}
