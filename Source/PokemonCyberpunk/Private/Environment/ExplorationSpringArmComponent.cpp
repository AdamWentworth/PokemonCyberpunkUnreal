#include "Environment/ExplorationSpringArmComponent.h"

FVector UExplorationSpringArmComponent::BlendLocations(const FVector& DesiredArmLocation,
    const FVector& TraceHitLocation, bool bHitSomething, float DeltaTime)
{
    const FVector SafeLocation = Super::BlendLocations(DesiredArmLocation, TraceHitLocation, bHitSomething, DeltaTime);
    const FVector Pivot = GetComponentLocation() + TargetOffset;
    const FVector SafeOffset = SafeLocation - Pivot;
    const float SafeDistance = SafeOffset.Size();
    if (CameraDistance < 0.0f || SafeDistance <= CameraDistance)
    {
        CameraDistance = SafeDistance;
        return SafeLocation;
    }

    // Retraction stays immediate so the camera never moves through the blocking surface.
    constexpr float RecoverySpeed = 8.0f;
    CameraDistance = FMath::FInterpTo(CameraDistance, SafeDistance, DeltaTime, RecoverySpeed);
    if (SafeDistance - CameraDistance < 0.5f)
    {
        CameraDistance = SafeDistance;
        return SafeLocation;
    }

    return Pivot + SafeOffset * (CameraDistance / SafeDistance);
}
