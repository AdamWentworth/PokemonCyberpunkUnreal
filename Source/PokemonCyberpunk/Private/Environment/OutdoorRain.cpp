#include "Environment/OutdoorRain.h"

#include "Camera/PlayerCameraManager.h"
#include "Components/AudioComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "GameFramework/Pawn.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "NiagaraComponent.h"
#include "NiagaraParameterStore.h"

namespace
{
constexpr float RainAudioFadeSeconds = 0.4f;
constexpr float ShelterBlendSeconds = 0.45f;
constexpr float ShelteredRainVolume = 0.2f;
constexpr float InteriorRainVolume = 0.12f;
constexpr float InteriorWindVolume = 0.17f;
constexpr float OpenAirCutoff = 20000.0f;
constexpr float InteriorCutoff = 1250.0f;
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
    WindAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("WindAudio"));
    for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get(), WindAudio.Get() })
    {
        Layer->SetupAttachment(RootComponent);
        Layer->SetAutoActivate(false);
        Layer->bAllowSpatialization = false;
    }

    InteriorAudioZone = CreateDefaultSubobject<UBoxComponent>(TEXT("InteriorAudioZone"));
    InteriorAudioZone->SetupAttachment(RootComponent);
    InteriorAudioZone->InitBoxExtent(FVector::ZeroVector);
    InteriorAudioZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    InteriorAudioZone->SetGenerateOverlapEvents(false);
}

void AOutdoorRain::BeginPlay()
{
    Super::BeginPlay();
    CacheRainShelter();
    if (!IsNetMode(NM_DedicatedServer))
    {
        ConfigureInteriorRainMask();
        // Keep both rain loops running in silence so changing intensity keeps their phase.
        for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get() })
        {
            if (Layer->GetSound())
            {
                Layer->SetVolumeMultiplier(0.0f);
                Layer->Play();
            }
        }
        if (WindAudio->GetSound())
        {
            WindAudio->Play();
        }
    }
    SetRainEnabled(bRainEnabled);
}

void AOutdoorRain::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const float ActiveIntensity = bRainEnabled && RainEffect->GetAsset() ? RainIntensity : 0.0f;
    if (ActiveIntensity > 0.0f || AudioIntensity > 0.0f)
    {
        UpdateRainView(DeltaSeconds, ActiveIntensity);
    }
    UpdateOutdoorAudio(DeltaSeconds, ActiveIntensity);
    UpdatePuddle(DeltaSeconds, ActiveIntensity);
    if (!WindAudio->GetSound() && ActiveIntensity == 0.0f && AudioIntensity == 0.0f && PuddleAmount == 0.0f)
    {
        SetActorTickEnabled(false);
    }
}

// Deactivating Niagara lets the existing drops finish falling.
void AOutdoorRain::SetRainEnabled(bool bEnabled)
{
    bRainEnabled = bEnabled;
    const bool bCanRun = HasActorBegunPlay() && !IsNetMode(NM_DedicatedServer);
    const float ActiveIntensity = bCanRun && bRainEnabled && RainEffect->GetAsset() ? RainIntensity : 0.0f;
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
    SetActorTickEnabled(bCanRun &&
        (WindAudio->GetSound() || ActiveIntensity > 0.0f || AudioIntensity > 0.0f || PuddleAmount > 0.0f));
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

void AOutdoorRain::ConfigureInteriorRainMask() const
{
    if (!InteriorRainParameters)
    {
        return;
    }

    UMaterialParameterCollectionInstance* Parameters = GetWorld()->GetParameterCollectionInstance(InteriorRainParameters);
    const FVector Center = InteriorAudioZone->GetComponentLocation();
    const FVector Extent = InteriorAudioZone->GetScaledBoxExtent();
    const FVector Forward = InteriorAudioZone->GetForwardVector();
    const FVector Right = InteriorAudioZone->GetRightVector();
    Parameters->SetVectorParameterValue(TEXT("InteriorCenter"), FLinearColor(Center.X, Center.Y, Center.Z));
    Parameters->SetVectorParameterValue(TEXT("InteriorExtent"), FLinearColor(Extent.X, Extent.Y, Extent.Z));
    Parameters->SetVectorParameterValue(TEXT("InteriorForward"), FLinearColor(Forward.X, Forward.Y, Forward.Z));
    Parameters->SetVectorParameterValue(TEXT("InteriorRight"), FLinearColor(Right.X, Right.Y, Right.Z));
}

// Follow the active camera and track cover at the canopy edge.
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
}

void AOutdoorRain::UpdateOutdoorAudio(float DeltaSeconds, float ActiveIntensity)
{
    bool bInside = false;
    if (const APawn* Player = UGameplayStatics::GetPlayerPawn(this, 0))
    {
        const FVector HalfSize = InteriorAudioZone->GetUnscaledBoxExtent();
        const FVector LocalPlayer = InteriorAudioZone->GetComponentTransform().InverseTransformPosition(Player->GetActorLocation());
        bInside = HalfSize.GetMin() > 0.0f && FBox(-HalfSize, HalfSize).IsInside(LocalPlayer);
    }

    const float TargetMix = bInside ? 1.0f : 0.0f;
    const float BlendedMix = FMath::Lerp(TargetMix, InteriorMix, FMath::Exp(-DeltaSeconds / ShelterBlendSeconds));
    const float NextMix = FMath::IsNearlyEqual(BlendedMix, TargetMix, 0.001f) ? TargetMix : BlendedMix;
    if (NextMix != InteriorMix)
    {
        const bool bWasFiltered = InteriorMix > 0.0f;
        InteriorMix = NextMix;
        const bool bFiltered = InteriorMix > 0.0f;
        const float Cutoff = OpenAirCutoff * FMath::Pow(InteriorCutoff / OpenAirCutoff, InteriorMix);
        for (UAudioComponent* Layer : { RainAudio.Get(), RainAudioSecondLayer.Get(), WindAudio.Get() })
        {
            if (Layer->GetSound())
            {
                if (bFiltered != bWasFiltered)
                {
                    Layer->SetLowPassFilterEnabled(bFiltered);
                }
                Layer->SetLowPassFilterFrequency(Cutoff);
            }
        }
    }

    AudioIntensity = FMath::FInterpConstantTo(AudioIntensity, ActiveIntensity, DeltaSeconds, 1.0f / RainAudioFadeSeconds);
    const float CanopyGain = FMath::Lerp(1.0f, ShelteredRainVolume, ShelterMix);
    const float RainGain = AudioIntensity * FMath::Lerp(CanopyGain, InteriorRainVolume, InteriorMix);
    RainAudio->SetVolumeMultiplier(RainGain);
    RainAudioSecondLayer->SetVolumeMultiplier(RainGain);
    WindAudio->SetVolumeMultiplier(FMath::Lerp(1.0f, InteriorWindVolume, InteriorMix));
}
