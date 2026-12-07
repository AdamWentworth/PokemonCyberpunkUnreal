#pragma once

#include "GameFramework/SpringArmComponent.h"
#include "ExplorationSpringArmComponent.generated.h"

// Keeps Unreal's collision checks and eases the camera back out after an obstruction clears.
UCLASS()
class POKEMONCYBERPUNK_API UExplorationSpringArmComponent : public USpringArmComponent
{
    GENERATED_BODY()

protected:
    virtual FVector BlendLocations(const FVector& DesiredArmLocation, const FVector& TraceHitLocation,
        bool bHitSomething, float DeltaTime) override;

private:
    float CameraDistance = -1.0f;
};
