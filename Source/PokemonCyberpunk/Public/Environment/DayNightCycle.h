#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "DayNightCycle.generated.h"

class ADirectionalLight;
class ALight;

// Advances the level's lighting through a repeating day and night.
UCLASS(Blueprintable)
class POKEMONCYBERPUNK_API ADayNightCycle : public AActor
{
    GENERATED_BODY()

public:
    ADayNightCycle();

    virtual void Tick(float DeltaSeconds) override;

protected:
    virtual void BeginPlay() override;

    // The sun's rotation and intensity as placed in the map define the noon lighting.
    UPROPERTY(EditInstanceOnly, Category = "Day and Night")
    TObjectPtr<ADirectionalLight> Sun;

    // The moon follows the opposite side of the sun's path.
    UPROPERTY(EditInstanceOnly, Category = "Day and Night")
    TObjectPtr<ADirectionalLight> Moon;

    // Lights fade toward their authored intensities after sunset.
    UPROPERTY(EditInstanceOnly, Category = "Day and Night")
    TArray<TObjectPtr<ALight>> NightLights;

    // In-game hour when the level starts.
    UPROPERTY(EditAnywhere, Category = "Day and Night", meta = (ClampMin = "0.0", ClampMax = "24.0"))
    float StartHour = 12.0f;

    // Real seconds of play in a full in-game day.
    UPROPERTY(EditAnywhere, Category = "Day and Night", meta = (ClampMin = "1.0", Units = "s"))
    float DayLengthSeconds = 120.0f;

private:
    void UpdateLighting(float Hour);

    float ElapsedSeconds = 0.0f;
    FVector NoonSunDirection = FVector::ZeroVector;
    FVector SunriseSunDirection = FVector::ZeroVector;
    float NoonSunIntensity = 0.0f;
    float FullMoonIntensity = 0.0f;
    TArray<float> NightLightIntensities;
};
