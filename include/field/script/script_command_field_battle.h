#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_BATTLE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_BATTLE_H

// Overlay 36's scrcmd_fld_battle.c: the script commands that check teams against a regulation

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_FieldBattle_RegisterAllowedSpecies(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldBattle_CheckPartyRegulation(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_FIELD_BATTLE_H
