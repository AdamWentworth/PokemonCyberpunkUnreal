#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "HingedDoor.generated.h"

class UStaticMeshComponent;
class USceneComponent;

// A level-placed door with a centered interaction point and a separate hinge.
UCLASS()
class POKEMONCYBERPUNK_API AHingedDoor : public AActor, public IInteractable
{
    GENERATED_BODY()

public:
    AHingedDoor();

    virtual void OnConstruction(const FTransform& Transform) override;
    virtual void Tick(float DeltaTime) override;
    virtual void Interact(AActor* Interactor, UPrimitiveComponent* HitComponent) override;
    virtual FText GetInteractionPrompt() const override;

private:
    bool IsSwingBlocked(float Yaw) const;

    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<USceneComponent> Hinge;

    UPROPERTY(VisibleAnywhere, Category = "Door")
    TObjectPtr<UStaticMeshComponent> DoorMesh;

    // Position of the mesh's hinge relative to the center of the doorway.
    UPROPERTY(EditAnywhere, Category = "Door")
    FVector HingeOffset = FVector::ZeroVector;

    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "20.0", ClampMax = "110.0"))
    float OpenAngle = 95.0f;

    UPROPERTY(EditAnywhere, Category = "Door", meta = (ClampMin = "30.0", Units = "deg/s"))
    float SwingSpeed = 155.0f;

    float TargetYaw = 0.0f;
};
