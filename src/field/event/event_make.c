#include "types.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_proc.h"
#include "battle/battle_result.h"
#include "battle/client/client_net.h"
#include "demo/comm_battle/comm_battle_demo.h"
#include "field/event/event_make.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/save_data/save_data_save_control.h"
#include "tournament/battle_subway/battle_subway_script.h"

#define HEAPID_BATTLE_PROC 0x76

enum {
    PROC_STEP_COMM_DEMO = 0,
    PROC_STEP_COMM_DEMO_WAIT,
    PROC_STEP_SYNC_LIST,
    PROC_STEP_SYNC_LIST_WAIT,
    PROC_STEP_MULTI_LIST,
    PROC_STEP_MULTI_LIST_WAIT,
    PROC_STEP_LOAD_BATTLE,
    PROC_STEP_LOAD_BATTLE_WAIT,
    PROC_STEP_BATTLE,
    PROC_STEP_BATTLE_WAIT,
    PROC_STEP_BATTLE_ENDED,
    PROC_STEP_SYNC_END,
    PROC_STEP_SYNC_END_WAIT,
    PROC_STEP_RESULT_DEMO,
    PROC_STEP_RESULT_DEMO_WAIT,
    PROC_STEP_SAVE_SELECT,
    PROC_STEP_SAVE_SELECT_WAIT,
    PROC_STEP_DONE,
};

enum {
    EVENT_STEP_START,
    EVENT_STEP_WAIT,
};

const GameProcFunctions EVENT_MAKE_BATTLE_PROC_FUNCTIONS = { BattleProc_Init, BattleProc_Main, BattleProc_Exit };

BOOL BattleProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    BattleProcWork *procWork;

    GFL_HeapCreateChild(1, HEAPID_BATTLE_PROC, 0x4000);
    procWork = GFL_ProcInitSubsystem(proc, sizeof(BattleProcWork), HEAPID_BATTLE_PROC);
    procWork->manager = CreateGameProcManager(HEAPID_BATTLE_PROC);
    return TRUE;
}

BOOL BattleProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleParam *battle = param;
    BattleProcWork *procWork = work;

    if (battle->markNetErrorShown == TRUE && GFL_NetErrorCheck()) {
        GFL_NetErrorMarkShown();
    }
    FreeGameProcManager(procWork->manager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BATTLE_PROC);
    return TRUE;
}

BOOL BattleProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    BattleParam *battle = param;
    BattleProcWork *procWork = work;
    BOOL running = GFL_ProcManagerUpdate(procWork->manager);
    s32 last;
    u32 first;
    u32 second;
    s32 i;
    s32 j;
    u32 client;
    u32 source;
    BOOL saved;

    if (running != TRUE && GFL_NetErrorCheck() && (s32)*state >= 0 && (s32)*state < PROC_STEP_RESULT_DEMO) {
        if (procWork->commandsSet == TRUE) {
            NetCommand_RemoveTable(0x100);
        }
        if (procWork->ov167Loaded == TRUE) {
            GFL_OvlUnload(OVERLAY_ID(167));
        }
        if (procWork->vsPlayerLoaded == TRUE) {
            freeVSPlayerBlkClearPtr();
        }
        return TRUE;
    }
    switch (*state) {
    case PROC_STEP_COMM_DEMO:
        if (battle->setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            battle->players->demoType = COMM_BATTLE_DEMO_TYPE_SINGLE_START;
        } else {
            battle->players->demoType = COMM_BATTLE_DEMO_TYPE_MULTI_START;
        }
        QueueGameProc(procWork->manager, OVERLAY_ID(305), &CommBattleDemoProc, battle->players);
        *state = PROC_STEP_COMM_DEMO_WAIT;
        break;
    case PROC_STEP_COMM_DEMO_WAIT:
        if (running == TRUE) {
            break;
        }
        if (battle->setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            *state = PROC_STEP_LOAD_BATTLE;
        } else {
            *state = PROC_STEP_SYNC_LIST;
        }
        break;
    case PROC_STEP_SYNC_LIST:
        GFL_NetSendTiming(NetHandle_GetOwn(), 0xc9);
        *state = PROC_STEP_SYNC_LIST_WAIT;
        break;
    case PROC_STEP_SYNC_LIST_WAIT:
        if (GFL_NetIsTimingRecv(NetHandle_GetOwn(), 0xc9)) {
            *state = PROC_STEP_MULTI_LIST;
        }
        break;
    case PROC_STEP_MULTI_LIST:
        if (battle->setup->fieldSituation.playerClientId <= 1) {
            procWork->ov171Param.flipped = 0;
            procWork->ov171Param.party0 = battle->players->players[0].party;
            procWork->ov171Param.party1 = battle->players->players[1].party;
        } else {
            procWork->ov171Param.flipped = 1;
            procWork->ov171Param.party0 = battle->players->players[1].party;
            procWork->ov171Param.party1 = battle->players->players[0].party;
        }
        QueueGameProc(procWork->manager, OVERLAY_ID(171), &VS_MULTI_LIST_PROC_FUNCTIONS, &procWork->ov171Param);
        *state = PROC_STEP_MULTI_LIST_WAIT;
        break;
    case PROC_STEP_MULTI_LIST_WAIT:
        if (running == TRUE) {
            break;
        }
        *state = PROC_STEP_LOAD_BATTLE;
        break;
    case PROC_STEP_LOAD_BATTLE:
        procWork->ov167Loaded = TRUE;
        GFL_OvlLoad(OVERLAY_ID(167));
        procWork->commandsSet = TRUE;
        NetCommand_AddTable(0x100, BATTLE_NET_COMMANDS, 9, NULL);
        GFL_NetSendTiming(NetHandle_GetOwn(), 0xc8);
        *state = PROC_STEP_LOAD_BATTLE_WAIT;
        break;
    case PROC_STEP_LOAD_BATTLE_WAIT:
        if (GFL_NetIsTimingRecv(NetHandle_GetOwn(), 0xc8)) {
            *state = PROC_STEP_BATTLE;
        }
        break;
    case PROC_STEP_BATTLE:
        procWork->vsPlayerLoaded = TRUE;
        BattleRecord_Init(HEAPID_BATTLE_PROC);
        QueueGameProc(procWork->manager, -1, &BATTLE_PROC_FUNCTIONS, battle->setup);
        *state = PROC_STEP_BATTLE_WAIT;
        break;
    case PROC_STEP_BATTLE_WAIT:
        if (running == TRUE) {
            break;
        }
        *state = PROC_STEP_BATTLE_ENDED;
        break;
    case PROC_STEP_BATTLE_ENDED:
        *state = PROC_STEP_SYNC_END;
        break;
    case PROC_STEP_SYNC_END:
        GFL_NetSendTiming(NetHandle_GetOwn(), 0xca);
        *state = PROC_STEP_SYNC_END_WAIT;
        break;
    case PROC_STEP_SYNC_END_WAIT:
        if (!GFL_NetIsTimingRecv(NetHandle_GetOwn(), 0xca)) {
            break;
        }
        NetCommand_RemoveTable(0x100);
        procWork->commandsSet = FALSE;
        GFL_OvlUnload(OVERLAY_ID(167));
        procWork->ov167Loaded = FALSE;
        BattleRecord_LoadToolOverlay();
        BattleRecordTool_StoreSetup(battle->setup);
        BattleRecord_UnloadToolOverlay();
        *state = PROC_STEP_RESULT_DEMO;
        break;
    case PROC_STEP_RESULT_DEMO:
        if (battle->setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            battle->players->demoType = COMM_BATTLE_DEMO_TYPE_SINGLE_END;
        } else {
            battle->players->demoType = COMM_BATTLE_DEMO_TYPE_MULTI_END;
        }
        switch (battle->setup->result) {
        case BATTLE_RESULT_VICTORY:
        case BATTLE_RESULT_FLEE_FOE:
            battle->players->result = COMM_BATTLE_DEMO_RESULT_WINDOW;
            break;
        case BATTLE_RESULT_DEFEAT:
        case BATTLE_RESULT_FLEE:
            battle->players->result = COMM_BATTLE_DEMO_RESULT_LOSE;
            break;
        case BATTLE_RESULT_DRAW:
            battle->players->result = COMM_BATTLE_DEMO_RESULT_DRAW;
            break;
        case BATTLE_RESULT_6:
            break;
        default:
            battle->players->result = COMM_BATTLE_DEMO_RESULT_DRAW;
            break;
        }
        if (battle->setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            last = 1;
            first = 0;
            second = 1;
        } else {
            last = 3;
            first = 0;
            second = 2;
        }
        client = battle->setup->fieldSituation.playerClientId;
        for (i = 0; i <= last; i++) {
            if ((i & 1) == (client & 1)) {
                if (client & 1) {
                    source = (i & 2) + 1;
                } else {
                    source = i & 2;
                }
                for (j = 0; j < 6; j++) {
                    battle->players->players[first + (i >> 1)].order[j] = battle->setup->monStatus[source][j];
                }
            } else {
                if (client & 1) {
                    source = i & 2;
                } else {
                    source = (i & 2) + 1;
                }
                for (j = 0; j < 6; j++) {
                    battle->players->players[second + (i >> 1)].order[j] = battle->setup->monStatus[source][j];
                }
            }
        }
        if (battle->setup->result == BATTLE_RESULT_6) {
            *state = PROC_STEP_SAVE_SELECT_WAIT;
            break;
        }
        QueueGameProc(procWork->manager, OVERLAY_ID(305), &CommBattleDemoProc, battle->players);
        *state = PROC_STEP_RESULT_DEMO_WAIT;
        break;
    case PROC_STEP_RESULT_DEMO_WAIT:
        if (running == TRUE) {
            break;
        }
        *state = PROC_STEP_SAVE_SELECT;
        break;
    case PROC_STEP_SAVE_SELECT:
        if (battle->setup->recordBuffer == NULL) {
            saved = FALSE;
        } else {
            saved = BattleRecord_IsVersionSupported(battle->setup->commonVersion) ? TRUE : FALSE;
        }
        battle->ov306Param.gameData = battle->gameData;
        battle->ov306Param.compatible = saved;
        battle->ov306Param.comm = 1;
        battle->ov306Param.recorded = 1;
        battle->ov306Param.mode = battle->rule;
        battle->ov306Param.counter = battle->counter;
        QueueGameProc(procWork->manager, OVERLAY_ID(306), &BattleRecordSelectProcFunctions, &battle->ov306Param);
        *state = PROC_STEP_SAVE_SELECT_WAIT;
        break;
    case PROC_STEP_SAVE_SELECT_WAIT:
        if (running == TRUE) {
            break;
        }
        freeVSPlayerBlkClearPtr();
        procWork->vsPlayerLoaded = FALSE;
        *state = PROC_STEP_DONE;
        break;
    case PROC_STEP_DONE:
        return TRUE;
    }
    return FALSE;
}

GameEvent *eventMakeFunction(GameSystem *gsys, void *data) {
    const EventMakeArgs *args = data;

    return EventMake_Create(gsys, args->setup, args->players, args->markNetErrorShown);
}

GameEvent *EventMake_Create(GameSystem *gsys, BattleSetup *setup, BattlePlayers *players, u32 markNetErrorShown) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventMake_Callback, sizeof(EventMakeWork));
    EventMakeWork *work = GameEvent_GetData(event);

    work->gsys = gsys;
    work->setup = setup;
    work->players = players;
    work->markNetErrorShown = markNetErrorShown;
    return event;
}

GameEventReturnCode EventMake_Callback(GameEvent *event, u32 *state, void *data) {
    EventMakeWork *work = data;
    GameSystem *gsys = work->gsys;
    BattleParam *param;

    switch (*state) {
    case EVENT_STEP_START:
        param = &work->param;
        work->param.gameData = GSYS_GetGameData(gsys);
        param->setup = work->setup;
        param->players = work->players;
        param->rule = work->players->rule;
        param->counter = work->players->counter;
        param->markNetErrorShown = work->markNetErrorShown;
        GSYS_QueueProc(gsys, -1, &EVENT_MAKE_BATTLE_PROC_FUNCTIONS, param);
        (*state)++;
        break;
    case EVENT_STEP_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}
