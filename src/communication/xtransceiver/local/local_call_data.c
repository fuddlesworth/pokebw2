// The ROM names this file local_tvt_calldata.c.
#include "communication/xtransceiver/local/local_call_data.h"
#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_person_secret.h"
#include "constants/arc.h"
#include "constants/battle_bgs.h"
#include "constants/zones.h"
#include "field/player/player_state.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_hollow_rival.h"
#include "system/save_data/save_data_save_control.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_weather.h"

// The table of the calls the player can make on the Xtransceiver and the save data of the calls made, named after
// the ROM's "local_tvt_calldata.c". The table has an entry for each person and count of calls made with it, with
// the messages of that call and where the person is

#define CALL_DATA_COUNT 142

// Where the face of a person is
enum {
    CALL_BACKGROUND_ZONE,
    CALL_BACKGROUND_0,
    CALL_BACKGROUND_1,
};

struct LocalXtransceiverCallEntry {
    u16 person;
    u16 callCount;
    u16 background;
    u16 zoneId;
    u16 listed;
    u16 greetingMessage;
    u16 chatMessage;
    u16 byeMessage;
    u16 extraMessage;
    u16 unk12;
};

struct LocalXtransceiverCallData {
    GameData *gameData;
    LocalXtransceiverCallEntry *entries;
    GameSystem *gsys;
    HollowRivalSave *save;
};

static LocalXtransceiverCallEntry *LocalXtransceiverCallData_GetEntry(LocalXtransceiverCallData *data, u16 person);

// Where LOCAL_XTRANSCEIVER_CALL_SECRET can be called from once the calls with it have reached the last stage
// clang-format off
static const u32 sLocalXtransceiverSecretZones[] = {
    ZONE_NIMBASA_CITY, ZONE_DRIFTVEIL_CITY, ZONE_MISTRALTON_CITY, ZONE_LACUNOSA_TOWN, ZONE_UNDELLA_TOWN,
    ZONE_LENTIMAS_TOWN, ZONE_ROUTE_5,       ZONE_ROUTE_6,         ZONE_ROUTE_7,       ZONE_ROUTE_9,
    ZONE_ROUTE_11,      ZONE_ROUTE_12,      ZONE_ROUTE_13,        ZONE_ROUTE_14,      ZONE_ROUTE_16,
};

// clang-format on

LocalXtransceiverCallData *LocalXtransceiverCallData_Create(GameSystem *gsys, GameData *gameData, HeapID heapId) {
    LocalXtransceiverCallData *data =
        GFL_HeapAllocate(heapId, sizeof(LocalXtransceiverCallData), TRUE, "local_tvt_calldata.c", 103);

    data->gameData = gameData;
    data->gsys = gsys;
    data->save = getHollow_RivalBlk(GameData_GetSaveControl(gameData));
    data->entries = GFL_ArcSystemReadHeapNewLZ(ARCID_LOCAL_TVT_CALL_DATA, 0, FALSE, heapId);
    return data;
}

void LocalXtransceiverCallData_Free(LocalXtransceiverCallData *data) {
    GFL_HeapFree(data->entries);
    GFL_HeapFree(data);
}

u32 LocalXtransceiverCallData_GetBackground(LocalXtransceiverCallData *data, u16 person) {
    LocalXtransceiverCallEntry *entry = LocalXtransceiverCallData_GetEntry(data, person);

    switch (entry->background) {
    case CALL_BACKGROUND_0:
        return 0;
    case CALL_BACKGROUND_1:
        return 1;
    case CALL_BACKGROUND_ZONE:
        return LocalXtransceiverCallData_GetZoneBackground(data, entry->zoneId);
    }
    return 0;
}

u32 LocalXtransceiverCallData_GetObject(LocalXtransceiverCallData *data, u16 person) {
    LocalXtransceiverCallEntry *entry = LocalXtransceiverCallData_GetEntry(data, person);

    return LocalXtransceiverCallData_GetZoneObject(data, GetVersionedMapChangeZoneNumber2(entry->zoneId));
}

u32 LocalXtransceiverCallData_GetBadgeCount(LocalXtransceiverCallData *data) {
    return getBadgeCount(getTrainerGameInfoAddress(GameData_GetSaveControl(data->gameData)));
}

GameData *LocalXtransceiverCallData_GetGameData(LocalXtransceiverCallData *data) {
    return data->gameData;
}

u16 LocalXtransceiverCallData_GetGreetingMessage(LocalXtransceiverCallData *data, u16 person) {
    return LocalXtransceiverCallData_GetEntry(data, person)->greetingMessage;
}

u16 LocalXtransceiverCallData_GetChatMessage(LocalXtransceiverCallData *data, u16 person) {
    return LocalXtransceiverCallData_GetEntry(data, person)->chatMessage;
}

u16 LocalXtransceiverCallData_GetByeMessage(LocalXtransceiverCallData *data, u16 person) {
    return LocalXtransceiverCallData_GetEntry(data, person)->byeMessage;
}

u16 LocalXtransceiverCallData_GetExtraMessage(LocalXtransceiverCallData *data, u16 person) {
    return LocalXtransceiverCallData_GetEntry(data, person)->extraMessage;
}

BOOL LocalXtransceiverCallData_CanCall(LocalXtransceiverCallData *data, u16 person) {
    if (person == LOCAL_XTRANSCEIVER_CALL_SECRET) {
        BOOL noMeeting = HollowRivalSave_GetMeeting(data->save) == 0;
        BOOL flag = HollowRivalSave_GetFlag(data->save, LOCAL_XTRANSCEIVER_CALL_SECRET);
        u32 callCount = LocalXtransceiverCallData_GetCallCount(data, LOCAL_XTRANSCEIVER_CALL_SECRET);
        u32 stage = LocalXtransceiverSecret_GetStage(callCount);
        u32 canCallStage = LocalXtransceiverSecret_CanCallStage(stage);
        u32 zoneId = PlayerState_GetZoneID(GameData_GetPlayerState(data->gameData));
        BOOL inZone = GameData_IsSecretCallZone(data->gameData, zoneId);

        if (callCount == LocalXtransceiverSecret_GetStageCount(stage)) {
            u32 i;

            for (i = 0; i < NELEMS(sLocalXtransceiverSecretZones); i++) {
                if (zoneId == sLocalXtransceiverSecretZones[i]) {
                    inZone = TRUE;
                    break;
                }
            }
        }
        if (noMeeting && flag && inZone && canCallStage) {
            return TRUE;
        }
        return FALSE;
    }
    return HollowRivalSave_GetFlag(data->save, person);
}

BOOL LocalXtransceiverCallData_IsListed(LocalXtransceiverCallData *data, u16 person) {
    if (LocalXtransceiverCallData_GetEntry(data, person)->listed != 0) {
        return TRUE;
    }
    return FALSE;
}

u32 LocalXtransceiverCallData_GetZoneBackground(LocalXtransceiverCallData *data, u16 zoneId) {
    switch (GetZoneBattleBGID(zoneId)) {
    case BATTLE_BG_GRASS:
    case BATTLE_BG_GRASS_SEASONAL:
    case BATTLE_BG_ENTREE_FOREST:
        return 3;
    case BATTLE_BG_CITY:
    case BATTLE_BG_CITY_SEASONAL:
        return 2;
    case BATTLE_BG_CAVE:
    case BATTLE_BG_CAVE_2:
        return 1;
    case BATTLE_BG_MOUNTAIN:
        return 4;
    case BATTLE_BG_ABYSSAL_RUINS:
        return 5;
    case BATTLE_BG_INDOOR:
    case BATTLE_BG_SHAUNTAL:
    case BATTLE_BG_MARSHAL:
    case BATTLE_BG_GRIMSLEY:
    case BATTLE_BG_CAITLIN:
    case BATTLE_BG_NS_CASTLE:
    case BATTLE_BG_CHAMPION:
    case BATTLE_BG_DRAGONSPIRAL_TOWER:
        return 0;
    case BATTLE_BG_DESERT:
        return 6;
    }
    return 3;
}

u32 LocalXtransceiverCallData_GetZoneObject(LocalXtransceiverCallData *data, u16 zoneId) {
    switch (GetWeatherAll(data->gsys, zoneId)) {
    case WEATHER_SUNNY:
    case WEATHER_TINT_9:
    case WEATHER_ENTRALINK_WHITE:
    case WEATHER_ENTRALINK_BLACK:
    case WEATHER_ENTRALINK_WHITE_UNVISITED:
    case WEATHER_ENTRALINK_BLACK_UNVISITED:
        return LOCAL_XTRANSCEIVER_OBJECT_NONE;
    case WEATHER_FLAKE:
    case WEATHER_BLIZZARD:
    case WEATHER_FLUTTER:
    case WEATHER_DIAMOND_DUST:
        return 2;
    case WEATHER_RAIN:
    case WEATHER_THUNDERSTORM:
    case WEATHER_GUSTY_RAIN:
        return 0;
    case WEATHER_SANDSTORM:
    case WEATHER_SANDSTORM_2:
        return 1;
    }
    return LOCAL_XTRANSCEIVER_OBJECT_NONE;
}

u16 LocalXtransceiverCallData_GetCallCount(LocalXtransceiverCallData *data, u16 person) {
    return HollowRivalSave_GetValue(data->save, person);
}

BOOL LocalXtransceiverCallData_IsPlayerMale(LocalXtransceiverCallData *data) {
    if (getTrainerGender(GetGameDataPlayerInfo(data->gameData)) == 0) {
        return TRUE;
    }
    return FALSE;
}

void LocalXtransceiverCallData_AddCall(LocalXtransceiverCallData *data, u16 person, u32 max) {
    u32 callCount = HollowRivalSave_GetValue(data->save, person);

    if (callCount < max) {
        HollowRivalSave_SetValue(data->save, person, callCount + 1);
    }
}

void LocalXtransceiverCallData_SetMeeting(LocalXtransceiverCallData *data, u32 value) {
    HollowRivalSave_SetMeeting(data->save, value);
}

static LocalXtransceiverCallEntry *LocalXtransceiverCallData_GetEntry(LocalXtransceiverCallData *data, u16 person) {
    u16 callCount = HollowRivalSave_GetValue(data->save, person);
    int i;

    for (i = 0; i < CALL_DATA_COUNT; i++) {
        LocalXtransceiverCallEntry *entry = &data->entries[i];

        if (entry->person == person && entry->callCount == callCount) {
            return entry;
        }
    }
    return NULL;
}

void LocalXtransceiverCallData_SetMeetingToday(LocalXtransceiverCallData *data) {
    HollowRivalSave_SetMeetingToday(data->save, 1);
}

BOOL LocalXtransceiverCallData_IsMeetingToday(LocalXtransceiverCallData *data) {
    return HollowRivalSave_IsMeetingToday(data->save);
}

void LocalXtransceiverCallData_ClearMeetingIfMet(LocalXtransceiverCallData *data) {
    if (HollowRivalSave_IsMet(data->save)) {
        HollowRivalSave_SetMeeting(data->save, 0);
        HollowRivalSave_SetHasSpecies(data->save, 0);
        HollowRivalSave_SetMet(data->save, 0);
    }
}

BOOL LocalXtransceiverCallData_IsSecretUnknown(LocalXtransceiverCallData *data) {
    if (HollowRivalSave_GetFlag(data->save, LOCAL_XTRANSCEIVER_CALL_SECRET) == 0) {
        return TRUE;
    }
    return FALSE;
}
