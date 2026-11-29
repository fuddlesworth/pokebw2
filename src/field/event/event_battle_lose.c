#include "types.h"
#include "field/beacon/beacon_game_beacon_set.h"
#include "field/event/event_battle_lose.h"
#include "field/event/event_game_clear.h"
#include "field/event/event_pleasure_boat.h"
#include "field/script/script.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/ui/ui_brightness.h"
#include "system/zone/zone_data.h"

// EventBattleLose_Callback's steps: the message and the screen's fade, the blackout, the script, and the end
enum {
    BATTLE_LOSE_STEP_START,
    BATTLE_LOSE_STEP_BLACKOUT,
    BATTLE_LOSE_STEP_SCRIPT,
    BATTLE_LOSE_STEP_END,
};

GameEventReturnCode EventBattleLose_Callback(GameEvent *event, u32 *state, void *data) {
    BattleLoseData *work = data;

    switch (*state) {
    case BATTLE_LOSE_STEP_START:
        BrightnessController_SetScreenBrightness(-16, 0x37, 1);
        BrightnessController_SetScreenBrightness(-16, 0x3f, 2);
        GameBeacon_BroadcastBattleLostMission();
        GSYS_QueueProcAsEvent(event, OVERLAY_ID(295), &BATTLE_LOSE_MESSAGE_PROC_FUNCTIONS, work);
        (*state)++;
        break;
    case BATTLE_LOSE_STEP_BLACKOUT:
        BrightnessController_SetScreenBrightness(0, 0x3f, 3);
        GameEvent_ChainNext(event, EventMapChangeBlackout_CreateExternal(work->gsys));
        (*state)++;
        break;
    case BATTLE_LOSE_STEP_SCRIPT:
        if (!work->returnNonLeague) {
            EventScriptCall_Start(event, 2, NULL, 0, HEAPID_FIELD_MAP);
        } else {
            EventScriptCall_Start(event, 0x7d1, NULL, 0, HEAPID_FIELD_MAP);
        }
        (*state)++;
        break;
    case BATTLE_LOSE_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

GameEvent *EventBattleLose_Create(GameSystem *gsys) {
    GameData *gameData = GSYS_GetGameData(gsys);
    GameEvent *event = GameEvent_Create(gsys, NULL, EventBattleLose_Callback, 12);
    BattleLoseData *data = GameEvent_GetData(event);
    data->gsys = gsys;
    data->returnNonLeague = IsReturnLocationNonLeaguePokemonCenter(gameData);
    data->playerInfo = GetGameDataPlayerInfo(gameData);
    PleasureBoat_Free(GameData_GetPleasureBoatPtr(gameData));
    GSYS_SetGameCommPaused(gsys, 0);
    return event;
}
