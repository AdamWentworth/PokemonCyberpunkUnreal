#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OutdoorRain.generated.h"

class AStaticMeshActor;
class UAudioComponent;
class UBoxComponent;
class UMaterialParameterCollection;
class UNiagaraComponent;

// Places a local volume of world-space rain around the active camera.
UCLASS()
class POKEMONCYBERPUNK_API AOutdoorRain : public AActor
{
    GENERATED_BODY()

public:
    AOutdoorRain();

    virtual void Tick(float DeltaSeconds) override;

    UFUNCTION(BlueprintCallable, Category = "Rain")
    void SetRainEnabled(bool bEnabled);

    UFUNCTION(BlueprintPure, Category = "Rain")
    bool IsRainEnabled() const { return bRainEnabled; }

    // Light rain and heavy rain use the same effect and audio layers.
    UFUNCTION(BlueprintCallable, Category = "Rain")
    void SetRainIntensity(float Intensity);

protected:
    virtual void BeginPlay() override;

private:
    void CacheRainShelter();
    void ConfigureInteriorRainMask() const;
    void UpdateRainView(float DeltaSeconds, float ActiveIntensity);
    void UpdateOutdoorAudio(float DeltaSeconds, float ActiveIntensity);
    void UpdatePuddle(float DeltaSeconds, float ActiveIntensity);

    // The actor's Z position sets the base height of the spawn volume.
    UPROPERTY(VisibleAnywhere, Category = "Rain")
    TObjectPtr<UNiagaraComponent> RainEffect;

    // The two ambience layers loop independently at equal gain.
    UPROPERTY(VisibleAnywhere, Category = "Rain")
    TObjectPtr<UAudioComponent> RainAudio;

    UPROPERTY(VisibleAnywhere, Category = "Rain")
    TObjectPtr<UAudioComponent> RainAudioSecondLayer;

    // A nonspatial wind bed can share the room's outdoor sound transition.
    UPROPERTY(VisibleAnywhere, Category = "Audio")
    TObjectPtr<UAudioComponent> WindAudio;

    // Set the room bounds in the level to muffle outdoor sound and mask rain inside.
    UPROPERTY(VisibleAnywhere, Category = "Audio")
    TObjectPtr<UBoxComponent> InteriorAudioZone;

    // The streak and splash materials use these room bounds to keep the interior dry.
    UPROPERTY(EditInstanceOnly, Category = "Rain")
    TObjectPtr<UMaterialParameterCollection> InteriorRainParameters;

    // An optional puddle surface that collects rain and dries over time.
    UPROPERTY(EditInstanceOnly, Category = "Rain")
    TObjectPtr<AStaticMeshActor> RippleSurface;

    // Determines whether the level starts with rain.
    UPROPERTY(EditAnywhere, Category = "Rain")
    bool bRainEnabled = true;

    // A single intensity drives drop density, ripple strength, and ambience gain.
    UPROPERTY(EditAnywhere, Category = "Rain", meta = (ClampMin = "0.0", ClampMax = "1.0"))
    float RainIntensity = 1.0f;

    FBox RainShelter{ForceInit};
    float ShelterMix = 0.0f;
    float InteriorMix = 0.0f;
    float AudioIntensity = 0.0f;
    float PuddleAmount = 0.0f;
};
