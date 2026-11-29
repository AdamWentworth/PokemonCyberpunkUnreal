#include "Environment/OutdoorRain.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/SceneComponent.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"

AOutdoorRain::AOutdoorRain()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;

    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    RainEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainEffect"));
    RainEffect->SetupAttachment(RootComponent);
    RainEffect->SetAutoActivate(false);
}

void AOutdoorRain::BeginPlay()
{
    Super::BeginPlay();
    SetRainEnabled(bRainEnabled);
}

void AOutdoorRain::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    UpdateRainLocation();
}

// Deactivating Niagara lets the existing drops finish falling.
void AOutdoorRain::SetRainEnabled(bool bEnabled)
{
    bRainEnabled = bEnabled;
    const bool bShouldSpawn = HasActorBegunPlay() && bRainEnabled && RainEffect->GetAsset() && !IsNetMode(NM_DedicatedServer);
    if (bShouldSpawn)
    {
        UpdateRainLocation();
        RainEffect->Activate();
    }
    else
    {
        RainEffect->Deactivate();
    }
    SetActorTickEnabled(bShouldSpawn);
}

// Move the spawn volume in the horizontal plane as the exploration or battle camera moves.
void AOutdoorRain::UpdateRainLocation()
{
    if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
    {
        const FVector CameraLocation = Camera->GetCameraLocation();
        RainEffect->SetWorldLocation(FVector(CameraLocation.X, CameraLocation.Y, GetActorLocation().Z));
    }
}
