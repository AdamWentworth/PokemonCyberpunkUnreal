#pragma once

#include "CoreMinimal.h"

class ACharacter;
class USpringArmComponent;

// A dialogue view relative to Wes's camera boom, held steady between dialogue pages.
struct FDialogueCameraShot
{
    FVector EyeOffset;
    FVector PivotOffset;
    FRotator Rotation;
    float FieldOfView = 76.0f;

    static TOptional<FDialogueCameraShot> Find(const ACharacter& Wes, const ACharacter& Speaker,
        const USpringArmComponent& Boom, const FVector& CurrentEye, float AspectRatio);
};
