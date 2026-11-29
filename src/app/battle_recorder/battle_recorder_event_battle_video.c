#include "types.h"
#include "app/battle_recorder/battle_recorder_battle_video.h"
#include "app/battle_recorder/battle_recorder_event_battle_video.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/sound/sound_system.h"

// The steps of the event
enum {
    STEP_WAIT_COMM_EXIT,
    STEP_CLOSE_FIELD,
    STEP_START_BATTLE_VIDEO,
    STEP_WAIT_BATTLE_VIDEO,
    STEP_EMPTY,
    STEP_OPEN_FIELD,
    STEP_END,
};

typedef struct {
    u32 bgm;
    GameSystem *gsys;
    Field *field;
    BattleVideoParam param;
    u32 mode;
    u32 unk18;
} EventBattleVideo;

GameEventReturnCode EventBattleVideo_Callback(GameEvent *event, u32 *state, void *data);

GameEventReturnCode EventBattleVideo_Callback(GameEvent *event, u32 *state, void *data) {
    EventBattleVideo *work = data;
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
    case STEP_CLOSE_FIELD:
        GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
        *state = STEP_START_BATTLE_VIDEO;
        break;
    case STEP_START_BATTLE_VIDEO:
        work->param.gameData = GSYS_GetGameData(gsys);
        work->param.mode = work->mode;
        GSYS_QueueProc(gsys, OVERLAY_NONE, &BATTLE_VIDEO_PROC_FUNCTIONS, &work->param);
        (*state)++;
        break;
    case STEP_WAIT_BATTLE_VIDEO:
        if (!GSYS_GetProcManagerState(gsys)) {
            (*state)++;
        }
        break;
    case STEP_EMPTY:
        (*state)++;
        break;
    case STEP_OPEN_FIELD:
        GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
        GFL_SoundBGMFadeIn(60);
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBattleVideo_Create(GameSystem *gsys, Field *field, u32 mode) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleVideo_Callback, sizeof(EventBattleVideo));
    EventBattleVideo *work;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = field;
    work->mode = mode;
    return event;
}

// Called through GameEvent_CreateOverlayDelegate, by the NetConnectBattleVideo script command
GameEvent *EventBattleVideo_CreateFromArgs(GameSystem *gsys, void *data) {
    EventBattleVideoArgs *args = data;

    return EventBattleVideo_Create(gsys, args->field, args->mode);
}
