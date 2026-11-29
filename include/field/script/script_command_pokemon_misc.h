#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_MISC_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_MISC_H

// Overlay 36's scrcmd_pokemon_misc.c (a descriptive name): script commands of the party's Pokémon, the Pokédex,
// in-game trades and the move tutors. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"

BOOL ScriptCommand_PokemonMisc_CallPokemonSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_TrainerCardSetFavePokemon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_TrainerCardSaveGymVictoryParty(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_WordSetGymVictoryParty(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_PokemonPartyGetIV(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_PokemonDexGetEvaluationParams(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_PokemonDexIsComplete(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_MoveTutorCheckParty(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_MoveTutorGetMoveID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_MoveTutorCheckPkm(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_MoveTutorCallPokemonSelect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_PokemonPartyCheckPokerus(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_PokemonPartyGetHiddenPowerType(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_CallPokemonNameInput(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_CallPokemonMoveReplace(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_CallEggHatch(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_FieldTradeCheck(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_FieldTradeStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_FieldTradeGetSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_ItemGetRandomOwnedTMMove(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_FieldTradeSavePokemon(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_WordSetLoadPastTradePkmName(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonMisc_ControlLegendMon(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_MISC_H
