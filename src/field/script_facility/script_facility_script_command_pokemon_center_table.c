#include "types.h"
#include "field/script/script.h"
#include "field/script_facility/script_facility_script_command_pokemon_center.h"

// The command table of the Pokémon Centers' script plugin. The overlay has it ahead of the rest of its rodata, which
// MWCC lays out by size within a file, so it is in a file of its own, linked before the commands.

const FieldScriptCommand POKEMON_CENTER_SCRIPT_COMMANDS[] = {
    ScriptCommand_PokemonCenter_Medal,
    ScriptCommand_PokemonCenter_FindEarnedMedal,
    NULL,
    NULL,
    NULL,
    ScriptCommand_PokemonCenter_GetMatchState,
    ScriptCommand_PokemonCenter_SetMatchInProgress,
    ScriptCommand_PokemonCenter_ClearMatchInProgress,
    ScriptCommand_PokemonCenter_SetMatchState,
    ScriptCommand_PokemonCenter_AddBattlePoints,
    NULL,
    NULL,
    NULL,
    (FieldScriptCommand)0xFFFFFFFF,
};
