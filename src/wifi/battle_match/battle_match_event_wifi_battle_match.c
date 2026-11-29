// The ROM names this file event_wifibattlematch.c.
#include "types.h"
#include "gfl/heap/heap.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "wifi/battle_match/battle_match.h"
#include "wifi/battle_match/battle_match_event_wifi_battle_match.h"

// The steps of the event
enum {
    STEP_WAIT_COMM_EXIT,
    STEP_FADE_OUT,
    STEP_CLOSE_FIELD,
    STEP_CALL_PROC,
    STEP_WAIT_PROC,
    STEP_CLEAR_MATCH_IN_PROGRESS,
    STEP_OPEN_FIELD,
    STEP_FADE_IN,
    STEP_END,
};

typedef struct {
    u32 bgm;
    GameSystem *gsys;
    Field *field;
    WifiBattleMatchParam *param;
    u32 startFrom;
    u32 teamSource;
    u32 battleType;
    // Never set, so the field transitions are skipped
    BOOL useTransitions;
} EventWifiBattleMatch;

GameEventReturnCode EventWifiBattleMatch_Callback(GameEvent *event, u32 *state, void *data);

GameEventReturnCode EventWifiBattleMatch_Callback(GameEvent *event, u32 *state, void *data) {
    EventWifiBattleMatch *work = data;
    GameSystem *gsys = work->gsys;

    switch (*state) {
    case STEP_WAIT_COMM_EXIT:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
            work->bgm = GFL_SoundBGMGetID();
            GFL_SoundBGMFadeOut(6);
            (*state)++;
        }
        break;
    case STEP_FADE_OUT:
        if (work->useTransitions) {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceOutTransitionDefault(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0));
        }
        (*state)++;
        break;
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        (*state)++;
        break;
    case STEP_CALL_PROC: {
        WifiBattleMatchParam *param =
            GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(WifiBattleMatchParam), TRUE, "event_wifibattlematch.c", 135);

        work->param = param;
        param->startFrom = work->startFrom;
        param->gameData = GSYS_GetGameData(gsys);
        param->battleType = work->battleType;
        param->teamSource = work->teamSource;
        GSYS_QueueProc(gsys, OVERLAY_WIFIBATTLEMATCH, &WIFIBATTLEMATCH_PROC_FUNCTIONS, work->param);
        (*state)++;
        break;
    }
    case STEP_WAIT_PROC:
        if (!GSYS_GetProcManagerState(gsys)) {
            GFL_HeapFree(work->param);
            (*state)++;
        }
        break;
    case STEP_CLEAR_MATCH_IN_PROGRESS:
        RecordSave_ClearMatchInProgress(getRecordBlkAddress(GameData_GetSaveControl(GSYS_GetGameData(gsys))));
        (*state)++;
        break;
    case STEP_OPEN_FIELD:
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
        GFL_SoundBGMFadeIn(60);
        (*state)++;
        break;
    case STEP_FADE_IN:
        if (work->useTransitions) {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        }
        (*state)++;
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventWifiBattleMatch_Create(GameSystem *gsys, Field *field, u32 startFrom, u32 teamSource, u32 battleType) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWifiBattleMatch_Callback, sizeof(EventWifiBattleMatch));
    EventWifiBattleMatch *work;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = field;
    work->startFrom = (u16)startFrom;
    work->teamSource = teamSource;
    work->battleType = battleType;
    work->useTransitions = FALSE;
    return event;
}

// Called through GameEvent_CreateOverlayDelegate, by the NetConnectWiFiBattle script command
GameEvent *EventWifiBattleMatch_CreateFromArgs(GameSystem *gsys, void *data) {
    EventWifiBattleMatchArgs *args = data;

    return EventWifiBattleMatch_Create(gsys, args->field, args->startFrom, args->teamSource, args->battleType);
}
