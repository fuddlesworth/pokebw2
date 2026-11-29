// The ROM names this file effect_encount.c.
// Phenomena: shaking grass, dust clouds, rippling water and flying shadows, which appear near the player as they walk
// and start a battle or give an item when the player steps on them. The name is the ROM's own, from
// GFL_HeapAllocate's file argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/items.h"
#include "constants/zones.h"
#include "field/actor/actor.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/effect/effect.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_event_wild_battle.h"
#include "field/encounter/encounter_pokemon_set.h"
#include "field/event/event_one_time_gifts.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_controller.h"
#include "field/map/map_g3d_mapper.h"
#include "field/script/script_event.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/system_link_festival.h"

// The phenomena that the zone's encounter tables allow: of land, with shaking grass, and of water, with rare surfing
// or fishing
#define PHENOMENON_MASK_LAND 0x1
#define PHENOMENON_MASK_WATER 0x2

// The script that gives the item of a dust cloud or a flying Pokémon's shadow
#define SCRID_PHENOMENON_ITEM 0x2795

// A tile around the player where a phenomenon could appear
typedef struct {
    u8 kind;
    u16 x;
    u16 y;
    u16 z;
    fx32 height;
} EffectEncounterCandidate;

typedef struct {
    u16 count;
    // An area of 11 by 11 tiles around the player
    EffectEncounterCandidate entries[121];
} EffectEncounterCandidates;

struct EffectEncounterState {
    FieldEffects *fieldEffects;
    EffectEncounterCandidates candidates;
    // The phenomenon's field effect
    FieldEffectTask *effect;
    // The steps between phenomena, and the chance of one, in tenths of a percent
    u16 steps;
    u16 chance;
    // The item the phenomenon gave
    u16 itemId;
};

// The area around the player that EffectEncounter_GetSearchArea finds, in tiles
typedef struct {
    s16 x;
    s16 z;
    // The player's tile in its block of 32 by 32, the block, and the block's first tile
    s16 blockTileX;
    s16 blockTileZ;
    s16 blockX;
    s16 blockZ;
    u16 originX;
    u16 originZ;
    s16 minX;
    s16 minZ;
    s16 maxX;
    s16 maxZ;
} EffectEncounterArea;

void EffectEncounter_ConsumeSpot(EncounterSystem *system);
static void EffectEncounter_SuspendSpot(EncounterSystem *system);
static void EffectEncounter_ResumeSpot(EncounterSystem *system, EffectEncounterState *state);
static BOOL EffectEncounter_UpdateStepCounter(EncounterState *encounterState, EffectEncounterState *state);
static void setShakingSpotOff(EncounterState *encounterState);
static void EffectEncounter_GetSearchArea(EncounterSystem *system, EffectEncounterState *state,
                                          EffectEncounterArea *area);
static void positionShakingSpot(EncounterSystem *system, EffectEncounterState *state, u8 kindMask);
static void EffectEncounter_PlaceRandomCandidate(EncounterSystem *system, EffectEncounterState *state);
static BOOL IsPositionOccupiedByActorAny(EncounterSystem *system, s16 x, s16 y, s16 z, BOOL skipPlayer);
static BOOL EncounterSystem_CancelPhenomenonIfActorHitCore(EncounterSystem *system);
static void EncounterSystem_CancelPhenomenonCore(EncounterSystem *system, EffectEncounterState *state);
static void EffectEncounter_CreateSpotEffect(EncounterSystem *system, EffectEncounterState *state,
                                             RareEncounterSpot *spot);
static void EffectEncounter_FreeSpotEffect(EffectEncounterState *state);
static u16 EffectEncounter_GenDustCloudItem(u16 zoneId);
static u16 GetRandomWingItemID(void);
static GameEvent *CallGivePhenomenonItem(EncounterSystem *system, u16 itemId);

// The steps between phenomena and their chance, for each setting of the zone's encounter data
static const u8 sPhenomenonStepChances[3][2] = { { 20, 10 }, { 20, 10 }, { 5, 15 } };

// The shards a dust cloud gives in the zones of DUST_CLOUD_SHARD_ZONES
static const u16 DUST_CLOUD_ITEMS_SHARDS[4] = { ITEM_RED_SHARD, ITEM_BLUE_SHARD, ITEM_YELLOW_SHARD, ITEM_GREEN_SHARD };

// Whether each phenomenon is one of land or water, which UpdatePhenomenon picks by the zone's encounter tables
static const u8 sPhenomenonKindMasks[10] = {
    [ENCOUNTER_EFFECT_GRASS] = PHENOMENON_MASK_LAND,      [ENCOUNTER_EFFECT_GRASS_B] = PHENOMENON_MASK_LAND,
    [ENCOUNTER_EFFECT_GRASS_C] = PHENOMENON_MASK_LAND,    [ENCOUNTER_EFFECT_REALLY_TALL_GRASS] = PHENOMENON_MASK_LAND,
    [ENCOUNTER_EFFECT_DUST_CLOUD] = PHENOMENON_MASK_LAND, [ENCOUNTER_EFFECT_WATER_0] = PHENOMENON_MASK_WATER,
    [ENCOUNTER_EFFECT_WATER_1] = PHENOMENON_MASK_WATER,   [ENCOUNTER_EFFECT_FLYING_SHADOW] = PHENOMENON_MASK_LAND,
};

// The rarer items of a dust cloud
static const u16 DUST_CLOUD_ITEMS_NORMAL[10] = { ITEM_SUN_STONE,   ITEM_MOON_STONE, ITEM_FIRE_STONE,  ITEM_THUNDERSTONE,
                                                 ITEM_WATER_STONE, ITEM_LEAF_STONE, ITEM_SHINY_STONE, ITEM_DUSK_STONE,
                                                 ITEM_DAWN_STONE,  ITEM_OVAL_STONE };

// The area around the player a phenomenon can appear in, left, right, up and down, all around for the first and in
// one direction for the others
static const s8 sPhenomenonSearchOffsets[5][4] = {
    { -5, 5, -5, 5 }, { 0, 5, -5, 5 }, { -5, 0, -5, 5 }, { -5, 5, -5, 0 }, { -5, 5, 0, 5 },
};

static const u16 DUST_CLOUD_SHARD_ZONES[15] = {
    ZONE_RELIC_PASSAGE,        ZONE_RELIC_PASSAGE_2,      ZONE_RELIC_PASSAGE_3,      ZONE_REVERSAL_MOUNTAIN_2,
    ZONE_REVERSAL_MOUNTAIN_3,  ZONE_REVERSAL_MOUNTAIN_4,  ZONE_REVERSAL_MOUNTAIN_5,  ZONE_REVERSAL_MOUNTAIN_6,
    ZONE_REVERSAL_MOUNTAIN_7,  ZONE_REVERSAL_MOUNTAIN_8,  ZONE_REVERSAL_MOUNTAIN_9,  ZONE_REVERSAL_MOUNTAIN_10,
    ZONE_REVERSAL_MOUNTAIN_11, ZONE_REVERSAL_MOUNTAIN_12, ZONE_REVERSAL_MOUNTAIN_13,
};

static inline BOOL RareEncounterSpot_IsAt(const RareEncounterSpot *spot, const s16 *pos) {
    if (spot->x != pos[0] || spot->z != pos[2] || spot->y != pos[1]) {
        return FALSE;
    }
    return TRUE;
}

EffectEncounterState *EffectEncounterState_Create(HeapID heapId) {
    return GFL_HeapAllocate(heapId, sizeof(EffectEncounterState), TRUE, "effect_encount.c", 132);
}

void EffectEncounterState_Free(EffectEncounterState *state) {
    MI_CpuFill8(state, 0, sizeof(EffectEncounterState));
    GFL_HeapFree(state);
}

void PrepareFieldEncounterSystem(EncounterSystem *system, EffectEncounterState *state) {
    state->fieldEffects = Field_GetFieldEffects(system->field);
    EffectEncounter_LoadSetting(system, state);
    EffectEncounter_ResumeSpot(system, state);
}

void EffectEncounter_Exit(EncounterSystem *system, EffectEncounterState *state) {
    EffectEncounter_SuspendSpot(system);
    EffectEncounter_FreeSpotEffect(state);
}

void EffectEncounter_LoadSetting(EncounterSystem *system, EffectEncounterState *state) {
    u8 setting = system->encounterData->flags;

    if (setting > 2) {
        setting = 0;
    }
    state->steps = sPhenomenonStepChances[setting][0];
    state->chance = sPhenomenonStepChances[setting][1];
}

void UpdatePhenomenon(EncounterSystem *system) {
    u8 kindMask = 0;
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);
    EffectEncounterState *state;
    MapMatrix *matrix;
    u16 zoneId;
    VecFx32 pos;
    u32 chance;

    if (!EncounterSystem_IsActive(system, 2)) {
        return;
    }
    state = system->effectEncounterState;
    matrix = GetMapMatrixSystem(system->gameData);
    if (system->field == NULL || matrix == NULL) {
        return;
    }
    zoneId = Field_GetPlayerStateZoneID(system->field);
    CopyActorWPosition(FieldPlayer_GetActor(Field_GetPlayer(system->field)), &pos);
    if (!RangeCheckChunkCoordinateWorld(matrix, pos.x, pos.z)) {
        return;
    }
    {
        u16 matrixZoneId = GetZoneIDAtMatrixXZWorld(matrix, pos.x, pos.z);

        if (zoneId == MATRIX_ZONE_NONE || matrixZoneId == MATRIX_ZONE_NONE || zoneId != matrixZoneId) {
            return;
        }
    }
    if (!isBadgeObtained(getTrainerCardDataBlkAddress(system->gameData), 0)) {
        return;
    }
    if (Field_GetResolvedControllerTypeID(system->field) != FIELD_MAP_CONTROL_TYPE_GRID) {
        return;
    }
    if (system->encounterData->userData[ENCTYPE_GRASS_SHAKING]) {
        kindMask |= PHENOMENON_MASK_LAND;
    }
    if (system->encounterData->userData[ENCTYPE_SURF_RARE] || system->encounterData->userData[ENCTYPE_FISHING_RARE]) {
        kindMask |= PHENOMENON_MASK_WATER;
    }
    if (kindMask == 0) {
        return;
    }
    if (encounterState->rareSpot.active) {
        return;
    }
    if (!EffectEncounter_UpdateStepCounter(encounterState, state)) {
        return;
    }
    chance = PassPower_ApplyExploringChance(state->chance);
    if (GFL_RandomLCAlt(1000) >= chance * 10) {
        setShakingSpotOff(encounterState);
        return;
    }
    positionShakingSpot(system, state, kindMask);
    if (state->candidates.count != 0) {
        EffectEncounter_PlaceRandomCandidate(system, state);
    }
}

void EncounterSystem_CancelPhenomenon(EncounterSystem *system) {
    EncounterSystem_CancelPhenomenonCore(system, system->effectEncounterState);
}

BOOL EncounterSystem_CancelPhenomenonIfActorHit(EncounterSystem *system) {
    return EncounterSystem_CancelPhenomenonIfActorHitCore(system);
}

BOOL EncounterState_CheckSpecialEncounterPosition(EncounterSystem *encounter, const s16 *gridPosition) {
    EncounterState *encounterState = GameData_GetEncounterState(encounter->gameData);

    if (!encounterState->rareSpot.active) {
        return FALSE;
    }
    if (encounterState->rareSpot.x != gridPosition[0] || encounterState->rareSpot.z != gridPosition[2] ||
        encounterState->rareSpot.y != gridPosition[1]) {
        return FALSE;
    }
    return TRUE;
}

GameEvent *CreateRandomPhenomenonEvent(EncounterSystem *system) {
    EffectEncounterState *state = system->effectEncounterState;
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);
    RareEncounterSpot *spot = &encounterState->rareSpot;
    BOOL gaveItem = FALSE;
    GameEvent *event;
    GridPosition pos;
    u16 roll;

    if (!encounterState->rareSpot.active) {
        return NULL;
    }
    FieldActor_GetGPosition(FieldPlayer_GetActor(Field_GetPlayer(system->field)), &pos);
    if (!RareEncounterSpot_IsAt(spot, &pos.x)) {
        return NULL;
    }
    roll = GFL_RandomLCAlt(1000);
    if (spot->kind == ENCOUNTER_EFFECT_FLYING_SHADOW) {
        if (roll < 200) {
            event = EventWildBattleCall_CreateRandom(system, ENCOUNTER_MODE_EFFECT);
        } else {
            u16 itemId = GetRandomWingItemID();

            event = CallGivePhenomenonItem(system, itemId);
            GameBeacon_BroadcastMission(0x19, itemId);
            gaveItem = TRUE;
        }
    } else if (spot->kind == ENCOUNTER_EFFECT_DUST_CLOUD) {
        if (roll < 400) {
            event = EventWildBattleCall_CreateRandom(system, ENCOUNTER_MODE_EFFECT);
        } else {
            u16 itemId = EffectEncounter_GenDustCloudItem(spot->zoneId);

            event = CallGivePhenomenonItem(system, itemId);
            GameBeacon_BroadcastMission(0x1a, itemId);
            gaveItem = TRUE;
        }
    } else {
        event = EventWildBattleCall_CreateRandom(system, ENCOUNTER_MODE_EFFECT);
    }
    if (event == NULL) {
        EncounterSystem_CancelPhenomenonCore(system, state);
        return NULL;
    }
    if (gaveItem) {
        EncounterSystem_CancelPhenomenonCore(system, state);
    } else {
        FieldPlayer *player;

        if (spot->kind == ENCOUNTER_EFFECT_WATER_0 || spot->kind == ENCOUNTER_EFFECT_WATER_1) {
            EffectEncounter_SetEffectHidden(system, TRUE);
        }
        spot->triggered = 1;
        player = Field_GetPlayer(system->field);
        if (FieldPlayer_IsGridHopping(player)) {
            FieldPlayer_FinishGridHop(player);
        }
    }
    return event;
}

BOOL EffectEncounter_GetSpotDistance(EncounterSystem *system, u16 *distance) {
    RareEncounterSpot *spot = &GameData_GetEncounterState(system->gameData)->rareSpot;
    GridPosition pos;
    s16 dx;
    s16 dz;

    if (!spot->active) {
        *distance = 0;
        return FALSE;
    }
    FieldActor_GetGPosition(FieldPlayer_GetActor(Field_GetPlayer(system->field)), &pos);
    dx = spot->x - pos.x;
    if (dx < 0) {
        dx *= -1;
    }
    dz = spot->z - pos.z;
    if (dz < 0) {
        dz *= -1;
    }
    if (dx > dz) {
        *distance = dx;
    } else {
        *distance = dz;
    }
    return TRUE;
}

void EffectEncounter_ConsumeSpot(EncounterSystem *system) {
    RareEncounterSpot *spot = &GameData_GetEncounterState(system->gameData)->rareSpot;

    if (spot->active) {
        spot->triggered = 1;
        if (system->effectEncounterState->effect != NULL) {
            EncounterTask_SetPaused(system->effectEncounterState->effect, 1);
        }
    }
}

void EffectEncounter_SetEffectPaused(EncounterSystem *system, u32 paused) {
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);
    EffectEncounterState *state = system->effectEncounterState;

    if (encounterState->rareSpot.active && state->effect != NULL) {
        EncounterTask_SetPaused(state->effect, paused);
    }
}

void EffectEncounter_SetEffectHidden(EncounterSystem *system, u32 hidden) {
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);
    EffectEncounterState *state = system->effectEncounterState;

    if (encounterState->rareSpot.active && state->effect != NULL) {
        EncounterTask_SetDrawHidden(state->effect, hidden);
    }
}

u16 EffectEncounter_GetItemId(EncounterSystem *system) {
    return system->effectEncounterState->itemId;
}

static void EffectEncounter_SuspendSpot(EncounterSystem *system) {
    RareEncounterSpot *spot = &GameData_GetEncounterState(system->gameData)->rareSpot;

    if (spot->active) {
        spot->suspended = 1;
    }
}

static void EffectEncounter_ResumeSpot(EncounterSystem *system, EffectEncounterState *state) {
    RareEncounterSpot *spot = &GameData_GetEncounterState(system->gameData)->rareSpot;

    if (spot->active && spot->suspended) {
        u16 zoneId;

        spot->suspended = 0;
        zoneId = Field_GetPlayerStateZoneID(system->field);
        if (zoneId != spot->zoneId || spot->triggered) {
            MI_CpuFill8(spot, 0, sizeof(RareEncounterSpot));
        } else {
            EffectEncounter_CreateSpotEffect(system, state, spot);
        }
    }
}

static BOOL EffectEncounter_UpdateStepCounter(EncounterState *encounterState, EffectEncounterState *state) {
    u16 steps = state->steps;
    u32 *counter = &encounterState->phenomenonSteps;

    if (*counter < 0xffffffff) {
        (*counter)++;
    }
    if (*counter >= PassPower_ApplyExploring(steps)) {
        return TRUE;
    }
    return FALSE;
}

static void setShakingSpotOff(EncounterState *encounterState) {
    encounterState->phenomenonSteps = 0;
}

static void EffectEncounter_GetSearchArea(EncounterSystem *system, EffectEncounterState *state,
                                          EffectEncounterArea *area) {
    FieldActor *actor = FieldPlayer_GetActor(Field_GetPlayer(system->field));
    const s8 *offsets;
    s16 minX, maxX, minZ, maxZ;

    area->x = GetGPositionX(actor);
    area->z = GetGPositionZ(actor);
    area->blockTileX = area->x % 32;
    area->blockTileZ = area->z % 32;
    area->blockX = area->x / 32;
    area->blockZ = area->z / 32;
    area->originX = area->x - area->blockTileX;
    area->originZ = area->z - area->blockTileZ;
    if (system->encounterData->flags != 2) {
        offsets = sPhenomenonSearchOffsets[GFL_RandomLCAlt(4) + 1];
    } else {
        offsets = sPhenomenonSearchOffsets[0];
    }
    minX = area->blockTileX + offsets[0];
    if (minX < 0) {
        minX = 0;
    }
    maxX = area->blockTileX + offsets[1];
    if (maxX >= 32) {
        maxX = 31;
    }
    minZ = area->blockTileZ + offsets[2];
    if (minZ < 0) {
        minZ = 0;
    }
    maxZ = area->blockTileZ + offsets[3];
    if (maxZ >= 32) {
        maxZ = 31;
    }
    area->minX = minX + area->originX;
    area->maxX = maxX + area->originX;
    area->minZ = minZ + area->originZ;
    area->maxZ = maxZ + area->originZ;
}

// Finds the tiles around the player where a phenomenon of the kinds can appear
static void positionShakingSpot(EncounterSystem *system, EffectEncounterState *state, u8 kindMask) {
    VecFx32 pos;
    EffectEncounterArea area;
    MapTerrainBuf terrain;
    FieldG3DMapper *mapper = Field_GetG3DMapper(system->field);
    u32 chunk;
    fx32 startX;
    s16 z;

    MI_CpuFill8(&state->candidates, 0, sizeof(EffectEncounterCandidates));
    pos.y = 0;
    chunk = FieldG3DMapper_GetBasePositionChunkHandleIdx(mapper);
    if (!FieldG3DMapper_CheckChunkHandleTerrainReady(mapper, chunk)) {
        return;
    }
    EffectEncounter_GetSearchArea(system, state, &area);
    z = area.minZ;
    pos.z = FX32_CONST(z * 16) + FX32_CONST(8);
    startX = FX32_CONST(area.minX * 16) + FX32_CONST(8);
    for (; z <= area.maxZ; z++) {
        s16 x;

        pos.x = startX;
        for (x = area.minX; x <= area.maxX; x++) {
            u32 kind;

            FieldG3DMapper_GetChunkHandleTerrain(mapper, chunk, &pos, &terrain);
            kind = MapTile_GetEncounterEffectKind(terrain.tileType);
            if (kindMask & sPhenomenonKindMasks[kind]) {
                state->candidates.entries[state->candidates.count].kind = kind;
                state->candidates.entries[state->candidates.count].x = x;
                state->candidates.entries[state->candidates.count].z = z;
                state->candidates.entries[state->candidates.count++].height = terrain.height;
            }
            pos.x += FX32_CONST(16);
        }
        pos.z += FX32_CONST(16);
    }
}

// Puts a phenomenon on one of the tiles found, if nothing stands there
static void EffectEncounter_PlaceRandomCandidate(EncounterSystem *system, EffectEncounterState *state) {
    u16 index = GFL_RandomLCAlt(state->candidates.count);
    EffectEncounterCandidate *candidate = &state->candidates.entries[index];
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);
    RareEncounterSpot *spot = &encounterState->rareSpot;

    candidate->y = (candidate->height >> 4) / FX32_ONE;
    if (FunfestGimmick_IsSparkleOnTile(Field_GetFunfestGimmick(system->field), candidate->x, candidate->z,
                                       candidate->height)) {
        return;
    }
    if (IsPositionOccupiedByActorAny(system, candidate->x, candidate->y, candidate->z, FALSE)) {
        return;
    }
    spot->x = candidate->x;
    spot->y = candidate->y;
    spot->z = candidate->z;
    spot->height = candidate->height;
    spot->kind = candidate->kind;
    spot->zoneId = Field_GetPlayerStateZoneID(system->field);
    spot->active = 1;
    setShakingSpotOff(encounterState);
    EffectEncounter_CreateSpotEffect(system, state, spot);
}

static BOOL IsPositionOccupiedByActorAny(EncounterSystem *system, s16 x, s16 y, s16 z, BOOL skipPlayer) {
    GridPosition pos;
    FieldActor *actor;
    u32 index = 0;
    MMSystem *mmSystem;
    FieldActor *player;

    player = FieldPlayer_GetActor(Field_GetPlayer(system->field));
    mmSystem = Field_GetActorSystem(system->field);

    for (;;) {
        if (!NextActor(mmSystem, &actor, &index)) {
            break;
        }
        const FieldActorConfig *config;

        if (!FieldActor_CheckActionCommandEnd(actor)) {
            continue;
        }
        if (actor == player && skipPlayer) {
            continue;
        }
        config = GetActorMdlInfo(actor);
        FieldActor_GetGPosition(actor, &pos);
        if (y == pos.y && x >= pos.x && x < pos.x + config->collWidth && z <= pos.z && z > pos.z - config->collHeight) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL EncounterSystem_CancelPhenomenonIfActorHitCore(EncounterSystem *system) {
    RareEncounterSpot *spot = &GameData_GetEncounterState(system->gameData)->rareSpot;

    if (!spot->active) {
        return FALSE;
    }
    if (IsPositionOccupiedByActorAny(system, spot->x, spot->y, spot->z, TRUE)) {
        EncounterSystem_CancelPhenomenonCore(system, system->effectEncounterState);
        return TRUE;
    }
    return FALSE;
}

static void EncounterSystem_CancelPhenomenonCore(EncounterSystem *system, EffectEncounterState *state) {
    EncounterState *encounterState = GameData_GetEncounterState(system->gameData);

    EffectEncounter_FreeSpotEffect(state);
    MI_CpuFill8(&encounterState->rareSpot, 0, sizeof(RareEncounterSpot));
}

static void EffectEncounter_CreateSpotEffect(EncounterSystem *system, EffectEncounterState *state,
                                             RareEncounterSpot *spot) {
    if (state->effect == NULL) {
        state->effect = EncounterTask_Start(system, state->fieldEffects, spot->x, spot->z, spot->height, spot->kind);
        if (state->effect == NULL) {
            MI_CpuFill8(spot, 0, sizeof(RareEncounterSpot));
        }
    }
}

static void EffectEncounter_FreeSpotEffect(EffectEncounterState *state) {
    if (state->effect != NULL) {
        FieldEffects_DeleteObject(state->effect);
        state->effect = NULL;
    }
}

static u16 EffectEncounter_GenDustCloudItem(u16 zoneId) {
    u16 roll = GFL_RandomLCAlt(1000);
    u32 i;

    for (i = 0; i < 15; i++) {
        if (zoneId == DUST_CLOUD_SHARD_ZONES[i]) {
            return DUST_CLOUD_ITEMS_SHARDS[roll / 250U];
        }
    }
    if (roll < 100) {
        return DUST_CLOUD_ITEMS_NORMAL[(u16)(GFL_RandomLCAlt(1000) / 100)];
    }
    if (roll < 950) {
        return (u16)(GFL_RandomLCAlt(1700) / 100) + ITEM_FIRE_GEM;
    }
    return ITEM_EVERSTONE;
}

static u16 GetRandomWingItemID(void) {
    u16 roll = GFL_RandomLCAlt(1000);

    if (roll < 900) {
        return (u16)(GFL_RandomLCAlt(600) / 100) + ITEM_HEALTH_WING;
    }
    return ITEM_PRETTY_WING;
}

static GameEvent *CallGivePhenomenonItem(EncounterSystem *system, u16 itemId) {
    system->effectEncounterState->itemId = itemId;
    return EventScriptCall_Create(system->gsys, SCRID_PHENOMENON_ITEM, NULL, Field_GetHeapID(system->field));
}
