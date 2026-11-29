#include "types.h"
#include "field/script/script.h"
#include "field/script/script_plugin.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"

// The zones of each plugin, by the overlay that holds it (swan's names, https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0). Declared in the order that MWCC lays out as the original does
static const u16 OVL55_57_ZONES[] = { 193 };
static const u16 OVL63_ZONES[] = { 573 };
static const u16 OVL65_ZONES[] = { 1,   8,   20,  41,  65,  99,  109, 115, 122, 398,
                                   407, 413, 425, 435, 443, 454, 460, 472, 602, 146 };
static const u16 OVL58_59_ZONES[] = { 490, 491 };
static const u16 OVL66_ZONES[] = { 604, 427, 139, 213 };
static const u16 OVL55_56_ZONES[] = { 192 };
static const u16 OVL62_ZONES[] = { 566, 567, 568, 574 };
static const u16 OVL51_ZONES[] = { 52 };
static const u16 OVL61_ZONES[] = { 478, 479, 480, 481, 482, 483, 484, 485, 486, 487, 492, 493 };
static const u16 OVL53_ZONES[] = { 381 };
static const u16 OVL54_ZONES[] = { 241, 242, 243, 244, 245 };
static const u16 OVL64_ZONES[] = { 561, 564, 553, 563, 558, 579, 580, 581, 582, 583 };
static const u16 OVL67_ZONES[] = { 465, 463, 474 };
static const u16 OVL68_ZONES[] = { 565, 614, 53 };
static const u16 OVL52_ZONES[] = { 140, 141, 142, 143, 144 };
static const u16 OVL50_ZONES[] = { 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76 };

const ScriptPluginEntry SCRIPT_PLUGIN_TABLE[] = {
    { NULL, NULL, 0, OVERLAY_NONE, 0 },
    { BATTLE_SUBWAY_SCRIPT_COMMANDS, OVL50_ZONES, NELEMS(OVL50_ZONES), OVERLAY_ID(50), OVERLAY_NONE },
    { PLEASURE_BOAT_SCRIPT_COMMANDS, OVL51_ZONES, NELEMS(OVL51_ZONES), OVERLAY_ID(51), OVERLAY_NONE },
    { POKEMON_LEAGUE_SCRIPT_COMMANDS, OVL52_ZONES, NELEMS(OVL52_ZONES), OVERLAY_ID(52), OVERLAY_NONE },
    { PALETTE_PARK_SCRIPT_COMMANDS, OVL53_ZONES, NELEMS(OVL53_ZONES), OVERLAY_ID(53), OVERLAY_NONE },
    { ABYSSAL_RUINS_SCRIPT_COMMANDS, OVL54_ZONES, NELEMS(OVL54_ZONES), OVERLAY_ID(54), OVERLAY_NONE },
    { WORLD_TOURNAMENT_SCRIPT_COMMANDS, OVL55_56_ZONES, NELEMS(OVL55_56_ZONES), OVERLAY_ID(55), OVERLAY_ID(56) },
    { WORLD_TOURNAMENT_SCRIPT_COMMANDS, OVL55_57_ZONES, NELEMS(OVL55_57_ZONES), OVERLAY_ID(55), OVERLAY_ID(57) },
    { JOIN_AVENUE_SCRIPT_COMMANDS, OVL58_59_ZONES, NELEMS(OVL58_59_ZONES), OVERLAY_ID(58), OVERLAY_ID(59) },
    { BLACK_TOWER_SCRIPT_COMMANDS, OVL61_ZONES, NELEMS(OVL61_ZONES), OVERLAY_ID(61), OVERLAY_NONE },
    { POKESTAR_SCRIPT_COMMANDS, OVL62_ZONES, NELEMS(OVL62_ZONES), OVERLAY_ID(62), OVERLAY_NONE },
    { BADGE_GATE_SCRIPT_COMMANDS, OVL63_ZONES, NELEMS(OVL63_ZONES), OVERLAY_ID(63), OVERLAY_NONE },
    { PLASMA_FRIGATE_SCRIPT_COMMANDS, OVL64_ZONES, NELEMS(OVL64_ZONES), OVERLAY_ID(64), OVERLAY_NONE },
    { POKEMON_CENTER_SCRIPT_COMMANDS, OVL65_ZONES, NELEMS(OVL65_ZONES), OVERLAY_ID(65), OVERLAY_NONE },
    { PLUGIN_14_SCRIPT_COMMANDS, OVL66_ZONES, NELEMS(OVL66_ZONES), OVERLAY_ID(66), OVERLAY_NONE },
    { PLUGIN_15_SCRIPT_COMMANDS, OVL67_ZONES, NELEMS(OVL67_ZONES), OVERLAY_ID(67), OVERLAY_NONE },
    { PLUGIN_16_SCRIPT_COMMANDS, OVL68_ZONES, NELEMS(OVL68_ZONES), OVERLAY_ID(68), OVERLAY_NONE },
};

void SetScriptPluginByZone(GameData *gameData, u16 zoneId) {
    u32 i;
    u32 j;

    for (i = 0; i < 17; i++) {
        if (i != 0) {
            for (j = 0; j < SCRIPT_PLUGIN_TABLE[i].zoneCount; j++) {
                if (zoneId == SCRIPT_PLUGIN_TABLE[i].zones[j]) {
                    SetScriptPluginNumber(gameData, i);
                    return;
                }
            }
        }
    }
}

void LoadScriptPluginOverlays(GameData *gameData) {
    u32 pluginNumber = GetScriptPluginNumber(gameData);

    if (pluginNumber != 0) {
        if (SCRIPT_PLUGIN_TABLE[pluginNumber].overlay0 != -1) {
            GFL_OvlLoad(SCRIPT_PLUGIN_TABLE[pluginNumber].overlay0);
        }
        if (SCRIPT_PLUGIN_TABLE[pluginNumber].overlay1 != -1) {
            GFL_OvlLoad(SCRIPT_PLUGIN_TABLE[pluginNumber].overlay1);
        }
    }
}

void UnloadScriptPluginOverlays(GameData *gameData) {
    u32 pluginNumber = GetScriptPluginNumber(gameData);

    if (pluginNumber != 0) {
        if (SCRIPT_PLUGIN_TABLE[pluginNumber].overlay1 != -1) {
            GFL_OvlUnload(SCRIPT_PLUGIN_TABLE[pluginNumber].overlay1);
        }
        if (SCRIPT_PLUGIN_TABLE[pluginNumber].overlay0 != -1) {
            GFL_OvlUnload(SCRIPT_PLUGIN_TABLE[pluginNumber].overlay0);
        }
        SetScriptPluginNumber(gameData, 0);
    }
}

const FieldScriptCommand *GetCurrentScriptPluginTable(GameData *gameData) {
    u32 pluginNumber = GetScriptPluginNumber(gameData);

    if (pluginNumber == 0) {
        return NULL;
    }
    return SCRIPT_PLUGIN_TABLE[pluginNumber].commands;
}

u32 GetCurrentScriptPluginCommandCount(GameData *gameData) {
    u32 count;

    if (GetScriptPluginNumber(gameData) == 0 || GetCurrentScriptPluginTable(gameData) == NULL) {
        return 0;
    }
    count = 0;
    while ((u32)GetCurrentScriptPluginTable(gameData)[count] != (u32)-1) {
        count++;
    }
    return count;
}
