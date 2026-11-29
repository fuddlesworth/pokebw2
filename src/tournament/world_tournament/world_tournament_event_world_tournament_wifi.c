// The ROM names this file event_wbt_wifi.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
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
    WorldTournamentDownloadNetParam *param;
} EventWorldTournamentWifi;

GameEventReturnCode EventWorldTournamentWifi_Callback(GameEvent *event, u32 *state, void *data);

// Called through GameEvent_CreateOverlayDelegate, by a script command in overlay 56
GameEvent *EventWorldTournamentWifi_Create(GameSystem *gsys, void *args) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, EventWorldTournamentWifi_Callback, sizeof(EventWorldTournamentWifi));
    EventWorldTournamentWifi *work = GameEvent_GetData(event);
    WorldTournamentDownloadNetParam *param;

    MI_CpuFill8(work, 0, sizeof(EventWorldTournamentWifi));
    work->gsys = gsys;
    work->field = field;
    work->param =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(WorldTournamentDownloadNetParam), TRUE, "event_wbt_wifi.c", 105);
    param = work->param;
    param->gsys = gsys;
    param->gameData = GSYS_GetGameData(gsys);
    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }
    return event;
}

GameEventReturnCode EventWorldTournamentWifi_Callback(GameEvent *event, u32 *state, void *data) {
    EventWorldTournamentWifi *work = data;

    switch (*state) {
    case STEP_WAIT_COMM_EXIT:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(work->gsys))) {
            *state = STEP_START_DOWNLOAD;
        }
        break;
    case STEP_START_DOWNLOAD:
        GameEvent_ChainNext(
            event, EventFieldSubprocessTransition_Create(work->gsys, work->field, OVERLAY_WORLD_TOURNAMENT_DOWNLOAD_NET,
                                                         &WORLD_TOURNAMENT_DOWNLOAD_NET_PROC_FUNCTIONS, work->param));
        *state = STEP_END;
        break;
    case STEP_END:
        GFL_HeapFree(work->param);
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
