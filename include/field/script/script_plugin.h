#ifndef POKEBW2_FIELD_SCRIPT_SCRIPT_PLUGIN_H
#define POKEBW2_FIELD_SCRIPT_SCRIPT_PLUGIN_H

#include "types.h"
#include "field/script/script.h"
#include "struct_decls.h"

struct ScriptPluginEntry {
    const FieldScriptCommand *commands;
    const u16 *zones;
    u32 zoneCount;
    s32 overlay0;
    s32 overlay1;
};

extern const ScriptPluginEntry SCRIPT_PLUGIN_TABLE[];

// The plugins' command tables, each in its plugin's overlay
extern const FieldScriptCommand BATTLE_SUBWAY_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PLEASURE_BOAT_SCRIPT_COMMANDS[];
extern const FieldScriptCommand POKEMON_LEAGUE_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PALETTE_PARK_SCRIPT_COMMANDS[];
extern const FieldScriptCommand ABYSSAL_RUINS_SCRIPT_COMMANDS[];
extern const FieldScriptCommand WORLD_TOURNAMENT_SCRIPT_COMMANDS[];
extern const FieldScriptCommand JOIN_AVENUE_SCRIPT_COMMANDS[];
extern const FieldScriptCommand BLACK_TOWER_SCRIPT_COMMANDS[];
extern const FieldScriptCommand POKESTAR_SCRIPT_COMMANDS[];
extern const FieldScriptCommand BADGE_GATE_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PLASMA_FRIGATE_SCRIPT_COMMANDS[];
extern const FieldScriptCommand POKEMON_CENTER_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PLUGIN_14_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PLUGIN_15_SCRIPT_COMMANDS[];
extern const FieldScriptCommand PLUGIN_16_SCRIPT_COMMANDS[];

void SetScriptPluginByZone(GameData *gameData, u16 zoneId);
void LoadScriptPluginOverlays(GameData *gameData);
void UnloadScriptPluginOverlays(GameData *gameData);
const FieldScriptCommand *GetCurrentScriptPluginTable(GameData *gameData);
u32 GetCurrentScriptPluginCommandCount(GameData *gameData);

#endif // POKEBW2_FIELD_SCRIPT_SCRIPT_PLUGIN_H
