#include "types.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "tournament/battle_subway/battle_subway_event_wifi_battle_subway.h"
#include "tournament/battle_subway/battle_subway_wifi_battle_subway.h"

// The steps of the event
enum {
    STEP_WAIT_COMM_EXIT,
    STEP_FADE_OUT,
    STEP_CLOSE_FIELD,
    STEP_START_PROC,
    STEP_WAIT_PROC,
    STEP_OPEN_FIELD,
    STEP_FADE_IN,
    STEP_END,
};

// Also the parameter of the Wi-Fi Battle Subway proc, which sets procResult
typedef struct {
    u32 mode;
    GameSystem *gsys;
    u32 procResult;
    u16 *result;
} EventWifiBSubway;

GameEventReturnCode EventWifiBSubway_Callback(GameEvent *event, u32 *state, void *data);

// Called through GameEvent_CreateOverlayDelegate, by a script command in overlay 50
GameEvent *EventWifiBSubway_CreateFromArgs(GameSystem *gsys, void *data) {
    EventWifiBSubwayArgs *args = data;

    return EventWifiBSubway_Create(gsys, args->mode, args->result);
}

GameEvent *EventWifiBSubway_Create(GameSystem *gsys, u32 mode, u16 *result) {
    GSYS_GetGameData(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWifiBSubway_Callback, sizeof(EventWifiBSubway));
    EventWifiBSubway *work = GameEvent_GetData(event);

    work->mode = mode;
    work->gsys = gsys;
    work->result = result;
    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }
    return event;
}

GameEventReturnCode EventWifiBSubway_Callback(GameEvent *event, u32 *state, void *data) {
    EventWifiBSubway *work = data;
    GameSystem *gsys = work->gsys;
    Field *field = GSYS_GetField(gsys);

    switch (*state) {
    case STEP_WAIT_COMM_EXIT:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
            (*state)++;
        }
        break;
    case STEP_FADE_OUT:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceOutTransitionDefault(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0));
        (*state)++;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
        (*state)++;
        break;
    case STEP_START_PROC:
        GSYS_QueueProc(gsys, OVERLAY_WIFI_BATTLE_SUBWAY, &WIFI_BATTLE_SUBWAY_PROC_FUNCTIONS, work);
        (*state)++;
        break;
    case STEP_WAIT_PROC:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->procResult == 0) {
                *work->result = TRUE;
            } else {
                *work->result = FALSE;
            }
            (*state)++;
        }
        break;
    case STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_FADE_IN:
        GameEvent_ChainNext(event,
                            CallFieldMapEntranceInTransition(gsys, field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        (*state)++;
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
