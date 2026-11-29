#include "Environment/DayNightCycle.h"

#include "Components/LightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/Light.h"

namespace
{
constexpr float HoursPerDay = 24.0f;
constexpr float SunriseHour = 6.0f;
}

ADayNightCycle::ADayNightCycle()
{
    PrimaryActorTick.bCanEverTick = true;
}

// Use the lights as authored in the level to define noon and full night.
void ADayNightCycle::BeginPlay()
{
    Super::BeginPlay();
    if (!IsValid(Sun))
    {
        SetActorTickEnabled(false);
        return;
    }

    const FRotator NoonRotation = Sun->GetActorRotation();
    NoonSunDirection = NoonRotation.Vector();
    // The sunrise direction is level with the horizon and a quarter turn from noon.
    SunriseSunDirection = FRotator(0.0, NoonRotation.Yaw - 90.0, 0.0).Vector();
    NoonSunIntensity = Sun->GetLightComponent()->Intensity;
    if (IsValid(Moon))
    {
        FullMoonIntensity = Moon->GetLightComponent()->Intensity;
    }

    NightLightIntensities.Reserve(NightLights.Num());
    for (const ALight* Light : NightLights)
    {
        NightLightIntensities.Add(IsValid(Light) ? Light->GetLightComponent()->Intensity : 0.0f);
    }

    UpdateLighting(StartHour);
}

void ADayNightCycle::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    const float Duration = FMath::Max(1.0f, DayLengthSeconds);
    ElapsedSeconds = FMath::Fmod(ElapsedSeconds + DeltaSeconds, Duration);
    UpdateLighting(StartHour + HoursPerDay * (ElapsedSeconds / Duration));
}

// Turns the sun through a full orbit and crossfades the lights around the horizon.
void ADayNightCycle::UpdateLighting(float Hour)
{
    if (!IsValid(Sun))
    {
        return;
    }

    const float Phase = (Hour - SunriseHour) * (2.0f * PI / HoursPerDay);
    const FVector SunDirection = NoonSunDirection * FMath::Sin(Phase) + SunriseSunDirection * FMath::Cos(Phase);
    Sun->SetActorRotation(SunDirection.Rotation());

    const float SunHeight = static_cast<float>(-SunDirection.Z);
    const float Daylight = FMath::SmoothStep(-0.06f, 0.12f, SunHeight);
    // Bring up the lamps before sunset so the paths stay readable at twilight.
    const float Nightfall = 1.0f - FMath::SmoothStep(-0.10f, 0.18f, SunHeight);
    Sun->GetLightComponent()->SetIntensity(NoonSunIntensity * Daylight);

    if (IsValid(Moon))
    {
        Moon->SetActorRotation((-SunDirection).Rotation());
        Moon->GetLightComponent()->SetIntensity(FullMoonIntensity * Nightfall);
    }

    for (int32 Index = 0; Index < NightLights.Num(); ++Index)
    {
        ALight* Light = NightLights[Index].Get();
        if (IsValid(Light))
        {
            ULightComponent* Component = Light->GetLightComponent();
            Component->SetIntensity(NightLightIntensities[Index] * Nightfall);
            Component->SetVisibility(Nightfall > 0.0f);
        }
    }
}
