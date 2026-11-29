#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_JOIN_AVENUE_STORE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_JOIN_AVENUE_STORE_H

// Overlay 12's scrcmd_join_avenue_store.c (a guess): script commands from the end of overlay 12.
// ScriptCommand_JoinAvenueStore_JoinAvenueStoreStart, ScriptCommand_JoinAvenueStore_JoinAvenueStoreEnd and
// ScriptCommand_JoinAvenueStore_LensFlareRequest are swan's names (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_JoinAvenueStore_JoinAvenueStoreStart(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenueStore_JoinAvenueStoreEnd(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenueStore_PokestarGetLevel(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_JoinAvenueStore_LensFlareRequest(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_JOIN_AVENUE_STORE_H
