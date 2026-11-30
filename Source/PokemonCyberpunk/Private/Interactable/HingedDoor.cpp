#include "Interactable/HingedDoor.h"

#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

AHingedDoor::AHingedDoor()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;

    RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Doorway"));
    Hinge = CreateDefaultSubobject<USceneComponent>(TEXT("Hinge"));
    Hinge->SetupAttachment(RootComponent);
    Hinge->SetMobility(EComponentMobility::Movable);

    DoorMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("DoorMesh"));
    DoorMesh->SetupAttachment(Hinge);
    DoorMesh->SetMobility(EComponentMobility::Movable);
    DoorMesh->SetCollisionProfileName(UCollisionProfile::BlockAllDynamic_ProfileName);

    // Keep the interaction centered in the doorway even when the leaf is open.
    UBoxComponent* InteractionBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("InteractionBounds"));
    InteractionBounds->SetupAttachment(RootComponent);
    InteractionBounds->InitBoxExtent(FVector(32.0f, 34.0f, 48.0f));
    InteractionBounds->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    InteractionBounds->SetCollisionObjectType(ECC_WorldDynamic);
    InteractionBounds->SetCollisionResponseToAllChannels(ECR_Ignore);
    InteractionBounds->SetGenerateOverlapEvents(false);
}

void AHingedDoor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Hinge->SetRelativeLocation(HingeOffset);
}

void AHingedDoor::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
    if (TargetYaw != 0.0f)
    {
        TargetYaw = 0.0f;
    }
    else if (IsValid(Interactor) && DoorMesh->GetStaticMesh())
    {
        // Rotate the closed leaf away from the person using the door.
        const FVector LeafOffset = GetActorQuat().RotateVector(DoorMesh->GetStaticMesh()->GetBoundingBox().GetCenter());
        const FVector PositiveSwing = FVector::CrossProduct(GetActorUpVector(), LeafOffset);
        const float Side = FVector::DotProduct(Interactor->GetActorLocation() - GetActorLocation(), PositiveSwing);
        TargetYaw = Side > 0.0f ? -OpenAngle : OpenAngle;
    }

    SetActorTickEnabled(true);
}

FText AHingedDoor::GetInteractionPrompt() const
{
    return TargetYaw == 0.0f
        ? NSLOCTEXT("HingedDoor", "Open", "Open door")
        : NSLOCTEXT("HingedDoor", "Close", "Close door");
}

void AHingedDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    const float CurrentYaw = Hinge->GetRelativeRotation().Yaw;

    // Limit each rotation step so a frame hitch cannot skip a character in the swing arc.
    const float NextYaw = FMath::FInterpConstantTo(CurrentYaw, TargetYaw, FMath::Min(DeltaTime, 0.05f), SwingSpeed);
    if (!IsSwingBlocked(NextYaw))
    {
        Hinge->SetRelativeRotation(FRotator(0.0f, NextYaw, 0.0f));
        if (FMath::IsNearlyEqual(NextYaw, TargetYaw))
        {
            SetActorTickEnabled(false);
        }
    }
}

bool AHingedDoor::IsSwingBlocked(float Yaw) const
{
    const UStaticMesh* Mesh = DoorMesh->GetStaticMesh();
    if (!Mesh)
    {
        return false;
    }

    // Rotating a component does not sweep its collision. Check the next leaf position first.
    const FBox Bounds = Mesh->GetBoundingBox();
    const FQuat NextRotation = GetActorQuat() * FRotator(0.0f, Yaw, 0.0f).Quaternion();
    const FVector Scale = DoorMesh->GetComponentScale();
    const FVector Center = Hinge->GetComponentLocation() + NextRotation.RotateVector(Bounds.GetCenter() * Scale);
    return GetWorld()->OverlapAnyTestByObjectType(Center, NextRotation, FCollisionObjectQueryParams(ECC_Pawn),
        FCollisionShape::MakeBox(Bounds.GetExtent() * Scale.GetAbs()),
        FCollisionQueryParams(SCENE_QUERY_STAT(DoorSwing), false, this));
}
