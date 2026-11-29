// The ROM names this file field_encount_st.c.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/zones.h"
#include "field/encounter/encounter.h"
#include "field/map/map.h"
#include "field/player/player.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/os.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_encounter.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_weather.h"

// A group of ROAMING_POKEMON_ZONES's indices. The groups hold indices 0 to 15 once each, but nothing reads them, so
// what they are for is unknown
typedef struct {
    u16 count;
    u8 indices[4];
} RoamingZoneGroup;

BOOL EncounterData_Load(EncounterData *encounterData, ArcTool *arc, u16 zoneId, u8 season) {
    u32 fileId;
    u32 count;

    MI_CpuFill8(encounterData, 0, sizeof(EncounterData));
    fileId = GetZoneEncounterID(zoneId);
    if (fileId == 0x1fff) {
        return FALSE;
    }
    count = GFL_ArcToolGetDataLength(arc, fileId) / sizeof(EncounterData);
    if (count != 1 && count != 4) {
        return FALSE;
    }
    if (count == 1) {
        season = 0;
    }
    GFL_ArcToolReadRange(arc, fileId, season * sizeof(EncounterData), sizeof(EncounterData), encounterData);
    encounterData->fishingEnable = TRUE;
    return TRUE;
}

EncounterState *EncounterState_Create(HeapID heapId) {
    EncounterState *state = GFL_HeapAllocate(heapId, sizeof(EncounterState), TRUE, "field_encount_st.c", 0x2d);
    EncounterState_SetTerrain(state, 0xff);
    return state;
}

void EncounterState_Free(EncounterState *state) {
    GFL_HeapFree(state);
}

void GameData_LoadEncounterZone(GameData *gameData, Field *field) {
    EncounterSystem *system = Field_GetEncounterSystem(field);
    FieldPlayer *player;
    EncounterState *state;
    u32 terrain;

    player = Field_GetPlayer(field);
    EffectEncounter_LoadSetting(system, system->effectEncounterState);
    state = GameData_GetEncounterState(gameData);
    terrain = FieldPlayer_GetTileTypeUnder(player);
    EncounterState_SetTerrain(state, terrain);
}

void GameData_ResetPhenomenonSteps(GameData *gameData) {
    EncounterState *state = GameData_GetEncounterState(gameData);
    state->phenomenonSteps = 0;
}

void GameData_InitEncounterTerrain(GameData *gameData, Field *field) {
    FieldPlayer *player = Field_GetPlayer(field);
    EncounterState *state = GameData_GetEncounterState(gameData);
    u32 terrain = FieldPlayer_GetTileTypeUnder(player);
    EncounterState_SetTerrain(state, terrain);
}

void EncounterState_SetTerrain(EncounterState *state, u32 terrain) {
    state->terrain = terrain;
    state->rateStepCounter = 0;
    state->encounterRate = 1;
    state->rateBlockCounter = 0;
    state->rateStepIncrement = 0;
}

void Encounter_OnZoneChange(GameData *gameData) {
}

// The routes a roaming Pokémon moves between, by EncounterSave's zone clock, and none for the last
static const u16 ROAMING_POKEMON_ZONES[17] = {
    ZONE_ROUTE_2,  ZONE_ROUTE_3,  ZONE_ROUTE_4,  ZONE_ROUTE_5,  ZONE_ROUTE_6,  ZONE_ROUTE_7,
    ZONE_ROUTE_8,  ZONE_ROUTE_9,  ZONE_ROUTE_10, ZONE_ROUTE_11, ZONE_ROUTE_12, ZONE_ROUTE_13,
    ZONE_ROUTE_14, ZONE_ROUTE_15, ZONE_ROUTE_16, ZONE_ROUTE_18, 0xffff,
};

u16 EncounterSave_GetRoamingPkmZone(EncounterSave *save, u8 slot) {
    u32 clock = EncounterSave_GetRoamingPkmZoneClock(save, slot);
    if (clock > 16) {
        return ZONE_ROUTE_2;
    }
    return ROAMING_POKEMON_ZONES[clock];
}

u32 EncounterSave_HasActiveEntry(EncounterSave *save) {
    return 0;
}

void EncounterSave_SpawnEntry(GameData *gameData, u8 slot) {
    // Nothing reads these groups, so which of the empty functions held them is a guess
    static const RoamingZoneGroup sRoamingZoneGroups[5] = {
        { 3, { 0, 1, 15 } }, { 3, { 2, 3, 14 } }, { 3, { 4, 5, 6 } }, { 3, { 7, 8, 9 } }, { 4, { 10, 11, 12, 13 } },
    };
}

void EncounterSave_SpawnPendingEntries(GameData *gameData) {
}

u32 GetDefaultWeatherValue(GameData *gameData, u16 zoneId) {
    return WEATHER_NONE;
}

BOOL EncounterSave_IsAnyEntryActive(GameData *gameData) {
    return FALSE;
}
