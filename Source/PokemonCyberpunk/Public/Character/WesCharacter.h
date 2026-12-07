#pragma once

#include "CoreMinimal.h"
#include "Environment/DialogueCameraShot.h"
#include "GameFramework/Character.h"
#include "WesCharacter.generated.h"

// Forward declarations for Unreal components and input types.
class UBlendSpace1D;
class UCameraComponent;
class UInputAction;
class UPhysicalMaterial;
class UPrimitiveComponent;
class USoundBase;
class USpringArmComponent;
struct FInputActionValue;

USTRUCT()
struct FFootstepSoundVariants
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, Category = "Audio")
    TArray<TObjectPtr<USoundBase>> Sounds;
};

// The playable trainer. Unreal handles walking and collision;
// this class connects input, camera movement, and interactions.
UCLASS()
class POKEMONCYBERPUNK_API AWesCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    AWesCharacter();

    // Runs every frame to update animations and interaction prompts.
    virtual void Tick(float DeltaTime) override;

    // Connects keyboard/controller actions to the character's functions.
    virtual void SetupPlayerInputComponent(UInputComponent* PlayerInputComponent) override;

    // Stops Wes and turns him toward an NPC before dialogue begins.
    void PrepareForDialogue(const ACharacter& Speaker);

    // Plays a footstep when the locomotion animation plants a foot.
    void PlayFootstep(FName FootBone) const;

    // Allows Blueprints to check whether Wes is in a conversation.
    UFUNCTION(BlueprintPure, Category = "Dialogue")
    bool IsInDialogue() const;

protected:
    // Called when Wes enters the running game.
    virtual void BeginPlay() override;

private:
    // Handle movement, camera rotation, running, and interactions.
    void Move(const FInputActionValue& Value);
    void Look(const FInputActionValue& Value);
    void StartRunning();
    void StopRunning();
    void Interact();

    void UpdateExplorationCamera(float DeltaTime);

    // Finds the closest interactable object that isn't blocked by an obstacle.
    UPrimitiveComponent* FindInteractionTarget() const;

    // Spring arm positions the third-person camera behind Wes.
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<USpringArmComponent> CameraBoom;

    // The camera through which the player sees the world.
    UPROPERTY(VisibleAnywhere, Category = "Camera")
    TObjectPtr<UCameraComponent> FollowCamera;

    // Preserve the character Blueprint's camera settings outside authored zones.
    float DefaultCameraArmLength = 0.0f;
    float DefaultFieldOfView = 0.0f;
    FVector DefaultCameraOffset = FVector::ZeroVector;
    FVector DefaultCameraPivot = FVector::ZeroVector;
    FRotator DefaultCameraRotation = FRotator::ZeroRotator;
    TOptional<FDialogueCameraShot> DialogueShot;

    // Animation system that blends between standing, walking, and running.
    UPROPERTY(EditDefaultsOnly, Category = "Animation")
    TObjectPtr<UBlendSpace1D> Locomotion;

    // Sets the available footstep sounds for each walkable surface type.
    UPROPERTY(EditDefaultsOnly, Category = "Audio")
    TMap<TObjectPtr<UPhysicalMaterial>, FFootstepSoundVariants> FootstepSounds;

    // Input actions configured in the Unreal Editor.
    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> MoveAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> LookAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> RunAction;

    UPROPERTY(EditDefaultsOnly, Category = "Input")
    TObjectPtr<UInputAction> InteractAction;

    // Normal walking and running speeds, measured in Unreal units per second.
    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float WalkSpeed = 180.0f;

    UPROPERTY(EditDefaultsOnly, Category = "Movement")
    float RunSpeed = 400.0f;
};
