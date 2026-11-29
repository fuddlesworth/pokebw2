#include "types.h"
#include "field/script/script.h"
#include "field/script_facility/script_facility_script_command_battle_subway.h"

// The command table of the Battle Subway's script plugin. The overlay has it after the rest of its rodata, which MWCC
// lays out by size within a file, so it is in a file of its own, linked after the commands.

const FieldScriptCommand BATTLE_SUBWAY_SCRIPT_COMMANDS[] = {
    ScriptCommand_BattleSubway_ClearWork, ScriptCommand_BattleSubway_CreateWork, ScriptCommand_BattleSubway_FreeWork,
    ScriptCommand_BattleSubway_Tool,      (FieldScriptCommand)0xFFFFFFFF,
};
