#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MAP_CHANGE_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MAP_CHANGE_H

// Overlay 36's scrcmd_mapchange.c: the script commands that change the map. Names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "struct_decls.h"
#include "system/game/game_vm.h"

BOOL ScriptCommand_MapChange_MapChangeWarp(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeFake(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeQuicksand(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeWarpPad(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeUnionRoom(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeCore(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeWarpRail(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeRail(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_MapChange_MapChangeFlyWarp(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_COMMAND_MAP_CHANGE_H
