#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OutdoorRain.generated.h"

class AStaticMeshActor;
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

protected:
    virtual void BeginPlay() override;

private:
    void UpdateRainLocation();

    // The actor's Z position sets the base height of the spawn volume.
    UPROPERTY(VisibleAnywhere, Category = "Rain")
    TObjectPtr<UNiagaraComponent> RainEffect;

    // An optional water surface that shows ripples while this rain is active.
    UPROPERTY(EditInstanceOnly, Category = "Rain")
    TObjectPtr<AStaticMeshActor> RippleSurface;

    // Determines whether the level starts with rain.
    UPROPERTY(EditAnywhere, Category = "Rain")
    bool bRainEnabled = true;
};
