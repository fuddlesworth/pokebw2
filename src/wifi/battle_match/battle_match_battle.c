// wifibattlematch_battle.c, in overlay 290 (a guessed name; the file has no string): the proc that runs a battle of
// the Battle Competition, for wifibattlematch_sys.c's battle step

#include "types.h"
#include "app/battle_recorder/battle_recorder_record_select.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_proc.h"
#include "battle/battle_result.h"
#include "battle/client/client_net.h"
#include "constants/pokemon.h"
#include "constants/sound.h"
#include "demo/comm_battle/comm_battle_demo.h"
#include "dwc/dwc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "pml/pml_regulation.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_box.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "wifi/battle_match/battle_match.h"
#include "wifi/battle_match/battle_match_battle.h"
#include "wifi/battle_match/battle_match_battle_championship_flow.h"
#include "wifi/battle_match/battle_match_link.h"
#include "wifi/battle_match/battle_match_live_battle_match_irc.h"
#include "wifi/battle_match/battle_match_sub_proc.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/login/login.h"

// The heap of the proc that runs the battle

// The battle wrapper's steps; the unassigned no-op state 13 stays unexplained.
// 13 has a case but is never set
enum {
    BATTLE_START_INTRO = 0,
    BATTLE_WAIT_INTRO = 1,
    BATTLE_START_SYNC = 2,
    BATTLE_WAIT_SYNC = 3,
    BATTLE_START_PROC = 4,
    BATTLE_WAIT_PROC = 5,
    BATTLE_ADVANCE_TO_RESULT_SYNC = 6,
    BATTLE_START_RESULT_SYNC = 7,
    BATTLE_WAIT_RESULT_SYNC = 8,
    BATTLE_START_RESULT_ACK = 9,
    BATTLE_WAIT_RESULT_ACK = 10,
    BATTLE_START_RESULT_DEMO = 11,
    BATTLE_WAIT_RESULT_DEMO = 12,
    BATTLE_END = 14,
    BATTLE_WAIT_ERROR = 15,
};

// The battle proc's work
typedef struct {
    GameProcManager *manager;
    u32 timer;
    BOOL ov167Loaded;
    BOOL commandsSet;
} WifiBattleMatchBattleWork;

static BOOL WifiBattleMatchSystem_BattleProcInit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchSystem_BattleProcExit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchSystem_BattleProcMain(GameProc *proc, u32 *state, void *param, void *work);

const GameProcFunctions WIFIBATTLEMATCH_BATTLE_PROC_FUNCTIONS = {
    WifiBattleMatchSystem_BattleProcInit,
    WifiBattleMatchSystem_BattleProcMain,
    WifiBattleMatchSystem_BattleProcExit,
};

static BOOL WifiBattleMatchSystem_BattleProcInit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchBattleParam *battle = param;
    WifiBattleMatchBattleWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_BATTLE_MATCH_BATTLE, 0x150);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchBattleWork), HEAPID_WIFI_BATTLE_MATCH_BATTLE);
    MI_CpuFill8(work, 0, sizeof(WifiBattleMatchBattleWork));
    battle->result = WIFIBATTLEMATCH_BATTLE_RESULT_FINISHED;
    work->manager = CreateGameProcManager(HEAPID_WIFI_BATTLE_MATCH_BATTLE);
    GFL_SoundBGMFadeOut(0x10);
    return TRUE;
}

static BOOL WifiBattleMatchSystem_BattleProcExit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchBattleWork *work = data;

    if (work->ov167Loaded) {
        GFL_OvlUnload(OVERLAY_ID(167));
        work->ov167Loaded = FALSE;
    }
    if (work->commandsSet) {
        NetCommand_RemoveTable(0x100);
        work->commandsSet = FALSE;
    }
    FreeGameProcManager(work->manager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_BATTLE_MATCH_BATTLE);
    return TRUE;
}

static BOOL WifiBattleMatchSystem_BattleProcMain(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchBattleParam *battle = param;
    WifiBattleMatchBattleWork *work = data;
    int running = GFL_ProcManagerUpdate(work->manager);
    BOOL queue;
    int last;
    u32 first;
    u32 second;
    int i;
    int j;
    u32 client;
    u32 source;

    switch (*state) {
    case BATTLE_START_INTRO:
        GFL_SoundBGMPlay(battle->setup->fieldSituation.bgm, SND_CHANNEL_MASK_ALL);
        battle->players->base.demoType = COMM_BATTLE_DEMO_TYPE_SINGLE_START;
        QueueGameProc(work->manager, OVERLAY_ID(305), &CommBattleDemoProc, battle->players);
        running = PROCMGR_PROC_ENDED;
        *state = BATTLE_WAIT_INTRO;
        break;
    case BATTLE_WAIT_INTRO:
        if (running == PROCMGR_RUNNING) {
            break;
        }
        *state = BATTLE_START_SYNC;
        break;
    case BATTLE_START_SYNC:
        GFL_OvlLoad(OVERLAY_ID(167));
        work->ov167Loaded = TRUE;
        NetCommand_AddTable(0x100, BATTLE_NET_COMMANDS, 9, NULL);
        work->commandsSet = TRUE;
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xc8, 0x24);
        *state = BATTLE_WAIT_SYNC;
        break;
    case BATTLE_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xc8, 0x24)) {
            *state = BATTLE_START_PROC;
        }
        break;
    case BATTLE_START_PROC:
        QueueGameProc(work->manager, OVERLAY_NONE, &BATTLE_PROC_FUNCTIONS, battle->setup);
        running = PROCMGR_PROC_ENDED;
        *state = BATTLE_WAIT_PROC;
        break;
    case BATTLE_WAIT_PROC:
        if (running == PROCMGR_RUNNING) {
            break;
        }
        *state = BATTLE_ADVANCE_TO_RESULT_SYNC;
        break;
    case BATTLE_ADVANCE_TO_RESULT_SYNC:
        *state = BATTLE_START_RESULT_SYNC;
        break;
    case BATTLE_START_RESULT_SYNC:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xd2, 0x24);
        work->timer = 0;
        *state = BATTLE_WAIT_RESULT_SYNC;
        break;
    case BATTLE_WAIT_RESULT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xd2, 0x24)) {
            NetCommand_RemoveTable(0x100);
            work->commandsSet = FALSE;
            GFL_OvlUnload(OVERLAY_ID(167));
            work->ov167Loaded = FALSE;
            *state = BATTLE_START_RESULT_ACK;
        }
        if (GFL_NetIsInitialized()) {
            if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC) {
                if (work->timer++ > 600) {
                    NetCommand_RemoveTable(0x100);
                    work->commandsSet = FALSE;
                    GFL_OvlUnload(OVERLAY_ID(167));
                    work->ov167Loaded = FALSE;
                    *state = BATTLE_START_RESULT_ACK;
                    work->timer = 0;
                }
            }
        }
        break;
    case BATTLE_START_RESULT_ACK:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xd3, 0x24);
        *state = BATTLE_WAIT_RESULT_ACK;
        work->timer = 0;
        break;
    case BATTLE_WAIT_RESULT_ACK:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xd3, 0x24)) {
            *state = BATTLE_START_RESULT_DEMO;
        }
        if (GFL_NetIsInitialized()) {
            if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC) {
                if (work->timer++ > 600) {
                    *state = BATTLE_START_RESULT_DEMO;
                    work->timer = 0;
                }
            }
        }
        break;
    case BATTLE_START_RESULT_DEMO:
        queue = TRUE;
        if (battle->setup->fieldSituation.multiMode == BATTLE_MULTI_MODE_NONE) {
            battle->players->base.demoType = COMM_BATTLE_DEMO_TYPE_SINGLE_END;
        } else {
            battle->players->base.demoType = COMM_BATTLE_DEMO_TYPE_MULTI_END;
        }
        switch (battle->setup->result) {
        case BATTLE_RESULT_VICTORY:
        case BATTLE_RESULT_FLEE_FOE:
            battle->players->base.result = COMM_BATTLE_DEMO_RESULT_WINDOW;
            break;
        case BATTLE_RESULT_DEFEAT:
        case BATTLE_RESULT_FLEE:
            battle->players->base.result = COMM_BATTLE_DEMO_RESULT_LOSE;
            break;
        case BATTLE_RESULT_DRAW:
            battle->players->base.result = COMM_BATTLE_DEMO_RESULT_DRAW;
            break;
        case BATTLE_RESULT_6:
            work->timer = 0;
            queue = FALSE;
            *state = BATTLE_WAIT_ERROR;
            break;
        default:
            battle->players->base.result = COMM_BATTLE_DEMO_RESULT_DRAW;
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
                    battle->players->base.players[first + (i >> 1)].order[j] = battle->setup->monStatus[source][j];
                }
            } else {
                if (client & 1) {
                    source = i & 2;
                } else {
                    source = (i & 2) + 1;
                }
                for (j = 0; j < 6; j++) {
                    battle->players->base.players[second + (i >> 1)].order[j] = battle->setup->monStatus[source][j];
                }
            }
        }
        if (queue) {
            QueueGameProc(work->manager, OVERLAY_ID(305), &CommBattleDemoProc, battle->players);
            running = PROCMGR_PROC_ENDED;
            *state = BATTLE_WAIT_RESULT_DEMO;
        }
        break;
    case BATTLE_WAIT_RESULT_DEMO:
        if (running == PROCMGR_RUNNING) {
            break;
        }
        *state = BATTLE_END;
        break;
    case 13:
        break;
    case BATTLE_END:
        return TRUE;
    case BATTLE_WAIT_ERROR:
        if (work->timer++ > 1800) {
            GFL_NetErrorMarkShown();
            battle->result = WIFIBATTLEMATCH_BATTLE_RESULT_ERROR;
            return TRUE;
        }
        break;
    }
    if (GFL_NetIsInitialized() && running != PROCMGR_RUNNING) {
        if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC) {
            if (GFL_NetErrorCheck()) {
                GFL_NetErrorMarkShown();
                battle->result = WIFIBATTLEMATCH_BATTLE_RESULT_IRC_ERROR;
                return TRUE;
            }
        } else {
            switch (DWCWrapperCommon_CheckError(TRUE, TRUE)) {
            case DWC_WRAPPER_RESULT_OK:
                break;
            case DWC_WRAPPER_RESULT_DISCONNECTED:
            case DWC_WRAPPER_RESULT_FAILED:
            case DWC_WRAPPER_RESULT_NET_ERROR:
            default:
                battle->result = WIFIBATTLEMATCH_BATTLE_RESULT_ERROR;
                return TRUE;
            case DWC_WRAPPER_RESULT_TIMEOUT:
                battle->result = WIFIBATTLEMATCH_BATTLE_RESULT_WIFI_TIMEOUT;
                return TRUE;
            }
        }
    }
    return FALSE;
}
