#ifndef POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_BATTLE_SUBWAY_H
#define POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_BATTLE_SUBWAY_H

#include "types.h"
#include "struct_decls.h"

// The commands of the Battle Subway's script plugin (plugin 1), which BATTLE_SUBWAY_SCRIPT_COMMANDS lists

BOOL ScriptCommand_BattleSubway_ClearWork(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_BattleSubway_CreateWork(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_BattleSubway_FreeWork(VM *vm, FieldScriptEnv *env);
// Runs one of the subway's operations, by the ID that follows the command, with two arguments and a variable for
// its result
BOOL ScriptCommand_BattleSubway_Tool(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_SCRIPT_FACILITY_SCRIPT_FACILITY_SCRIPT_COMMAND_BATTLE_SUBWAY_H
