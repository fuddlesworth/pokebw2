// The ROM names this file event_wbt_wifi.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/net/net_game_comm.h"
#include "system/system_field_event.h"
#include "system/system_game_event.h"
#include "system/system_game_system.h"
#include "tournament/world_tournament/world_tournament_download_net.h"
#include "tournament/world_tournament/world_tournament_event_world_tournament_wifi.h"

// The steps of the event
enum {
    STEP_WAIT_COMM_EXIT,
    STEP_START_DOWNLOAD,
    STEP_END,
};

typedef struct {
    GameSystem *gsys;
    Field *field;
    WbtDownloadParam *param;
} EventWbtWifi;

GameEventReturnCode EventWbtWifi_Callback(GameEvent *event, u32 *state, void *data);

// Called through GameEvent_CreateOverlayDelegate, by a script command in overlay 56
GameEvent *EventWbtWifi_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWbtWifi_Callback, sizeof(EventWbtWifi));
    EventWbtWifi *wk = GameEvent_GetData(event);
    WbtDownloadParam *param;

    MI_CpuFill8(wk, 0, sizeof(EventWbtWifi));
    wk->gsys = gsys;
    wk->field = field;
    wk->param = GFL_HeapAllocate(HEAPID_GAMEEVENT, sizeof(WbtDownloadParam), TRUE, "event_wbt_wifi.c", 105);
    param = wk->param;
    param->gsys = gsys;
    param->gameData = GSYS_GetGameData(gsys);
    if (GameCommSys_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSys_ExitReq(GSYS_GetGameCommSystem(gsys));
    }
    return event;
}

GameEventReturnCode EventWbtWifi_Callback(GameEvent *event, u32 *state, void *data) {
    EventWbtWifi *wk = data;

    switch (*state) {
    case STEP_WAIT_COMM_EXIT:
        // Wait for the comm system to shut down
        if (!GameCommSys_BootCheck(GSYS_GetGameCommSystem(wk->gsys))) {
            *state = STEP_START_DOWNLOAD;
        }
        break;
    case STEP_START_DOWNLOAD:
        GameEvent_ChainNext(event, EventFieldSubprocessTransition_Create(wk->gsys, wk->field, OVERLAY_WBT_DOWNLOAD,
                                                                         &WBT_DOWNLOAD_PROC_FUNCTIONS, wk->param));
        *state = STEP_END;
        break;
    case STEP_END:
        GFL_HeapFree(wk->param);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
