#include "types.h"
#include "demo/demo_3d/demo_3d_3d.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/event/event_3d_demo.h"
#include "gfl/gfl_gf_standard.h"
#include "nitro/rtc.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_event_sound.h"
#include "system/zone/zone_season.h"
#include "system/zone/zone_weather.h"

// The demos the event reacts to: the Ferris wheel, whose beacon its start sends, and the two cargo plane flights
// between Mistralton City and Lentimas Town, which mistralton_city_3.s and lentimas_town.s start with these ids
enum {
    DEMO3D_ID_FERRIS_WHEEL = 3,
    DEMO3D_ID_MISTRALTON_FLIGHT = 24,
    DEMO3D_ID_LENTIMAS_FLIGHT = 25,
};

// Event3DDemo_Callback's steps: the communication's pause, the demo, and the music and weather of its end
enum {
    EVENT_3D_DEMO_STEP_PAUSE_COMM,
    EVENT_3D_DEMO_STEP_WAIT_COMM_EXIT,
    EVENT_3D_DEMO_STEP_START_DEMO,
    EVENT_3D_DEMO_STEP_WAIT_DEMO,
    EVENT_3D_DEMO_STEP_END,
};

GameEvent *Event3DDemo_Create(GameSystem *gsys, GameEvent *parent, u32 demoId, u32 param, u32 realTime) {
    GameEvent *event = GameEvent_Create(gsys, parent, Event3DDemo_Callback, sizeof(Event3DDemoWork));
    Event3DDemoWork *work = GameEvent_GetData(event);
    MI_CpuFill8(work, 0, sizeof(Event3DDemoWork));
    work->gameSystem = gsys;
    work->gameCommSystem = GSYS_GetGameCommSystem(gsys);
    work->demoId = demoId;
    if (realTime) {
        SetupPlaySequenceEventRealTime(&work->param, gsys, demoId, param);
    } else {
        SetupPlaySequenceEventGameTime(&work->param, gsys, demoId, param);
    }
    if (demoId == DEMO3D_ID_FERRIS_WHEEL) {
        GameBeacon_BroadcastFerrisWheel();
    }
    return event;
}

GameEventReturnCode Event3DDemo_Callback(GameEvent *event, u32 *state, void *data) {
    Event3DDemoWork *work = data;

    switch (*state) {
    case EVENT_3D_DEMO_STEP_PAUSE_COMM:
        work->savedState = GSYS_IsGameCommPaused(work->gameSystem);
        GSYS_SetGameCommPaused(work->gameSystem, 1);
        if (!GameCommSystem_BootCheck(work->gameCommSystem)) {
            *state += 2;
        } else {
            GameCommSystem_ExitRequest(work->gameCommSystem);
            (*state)++;
        }
        break;
    case EVENT_3D_DEMO_STEP_WAIT_COMM_EXIT:
        if (!GameCommSystem_BootCheck(work->gameCommSystem)) {
            (*state)++;
        }
        break;
    case EVENT_3D_DEMO_STEP_START_DEMO:
        GSYS_QueueProc(work->gameSystem, OVERLAY_DEMO3D, &gDemo3DProcFunctions, &work->param);
        (*state)++;
        break;
    case EVENT_3D_DEMO_STEP_WAIT_DEMO:
        if (GSYS_GetProcManagerState(work->gameSystem)) {
            break;
        }
        GSYS_SetGameCommPaused(work->gameSystem, work->savedState);
        if (work->demoId == DEMO3D_ID_MISTRALTON_FLIGHT || work->demoId == DEMO3D_ID_LENTIMAS_FLIGHT) {
            GameEvent_ChainNext(event, CreateBGMFadeOutEvent(work->gameSystem, 0));
            if (work->demoId == DEMO3D_ID_LENTIMAS_FLIGHT) {
                SetNowWeather(GSYS_GetGameData(work->gameSystem), WEATHER_SUNNY);
            }
        }
        (*state)++;
        break;
    case EVENT_3D_DEMO_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

void CreateSequenceLoadParam(Demo3DParam *out, GameSystem *gsys, u32 demoId, u8 param, u32 startFrame, u8 hour,
                             u8 minute, u8 season) {
    MI_CpuFill8(out, 0, sizeof(Demo3DParam));
    out->gsys = gsys;
    out->demoId = demoId;
    out->param = param;
    out->startFrame = startFrame;
    out->hour = hour;
    out->minute = minute;
    out->season = season;
    out->playerSex = getTrainerGender(GetGameDataPlayerInfo(GSYS_GetGameData(gsys)));
}

void SetupPlaySequenceEventRealTime(Demo3DParam *out, GameSystem *gsys, u8 demoId, u8 param) {
    RTCTime time;
    u8 season;

    RTC_GetCachedTime(&time);
    season = Season_GetRealTime();
    CreateSequenceLoadParam(out, gsys, demoId, param, 0, time.hour, time.minute, season);
}

void SetupPlaySequenceEventGameTime(Demo3DParam *out, GameSystem *gsys, u8 demoId, u8 param) {
    GameData *data;
    u32 hour;
    u32 minute;
    u8 season;

    data = GSYS_GetGameData(gsys);
    hour = getCurrentHour(data);
    minute = getCurrentMinute(data);
    season = GameData_GetSeason(data);
    CreateSequenceLoadParam(out, gsys, demoId, param, 0, hour, minute, season);
}
