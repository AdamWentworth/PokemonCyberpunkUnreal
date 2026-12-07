#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ExplorationCameraZone.generated.h"

class UBoxComponent;

// Overrides the player's follow-camera framing while they are within an authored volume.
UCLASS()
class POKEMONCYBERPUNK_API AExplorationCameraZone : public AActor
{
    GENERATED_BODY()

public:
    AExplorationCameraZone();

    float GetArmLength() const { return ArmLength; }
    float GetAdditionalHeight() const { return AdditionalHeight; }
    float GetPivotHeight() const { return PivotHeight; }
    float GetAdditionalFieldOfView() const { return AdditionalFieldOfView; }
    float GetDownwardTilt() const { return DownwardTilt; }
    int32 GetPriority() const { return Priority; }

private:
    UPROPERTY(VisibleAnywhere, Category = "Camera Zone")
    TObjectPtr<UBoxComponent> Area;

    UPROPERTY(EditAnywhere, Category = "Camera Zone", meta = (ClampMin = "0.0", Units = "cm"))
    float ArmLength = 255.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Zone", meta = (Units = "cm"))
    float AdditionalHeight = 30.0f;

    // Raise the collision probe so low furniture is less likely to push the camera into Wes.
    UPROPERTY(EditAnywhere, Category = "Camera Zone", meta = (ClampMin = "0.0", Units = "cm"))
    float PivotHeight = 0.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Zone", meta = (Units = "deg"))
    float AdditionalFieldOfView = 8.0f;

    UPROPERTY(EditAnywhere, Category = "Camera Zone", meta = (Units = "deg"))
    float DownwardTilt = 8.0f;

    // Higher-priority framing wins when authored zones overlap.
    UPROPERTY(EditAnywhere, Category = "Camera Zone")
    int32 Priority = 0;
};
