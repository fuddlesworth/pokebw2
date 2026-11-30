// The ROM names this file field_encount.c.
// Wild encounters: the encounter system, the encounter rate while the player walks, and the battles it starts, wild,
// static, fishing and trainers'. The name is the ROM's own, from GFL_HeapAllocate's file argument. Function names
// from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/battle.h"
#include "constants/species.h"
#include "field/actor/actor.h"
#include "field/actor/actor_pair_system.h"
#include "field/encounter/encounter.h"
#include "field/encounter/encounter_event_wild_battle.h"
#include "field/encounter/encounter_pokemon_set.h"
#include "field/event/event_battle.h"
#include "field/event/event_data.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/player/player.h"
#include "field/weather/weather_light.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_trainer_tool.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_field_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_weather.h"

static int FieldEncounter_DecideTypeByTerrain(u32 tileType, u32 mode);
static const EncounterRateConfig *EncounterSystem_GetEncounterRateConfig(EncounterSystem *system, int encounterType);
static BOOL EncounterSystem_CheckRNGEncounter(EncounterSystem *system, EncounterState *state, u32 rate,
                                              int encounterType);
static void FieldEncounter_SetupNormal(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                       HeapID heapId, WildPkmParam *params);
static void FieldEncounter_SetupRoaming(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                        HeapID heapId, RoamingPkm *roamingPkm);
static void FieldEncounter_SetupNPokemon(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                         HeapID heapId, u8 index);
static void EncounterState_SyncToPlayer(EncounterState *state, FieldPlayer *player);
static void EncounterState_UpdateTerrain(EncounterState *state, u32 tileType);
static void EncounterSystem_UpdateEncounterRate(EncounterSystem *system, EncounterState *state, u32 tileType);
static u32 EncounterState_GetEncounterRateStepCounter(EncounterState *state);

// How the encounter rate climbs, for each setting of the zone's encounter data
static const EncounterRateConfig ENCOUNTER_RATE_CONFIGS[12] = {
    { 3, 1, 13, 2 }, { 3, 1, 19, 2 }, { 2, 3, 13, 3 }, { 2, 2, 19, 2 }, { 5, 1, 31, 2 }, { 5, 1, 31, 2 },
    { 2, 18, 7, 8 }, { 2, 9, 7, 4 },  { 2, 3, 13, 3 }, { 1, 12, 7, 3 }, { 1, 9, 7, 3 },  { 2, 3, 13, 3 },
};

EncounterSystem *EncounterSystem_Create(Field *field) {
    HeapID heapId = Field_GetHeapID(field);
    EncounterSystem *system = GFL_HeapAllocate(heapId, sizeof(EncounterSystem), TRUE, "field_encount.c", 103);

    system->field = field;
    system->gsys = Field_GetGameSystem(field);
    system->gameData = GSYS_GetGameData(system->gsys);
    system->encounterData = GetEncounterData(GameData_GetEventData(system->gameData));
    system->effectEncounterState = EffectEncounterState_Create(heapId);
    PrepareFieldEncounterSystem(system, system->effectEncounterState);
    return system;
}

void EncounterSystem_Free(EncounterSystem *system) {
    EffectEncounter_Exit(system, system->effectEncounterState);
    EffectEncounterState_Free(system->effectEncounterState);
    GFL_HeapFree(system);
}

BOOL EncounterSystem_IsActive(EncounterSystem *system, u32 unused) {
    if (system == NULL || system->encounterData == NULL || !system->encounterData->fishingEnable) {
        return FALSE;
    }
    if (GetZoneEncounterID(Field_GetPlayerStateZoneID(system->field)) == 0x1fff) {
        MI_CpuFill8(system->encounterData, 0, sizeof(EncounterData));
        return FALSE;
    }
    return TRUE;
}

void EncounterSystem_Update(EncounterSystem *system, BOOL moved, BOOL turned) {
    EncounterState *state = GameData_GetEncounterState(system->gameData);
    FieldPlayer *player = Field_GetPlayer(system->field);
    u32 tileType;

    FieldPlayer_GetActor(player);
    tileType = FieldPlayer_GetTileTypeUnder(player);
    if (EncounterSystem_IsActive(system, 1)) {
        if (moved || turned) {
            EncounterState_UpdateTerrain(state, tileType);
        }
        if (state->rateStepIncrement) {
            EncounterSystem_UpdateEncounterRate(system, state, tileType);
        } else if (moved) {
            EncounterSystem_UpdateEncounterRate(system, state, tileType);
            state->rateStepIncrement = 1;
        }
    }
}

GameEvent *EventWildBattleCall_CreateRandom(EncounterSystem *system, u32 mode) {
    WildPkmParam params[2];
    EncounterManager manager;
    int encounterType;
    BOOL forced = FALSE;
    BattleSetup *setup;
    u8 nIndex = N_POKEMON_NONE;
    RoamingPkm *roamingPkm = NULL;
    EncounterState *state;
    FieldPlayer *player;

    player = Field_GetPlayer(system->field);
    state = GameData_GetEncounterState(system->gameData);

    if (mode == ENCOUNTER_MODE_EFFECT || mode == ENCOUNTER_MODE_SWEET_SCENT) {
        forced = TRUE;
    }
    if (!EncounterSystem_IsActive(system, 1)) {
        return NULL;
    }
    encounterType = FieldEncounter_DecideTypeByTerrain(FieldPlayer_GetTileTypeUnder(player), mode);
    if (encounterType >= ENCTYPE_COUNT || system->encounterData->userData[encounterType] == 0) {
        return NULL;
    }
    CreateEncounterManager(&manager, system->gameData, encounterType, mode,
                           FieldWeather_GetWeatherId(Field_GetWeatherSystem(system->field)));
    if (!forced &&
        !EncounterSystem_CheckRNGEncounter(
            system, state, FieldEncounter_CalculationEncounterRate(&manager, system->gameData, state->encounterRate),
            encounterType)) {
        return NULL;
    }
    if (mode == ENCOUNTER_MODE_EFFECT) {
        RecordAddOne(GameData_GetRecords(system->gameData), 0x70);
    } else {
        u16 zoneId = Field_GetPlayerStateZoneID(system->field);

        roamingPkm = FieldEncounter_RndCheckRoaming(&manager, zoneId);
        nIndex = FieldEncounter_RndCheckNPokemon(&manager, zoneId);
    }
    if (roamingPkm != NULL) {
        setup = BattleSetup_Create(4);
        FieldEncounter_SetupRoaming(system, &manager, setup, 4, roamingPkm);
    } else if (nIndex != N_POKEMON_NONE) {
        setup = BattleSetup_Create(4);
        FieldEncounter_SetupNPokemon(system, &manager, setup, 4, nIndex);
    } else {
        int count;

        MI_CpuFill8(params, 0, sizeof(params));
        count =
            FieldEncounter_GenWilds(system->encounterData, &manager, Field_GetPlayerStateZoneID(system->field), params);
        if (count == 0) {
            return NULL;
        }
        if (manager.doubleBattle && count == 1) {
            if (manager.pairActive) {
                return NULL;
            }
            manager.doubleBattle = FALSE;
            manager.pokemonCount = count;
        }
        setup = BattleSetup_Create(4);
        FieldEncounter_SetupNormal(system, &manager, setup, 4, params);
    }
    EncounterState_SyncToPlayer(state, player);
    return EventWildBattleCall_CreateCore(system->gsys, system->field, setup, 0, mode, nIndex);
}

GameEvent *EventWildBattleCall_CreateStatic(EncounterSystem *system, u16 species, u8 level, u8 form, u16 flags) {
    BattleSetup *setup;
    WildPkmParam params[2];
    EncounterManager manager;
    WildPkmParam *param;

    Field_GetPlayer(system->field);
    CreateEncounterManager(&manager, system->gameData, ENCTYPE_NONE, ENCOUNTER_MODE_NORMAL,
                           FieldWeather_GetWeatherId(Field_GetWeatherSystem(system->field)));
    param = &params[0];
    MI_CpuFill8(params, 0, sizeof(params));
    param->species = species;
    param->level = level;
    param->form = form;
    if (flags & STATIC_ENCOUNTER_FLAG_NO_ITEM) {
        param->item = 0xffff;
    }
    if (flags & STATIC_ENCOUNTER_FLAG_SHINY) {
        param->shinyLock = WILD_SHINY_FORCED;
    } else if (flags & STATIC_ENCOUNTER_FLAG_NOT_SHINY) {
        param->shinyLock = WILD_SHINY_NEVER;
    } else {
        param->shinyLock = WILD_SHINY_RANDOM;
    }
    if (flags & STATIC_ENCOUNTER_FLAG_HIDDEN_ABILITY) {
        param->hiddenAbility = TRUE;
    }
    if (flags & STATIC_ENCOUNTER_FLAG_MALE) {
        param->sex = WILD_SEX_MALE;
    } else if (flags & STATIC_ENCOUNTER_FLAG_FEMALE) {
        param->sex = WILD_SEX_FEMALE;
    }
    setup = BattleSetup_Create(4);
    FieldEncounter_SetupNormal(system, &manager, setup, 4, params);
    if (flags & 0x200) {
        setup->fieldSituation.env.terrain = 5;
        setup->fieldSituation.env.bgType = 6;
    }
    if (flags & 1) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_LEGENDARY);
    } else if (flags & 0x80) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_AMBUSH);
    }
    if (flags & 0x100) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_200);
    }
    if (flags & 0x400) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_DISGUISED);
    }
    if (flags & 0x800) {
        setup->fieldSituation.env.bgType = 0x14;
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_NO_BALLS);
    }
    if (species == SPECIES_KYUREM) {
        setup->fieldSituation.env.bgType = 0x14;
    }
    return EventWildBattleCall_Create(system->gsys, system->field, setup, 1, ENCOUNTER_MODE_NORMAL);
}

BattleSetup *BattleSetup_CreateFishing(EncounterSystem *system, BOOL rare) {
    WildPkmParam params[2];
    EncounterManager manager;
    int encounterType;
    u8 rate;
    BattleSetup *setup;

    if (system->encounterData == NULL || !system->encounterData->fishingEnable) {
        return NULL;
    }
    encounterType = ENCTYPE_FISHING_RARE;
    if (rare != TRUE) {
        encounterType = ENCTYPE_FISHING;
    }
    rate = system->encounterData->userData[encounterType];
    if (rate == 0) {
        return NULL;
    }
    CreateEncounterManager(&manager, system->gameData, encounterType, rare,
                           FieldWeather_GetWeatherId(Field_GetWeatherSystem(system->field)));
    if (rare != TRUE) {
        u32 encounterRate = FieldEncounter_CalculationEncounterRate(&manager, system->gameData, rate);

        if (GFL_RandomLC(100) > encounterRate) {
            return NULL;
        }
    }
    MI_CpuFill8(params, 0, sizeof(params));
    if ((u32)FieldEncounter_GenWilds(system->encounterData, &manager, Field_GetPlayerStateZoneID(system->field),
                                     params) < manager.pokemonCount) {
        return NULL;
    }
    setup = BattleSetup_Create(4);
    FieldEncounter_SetupNormal(system, &manager, setup, 4, params);
    BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_FISHING);
    setup->fieldSituation.env.terrain = 6;
    return setup;
}

void SaveBattleFieldStatus(BattleFieldStatus *status, GameData *gameData, Field *field) {
    u16 zoneId = Field_GetPlayerStateZoneID(field);
    FieldPlayer *player = Field_GetPlayer(field);
    RTCTime time;

    status->bgId = GetZoneBattleBGID(zoneId);
    status->terrain = GetTileEncounterType(GetTileClass(FieldPlayer_GetTileTypeUnder(player)));
    status->zoneId = zoneId;
    RTC_GetCachedTime(&time);
    status->hour = time.hour;
    status->minute = time.minute;
    status->weather = ConvFieldWeatherToBattle(field);
    status->season = GameData_GetSeason(gameData);
}

static int FieldEncounter_DecideTypeByTerrain(u32 tileType, u32 mode) {
    u32 flags;
    u32 tileClass;

    if (!MapTile_IsValid(tileType)) {
        return ENCTYPE_NONE;
    }
    flags = GetTileFlags(tileType);
    if (mode != ENCOUNTER_MODE_EFFECT && !(flags & TILE_FLAG_ENCOUNTER)) {
        return ENCTYPE_NONE;
    }
    tileClass = GetTileClass(tileType);
    if (flags & TILE_FLAG_WATER) {
        if (mode == ENCOUNTER_MODE_EFFECT) {
            return ENCTYPE_SURF_RARE;
        }
        return ENCTYPE_SURF;
    }
    if (mode == ENCOUNTER_MODE_EFFECT) {
        return ENCTYPE_GRASS_SHAKING;
    }
    if (MapTile_IsTallGrassDoubleBattle(tileClass)) {
        return ENCTYPE_GRASS_RARE;
    }
    return ENCTYPE_GRASS;
}

static const EncounterRateConfig *EncounterSystem_GetEncounterRateConfig(EncounterSystem *system, int encounterType) {
    u8 index;

    if (encounterType >= ENCTYPE_FISHING) {
        return NULL;
    }
    index = system->encounterData->userData[encounterType] - 1;
    if (index >= 12) {
        index = 0;
    }
    return &ENCOUNTER_RATE_CONFIGS[index];
}

static BOOL EncounterSystem_CheckRNGEncounter(EncounterSystem *system, EncounterState *state, u32 rate,
                                              int encounterType) {
    const EncounterRateConfig *config = EncounterSystem_GetEncounterRateConfig(system, encounterType);

    if (config == NULL) {
        return FALSE;
    }
    if (rate > 100) {
        rate = 100;
    }
    if (EncounterState_GetEncounterRateStepCounter(state) <= config->steps) {
        return FALSE;
    }
    if (GFL_RandomLC(100) <= rate) {
        return TRUE;
    }
    return FALSE;
}

static void FieldEncounter_SetupNormal(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                       HeapID heapId, WildPkmParam *params) {
    PokemonParty *party = PokemonParty_Create(heapId);
    PartyPkm *pkm = GFL_HeapAllocate(heapId, PokemonParty_GetPkmRawSize(), TRUE, "field_encount.c", 648);
    BattleFieldStatus status;
    int i;

    for (i = 0; i < (u8)manager->doubleBattle + 1; i++) {
        FieldEncounter_CreateWildPkm(pkm, manager, &params[i]);
        PokemonParty_AddPkm(party, pkm);
    }
    SaveBattleFieldStatus(&status, system->gameData, system->field);
    if (manager->pairActive) {
        BattleSetup_SetWildMulti(setup, system->gameData, party, GetNowFollowerAllyTrainerID(system->gameData), &status,
                                 heapId);
    } else {
        BattleSetup_SetWildNormal(setup, system->gameData, party, &status, manager->doubleBattle, heapId);
    }
    if (manager->encounterType == ENCTYPE_GRASS_RARE) {
        BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_DARK_GRASS);
    }
    GFL_HeapFree(pkm);
    GFL_HeapFree(party);
}

static void FieldEncounter_SetupRoaming(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                        HeapID heapId, RoamingPkm *roamingPkm) {
    PokemonParty *party = PokemonParty_Create(heapId);
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "field_encount.c", 684);
    BattleFieldStatus status;

    FieldEncounter_GenRoamingPkm(pkm, manager, roamingPkm);
    PokemonParty_AddPkm(party, pkm);
    SaveBattleFieldStatus(&status, system->gameData, system->field);
    BattleSetup_SetWildNormal(setup, system->gameData, party, &status, FALSE, heapId);
    BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_ROAMING);
    GFL_HeapFree(pkm);
    GFL_HeapFree(party);
}

static void FieldEncounter_SetupNPokemon(EncounterSystem *system, EncounterManager *manager, BattleSetup *setup,
                                         HeapID heapId, u8 index) {
    PokemonParty *party = PokemonParty_Create(heapId);
    PartyPkm *pkm = GFL_HeapAllocate(HEAPID_TAIL(heapId), PokemonParty_GetPkmRawSize(), TRUE, "field_encount.c", 712);
    BattleFieldStatus status;

    makeNPokemonFromData(pkm, index);
    PokemonParty_AddPkm(party, pkm);
    SaveBattleFieldStatus(&status, system->gameData, system->field);
    BattleSetup_SetWildNormal(setup, system->gameData, party, &status, FALSE, heapId);
    BattleSetup_SetFlag(setup, BATTLE_SETUP_FLAG_N_POKEMON);
    GFL_HeapFree(pkm);
    GFL_HeapFree(party);
}

void BattleSetup_SetTrainerLocal(EncounterSystem *encounterSystem, BattleSetup *setup, u32 style, u32 partnerId,
                                 u32 trainerId, u32 trainerId2, HeapID heapId) {
    GameData *gameData = encounterSystem->gameData;
    u32 terrain;
    BattleFieldStatus status;

    BattleSetup_Reset(setup);
    SaveBattleFieldStatus(&status, encounterSystem->gameData, encounterSystem->field);
    terrain = GetTrainerClassBattlePedestal(TrainerData_GetParam(trainerId, TRAINER_PARAM_CLASS));
    if (terrain != TRAINER_PEDESTAL_NONE) {
        status.terrain = terrain;
    }
    status.bgId = CheckOverridenTrainerBattleBG(TrainerData_GetParam(trainerId, TRAINER_PARAM_CLASS), status.bgId);
    switch (style) {
    case BTL_STYLE_DOUBLE:
        if (partnerId) {
            BattleSetup_SetTrainer2v2(setup, gameData, &status, partnerId, trainerId, trainerId2, heapId);
            return;
        }
        BattleSetup_SetTrainer1v1Double(setup, gameData, &status, trainerId, heapId);
        return;
    case BTL_STYLE_SINGLE:
        if (trainerId2) {
            BattleSetup_SetTrainer1v2(setup, gameData, &status, trainerId, trainerId2, heapId);
            return;
        }
        BattleSetup_SetTrainer1v1Single(setup, gameData, &status, trainerId, heapId);
        return;
    case BTL_STYLE_TRIPLE:
        BattleSetup_SetTrainer3v3(setup, gameData, &status, trainerId, heapId);
        return;
    case BTL_STYLE_ROTATION:
        BattleSetup_SetTrainerRotation(setup, gameData, &status, trainerId, heapId);
        break;
    }
}

u32 ConvFieldWeatherToBattle(Field *field) {
    switch (FieldWeather_GetWeatherId(Field_GetWeatherSystem(field))) {
    case WEATHER_RAIN:
    case WEATHER_THUNDERSTORM:
    case WEATHER_GUSTY_RAIN:
        return BTL_WEATHER_RAIN;
    case WEATHER_SANDSTORM:
    case WEATHER_SANDSTORM_2:
        return BTL_WEATHER_SANDSTORM;
    case WEATHER_BLIZZARD:
    case WEATHER_FLUTTER:
        return BTL_WEATHER_HAIL;
    default:
        return BTL_WEATHER_NONE;
    }
}

static void EncounterState_SyncToPlayer(EncounterState *state, FieldPlayer *player) {
    FieldActor *actor = FieldPlayer_GetActor(player);

    MI_CpuFill8(state, 0, 0x14);
    state->x = GetGPositionX(actor);
    state->y = FieldActor_GetGPositionY(actor);
    state->z = GetGPositionZ(actor);
    EncounterState_SetTerrain(state, FieldPlayer_GetTileTypeUnder(player));
}

static void EncounterState_UpdateTerrain(EncounterState *state, u32 tileType) {
    u32 grass = GetTileFlags(tileType) & TILE_FLAG_ENCOUNTER;
    u32 tileClass;
    u32 oldClass;

    if (grass != (GetTileFlags(state->terrain) & TILE_FLAG_ENCOUNTER)) {
        EncounterState_SetTerrain(state, tileType);
        return;
    }
    tileClass = GetTileClass(tileType);
    oldClass = GetTileClass(state->terrain);
    if (tileClass != oldClass) {
        if (grass == 0) {
            state->terrain = tileType;
            return;
        }
        if (GetTileEncounterType(tileClass) == GetTileEncounterType(oldClass)) {
            state->terrain = tileType;
            return;
        }
        EncounterState_SetTerrain(state, tileType);
    }
}

static void EncounterSystem_UpdateEncounterRate(EncounterSystem *system, EncounterState *state, u32 tileType) {
    int encounterType = FieldEncounter_DecideTypeByTerrain(tileType, ENCOUNTER_MODE_NORMAL);
    const EncounterRateConfig *config = EncounterSystem_GetEncounterRateConfig(system, encounterType);

    if (config == NULL || state->rateStepCounter >= 10 * FX32_ONE || encounterType == ENCTYPE_NONE) {
        return;
    }
    state->rateStepCounter++;
    if (state->rateStepCounter <= config->steps) {
        return;
    }
    state->rateBlockCounter += state->rateStepIncrement;
    if (state->rateBlockCounter < config->threshold) {
        return;
    }
    state->rateBlockCounter = 0;
    if (state->encounterRate + config->increase > config->max) {
        state->encounterRate = config->max;
    } else {
        state->encounterRate += config->increase;
    }
}

static u32 EncounterState_GetEncounterRateStepCounter(EncounterState *state) {
    return state->rateStepCounter;
}
