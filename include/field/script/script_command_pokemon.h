#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_H

// Overlay 12's scrcmd_pokemon.c: the script commands of the party's and the boxes' Pokémon, and of the money. Names
// from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

// What ScriptCommand_Pokemon_PokemonPartyAdjustHappiness does with the happiness: sets it, adds to it, or subtracts
// from it
enum {
    POKEMON_PARTY_HAPPINESS_SET = 0,
    POKEMON_PARTY_HAPPINESS_ADD = 1,
    POKEMON_PARTY_HAPPINESS_SUBTRACT = 2,
};

// The ability argument of ScriptCommand_Pokemon_PokemonPartyAddEx and _BoxAddEx: 3 asks for the species' hidden
// ability, which the scripts pass for the Pokémon that have one. Any value from 3 up is stored as the second ability
#define POKEMON_ABILITY_HIDDEN 3

// What ScriptCommand_Pokemon_PokemonPartyGetMemberByType looks for in the party: the first slot, the first Pokémon that
// is not an egg, or the first that can battle
enum {
    PARTY_MEMBER_FIRST = 0,
    PARTY_MEMBER_NON_EGG = 1,
    PARTY_MEMBER_BATTLE_READY = 2,
};

// What ScriptCommand_Pokemon_PokemonPartyGetCount counts: all the party's Pokémon, the ones that are not eggs, the ones
// that can battle, the eggs that are not bad eggs, the bad eggs, and the slots left
enum {
    POKEMON_PARTY_COUNT_ALL = 0,
    POKEMON_PARTY_COUNT_NON_EGGS = 1,
    POKEMON_PARTY_COUNT_BATTLE_READY = 2,
    POKEMON_PARTY_COUNT_EGGS = 3,
    POKEMON_PARTY_COUNT_BAD_EGGS = 4,
    POKEMON_PARTY_COUNT_EMPTY_SLOTS = 5,
};

// What ScriptCommand_Pokemon_BoxGetCount counts: all the boxed Pokémon, the ones that are not eggs, the eggs, and the
// slots left. Its modes 1 and 2 count the same, and 4 has no case
// 4 is unused
enum {
    BOX_COUNT_ALL = 0,
    BOX_COUNT_NON_EGGS = 1,
    BOX_COUNT_NON_EGGS_2 = 2,
    BOX_COUNT_EGGS = 3,
    BOX_COUNT_EMPTY_SLOTS = 5,
};

BOOL CheckGetPartyPokemon(FieldScriptEnv *env, u32 index, PartyPkm **pkm);
u32 GetScriptPokemonStat(FieldScriptEnv *env, u32 index, u32 param);
BOOL CheckPokemonMoveLearned_NonEgg(PartyPkm *pkm, u16 move);
BOOL ScriptCommand_Pokemon_PokemonPartyGetTypes(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyRecoverAll(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetEVTotal(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyIsFullHP(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyIsFullPP(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyIsEgg(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetHappiness(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyAdjustHappiness(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetForme(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetMemberByType(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetCountBySpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_BoxGetCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyFindBySpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyHasMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyHasMoveAny(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyAddEx(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyAddNPokemon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetMoveCount(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyLearnMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyIsOriginGame(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartySetForme(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyChangeRotomForme(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_MoveReminderCheckPkm(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyIsFromWhiteForest(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetMetDate(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartySetIV(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyGetParam(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_BoxAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_BoxAddEx(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_PokemonPartyAddEgg(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_MoneyAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_MoneySub(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_Pokemon_MoneyCheck(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_H
