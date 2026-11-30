// The ROM names this file event_mapchange.c.
#include "types.h"
#include "communication/union/union_main.h"
#include "constants/arc.h"
#include "constants/flags.h"
#include "constants/npc_caches.h"
#include "constants/sound.h"
#include "constants/vars.h"
#include "constants/zones.h"
#include "demo/title/title_new_game.h"
#include "dsprot/dsprot.h"
#include "entralink/entralink_intrude_work.h"
#include "field/actor/actor.h"
#include "field/effect/effect_go_out_effect.h"
#include "field/event/event_3d_demo.h"
#include "field/event/event_data.h"
#include "field/event/event_map_change.h"
#include "field/event/event_one_time_gifts.h"
#include "field/event/event_season_banner.h"
#include "field/event/event_shaymin_form.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_controller.h"
#include "field/map/map_zone_change.h"
#include "field/menu/menu_subscreen.h"
#include "field/player/player_state.h"
#include "field/script/script.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "nitro/fx.h"
#include "pml/pml_pokemon_party.h"
#include "struct_decls.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_field_event.h"
#include "system/game/game_playtime_control.h"
#include "system/game/game_system.h"
#include "system/join_avenue/join_avenue_data.h"
#include "system/join_avenue/join_avenue_work.h"
#include "system/net/net_game_beacon.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_adventure.h"
#include "system/save_data/save_data_dream_world.h"
#include "system/save_data/save_data_high_link.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/interactive_sound/interactive_sound_switch_system.h"
#include "system/sound/interactive_sound/interactive_sound_system.h"
#include "system/sound/sound_event_sound.h"
#include "system/sound/sound_field_sound.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_key_info.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_field_status.h"
#include "system/zone/zone_season.h"
#include "system/zone/zone_weather.h"

struct EventGameOpening {
    GameSystem *gsys;
    GameSystemProcData *procData;
};

struct EventFieldFirst {
    GameSystem *gsys;
    GameData *gameData;
    ZoneSpawnInfo spawn;
};

struct EventFieldContinue {
    GameSystem *gsys;
    GameData *gameData;
    u16 zoneId;
    BOOL continueFromSave;
};

// The map-change bookkeeping performed after loading the destination zone
enum {
    MAP_CHANGE_MODE_NORMAL = 0,
    MAP_CHANGE_MODE_FLY = 1,
    MAP_CHANGE_MODE_ESCAPE = 2,
    MAP_CHANGE_MODE_TELEPORT = 3,
    MAP_CHANGE_MODE_UNION_ROOM = 4,
};

struct EventMapChange {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    u16 zoneId;
    ZoneSpawnInfo spawn;
    // The transition type of the warp the player leaves by
    u32 departureTransitionType;
    u8 mode;
    VecFx32 effectPosition;
    // Whether a change of season that the map change finds is applied
    BOOL canChangeSeason;
    BOOL seasonChanged;
    u16 previousSeason;
    u16 season;
    WarpSequence warp;
    BOOL lensFlareStarted;
};

struct EventMapChangeCore {
    EventMapChange *mapChange;
};

struct EventMapChangeBlackout {
    GameSystem *gsys;
    GameData *gameData;
    ZoneSpawnInfo spawn;
};

struct ZoneGimmick {
    u32 zoneId;
    u16 gimmickId;
};

struct EventEntralinkWarp {
    ZoneSpawnInfo spawn;
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    u32 unk28;
    u8 unk2C;
    u32 funfestMissionStatus;
};

GameEventReturnCode EventEntralinkWarp_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventEntralinkWarpIn_Callback(GameEvent *event, u32 *state, void *data);
void *EventMapChange_DSProtNop(void *arg0, void *arg1);
void *EventMapChange_DSProtTamper1(void *arg0, void *arg1);
void *EventMapChange_DSProtTamper2(void *arg0, void *arg1);

GameEventReturnCode EventGameOpening_Callback(GameEvent *event, u32 *state, void *data);
void EventFieldFirst_SetupCity(GameSystem *gsys);
GameEventReturnCode EventFieldFirst_Callback(GameEvent *event, u32 *state, void *data);
void EventFieldContinue_SetupCity(GameSystem *gsys);
GameEventReturnCode EventFieldContinue_Callback(GameEvent *event, u32 *state, void *data);
void EventMapChange_LoadSeasons(EventMapChange *work);
void EventMapChange_SetupWarpSequenceOut(EventMapChange *work, GameEvent *parent);
void EventMapChange_SetupWarpSequenceIn(EventMapChange *work, GameEvent *parent);
GameEventReturnCode EventMapChangeCore_Callback(GameEvent *event, u32 *state, void *data);
GameEvent *EventMapChangeCore_Create(EventMapChange *work, u8 mode);
GameEventReturnCode EventMapChangeWarp_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChange_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeEnding_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeFakeWarp_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeQuicksand_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeEscapeRope_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeDig_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeTeleport_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeDiveOut_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeDiveIn_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeWarpPad_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventMapChangeUnionRoomExit_Callback(GameEvent *event, u32 *state, void *data);
GameEventReturnCode EventUnionRoomWarp_Callback(GameEvent *event, u32 *state, void *data);
void InitMapChangeEvent(EventMapChange *work, GameSystem *gsys);
GameEventReturnCode EventMapChangeBlackout_Callback(GameEvent *event, u32 *state, void *data);

static inline void ClearLCDCVram(void) {
    GX_SetBankForLCDC(0x1ff);
    MIi_CpuClearFast(0, (void *)0x06800000, 0xa4000);
    GX_DisableBankForLCDC();
}

GameEvent *CreateGameEntryPointEvent(GameSystem *gsys, GameSystemProcData *procData) {
    switch (procData->entryPoint) {
    case GAME_ENTRYPOINT_OPENING:
        return EventGameOpening_Create(gsys, procData);
    case GAME_ENTRYPOINT_FIELD_CONTINUE:
        return EventFieldContinue_Create(gsys, procData);
    case GAME_ENTRYPOINT_DEBUG:
        return EventFieldFirst_Create(gsys, procData);
    }
}

enum {
    OPENING_CLEAR_VRAM = 0,
    OPENING_SET_SEASON = 1,
    OPENING_PLAY_DEMO = 2,
    OPENING_START_FIELD = 3,
};

GameEventReturnCode EventGameOpening_Callback(GameEvent *event, u32 *state, void *data) {
    EventGameOpening *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);
    u32 realSeason;
    u8 season;

    switch (*state) {
    case OPENING_CLEAR_VRAM:
        ClearLCDCVram();
        (*state)++;
        break;
    case OPENING_SET_SEASON:
        realSeason = Season_GetRealTime();
        Season_Set(gameData, realSeason);
        season = GameData_GetSeason(gameData);
        GameEvent_ChainNext(event, EventSeasonBanner_CreateStandalone(gsys, season, season));
        (*state)++;
        break;
    case OPENING_PLAY_DEMO:
        GameEvent_ChainNext(event, Event3DDemo_Create(gsys, event, 5, 0, 1));
        (*state)++;
        break;
    case OPENING_START_FIELD:
        GameEvent_Replace(event, EventFieldFirst_Create(gsys, work->procData));
        break;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventGameOpening_Create(GameSystem *gsys, GameSystemProcData *procData) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventGameOpening_Callback, sizeof(EventGameOpening));
    EventGameOpening *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->procData = procData;
    return event;
}

void EventFieldFirst_SetupCity(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    CityState *city = GameData_GetMyCityState(gameData);
    PlayerInfo *player = GetGameDataPlayerInfo(gameData);

    CityState_InitFromSave(city, player, GameData_GetSaveControl(gameData), 1);
    CityState_ApplyVersionZones(GameData_GetMyCityState(gameData));
}

enum {
    FIRST_LOAD_ZONE = 0,
    FIRST_CHANGE_BGM = 1,
    FIRST_OPEN_FIELD = 2,
    FIRST_RUN_OPEN_SCRIPT = 3,
    FIRST_FADE_IN = 4,
    FIRST_RUN_POST_FADE_SCRIPT = 5,
    FIRST_DONE = 6,
};

GameEventReturnCode EventFieldFirst_Callback(GameEvent *event, u32 *state, void *data) {
    EventFieldFirst *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);

    GameData_GetEventWork(gameData);
    switch (*state) {
    case FIRST_LOAD_ZONE:
        FieldScript_CallPlayerInitSetup(gsys, 1);
        FieldMapControl_LoadZone(gsys, work->spawn.zoneId);
        FieldMapControl_InitSpawn(gsys, &work->spawn);
        GameBeacon_SetZone(work->spawn.zoneId, gameData);
        (*state)++;
        break;
    case FIRST_CHANGE_BGM:
        GameEvent_ChainNext(
            event,
            EventBGMChange_Create(
                gsys, GetMapBGMIDByPlayerState2(gameData, work->spawn.zoneId, GameData_GetSeason(gameData)), 0, 60));
        (*state)++;
        break;
    case FIRST_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_Create(gsys));
        (*state)++;
        break;
    case FIRST_RUN_OPEN_SCRIPT:
        SetActorFlag(FieldPlayer_GetActor(Field_GetPlayer(GSYS_GetField(gsys))), 4);
        EventScriptCall_Start(event, 0x1d, NULL, 0, HEAPID_USER);
        (*state)++;
        break;
    case FIRST_FADE_IN:
        GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(gsys, GSYS_GetField(gsys),
                                                                    FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case FIRST_RUN_POST_FADE_SCRIPT:
        EventScriptCall_Start(event, 0x1e, NULL, 0, HEAPID_USER);
        (*state)++;
        break;
    case FIRST_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventFieldFirst_Create(GameSystem *gsys, GameSystemProcData *procData) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFieldFirst_Callback, sizeof(EventFieldFirst));
    EventFieldFirst *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    LoadAspertiaCitySpawnInfo(&work->spawn);

    GFL_OvlLoad(OVERLAY_NEW_GAME);
    InitDreamRadarFlagSave(GSYS_GetGameData(gsys), HEAPID_USER);
    GFL_OvlUnload(OVERLAY_NEW_GAME);

    if (procData->entryPoint == GAME_ENTRYPOINT_OPENING) {
        GFL_OvlLoad(OVERLAY_NEW_GAME);
        InitItemBag(GSYS_GetGameData(gsys), HEAPID_USER);
        GFL_OvlUnload(OVERLAY_NEW_GAME);
    }

    EventFieldFirst_SetupCity(gsys);
    setAdvTimeBlkRtcOffsetOwnerMacBdayMonthDay(getSaveAdventureDataBlk(GameData_GetSaveControl(work->gameData)));
    GameSystemTimer_Start();
    ClearLCDCVram();
    return event;
}

void EventFieldContinue_SetupCity(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    CityState *city = GameData_GetMyCityState(gameData);
    PlayerInfo *player = GetGameDataPlayerInfo(gameData);

    CityState_InitFromSave(city, player, GameData_GetSaveControl(gameData), 1);
    CityState_ApplyVersionZones(GameData_GetMyCityState(gameData));
}

enum {
    CONTINUE_SET_FLAG = 0,
    CONTINUE_CHANGE_BGM = 1,
    CONTINUE_OPEN_FIELD = 2,
    CONTINUE_RESUME_SCRIPT = 3,
    CONTINUE_SHOW_PLACE_NAME = 4,
};

GameEventReturnCode EventFieldContinue_Callback(GameEvent *event, u32 *state, void *data) {
    EventFieldContinue *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);
    EventWork *eventWork = GameData_GetEventWork(gameData);

    switch (*state) {
    case CONTINUE_SET_FLAG:
        FieldStatus_SetContinueFlag(GameData_GetFieldStatus(gameData), TRUE);
        if (work->continueFromSave) {
            ZoneSpawnInfo *next = GameData_GetNextZone(gameData);

            work->zoneId = next->zoneId;
            FieldMapControl_DeleteAllActors(gsys);
            FieldMapControl_LoadZone(gsys, work->zoneId);
            GameData_UpdatePartyForTimeOfDay(gameData);
            FieldMapControl_InitSpawn(gsys, next);
            GameBeacon_SetZone(next->zoneId, gameData);
        } else {
            s32 cacheIdx;
            MMSystem *mmSystem;

            FieldMapControl_LoadZone(gsys, work->zoneId);
            GameData_UpdatePartyForTimeOfDay(gameData);
            EvTime_Update(gameData);
            ZoneChange_OnGameStart(gameData, work->zoneId);
            UpdateWeatherToDefault(gameData, work->zoneId);
            cacheIdx = GetZoneNPCInfoCacheIdx(work->zoneId);
            mmSystem = GameData_GetMMSystem(gameData);
            if (cacheIdx < NPC_CACHE_NONE) {
                LoadMModelSystemInfoCache(mmSystem, cacheIdx);
            } else {
                FieldActorSystem_ClearCache(mmSystem);
            }
        }
        (*state)++;
        break;
    case CONTINUE_CHANGE_BGM:
        GameEvent_ChainNext(
            event, EventBGMChange_Create(
                       gsys, GetMapBGMIDByPlayerState2(gameData, work->zoneId, GameData_GetSeason(gameData)), 0, 60));
        (*state)++;
        break;
    case CONTINUE_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_Create(gsys));
        (*state)++;
        break;
    case CONTINUE_RESUME_SCRIPT:
        if (work->continueFromSave && *EventWork_GetWorkPtr(eventWork, EVENT_WORK_CONTINUE_SCRIPT) != 0) {
            EventScriptCall_Start(event, 0x83b, NULL, 0, HEAPID_FIELD_MAP);
        } else {
            u8 season = GameData_GetSeason(gameData);
            GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(gsys, GSYS_GetField(gsys),
                                                                        FIELD_TRANSITION_SEASON, 0, 0, season, season));
        }
        (*state)++;
        break;
    case CONTINUE_SHOW_PLACE_NAME: {
        Field *field = GSYS_GetField(gsys);

        if (Field_GetPlaceName(field) != NULL) {
            BeginContinuePlaceNameDisplay(Field_GetPlaceName(field), work->zoneId);
        }
        return GAMEEVENT_DONE;
    }
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventFieldContinue_Create(GameSystem *gsys, GameSystemProcData *procData) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventFieldContinue_Callback, sizeof(EventFieldContinue));
    EventFieldContinue *work = GameEvent_GetData(event);
    EventWork *eventWork;
    SaveControl *save;
    AdventureSave *adventure;
    PokemonParty *party;
    TrainerCardSave *trainerCard;

    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->zoneId = procData->zoneId;
    eventWork = GameData_GetEventWork(work->gameData);
    work->continueFromSave = EventWork_FlagGet(eventWork, EVENT_FLAG_CONTINUE_SCRIPT);
    EventWork_FlagReset(eventWork, EVENT_FLAG_CONTINUE_SCRIPT);

    save = GameData_GetSaveControl(work->gameData);
    adventure = getSaveAdventureDataBlk(save);
    party = SaveControl_GetPokemonPartySave(save);
    trainerCard = getTrainerCardDataBlkAddress(work->gameData);
    if (!hasClockNotBeenTampered(adventure)) {
        setNewDayForCountdown(getSaveAdventureTimeBlock(save));
        ShayminForm_RevertPartyAndRegister(work->gameData, party);
        setSecondsCurrentTimeInTrainerCard(trainerCard, RTC_ConvertSecondsCached());
    }
    setAdvTimeBlkRtcOffsetOwnerMacBdayMonthDay(adventure);
    TransformVsPokemonPartyBySeason(work->gameData, party, GameData_GetSeason(work->gameData));

    EventFieldContinue_SetupCity(gsys);
    GameSystemTimer_Start();
    ClearLCDCVram();
    return event;
}

void EventMapChange_LoadSeasons(EventMapChange *work) {
    u16 previousSeason;
    u16 season;
    HeapID heapId;
    AreaData *areaData;
    BOOL isExterior;

    GameData_GetSeasons(work->gameData, &previousSeason, &season);
    heapId = Field_GetHeapID(work->field);
    areaData = AreaData_Create(heapId, ZoneData_GetAreaID(work->spawn.zoneId), 0);
    isExterior = FALSE;
    if (AreaData_IsExterior(areaData)) {
        isExterior = TRUE;
    }
    AreaData_Free(areaData);

    if (season != previousSeason && isExterior) {
        work->seasonChanged = TRUE;
        work->previousSeason = previousSeason;
        work->season = season;
    }
}

void EventMapChange_SetupWarpSequenceOut(EventMapChange *work, GameEvent *parent) {
    WarpSequence *warp = &work->warp;

    warp->gsys = work->gsys;
    warp->gameData = work->gameData;
    warp->field = work->field;
    warp->departureTransitionType = work->departureTransitionType;
    warp->parent = parent;
    warp->zoneId = work->zoneId;
    warp->spawn = work->spawn;
    warp->outTransition = GetOutTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId);
    warp->inTransition = GetInTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId);
    warp->seasonChanged = (work->canChangeSeason && work->seasonChanged) ? TRUE : FALSE;
    warp->startSeason = Season_GetNext(work->previousSeason);
    warp->endSeason = work->season;
    warp->zoneBGMChanged = 0;
    warp->bgmFadedOut = 0;
}

void EventMapChange_SetupWarpSequenceIn(EventMapChange *work, GameEvent *parent) {
    WarpSequence *warp = &work->warp;

    warp->gsys = work->gsys;
    warp->gameData = work->gameData;
    warp->field = work->field;
    warp->departureTransitionType = work->departureTransitionType;
    warp->parent = parent;
    warp->zoneId = work->zoneId;
    warp->spawn = work->spawn;
    warp->outTransition = GetOutTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId);
    warp->inTransition = GetInTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId);
    warp->seasonChanged = (work->canChangeSeason && work->seasonChanged) ? TRUE : FALSE;
    warp->startSeason = Season_GetNext(work->previousSeason);
    warp->endSeason = work->season;
    if (work->spawn.changeType == ZONE_SPAWN_CHANGE_TYPE_POSITION) {
        warp->transitionType = WARP_TRANSITION_NONE;
    } else {
        warp->transitionType =
            GetWarpTransitionType(GetZoneWarpByID(GameData_GetEventData(work->gameData), work->spawn.warpId));
    }
}

enum {
    CORE_CLOSE_FIELD = 0,
    CORE_LOAD_DSPROT = 1,
    CORE_WAIT_COMM_END = 2,
    CORE_RUN_CHECKS = 3,
    CORE_OPEN_FIELD = 4,
    CORE_START_FIELD_EFFECTS = 5,
    CORE_DONE = 6,
};

GameEventReturnCode EventMapChangeCore_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChangeCore *core = data;
    EventMapChange *work = core->mapChange;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);

    switch (*state) {
    case CORE_CLOSE_FIELD: {
        FieldLensFlare *lensFlare;
        u32 fog;

        FieldStatus_SetBusyFlag(GameData_GetFieldStatus(gameData), FIELD_STATUS_BUSY_LOADING);
        lensFlare = Field_GetLensFlare(field);
        fog = GetZoneFogIndexAll(field, work->spawn.zoneId);
        FieldLensFlare_DecideForZoneTransit(lensFlare, work->spawn.zoneId, Field_GetPlayerStateZoneID(field), fog);
        GameEvent_ChainNext(event, EventFieldCloseKeepSound_Create(gsys, field));
        (*state)++;
        break;
    }
    case CORE_LOAD_DSPROT:
        GFL_OvlLoad(OVERLAY_DSPROT);
        DSProt_Init();
        if (IsZoneGameCommDisabled(work->spawn.zoneId) == TRUE) {
            u8 commNumber = GameCommSystem_BootCheck(comm);
            if (commNumber == GAME_COMM_NO_BEACON_SEARCH || commNumber == GAME_COMM_NO_INTRUDE) {
                GameCommSystem_ExitRequest(comm);
                *state = CORE_WAIT_COMM_END;
                break;
            }
        }
        *state = CORE_RUN_CHECKS;
        break;
    case CORE_WAIT_COMM_END:
        if (!GameCommSystem_BootCheck(comm)) {
            *state = CORE_RUN_CHECKS;
        }
        break;
    case CORE_RUN_CHECKS:
        DSPROT_CHECKED_CALL(DSProt_CallRunChecks2, EventMapChange_DSProtNop, EventMapChange_DSProtTamper1, work, gsys);
        FieldMapControl_DeleteAllActors(gsys);
        if (work->canChangeSeason && work->seasonChanged) {
            AdventureTime *adventureTime;
            u8 season;
            PokemonParty *party;

            Season_Set(gameData, work->season);
            adventureTime = getSaveAdventureTimeBlock(GameData_GetSaveControl(gameData));
            season = GameData_GetSeason(gameData);
            party = GameData_GetParty(gameData);
            TransformVsPokemonPartyBySeason(gameData, party, season);
            ShayminForm_CheckNight(gameData, party, &adventureTime->time, season);
        }
        DSPROT_CHECKED_CALL(DSProt_CallRunChecks4, EventMapChange_DSProtNop, EventMapChange_DSProtTamper2, work, gsys);
        FieldMapControl_LoadZone(gsys, work->spawn.zoneId);
        GameData_UpdateZoneChangeFlag(gameData, work->spawn.zoneId, work->zoneId);
        FieldMapControl_InitSpawn(gsys, &work->spawn);
        if (work->mode != MAP_CHANGE_MODE_UNION_ROOM) {
            GameBeacon_SetZone(work->spawn.zoneId, gameData);
        }
        switch (work->mode) {
        case MAP_CHANGE_MODE_FLY:
            ZoneChange_OnFly(gameData, work->spawn.zoneId);
            break;
        case MAP_CHANGE_MODE_ESCAPE:
            ZoneChange_OnEscape(gameData, work->spawn.zoneId);
            break;
        case MAP_CHANGE_MODE_TELEPORT:
            ZoneChange_OnTeleport(gameData, work->spawn.zoneId);
            break;
        }
        if (work->mode != MAP_CHANGE_MODE_NORMAL) {
            ShutdownFollowWork(work->gameData);
        }
        GFL_OvlUnload(OVERLAY_DSPROT);
        Intrude_OnZoneChange(comm);
        (*state)++;
        break;
    case CORE_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_Create(gsys));
        (*state)++;
        break;
    case CORE_START_FIELD_EFFECTS: {
        Field *currentField = GSYS_GetField(gsys);

        if (GameData_IsLensFlareRequested(gameData)) {
            work->lensFlareStarted = FALSE;
            GameData_SetLensFlareRequested(gameData, FALSE);
        }
        if (!work->lensFlareStarted) {
            FieldLensFlare_RequestStart(Field_GetLensFlare(currentField));
        }
        GameData_InitEncounterTerrain(gameData, currentField);
        GameEvent_ChainNext(event, EventWaitFieldSound_Create(gsys));
        (*state)++;
        break;
    }
    case CORE_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventMapChangeCore_Create(EventMapChange *work, u8 mode) {
    GameEvent *event = GameEvent_Create(work->gsys, NULL, EventMapChangeCore_Callback, sizeof(EventMapChangeCore));
    EventMapChangeCore *core = GameEvent_GetData(event);

    core->mapChange = work;
    work->mode = mode;
    return event;
}

enum {
    WARP_PREPARE = 0,
    WARP_RUN_CORE = 1,
    WARP_IN_SEQUENCE = 2,
    WARP_DONE = 3,
};

GameEventReturnCode EventMapChangeWarp_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    Field *field = work->field;

    switch (*state) {
    case WARP_PREPARE:
        EventMapChange_LoadSeasons(work);
        DisableAllActorsMovement(Field_GetActorSystem(field));
        EventMapChange_SetupWarpSequenceOut(work, event);
        GameEvent_ChainNext(event, EventWarpSequence_CreateOut(&work->warp));
        (*state)++;
        return GAMEEVENT_CONTINUE_DIRECT;
    case WARP_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_NORMAL));
        (*state)++;
        break;
    case WARP_IN_SEQUENCE:
        EventMapChange_SetupWarpSequenceIn(work, event);
        GameEvent_ChainNext(event, EventWarpSequence_CreateIn(&work->warp));
        (*state)++;
        break;
    case WARP_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    MAP_CHANGE_PREPARE_ACTORS = 0,
    MAP_CHANGE_SET_BGM = 1,
    MAP_CHANGE_RUN_CORE = 2,
    MAP_CHANGE_DONE = 3,
};

GameEventReturnCode EventMapChange_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;
    GameData *gameData = work->gameData;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case MAP_CHANGE_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case MAP_CHANGE_SET_BGM:
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        (*state)++;
        break;
    case MAP_CHANGE_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, work->mode));
        (*state)++;
        break;
    case MAP_CHANGE_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    ENDING_PREPARE_ACTORS = 0,
    ENDING_RUN_CORE = 1,
    ENDING_DONE = 2,
};

GameEventReturnCode EventMapChangeEnding_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    switch (*state) {
    case ENDING_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case ENDING_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, work->mode));
        (*state)++;
        break;
    case ENDING_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    FAKE_WARP_PREPARE = 0,
    FAKE_WARP_OUT_TRANSITION = 1,
    FAKE_WARP_RUN_CORE = 2,
    FAKE_WARP_IN_TRANSITION = 3,
    FAKE_WARP_DONE = 4,
};

GameEventReturnCode EventMapChangeFakeWarp_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    switch (*state) {
    case FAKE_WARP_PREPARE:
        EventMapChange_LoadSeasons(work);
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case FAKE_WARP_OUT_TRANSITION:
        if (work->canChangeSeason && work->seasonChanged) {
            GameEvent_ChainNext(event,
                                CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0));
        } else {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceOutTransitionDefault(
                           gsys, field, GetOutTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId), 0));
        }
        (*state)++;
        break;
    case FAKE_WARP_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, work->mode));
        (*state)++;
        break;
    case FAKE_WARP_IN_TRANSITION:
        if (work->canChangeSeason && work->seasonChanged) {
            GameEvent_ChainNext(event, CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_SEASON, 0, 0,
                                                                        work->previousSeason, work->season));
        } else {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceInTransition(
                           gsys, field, GetInTransitionTypeBetweenZones(work->zoneId, work->spawn.zoneId), 0, 1, 0, 0));
        }
        (*state)++;
        break;
    case FAKE_WARP_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    QUICKSAND_PREPARE_ACTORS = 0,
    QUICKSAND_DRAW_IN = 1,
    QUICKSAND_SET_BGM = 2,
    QUICKSAND_RUN_CORE = 3,
    QUICKSAND_ARRIVE = 4,
    QUICKSAND_DONE = 5,
};

GameEventReturnCode EventMapChangeQuicksand_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case QUICKSAND_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case QUICKSAND_DRAW_IN:
        GameEvent_ChainNext(event, EventQuicksandDrawIn_Create(event, gsys, field, &work->effectPosition));
        (*state)++;
        break;
    case QUICKSAND_SET_BGM:
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        (*state)++;
        break;
    case QUICKSAND_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_NORMAL));
        (*state)++;
        break;
    case QUICKSAND_ARRIVE:
        GameEvent_ChainNext(event, EventQuicksandArrive_Create(event, gsys, field));
        (*state)++;
        break;
    case QUICKSAND_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    ESCAPE_ROPE_PREPARE_ACTORS = 0,
    ESCAPE_ROPE_PLAY = 1,
    ESCAPE_ROPE_SET_BGM = 2,
    ESCAPE_ROPE_RUN_CORE = 3,
    ESCAPE_ROPE_ARRIVE = 4,
    ESCAPE_ROPE_DONE = 5,
};

GameEventReturnCode EventMapChangeEscapeRope_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case ESCAPE_ROPE_PREPARE_ACTORS:
        EventMapChange_LoadSeasons(work);
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case ESCAPE_ROPE_PLAY:
        GameEvent_ChainNext(event, EventEscapeRope_Create(event, gsys, field, work->seasonChanged));
        (*state)++;
        break;
    case ESCAPE_ROPE_SET_BGM:
        GameData_AdjustPlayerStateOnDiveOut(gameData);
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        (*state)++;
        break;
    case ESCAPE_ROPE_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_ESCAPE));
        (*state)++;
        break;
    case ESCAPE_ROPE_ARRIVE:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateSpinZoom(event, gsys, field, work->seasonChanged,
                                                                       work->previousSeason, work->season));
        (*state)++;
        break;
    case ESCAPE_ROPE_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    DIG_PREPARE_ACTORS = 0,
    DIG_PLAY = 1,
    DIG_SET_BGM = 2,
    DIG_RUN_CORE = 3,
    DIG_ARRIVE = 4,
    DIG_DONE = 5,
};

GameEventReturnCode EventMapChangeDig_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case DIG_PREPARE_ACTORS:
        EventMapChange_LoadSeasons(work);
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case DIG_PLAY:
        GameEvent_ChainNext(event, EventDig_Create(event, gsys, field, work->seasonChanged));
        (*state)++;
        break;
    case DIG_SET_BGM:
        GameData_AdjustPlayerStateOnDiveOut(gameData);
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        (*state)++;
        break;
    case DIG_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_ESCAPE));
        (*state)++;
        break;
    case DIG_ARRIVE:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateSpinZoomAlt(event, gsys, field, work->seasonChanged,
                                                                          work->previousSeason, work->season));
        (*state)++;
        break;
    case DIG_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    TELEPORT_PREPARE_ACTORS = 0,
    TELEPORT_PLAY_EFFECT = 1,
    TELEPORT_SET_BGM = 2,
    TELEPORT_RUN_CORE = 3,
    TELEPORT_ARRIVE = 4,
    TELEPORT_DONE = 5,
};

GameEventReturnCode EventMapChangeTeleport_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case TELEPORT_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case TELEPORT_PLAY_EFFECT:
        GameEvent_ChainNext(event, EventTeleportEffect_Create(event, gsys, field, TRUE));
        (*state)++;
        break;
    case TELEPORT_SET_BGM:
        SetPlayerSpecialState(GameData_GetPlayerState(gameData), FIELD_PLAYER_EXSTATE_NONE);
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        (*state)++;
        break;
    case TELEPORT_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_TELEPORT));
        (*state)++;
        break;
    case TELEPORT_ARRIVE:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateSpinZoomSmoke(event, gsys, field));
        (*state)++;
        break;
    case TELEPORT_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    DIVE_OUT_FADE_OUT = 0,
    DIVE_OUT_PREPARE_ACTORS = 1,
    DIVE_OUT_RUN_CORE = 2,
    DIVE_OUT_FADE_IN = 3,
    DIVE_OUT_DONE = 4,
};

GameEventReturnCode EventMapChangeDiveOut_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;
    FieldTaskManager *taskManager = Field_GetTaskManager(field);

    switch (*state) {
    case DIVE_OUT_FADE_OUT:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_WHITE, 0));
        (*state)++;
        break;
    case DIVE_OUT_PREPARE_ACTORS:
        if (FieldTaskManager_IsIdle(taskManager)) {
            GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
            (*state)++;
        }
        break;
    case DIVE_OUT_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_NORMAL));
        (*state)++;
        break;
    case DIVE_OUT_FADE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_WHITE, 0, 1, 0, 0));
        (*state)++;
        break;
    case DIVE_OUT_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    DIVE_IN_PREPARE_ACTORS = 0,
    DIVE_IN_FADE_OUT = 1,
    DIVE_IN_START_MAP_CHANGE = 2,
    DIVE_IN_FADE_IN = 3,
    DIVE_IN_DONE = 4,
};

GameEventReturnCode EventMapChangeDiveIn_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    switch (*state) {
    case DIVE_IN_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case DIVE_IN_FADE_OUT:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case DIVE_IN_START_MAP_CHANGE: {
        GameEvent *mapChange = GameEvent_Create(gsys, NULL, EventMapChange_Callback, sizeof(EventMapChange));
        EventMapChange *mapChangeWork = GameEvent_GetData(mapChange);

        *mapChangeWork = *work;
        GameEvent_ChainNext(event, mapChange);
        (*state)++;
        break;
    }
    case DIVE_IN_FADE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case DIVE_IN_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    WARP_PAD_PREPARE_ACTORS = 0,
    WARP_PAD_RISE_SPIN = 1,
    WARP_PAD_SET_BGM = 2,
    WARP_PAD_SPIN_DOWN = 3,
    WARP_PAD_DONE = 4,
};

GameEventReturnCode EventMapChangeWarpPad_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = work->gameData;
    Field *field = work->field;
    FieldSound *fieldSound = GameData_GetFieldSoundSystem(gameData);

    switch (*state) {
    case WARP_PAD_PREPARE_ACTORS:
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case WARP_PAD_RISE_SPIN:
        GameEvent_ChainNext(event, EventDig_CreateRisingSpin(event, gsys, field));
        (*state)++;
        break;
    case WARP_PAD_SET_BGM:
        FieldSound_SetZoneBGM(fieldSound, gameData, work->spawn.zoneId, work->season);
        FieldSound_FadeInImmediate(fieldSound, gameData);
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_NORMAL));
        (*state)++;
        break;
    case WARP_PAD_SPIN_DOWN:
        GameEvent_ChainNext(event, EventPlayerSpinDown_Create(event, gsys, field));
        (*state)++;
        break;
    case WARP_PAD_DONE:
        PlaceName_OnZoneChange(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    UNION_EXIT_TELEPORT = 0,
    UNION_EXIT_RUN_CORE = 1,
    UNION_EXIT_SWAP_OVERLAY = 2,
    UNION_EXIT_DONE = 3,
};

GameEventReturnCode EventMapChangeUnionRoomExit_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;
    GameData *gameData = work->gameData;

    switch (*state) {
    case UNION_EXIT_TELEPORT:
        GameEvent_ChainNext(event, EventTeleportEffect_Create(event, gsys, field, FALSE));
        (*state)++;
        break;
    case UNION_EXIT_RUN_CORE:
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_NORMAL));
        (*state)++;
        break;
    case UNION_EXIT_SWAP_OVERLAY:
        GFL_OvlUnload(OVERLAY_ID(28));
        GFL_OvlLoad(OVERLAY_ID(27));
        GameData_RestoreCGearPowerRequest(gameData);
        FieldSubscreen_ChangeImm(Field_GetSubscreen(field), 0);
        EventScriptCall_Start(event, 0x83a, NULL, 0, HEAPID_FIELD_MAP);
        (*state)++;
        break;
    case UNION_EXIT_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    UNION_WARP_SAVE_CGEAR = 0,
    UNION_WARP_SWAP_OVERLAY = 1,
    UNION_WARP_BOOT = 2,
    UNION_WARP_MOVE_ANIM = 3,
    UNION_WARP_DONE = 4,
};

GameEventReturnCode EventUnionRoomWarp_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChange *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;
    GameData *gameData = work->gameData;

    switch (*state) {
    case UNION_WARP_SAVE_CGEAR:
        GameData_SaveCGearPowerRequest(gameData);
        FieldSubscreen_ChangeImm(Field_GetSubscreen(field), 0);
        GameEvent_ChainNext(event, CallEventPrepareResidentActorsForZoneChange(gsys, field));
        (*state)++;
        break;
    case UNION_WARP_SWAP_OVERLAY:
        GFL_OvlUnload(OVERLAY_ID(27));
        GFL_OvlLoad(OVERLAY_ID(28));
        GameEvent_ChainNext(event, EventMapChangeCore_Create(work, MAP_CHANGE_MODE_UNION_ROOM));
        (*state)++;
        break;
    case UNION_WARP_BOOT:
        UnionMain_Boot(gsys);
        (*state)++;
        break;
    case UNION_WARP_MOVE_ANIM:
        GameEvent_ChainNext(event, EventQuicksandArrive_CreateMoveAnim(event, gsys, field));
        (*state)++;
        break;
    case UNION_WARP_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

void InitMapChangeEvent(EventMapChange *work, GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    u8 season = GameData_GetSeason(gameData);

    work->gsys = gsys;
    work->gameData = gameData;
    work->field = field;
    work->zoneId = Field_GetPlayerStateZoneID(field);
    work->canChangeSeason = FALSE;
    work->seasonChanged = FALSE;
    work->previousSeason = season;
    work->season = season;
    EffectEncounter_SetEffectPaused(Field_GetEncounterSystem(work->field), 1);
}

GameEvent *EventMapChangeWarp_CreateGrid(GameSystem *gsys, Field *field, u16 zoneId, const VecFx32 *pos, u16 dir,
                                         BOOL canChangeSeason) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeWarp_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeData(&work->spawn, zoneId, dir, pos->x, pos->y, pos->z);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->canChangeSeason = canChangeSeason;
    work->lensFlareStarted = TRUE;
    return event;
}

GameEvent *EventMapChangeWarp_CreateRail(GameSystem *gsys, Field *field, u16 zoneId, const RailPosition *pos, u16 dir,
                                         BOOL canChangeSeason) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeWarp_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeDataRail(&work->spawn, zoneId, dir, pos->componentId, pos->positionFront, pos->positionSide);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->canChangeSeason = canChangeSeason;
    work->lensFlareStarted = TRUE;
    return event;
}

GameEvent *EventMapChange_CreateRail(GameSystem *gsys, Field *field, u16 zoneId, const RailPosition *pos, u16 dir,
                                     BOOL canChangeSeason) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChange_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeDataRail(&work->spawn, zoneId, dir, pos->componentId, pos->positionFront, pos->positionSide);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->canChangeSeason = canChangeSeason;
    return event;
}

GameEvent *EventMapChangeQuicksand_Create(GameSystem *gsys, Field *field, const VecFx32 *effectPosition, u16 zoneId,
                                          VecFx32 *pos) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeQuicksand_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    CreateZoneChangeData(&work->spawn, zoneId, WARP_DIRECTION_UP, pos->x, pos->y, pos->z);
    VEC_Set(&work->effectPosition, effectPosition->x, effectPosition->y, effectPosition->z);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    return event;
}

GameEvent *EventMapChangeEscapeRope_Create(Field *field, GameSystem *gsys) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeEscapeRope_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    work->spawn = *GameData_GetEscapeRopeZone(work->gameData);
    AdjustEscapeRopeSpawn(work->gameData, &work->spawn);
    work->spawn.changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->canChangeSeason = TRUE;
    return event;
}

GameEvent *EventMapChangeDig_Create(GameSystem *gsys) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeDig_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    work->spawn = *GameData_GetEscapeRopeZone(work->gameData);
    AdjustEscapeRopeSpawn(work->gameData, &work->spawn);
    work->spawn.changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->canChangeSeason = TRUE;
    return event;
}

GameEvent *EventMapChangeTeleport_Create(GameSystem *gsys) {
    u16 returnLocation = GetReturnLocationIdx(GSYS_GetGameData(gsys));
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeTeleport_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    LoadZoneSpawnInfoCheckRail(&work->spawn, GetRespawnZoneMainZone(returnLocation));
    work->spawn.changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    work->departureTransitionType = WARP_TRANSITION_NONE;
    return event;
}

GameEvent *EventMapChangeDiveOut_Create(GameSystem *gsys) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeDiveOut_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    work->spawn = *GameData_GetNextZone(work->gameData);
    work->spawn.changeType = ZONE_SPAWN_CHANGE_TYPE_POSITION;
    work->spawn.warpDirection = WARP_DIRECTION_DOWN;
    work->departureTransitionType = WARP_TRANSITION_NONE;
    return event;
}

GameEvent *EventMapChangeDiveIn_Create(GameSystem *gsys, u16 zoneId) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeDiveIn_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);
    ZoneSpawnInfo returnSpawn;
    PlayerState *playerState;
    VecFx32 *pos;
    u16 currentZoneId;

    InitMapChangeEvent(work, gsys);
    LoadZoneSpawnInfoCheckRail(&work->spawn, zoneId);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->spawn.warpDirection = WARP_DIRECTION_UP;

    // Resurface where the dive started
    playerState = GameData_GetPlayerState(work->gameData);
    pos = PlayerState_GetWPosition(playerState);
    currentZoneId = PlayerState_GetZoneID(playerState);
    CreateZoneChangeData(&returnSpawn, currentZoneId, PlayerState_CalculationDirection(playerState), pos->x, pos->y,
                         pos->z);
    GameData_SetNextZone(work->gameData, &returnSpawn);
    return event;
}

GameEvent *EventMapChangeWarpPad_Create(GameSystem *gsys, Field *field, u16 zoneId, const VecFx32 *pos, u16 dir) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeWarpPad_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeData(&work->spawn, zoneId, dir, pos->x, pos->y, pos->z);
    work->departureTransitionType = WARP_TRANSITION_WARP_PAD;
    work->canChangeSeason = FALSE;
    work->lensFlareStarted = TRUE;
    return event;
}

GameEvent *EventUnionRoomWarp_Create(GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventUnionRoomWarp_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    CreateZoneChangeData(&work->spawn, ZONE_UNION_ROOM, ConvDirectionToWarpDirection(0), FX32_CONST(184), 0,
                         FX32_CONST(248));
    work->departureTransitionType = WARP_TRANSITION_NONE;
    return event;
}

GameEvent *EventMapChangeUnionRoomExit_Create(GameSystem *gsys, Field *field) {
    ZoneSpawnInfo *next = GameData_GetNextZone(GSYS_GetGameData(gsys));
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeUnionRoomExit_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    work->spawn = *next;
    return event;
}

GameEvent *EventEntralinkWarpIn_Create(GameSystem *gsys, u16 zoneId, const VecFx32 *pos, u32 a3) {
    Field *field = GSYS_GetField(gsys);
    GameData *gameData = GSYS_GetGameData(gsys);
    VecFx32 spawnPosition = *pos;
    ZoneSpawnInfo returnSpawn;
    ZoneSpawnInfo spawn;

    EventEntralinkWarp_CreateReturnLocation(&returnSpawn, field);
    GameData_SetEntralinkParentSpawnInfo(gameData, &returnSpawn);
    HighLinkSave_CountPlaySeconds(getHighLinkBlockAddress(GameData_GetSaveControl(gameData)),
                                  GameData_GetPlayTime(gameData), 0);
    CreateZoneChangeData(&spawn, zoneId, ConvDirectionToWarpDirection(0), spawnPosition.x, spawnPosition.y,
                         spawnPosition.z);
    return EventEntralinkWarpIn_CreateCore(gsys, field, &spawn, a3, 0);
}

GameEvent *EventEntralinkWarp_CreateOut(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);
    ZoneSpawnInfo spawn = *GameData_GetEntralinkParentSpawnInfo(gameData);
    GameEvent *event = EventEntralinkWarp_Create(gsys, field, &spawn);
    GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);

    if (!GameCommSystem_BootCheck(comm)) {
        GameCommSystem_ClearCounter(comm);
    }
    GameData_SetForceSeasonSync(gameData, FALSE);
    GameData_SetNetID(gameData, 0);
    GameData_SetBeaconNetID(gameData, 0);
    GameData_SetPlayerCount(gameData, 1);
    return event;
}

void EventEntralinkWarp_CreateReturnLocation(ZoneSpawnInfo *spawn, Field *field) {
    FieldPlayer *player = Field_GetPlayer(field);

    if (Field_GetResolvedControllerTypeID(field) == FIELD_MAP_CONTROL_TYPE_GRID) {
        VecFx32 *pos = GetMModelWPositionPtr(FieldPlayer_GetActor(player));

        CreateZoneChangeData(spawn, Field_GetPlayerStateZoneID(field), WARP_DIRECTION_DOWN, pos->x, pos->y, pos->z);
    } else {
        RailPosition railPosition;

        FieldPlayer_GetNoGridNextRailLocation(player, &railPosition);
        CreateZoneChangeDataRail(spawn, Field_GetPlayerStateZoneID(field), WARP_DIRECTION_DOWN,
                                 railPosition.componentId, railPosition.positionFront, railPosition.positionSide);
    }
}

GameEvent *EventMapChangeWarp_CreateFromEntity(GameSystem *gsys, Field *field, ZoneWarp *warp, u32 direction) {
    EventMapChange *work;
    GameEvent *event;
    ZoneSpawnInfo *remember;
    GameData *gameData;

    gameData = GSYS_GetGameData(gsys);
    event = GameEvent_Create(gsys, NULL, EventMapChangeWarp_Callback, sizeof(EventMapChange));
    work = GameEvent_GetData(event);
    InitMapChangeEvent(work, gsys);
    work->canChangeSeason = TRUE;
    if (IsWarpDestId256(warp)) {
        work->spawn = *GameData_GetNextZone(gameData);
    } else {
        SetupWarpParamByWarp(warp, &work->spawn, direction);
    }
    work->departureTransitionType = GetWarpTransitionType(warp);

    // Remember the exit when going from the overworld into a building or cave
    remember = GetOutboundWarpRememberSpawnInfo(gameData);
    if (GetIsZoneMatrix0(remember->zoneId) == TRUE && GetIsZoneMatrix0(work->spawn.zoneId) == FALSE) {
        GameData_SetEscapeRopeZone(gameData, remember);
    }
    GameData_UpdateEscapeRopeZone(gameData, &work->spawn);
    FieldStatus_SetBusyFlag(GameData_GetFieldStatus(gameData), FIELD_STATUS_BUSY_LOADING);
    return event;
}

GameEvent *EventMapChange_CreateGrid(GameSystem *gsys, Field *field, u8 mode, u16 zoneId, VecFx32 *pos, u16 dir) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChange_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeData(&work->spawn, zoneId, dir, pos->x, pos->y, pos->z);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->mode = mode;
    work->lensFlareStarted = TRUE;
    return event;
}

GameEvent *EventMapChange_CreateGridDefault(GameSystem *gsys, Field *field, u16 zoneId, VecFx32 *pos, u16 dir) {
    return EventMapChange_CreateGrid(gsys, field, MAP_CHANGE_MODE_NORMAL, zoneId, pos, dir);
}

GameEvent *EventMapChange_CreateForFly(GameSystem *gsys, Field *field, u32 unused, ZoneSpawnInfo *spawn,
                                       u16 warpDirection) {
    GameData *gameData = GSYS_GetGameData(gsys);
    GameEvent *event;
    EventMapChange *work;

    SetPlayerSpecialState(GameData_GetPlayerState(gameData), FIELD_PLAYER_EXSTATE_NONE);
    event = GameEvent_Create(gsys, NULL, EventMapChange_Callback, sizeof(EventMapChange));
    work = GameEvent_GetData(event);
    InitMapChangeEvent(work, gsys);
    work->spawn = *spawn;
    work->spawn.warpDirection = warpDirection;
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->mode = MAP_CHANGE_MODE_FLY;
    GameData_UpdateEscapeRopeZone(gameData, &work->spawn);
    return event;
}

GameEvent *EventMapChangeFakeWarp_Create(GameSystem *gsys, Field *field, u16 zoneId, const VecFx32 *pos, u16 dir) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeFakeWarp_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeData(&work->spawn, zoneId, dir, pos->x, pos->y, pos->z);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->lensFlareStarted = TRUE;
    return event;
}

GameEvent *EventMapChangeEnding_Create(GameSystem *gsys, Field *field, u16 zoneId, const VecFx32 *pos, u16 dir) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeEnding_Callback, sizeof(EventMapChange));
    EventMapChange *work = GameEvent_GetData(event);

    InitMapChangeEvent(work, gsys);
    dir = ConvDirectionToWarpDirection(dir);
    CreateZoneChangeData(&work->spawn, zoneId, dir, pos->x, pos->y, pos->z);
    work->departureTransitionType = WARP_TRANSITION_NONE;
    work->mode = MAP_CHANGE_MODE_NORMAL;
    work->lensFlareStarted = TRUE;
    return event;
}

void FieldMapControl_LoadBlackoutZone(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    ZoneSpawnInfo spawn;
    ZoneSpawnInfo escapeRopeSpawn;

    SetupTeleportZoneChange(GetReturnLocationIdx(gameData), &spawn);
    LoadZoneSpawnInfoCheckRail(&escapeRopeSpawn, GetRespawnZoneMainZone(GetReturnLocationIdx(gameData)));
    GameData_SetEscapeRopeZone(gameData, &escapeRopeSpawn);
    FieldMapControl_DeleteAllActors(gsys);
    FieldMapControl_LoadZone(gsys, spawn.zoneId);
    FieldMapControl_InitSpawn(gsys, &spawn);
    GameBeacon_SetZone(spawn.zoneId, gameData);
    EvTime_Update(gameData);
    ZoneChange_OnBlackout(gameData, spawn.zoneId);
    ShutdownFollowWork(gameData);
}

enum {
    BLACKOUT_LOAD_ZONE = 0,
    BLACKOUT_RESET_STATE = 1,
    BLACKOUT_OPEN_FIELD = 2,
    BLACKOUT_DONE = 3,
};

GameEventReturnCode EventMapChangeBlackout_Callback(GameEvent *event, u32 *state, void *data) {
    EventMapChangeBlackout *work = data;

    switch (*state) {
    case BLACKOUT_LOAD_ZONE:
        FieldMapControl_LoadBlackoutZone(work->gsys);
        (*state)++;
        break;
    case BLACKOUT_RESET_STATE:
        SetPlayerSpecialState(GameData_GetPlayerState(GSYS_GetGameData(work->gsys)), FIELD_PLAYER_EXSTATE_NONE);
        InteractiveSoundSwitchSystem_ResetSwitches(
            InteractiveSound_GetSwitchSystem(GameSystem_GetInteractiveSound(work->gsys)));
        GameEvent_ChainNext(event, EventBGMChange_Create(work->gsys,
                                                         GetMapBGMIDByPlayerState2(work->gameData, work->spawn.zoneId,
                                                                                   GameData_GetSeason(work->gameData)),
                                                         0, 60));
        (*state)++;
        break;
    case BLACKOUT_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_Create(work->gsys));
        (*state)++;
        break;
    case BLACKOUT_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventMapChangeBlackout_Create(GameSystem *gsys) {
    GSYS_GetGameData(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMapChangeBlackout_Callback, sizeof(EventMapChangeBlackout));
    EventMapChangeBlackout *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    SetupTeleportZoneChange(GetReturnLocationIdx(work->gameData), &work->spawn);
    return event;
}

u16 ConvWarpDirectionToAngle(s32 warpDirection) {
    switch (warpDirection) {
    default:
    case WARP_DIRECTION_UP:
        return 0;
    case WARP_DIRECTION_LEFT:
        return 0x4000;
    case WARP_DIRECTION_DOWN:
        return 0x8000;
    case WARP_DIRECTION_RIGHT:
        return 0xc000;
    }
}

void SetupZoneChangeSpawn(EventData *eventData, ZoneSpawnInfo *next, ZoneSpawnInfo *spawn) {
    if (next->changeType == ZONE_SPAWN_CHANGE_TYPE_POSITION) {
        *spawn = *next;
    } else if (!SetupZoneWarpArrival(eventData, spawn, next->warpId, next->positionWeightBits)) {
        LoadZoneSpawnInfoCheckRail(spawn, next->zoneId);
    }
}

void FieldMapControl_InitSpawn(GameSystem *gsys, ZoneSpawnInfo *next) {
    GameData *gameData = GSYS_GetGameData(gsys);
    PlayerState *playerState = GameData_GetPlayerState(gameData);
    EventData *eventData = GameData_GetEventData(gameData);
    ZoneSpawnInfo spawn;
    u16 respawnLocation;
    s32 cacheIdx;
    MMSystem *mmSystem;

    FieldStatus_SetNewLoadFlag(GameData_GetFieldStatus(gameData), TRUE);
    SetupZoneChangeSpawn(eventData, next, &spawn);
    if (spawn.changeType == ZONE_SPAWN_CHANGE_TYPE_3) {
        GameData_SetNextZone(gameData, GetOutboundWarpRememberSpawnInfo(gameData));
    }

    PlayerState_SetZoneID(playerState, spawn.zoneId);
    PlayerState_SetRotation(playerState, ConvWarpDirectionToAngle(spawn.warpDirection));
    if (!GetZoneSpawnInfoIsRail(&spawn)) {
        PlayerState_SetWPosition(playerState, &spawn.pos.vec);
        PlayerState_SetIsRail(playerState, FALSE);
    } else {
        PlayerState_SetRailPosition(playerState, &spawn.pos.rail);
        PlayerState_SetIsRail(playerState, TRUE);
    }

    InteractiveSound_ChangeZone(GameSystem_GetInteractiveSound(gsys), spawn.zoneId);
    SetGameDataNowSpawnZone(gameData, &spawn);
    respawnLocation = GetRespawnLocationIndexForRespawnZone(spawn.zoneId);
    if (respawnLocation != 0) {
        SetCurrentTeleportOrDeathZone(gameData, respawnLocation);
    }
    GameData_SetGimmickByZone(gameData, spawn.zoneId);
    EvTime_Update(gameData);
    ZoneChange_OnMapChange(gameData, spawn.zoneId);
    SetTeleportZoneDiscover(gameData, spawn.zoneId);
    FieldScript_CallOnZoneInit(gsys, 4);
    resetRebattleTrainers(GameData_GetEventWork(gameData));
    CallSpawnAllZoneNPCs(gameData, next);
    FunfestMission_OnZoneEnter(gsys, spawn.zoneId);
    GameData_UpdateFlashStatus(gameData, spawn.zoneId);
    ResetWeather(gsys, spawn.zoneId);

    cacheIdx = GetZoneNPCInfoCacheIdx(spawn.zoneId);
    mmSystem = GameData_GetMMSystem(gameData);
    if (cacheIdx < NPC_CACHE_NONE) {
        LoadMModelSystemInfoCache(mmSystem, cacheIdx);
    } else {
        FieldActorSystem_ClearCache(mmSystem);
    }
}

void CallSpawnAllZoneNPCs(GameData *gameData, const ZoneSpawnInfo *spawn) {
    EventData *eventData = GameData_GetEventData(gameData);
    u32 count = GetZoneNPCsCount(eventData);

    if (count != 0) {
        EventWork *eventWork = GameData_GetEventWork(gameData);
        MMSystem *mmSystem = GameData_GetMMSystem(gameData);

        SpawnAllZoneNPCs(mmSystem, GetZoneNPCs(eventData), spawn->zoneId, count, eventWork);
    }
}

void GameData_DeleteAllActors(GameData *gameData) {
    FieldActorSystem_DeleteAllActors(GameData_GetMMSystem(gameData));
}

// Allocates a list of people while in Join Avenue and frees it elsewhere, then resets the people in it and in the save
void GameData_UpdateJoinAvenueForZone(GameData *gameData, u16 zoneId) {
    JoinAvenueWork *joinAvenueWork = GameData_GetJoinAvenueWork(gameData);
    JoinAvenuePersonList **personList;

    if (IsZoneJoinAvenue(zoneId) || IsZoneJoinAvenueSubZone(zoneId)) {
        personList = GameData_GetJoinAvenuePersonListPtr(gameData);
        if (*personList == NULL) {
            *personList = JoinAvenuePersonList_Create(4, 8);
        }
    } else {
        personList = GameData_GetJoinAvenuePersonListPtr(gameData);
        if (*personList != NULL) {
            JoinAvenuePersonList_Free(*personList);
            *personList = NULL;
        }
    }

    if (IsZoneJoinAvenue(zoneId)) {
        u16 param =
            JoinAvenue_GetParam(JoinAvenue_GetInfo(SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData))),
                                JOIN_AVENUE_INFO_SEASON, 0);
        GameData_SetJoinAvenueSeason(gameData, param);
        JoinAvenue_RecordActivity(0x18);
    }

    JoinAvenueWork_Set(joinAvenueWork, 8, 0);
    {
        JoinAvenueSave *joinAvenue = SaveControl_GetJoinAvenue(GameData_GetSaveControl(gameData));
        JoinAvenuePersonList *lists[2] = { NULL, NULL };
        int i;

        personList = GameData_GetJoinAvenuePersonListPtr(gameData);
        lists[0] = JoinAvenue_GetPersonList(joinAvenue);
        if (*personList != NULL) {
            lists[1] = *personList;
        }
        for (i = 0; i < 2; i++) {
            if (lists[i] != NULL) {
                u32 j;

                for (j = 0; j < JoinAvenuePersonList_GetCount(lists[i]); j++) {
                    JoinAvenuePerson *person = JoinAvenuePersonList_Get(lists[i], j);

                    if (!JoinAvenuePerson_IsEmpty(person)) {
                        JoinAvenuePerson_SetParam(person, JOIN_AVENUE_PARAM_NO_EXPIRY, 0);
                    }
                }
            }
        }
    }
}

// Sets flag 8 when the zone changed, which GameData_UpdateJoinAvenueForZone clears
void GameData_UpdateZoneChangeFlag(GameData *gameData, u16 zoneId, u16 previousZoneId) {
    JoinAvenueWork *joinAvenueWork = GameData_GetJoinAvenueWork(gameData);

    if (zoneId != previousZoneId) {
        JoinAvenueWork_Set(joinAvenueWork, 8, 1);
    }
}

void GameData_UpdateFlashStatus(GameData *gameData, u16 zoneId) {
    FieldStatus *status = GameData_GetFieldStatus(gameData);
    u32 flags = GetZoneFlashFlags(zoneId);

    if ((flags & FIELD_FLASH_ALLOW) && FieldStatus_CheckFlashUsed(status)) {
        flags &= ~FIELD_FLASH_ALLOW;
        flags |= FIELD_FLASH_ACTIVE;
    }
    FieldStatus_SetFlashPerms(status, flags);
}

void FieldMapControl_LoadZone(GameSystem *gsys, u16 zoneId) {
    GameData *gameData = GSYS_GetGameData(gsys);
    EventData *eventData = GameData_GetEventData(gameData);
    MapMatrix *matrix;

    GSYS_GetField(gsys);

    if (GameData_IsForceSeasonSync(gameData) == TRUE && !IsZoneEntralinkHub(zoneId)) {
        FieldStatus_SetInLinkedWorld(GameData_GetFieldStatus(gameData), TRUE);
    } else {
        FieldStatus_SetInLinkedWorld(GameData_GetFieldStatus(gameData), FALSE);
    }

    if (GetZoneIsUnionRoom(zoneId)) {
        GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_UNION_ROOM_STANDBY);
    } else if (IsZone150Or151(zoneId) || GetZoneIsMusicalTheater(zoneId) || IsZoneRoyalUnova(zoneId)) {
        GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_BLANK_STANDBY_2);
    } else if (GetZoneIsPWTBattleStage(zoneId)) {
        GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_PWT);
    } else {
        u32 subscreen;

        if (GameData_IsForceSeasonSync(gameData) == TRUE &&
            GameData_GetLastSubscreen(gameData) != FIELD_SUBSCREEN_ID_BLANK_STANDBY) {
            GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_BLANK_STANDBY);
        } else if (GameData_IsForceSeasonSync(gameData) == FALSE &&
                   GameData_GetLastSubscreen(gameData) == FIELD_SUBSCREEN_ID_BLANK_STANDBY) {
            GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_DEFAULT);
        }
        subscreen = GameData_GetLastSubscreen(gameData);
        if (subscreen != FIELD_SUBSCREEN_ID_BLANK_STANDBY && subscreen != FIELD_SUBSCREEN_ID_ENTRALINK &&
            subscreen != FIELD_SUBSCREEN_ID_FUNFEST && subscreen != FIELD_SUBSCREEN_ID_DOWSING) {
            GameData_SetLastSubscreen(gameData, FIELD_SUBSCREEN_ID_DEFAULT);
        }
    }

    EventData_LoadZone(eventData, zoneId, GameData_GetSeason(gameData));
    matrix = GetMapMatrixSystem(gameData);
    MapMatrix_Load(matrix, GetZoneMatrixId(zoneId), zoneId, HEAPID_TAIL(HEAPID_USER));
    MapMatrix_Patch(matrix, gsys, HEAPID_TAIL(HEAPID_USER));
    GameData_UpdateFlashStatus(gameData, zoneId);
    GameData_UpdateJoinAvenueForZone(gameData, zoneId);

    SetAllowVersionSpecificArea(VERSION_AREA_BLACK2, FALSE);
    SetAllowVersionSpecificArea(VERSION_AREA_WHITE2, FALSE);
    SetAllowVersionSpecificArea(VERSION_AREA_2, FALSE);
    if (GameData_IsMapReplaceEventSet(gameData, 0)) {
        SetAllowVersionSpecificArea(VERSION_AREA_2, TRUE);
        SetAllowVersionSpecificArea(VERSION_AREA_OWN, TRUE);
    }
}

void FieldMapControl_DeleteAllActors(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);

    GSYS_GetField(gsys);
    GameData_DeleteAllActors(gameData);
}

void Field_SetPlayerHidden(Field *field, BOOL hidden) {
    SetActorHidden(FieldPlayer_GetActor(Field_GetPlayer(field)), hidden);
}

void GameData_SetGimmickByZone(GameData *gameData, s32 zoneId) {
    GimmickState *gimmick = GameData_GetGimmickState(gameData);
    ArcTool *handle;
    u32 i;
    ZoneGimmick *gimmicks;
    u32 count;

    GimmickState_Reset(gimmick);
    handle = GFL_ArcSystemCreateFileHandle(ARCID_GIMMICK_TBL, HEAPID_TAIL(HEAPID_USER));
    gimmicks = GFL_ArcToolReadHeapNew(handle, 0, HEAPID_TAIL(HEAPID_USER));
    count = GFL_ArcToolGetDataLength(handle, 0) / sizeof(ZoneGimmick);
    for (i = 0; i < count; i++) {
        if (zoneId == gimmicks[i].zoneId) {
            GimmickState_SetID(gimmick, gimmicks[i].gimmickId);
            break;
        }
    }
    GFL_HeapFree(gimmicks);
    GFL_ArcToolFree(handle);
}

GameEvent *EventEntralinkWarpIn_CreateCore(GameSystem *gsys, Field *field, ZoneSpawnInfo *spawn, u32 a3, u32 a4) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventEntralinkWarpIn_Callback, sizeof(EventEntralinkWarp));
    EventEntralinkWarp *work = GameEvent_GetData(event);

    work->spawn = *spawn;
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->field = field;
    work->unk28 = a3;
    work->unk2C = a4;
    return event;
}

GameEvent *EventEntralinkWarp_Create(GameSystem *gsys, Field *field, ZoneSpawnInfo *spawn) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventEntralinkWarp_Callback, sizeof(EventEntralinkWarp));
    EventEntralinkWarp *work = GameEvent_GetData(event);

    work->spawn = *spawn;
    work->gsys = gsys;
    work->gameData = GSYS_GetGameData(gsys);
    work->field = field;
    work->funfestMissionStatus = getStatusOfFunfestMission(GSYS_GetLinkFestival(gsys));
    return event;
}

enum {
    ENTRALINK_PREPARE = 0,
    ENTRALINK_RUN_MAP_CHANGE = 1,
    ENTRALINK_FADE_IN = 2,
    ENTRALINK_DONE = 3,
};

GameEventReturnCode EventEntralinkWarp_Callback(GameEvent *event, u32 *state, void *data) {
    EventEntralinkWarp *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = work->field;

    switch (*state) {
    case ENTRALINK_PREPARE:
        PlaceName_Cancel(Field_GetPlaceName(field));
        if (work->funfestMissionStatus != 0) {
            GFL_SoundSEPlay(SEQ_SE_FLD_131);
            GameEvent_ChainNext(event,
                                CallFieldMapEntranceOutTransition(gsys, field, FIELD_TRANSITION_FADE_WHITE, 0, 4));
        } else {
            GFL_SoundSEPlay(SEQ_SE_FLD_131);
            EncounterEffect_StartEvent(Field_GetEncounterEffect(field), event, 0x25);
        }
        (*state)++;
        break;
    case ENTRALINK_RUN_MAP_CHANGE: {
        GameEvent *mapChange = GameEvent_Create(gsys, NULL, EventMapChange_Callback, sizeof(EventMapChange));
        EventMapChange *mapChangeWork = GameEvent_GetData(mapChange);

        InitMapChangeEvent(mapChangeWork, gsys);
        mapChangeWork->spawn = work->spawn;
        mapChangeWork->departureTransitionType = WARP_TRANSITION_NONE;
        mapChangeWork->canChangeSeason = FALSE;
        GameEvent_ChainNext(event, mapChange);
        (*state)++;
        break;
    }
    case ENTRALINK_FADE_IN:
        if (work->funfestMissionStatus != 0) {
            GameEvent_ChainNext(event, EventGameTransition_CreateFadeInEventWithBgRestore(
                                           gsys, field, FIELD_TRANSITION_FADE_WHITE, 0, 2));
        } else {
            GameEvent_ChainNext(event, EventGameTransition_CreateFadeInEventWithBgRestore(
                                           gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 2));
        }
        (*state)++;
        break;
    case ENTRALINK_DONE:
        BeginForcePlaceNameDisplay(Field_GetPlaceName(field), work->spawn.zoneId);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

enum {
    ENTRALINK_IN_CHECK_ALLOWED = 0,
    ENTRALINK_IN_WAIT_COMM_END = 1,
    ENTRALINK_IN_DONE = 2,
};

GameEventReturnCode EventEntralinkWarpIn_Callback(GameEvent *event, u32 *state, void *data) {
    EventEntralinkWarp *work = data;
    GameCommSystem *comm = GSYS_GetGameCommSystem(work->gsys);

    switch (*state) {
    case ENTRALINK_IN_CHECK_ALLOWED: {
        u32 scriptId;

        if (!EventEntralinkWarpIn_CheckAllowed(work->gsys)) {
            scriptId = 0x279c;
            *state = ENTRALINK_IN_DONE;
        } else if (GameData_CheckPairFlag(work->gameData)) {
            scriptId = 0x27a1;
            *state = ENTRALINK_IN_DONE;
        } else {
            scriptId = 0x279a;
            GameCommSystem_ExitRequest(comm);
            *state = ENTRALINK_IN_WAIT_COMM_END;
        }
        EventScriptCall_Start(event, scriptId, NULL, 0, Field_GetHeapID(work->field));
        break;
    }
    case ENTRALINK_IN_WAIT_COMM_END:
        if (!GameCommSystem_BootCheck(comm)) {
            GameCommSystem_ClearCounter(comm);
            GameData_SetForceSeasonSync(work->gameData, TRUE);
            GameData_SetNetID(work->gameData, NetSystem_GetNetId());
            GameEvent_ChainNext(event, EventEntralinkWarp_Create(work->gsys, work->field, &work->spawn));
            *state = ENTRALINK_IN_DONE;
        }
        break;
    case ENTRALINK_IN_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

// Sets where an Escape Rope leads when warping into the zones that need a special exit
void GameData_UpdateEscapeRopeZone(GameData *gameData, const ZoneSpawnInfo *spawn) {
    ZoneSpawnInfo *remember = GetOutboundWarpRememberSpawnInfo(gameData);
    ZoneSpawnInfo *now = GetGameDataNowSpawnZone(gameData);
    ZoneSpawnInfo escapeRopeSpawn;

    if (IsZoneInVictoryRoad(spawn->zoneId)) {
        if (now->zoneId == ZONE_POKEMON_LEAGUE) {
            GameData_SetEscapeRopeZone(gameData, remember);
        } else if (now->zoneId == ZONE_VICTORY_ROAD) {
            LoadZoneSpawnInfoCheckRail(&escapeRopeSpawn, ZONE_VICTORY_ROAD);
            GameData_SetEscapeRopeZone(gameData, &escapeRopeSpawn);
        }
    }
    if (now->zoneId == ZONE_DESERT_RESORT_2 && GetZoneFlagsEnableEscapeRope(spawn->zoneId)) {
        GameData_SetEscapeRopeZone(gameData, remember);
    }
    if (now->zoneId == ZONE_CASTELIA_CITY_12 && spawn->zoneId == ZONE_CASTELIA_SEWERS) {
        GameData_SetEscapeRopeZone(gameData, remember);
    }
}

// An Escape Rope used outside the Abyssal Ruins leads to the next zone instead
void AdjustEscapeRopeSpawn(GameData *gameData, ZoneSpawnInfo *spawn) {
    if (IsZoneAbyssalRuinsOutside(GetGameDataNowSpawnZone(gameData)->zoneId)) {
        *spawn = *GameData_GetNextZone(gameData);
    }
}

void GameData_AdjustPlayerStateOnDiveOut(GameData *gameData) {
    PlayerState *playerState = GameData_GetPlayerState(gameData);

    if (FieldPlayerState_GetExState(playerState) != FIELD_PLAYER_EXSTATE_DIVE) {
        SetPlayerSpecialState(playerState, FIELD_PLAYER_EXSTATE_NONE);
    } else {
        SetPlayerSpecialState(playerState, FIELD_PLAYER_EXSTATE_SURF);
    }
}

// Applies the form changes of party Pokemon that happen at night. In the base game, only Sky Forme Shaymin changes,
// reverting to Land Forme.
void GameData_UpdatePartyForTimeOfDay(GameData *gameData) {
    SaveControl *save = GameData_GetSaveControl(gameData);
    PokemonParty *party = SaveControl_GetPokemonPartySave(save);
    u8 season = GameData_GetSeason(gameData);

    ShayminForm_CheckNight(gameData, party, &getSaveAdventureTimeBlock(save)->time, season);
}

// DS Protect tamper responses, which leak memory
void *EventMapChange_DSProtTamper1(void *arg0, void *arg1) {
    GFL_HeapAllocate(HEAPID_TAIL(HEAPID_GAME_EVENT), 0x1000, FALSE, "event_mapchange.c", 3931);
    return arg0;
}

void *EventMapChange_DSProtTamper2(void *arg0, void *arg1) {
    GFL_HeapAllocate(HEAPID_TAIL(HEAPID_GAME_EVENT), 0x1000, FALSE, "event_mapchange.c", 3937);
    return arg1;
}

void *EventMapChange_DSProtNop(void *arg0, void *arg1) {
    return arg0;
}

void CityState_InitFromSave(CityState *state, PlayerInfo *player, SaveControl *save, u32 unused) {
    u32 switched = KeyInfo_GetCityKey(getKeyInfoSaveBlk(save));

    state->initialized = TRUE;
#ifdef BLACK2
    if (!switched) {
        state->city = CITY_BLACK_CITY;
    } else {
        state->city = CITY_WHITE_FOREST;
    }
#else
    if (!switched) {
        state->city = CITY_WHITE_FOREST;
    } else {
        state->city = CITY_BLACK_CITY;
    }
#endif
}

BOOL CityState_IsCityValid(CityState *state) {
    if (state->initialized == TRUE && state->city >= 2) {
        return FALSE;
    }
    return TRUE;
}

BOOL CityState_IsSet(CityState *state) {
    if (!state->initialized) {
        return FALSE;
    }
    if (CityState_IsCityValid(state)) {
        return TRUE;
    }
    return FALSE;
}
