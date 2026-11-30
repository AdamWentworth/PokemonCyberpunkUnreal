#include "Environment/ExplorationCameraZone.h"

#include "Components/BoxComponent.h"

AExplorationCameraZone::AExplorationCameraZone()
{
    Area = CreateDefaultSubobject<UBoxComponent>(TEXT("Area"));
    SetRootComponent(Area);
    Area->InitBoxExtent(FVector(200.0f, 200.0f, 150.0f));
    Area->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Area->SetCollisionObjectType(ECC_WorldDynamic);
    Area->SetCollisionResponseToAllChannels(ECR_Ignore);
    Area->SetCollisionResponseToChannel(ECC_Pawn, ECR_Overlap);
    Area->SetGenerateOverlapEvents(true);
}
