#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_H

// Overlay 12's scrcmd_sp_poke.c (a guess): script commands 0x23B to 0x23D, which drive overlay 133's gimmick

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickSetVisible(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickPlay(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_SpecialPokemon_NuvemaGimmickWaitAnim(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_SPECIAL_POKEMON_H
