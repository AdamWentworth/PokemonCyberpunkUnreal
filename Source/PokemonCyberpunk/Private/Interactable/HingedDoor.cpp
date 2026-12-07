#include "Interactable/HingedDoor.h"

#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/CollisionProfile.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"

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

    ApproachBounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ApproachBounds"));
    ApproachBounds->SetupAttachment(RootComponent);
    ApproachBounds->InitBoxExtent(FVector(72.0f, 215.0f, 110.0f));
    ApproachBounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    ApproachBounds->SetGenerateOverlapEvents(false);

    SwingAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("SwingAudio"));
    SwingAudio->SetupAttachment(Hinge);
    SwingAudio->SetAutoActivate(false);
}

void AHingedDoor::OnConstruction(const FTransform& Transform)
{
    Super::OnConstruction(Transform);
    Hinge->SetRelativeLocation(HingeOffset);
}

void AHingedDoor::BeginPlay()
{
    Super::BeginPlay();
    SetActorTickEnabled(bAutomatic);
}

void AHingedDoor::Interact(AActor* Interactor, UPrimitiveComponent* HitComponent)
{
    if (!CanInteract())
    {
        return;
    }

    if (TargetYaw != 0.0f)
    {
        TargetYaw = 0.0f;
    }
    else if (IsValid(Interactor) && DoorMesh->GetStaticMesh())
    {
        TargetYaw = GetOpenYawFor(Interactor->GetActorLocation());
    }

    SetActorTickEnabled(true);
}

FText AHingedDoor::GetInteractionPrompt() const
{
    if (!CanInteract())
    {
        return FText::GetEmpty();
    }

    return TargetYaw == 0.0f
        ? NSLOCTEXT("HingedDoor", "Open", "Open door")
        : NSLOCTEXT("HingedDoor", "Close", "Close door");
}

float AHingedDoor::GetOpenYawFor(const FVector& ApproachLocation) const
{
    // Rotate the closed leaf away from the approaching pawn.
    const FVector LeafOffset = GetActorQuat().RotateVector(DoorMesh->GetStaticMesh()->GetBoundingBox().GetCenter());
    const FVector PositiveSwing = FVector::CrossProduct(GetActorUpVector(), LeafOffset);
    const float Side = FVector::DotProduct(ApproachLocation - GetActorLocation(), PositiveSwing);
    return Side > 0.0f ? -OpenAngle : OpenAngle;
}

void AHingedDoor::UpdateAutomaticTarget(float DeltaTime)
{
    const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0);
    const FVector HalfSize = ApproachBounds->GetUnscaledBoxExtent();
    const bool bPlayerNearby = IsValid(Player) && FBox(-HalfSize, HalfSize).IsInsideOrOn(
        ApproachBounds->GetComponentTransform().InverseTransformPosition(Player->GetActorLocation()));
    if (bPlayerNearby)
    {
        TimeOutsideApproach = 0.0f;
        if (TargetYaw == 0.0f && DoorMesh->GetStaticMesh())
        {
            // Keep the swing direction if someone returns while the door is closing.
            const float CurrentYaw = Hinge->GetRelativeRotation().Yaw;
            TargetYaw = FMath::IsNearlyZero(CurrentYaw)
                ? GetOpenYawFor(Player->GetActorLocation())
                : FMath::Sign(CurrentYaw) * OpenAngle;
        }
    }
    else if (TargetYaw != 0.0f)
    {
        TimeOutsideApproach += DeltaTime;
        if (TimeOutsideApproach >= AutomaticCloseDelay)
        {
            TargetYaw = 0.0f;
        }
    }
}

void AHingedDoor::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bAutomatic)
    {
        UpdateAutomaticTarget(DeltaTime);
    }

    const float CurrentYaw = Hinge->GetRelativeRotation().Yaw;
    if (CurrentYaw == TargetYaw)
    {
        UpdateSwingAudio(false);
        if (!bAutomatic)
        {
            SetActorTickEnabled(false);
        }
        return;
    }

    // Limit each rotation step so a frame hitch cannot skip a character in the swing arc.
    const float NextYaw = FMath::FInterpConstantTo(CurrentYaw, TargetYaw, FMath::Min(DeltaTime, 0.05f), SwingSpeed);
    if (!IsSwingBlocked(NextYaw))
    {
        const bool bReachedTarget = FMath::IsNearlyEqual(NextYaw, TargetYaw);
        Hinge->SetRelativeRotation(FRotator(0.0f, bReachedTarget ? TargetYaw : NextYaw, 0.0f));
        UpdateSwingAudio(!bReachedTarget);
        if (bReachedTarget)
        {
            if (!bAutomatic)
            {
                SetActorTickEnabled(false);
            }
            if (TargetYaw == 0.0f && CurrentYaw != 0.0f && CloseSound)
            {
                UGameplayStatics::PlaySoundAtLocation(this, CloseSound, GetActorLocation());
            }
        }
    }
    else
    {
        UpdateSwingAudio(false);
    }
}

void AHingedDoor::UpdateSwingAudio(bool bMoving)
{
    if (!SwingAudio->GetSound())
    {
        return;
    }

    const EAudioComponentPlayState State = SwingAudio->GetPlayState();
    if (bMoving && (State == EAudioComponentPlayState::Stopped || State == EAudioComponentPlayState::FadingOut))
    {
        SwingAudio->FadeIn(0.04f);
    }
    else if (!bMoving && (State == EAudioComponentPlayState::Playing || State == EAudioComponentPlayState::FadingIn))
    {
        SwingAudio->FadeOut(0.06f, 0.0f);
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
