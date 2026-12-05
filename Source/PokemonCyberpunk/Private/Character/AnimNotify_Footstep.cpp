#include "Character/AnimNotify_Footstep.h"

#include "Character/WesCharacter.h"
#include "Components/SkeletalMeshComponent.h"

void UAnimNotify_Footstep::Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
    const FAnimNotifyEventReference& EventReference)
{
    Super::Notify(MeshComp, Animation, EventReference);

    if (const AWesCharacter* Wes = Cast<AWesCharacter>(MeshComp->GetOwner()))
    {
        Wes->PlayFootstep(FootBone);
    }
}
