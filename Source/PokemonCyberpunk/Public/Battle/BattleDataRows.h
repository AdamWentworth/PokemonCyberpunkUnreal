#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h"
#include "BattleDataRows.generated.h"

// Defines one Pokemon type and the name shown to the player.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonTypeRow : public FTableRowBase
{
    GENERATED_BODY()

    // Original record ID used by references to this row.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SourceId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FText DisplayName;
};

// Defines the effectiveness of an attacking type against one defending type.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonTypeMatchupRow : public FTableRowBase
{
    GENERATED_BODY()

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 AttackingTypeId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 DefendingTypeId = INDEX_NONE;

    // Damage multiplier as a percentage. 100 is neutral and 0 is immunity.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MultiplierPercent = 100;
};

// Defines the base battle data for one move.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonMoveRow : public FTableRowBase
{
    GENERATED_BODY()

    // Original record ID used by references to this row.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SourceId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 TypeId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Power = 0;

    // Source accuracy value. Zero is preserved for the battle rules to interpret.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Accuracy = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BasePP = 0;

    // Signed priority used when ordering moves.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Priority = 0;

    // Source IDs for the move's targeting rule and effect.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 TargetId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 EffectId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 EffectChance = 0;
};

// Defines the base stats, types, and abilities shared by a species.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonSpeciesRow : public FTableRowBase
{
    GENERATED_BODY()

    // Original record ID used by references to this row.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SourceId = INDEX_NONE;

    // National Pokedex number, stored separately from the source record ID.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 NationalDexNumber = 0;

    // Types in the order stored by the source.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 PrimaryTypeId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SecondaryTypeId = INDEX_NONE;

    // Ability IDs in their original slot order.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 FirstAbilityId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SecondAbilityId = INDEX_NONE;

    // Species stats before any level or individual modifiers.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseHP = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseAttack = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseDefense = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseSpecialAttack = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseSpecialDefense = 0;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 BaseSpeed = 0;
};

// Defines one move learned by a species at a specified level.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonLevelUpMoveRow : public FTableRowBase
{
    GENERATED_BODY()

    // Source record IDs from the species and move tables.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SpeciesId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 MoveId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Level = 0;

    // Zero-based slot in the original learnset. Preserves the order of moves at the same level.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SourceSlot = INDEX_NONE;
};

// Defines one opponent Pokemon in an authored trainer encounter.
USTRUCT(BlueprintType)
struct POKEMONCYBERPUNK_API FPokemonOpponentRosterRow : public FTableRowBase
{
    GENERATED_BODY()

    // Identifies the encounter so a trainer can have different rosters in different battles.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    FName EncounterId;

    // Zero-based position in this encounter's opponent roster.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SlotIndex = INDEX_NONE;

    // Source record ID from the species table.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 SpeciesId = INDEX_NONE;

    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    int32 Level = 0;

    // Source record IDs for the equipped moves, in battle menu order.
    UPROPERTY(EditAnywhere, BlueprintReadOnly)
    TArray<int32> MoveIds;
};
