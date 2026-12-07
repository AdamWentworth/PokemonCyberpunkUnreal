#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Interactable/Interactable.h"
#include "HingedDoor.generated.h"

class UAudioComponent;
class UBoxComponent;
class USoundBase;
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
    virtual bool CanInteract() const override { return !bAutomatic; }

protected:
    virtual void BeginPlay() override;

private:
    float GetOpenYawFor(const FVector& ApproachLocation) const;
    bool IsSwingBlocked(float Yaw) const;
    void UpdateAutomaticTarget(float DeltaTime);
    void UpdateSwingAudio(bool bMoving);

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

    // A doorway can use an approach sensor in place of the manual prompt.
    UPROPERTY(EditAnywhere, Category = "Door|Automatic")
    bool bAutomatic = false;

    UPROPERTY(EditAnywhere, Category = "Door|Automatic", meta = (ClampMin = "0.1", Units = "s", EditCondition = "bAutomatic"))
    float AutomaticCloseDelay = 0.55f;

    UPROPERTY(VisibleAnywhere, Category = "Door|Automatic")
    TObjectPtr<UBoxComponent> ApproachBounds;

    // An optional loop at the hinge plays while the door is moving.
    UPROPERTY(VisibleAnywhere, Category = "Door|Audio")
    TObjectPtr<UAudioComponent> SwingAudio;

    // Plays when the leaf reaches its closed position.
    UPROPERTY(EditAnywhere, Category = "Door|Audio")
    TObjectPtr<USoundBase> CloseSound;

    float TimeOutsideApproach = 0.0f;
    float TargetYaw = 0.0f;
};
