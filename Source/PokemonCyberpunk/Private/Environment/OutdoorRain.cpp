#include "Environment/OutdoorRain.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraComponent.h"
#include "NiagaraParameterStore.h"

namespace
{
constexpr float RainAudioFadeSeconds = 0.4f;
constexpr float ShelterBlendSeconds = 0.45f;
constexpr float ShelteredRainVolume = 0.2f;
constexpr float PuddleFillSeconds = 14.0f;
constexpr float PuddleDrySeconds = 28.0f;
}

AOutdoorRain::AOutdoorRain()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    PrimaryActorTick.TickGroup = TG_PostUpdateWork;

    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
    RainEffect = CreateDefaultSubobject<UNiagaraComponent>(TEXT("RainEffect"));
    RainEffect->SetupAttachment(RootComponent);
    RainEffect->SetAutoActivate(false);

    RainAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("RainAudio"));
    RainAudioSecondLayer = CreateDefaultSubobject<UAudioComponent>(TEXT("RainAudioSecondLayer"));
    for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get() })
    {
        Layer->SetupAttachment(RootComponent);
        Layer->SetAutoActivate(false);
        Layer->bAllowSpatialization = false;
    }
}

void AOutdoorRain::BeginPlay()
{
    Super::BeginPlay();
    CacheRainShelter();
    if (!IsNetMode(NM_DedicatedServer))
    {
        // Keep both loops running in silence so changing intensity keeps their phase.
        for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get() })
        {
            if (Layer->GetSound())
            {
                Layer->SetVolumeMultiplier(0.0f);
                Layer->Play();
            }
        }
    }
    SetRainEnabled(bRainEnabled);
}

void AOutdoorRain::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float ActiveIntensity = bRainEnabled ? RainIntensity : 0.0f;
    if (ActiveIntensity > 0.0f || AudioIntensity > 0.0f)
    {
        UpdateRainView(DeltaSeconds, ActiveIntensity);
    }
    UpdatePuddle(DeltaSeconds, ActiveIntensity);
    if (ActiveIntensity == 0.0f && AudioIntensity == 0.0f && PuddleAmount == 0.0f)
    {
        SetActorTickEnabled(false);
    }
}

// Deactivating Niagara lets the existing drops finish falling.
void AOutdoorRain::SetRainEnabled(bool bEnabled)
{
    bRainEnabled = bEnabled;
    const bool bCanRun = HasActorBegunPlay() && RainEffect->GetAsset() && !IsNetMode(NM_DedicatedServer);
    const float ActiveIntensity = bCanRun && bRainEnabled ? RainIntensity : 0.0f;
    if (ActiveIntensity > 0.0f)
    {
        static const FName IntensityParameter(TEXT("User.RainIntensity"));
        RainEffect->SetVariableFloat(IntensityParameter, ActiveIntensity);
        UpdateRainView(0.0f, ActiveIntensity);
        RainEffect->Activate();
    }
    else
    {
        RainEffect->Deactivate();
    }
    if (IsValid(RippleSurface))
    {
        static const FName RippleStrength(TEXT("RainRippleStrength"));
        RippleSurface->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(RippleStrength, ActiveIntensity);
    }
    SetActorTickEnabled(bCanRun && (ActiveIntensity > 0.0f || AudioIntensity > 0.0f || PuddleAmount > 0.0f));
}

void AOutdoorRain::SetRainIntensity(float Intensity)
{
    RainIntensity = FMath::Clamp(Intensity, 0.0f, 1.0f);
    SetRainEnabled(bRainEnabled);
}

// Standing water shrinks after the rain and its ripples have stopped.
void AOutdoorRain::UpdatePuddle(float DeltaSeconds, float ActiveIntensity)
{
    if (!IsValid(RippleSurface))
    {
        PuddleAmount = 0.0f;
        return;
    }

    const float Rate = ActiveIntensity > 0.0f ? ActiveIntensity / PuddleFillSeconds : -1.0f / PuddleDrySeconds;
    const float Amount = FMath::Clamp(PuddleAmount + Rate * DeltaSeconds, 0.0f, 1.0f);
    if (Amount != PuddleAmount)
    {
        PuddleAmount = Amount;
        static const FName PuddleAmountParameter(TEXT("PuddleAmount"));
        RippleSurface->GetStaticMeshComponent()->SetScalarParameterValueOnMaterials(PuddleAmountParameter, PuddleAmount);
    }
}

// Use the same authored cover box that Niagara uses to exclude drops and splashes.
void AOutdoorRain::CacheRainShelter()
{
    const FNiagaraParameterStore& Parameters = RainEffect->GetOverrideParameters();
    FNiagaraBool bCoverEnabled;
    Parameters.GetParameterValue(bCoverEnabled, FNiagaraVariableBase(FNiagaraTypeDefinition::GetBoolDef(), TEXT("User.CoverEnabled")));
    if (!bCoverEnabled.GetValue())
    {
        return;
    }

    FVector3f Center = FVector3f::ZeroVector;
    FVector3f Size = FVector3f::ZeroVector;
    const FNiagaraTypeDefinition& VectorType = FNiagaraTypeDefinition::GetVec3Def();
    Parameters.GetParameterValue(Center, FNiagaraVariableBase(VectorType, TEXT("User.CoverCenter")));
    Parameters.GetParameterValue(Size, FNiagaraVariableBase(VectorType, TEXT("User.CoverSize")));
    if (Size.GetMin() > 0.0f)
    {
        const FVector LocalCenter = GetActorQuat().UnrotateVector(FVector(Center));
        const FVector HalfSize = FVector(Size) * 0.5;
        RainShelter = FBox(LocalCenter - HalfSize, LocalCenter + HalfSize);
    }
}

// Follow the exploration or battle camera and blend the ambience at the canopy edge.
void AOutdoorRain::UpdateRainView(float DeltaSeconds, float ActiveIntensity)
{
    if (const APlayerCameraManager* Camera = UGameplayStatics::GetPlayerCameraManager(this, 0))
    {
        const FVector CameraLocation = Camera->GetCameraLocation();
        RainEffect->SetWorldLocation(FVector(CameraLocation.X, CameraLocation.Y, GetActorLocation().Z));
        const FVector LocalCamera = GetActorQuat().UnrotateVector(CameraLocation);
        const float TargetMix = RainShelter.IsValid && RainShelter.IsInside(LocalCamera) ? 1.0f : 0.0f;
        ShelterMix = DeltaSeconds > 0.0f
            ? FMath::Lerp(TargetMix, ShelterMix, FMath::Exp(-DeltaSeconds / ShelterBlendSeconds))
            : TargetMix;
    }

    AudioIntensity = FMath::FInterpConstantTo(AudioIntensity, ActiveIntensity, DeltaSeconds, 1.0f / RainAudioFadeSeconds);
    const float Gain = AudioIntensity * FMath::Lerp(1.0f, ShelteredRainVolume, ShelterMix);
    for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get() })
    {
        Layer->SetVolumeMultiplier(Gain);
    }
}
