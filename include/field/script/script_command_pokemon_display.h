#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_DISPLAY_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_DISPLAY_H

// Overlay 36's scrcmd_poke_disp.c (a descriptive name): script commands of the field, such as a Pokémon shown on the
// screen, the records and the TV. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "field/script/script.h"
#include "struct_decls.h"

BOOL ScriptCommand_PokemonDisplay_CallPokemonPreview(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_IsOneShotDRObtained(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_CGearControlWarning(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_RecordAdd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_RecordGet(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_JoinAvenueRecordActivity(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_TVGenProgramMessageID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_TVCheckCommercial(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_TVGenCommercialMessageID(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_PokemonDisplay_StartSwapNpcEvent(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_POKEMON_DISPLAY_H
