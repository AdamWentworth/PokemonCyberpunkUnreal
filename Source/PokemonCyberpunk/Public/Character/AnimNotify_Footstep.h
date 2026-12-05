#pragma once

#include "Animation/AnimNotifies/AnimNotify.h"
#include "AnimNotify_Footstep.generated.h"

// Placed at a foot plant in a walking or running animation.
UCLASS(meta = (DisplayName = "Footstep"))
class POKEMONCYBERPUNK_API UAnimNotify_Footstep : public UAnimNotify
{
    GENERATED_BODY()

public:
    virtual void Notify(USkeletalMeshComponent* MeshComp, UAnimSequenceBase* Animation,
        const FAnimNotifyEventReference& EventReference) override;

private:
    // The planted foot bone supplies the location for the floor trace.
    UPROPERTY(EditAnywhere, Category = "Footstep")
    FName FootBone;
};
