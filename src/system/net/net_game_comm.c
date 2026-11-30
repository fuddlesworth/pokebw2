// The ROM names this file game_comm.c.
#include "types.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_main.h"
#include "field/beacon/beacon_game_beacon_search.h"
#include "field/map/map.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/text/text_string_buffer.h"
#include "musical/musical_event.h"
#include "system/game/game_data.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"

// The game's communication system: one at a time, it boots a communication (a GameCommNumber), runs its callbacks
// through a sequence of states, and ends it on request. It also logs the last players met over a communication

enum {
    GAME_COMM_SEQUENCE_INIT,
    GAME_COMM_SEQUENCE_INIT_WAIT,
    GAME_COMM_SEQUENCE_MAIN,
    GAME_COMM_SEQUENCE_EXIT,
    GAME_COMM_SEQUENCE_EXIT_WAIT,
    GAME_COMM_SEQUENCE_END,
};

typedef struct {
    // Set to 0 at each change of seq; the callbacks get it as their sequence
    u32 subSequence;
    u8 seq;
    u8 changed;
} GameCommSequence;

// A player met over a communication
typedef struct {
    u16 beaconType;
    u8 netId;
    u8 valid : 1;
    u8 gender1 : 1;
    u8 gender2 : 1;
    StringBuf *name1;
    StringBuf *name2;
} GameCommLogEntry;

// A ring of the last players met
typedef struct {
    GameCommLogEntry entries[GAME_COMM_LOG_COUNT];
    u8 start;
    u8 end;
} GameCommLog;

struct GameCommSystem {
    GameData *gameData;
    // An exit requested while booting
    u8 exitRequest : 1;
    u8 exitRequestAgain : 1;
    // Set while the research graph (research_graph.c) is shown, and while a Funfest mission runs
    u8 inResearchGraph : 1;
    u8 inFunfestMission : 1;
    u8 commNumber;
    u8 lastCommNumber;
    u32 counter;
    GameCommSequence seq;
    void *param;
    void *work;
    void *exitCallbackArg;
    GameCommExitCallback exitCallback;
    u8 unk24[0x18];
    GameCommLog log;
};

// A communication's callbacks. param is what it was booted with, and work is what init returned
typedef struct {
    void *(*init)(u32 *seq, void *param);
    BOOL (*initWait)(u32 *seq, void *param, void *work);
    void (*main)(u32 *seq, void *param, void *work);
    BOOL (*exit)(u32 *seq, void *param, void *work);
    BOOL (*exitWait)(u32 *seq, void *param, void *work);
    void (*fieldCreate)(void *param, void *work, Field *field);
    void (*fieldDelete)(void *param, void *work, Field *field);
} GameCommFuncs;

static void GameCommSystem_ExitRequestCallback(GameCommSystem *comm, GameCommExitCallback callback, void *callbackArg);
static void GameComm_SetSequence(GameCommSequence *seq, u8 next);
static void GameCommSystem_ClearUnk24(GameCommSystem *comm);
static void GameCommSystem_LogPlayers(GameCommSystem *comm, u32 netId1, u32 netId2, u32 beaconType);

static const GameCommFuncs sGameCommFuncs[GAME_COMM_NO_COUNT] = {
    [GAME_COMM_NO_NULL] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    [GAME_COMM_NO_BEACON_SEARCH] = {
        GameBeaconSearch_Init,
        GameBeaconSearch_InitWait,
        GameBeaconSearch_Main,
        GameBeaconSearch_Exit,
        GameBeaconSearch_ExitWait,
        NULL,
        NULL,
    },
    [GAME_COMM_NO_INTRUDE] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL },
    [GAME_COMM_NO_UNION] = {
        UnionComm_Init,
        UnionComm_InitWait,
        UnionComm_Main,
        UnionComm_Exit,
        UnionComm_ExitWait,
        UnionMain_OnFieldIn,
        UnionMain_OnFieldOut,
    },
    [GAME_COMM_NO_MUSICAL] = {
        MusicalComm_Init,
        NULL,
        MusicalComm_Update,
        MusicalComm_Exit,
        MusicalComm_ExitWait,
        NULL,
        NULL,
    },
    [GAME_COMM_NO_BEACON_SEARCH_UNUSED] = {
        GameBeaconSearch_Init,
        GameBeaconSearch_InitWait,
        GameBeaconSearch_Main,
        GameBeaconSearch_Exit,
        GameBeaconSearch_ExitWait,
        NULL,
        NULL,
    },
};

GameCommSystem *GameCommSystem_Create(HeapID heapId, GameData *gameData) {
    GameCommSystem *comm = GFL_HeapAllocate(heapId, sizeof(GameCommSystem), TRUE, "game_comm.c", 236);
    int i;
    PlayerInfo *info;
    GameCommLog *log;
    GameCommLogEntry *entry;

    comm->gameData = gameData;
    info = GetGameDataPlayerInfo(gameData);
    log = &comm->log;
    for (i = 0; i < GAME_COMM_LOG_COUNT; i++) {
        entry = &log->entries[i];
        entry->name1 = GFL_StringBufCreate(8, heapId);
        entry->name2 = GFL_StringBufCreate(8, heapId);
        textCopy(info->name, entry->name1);
        textCopy(info->name, entry->name2);
    }
    return comm;
}

void FreeGameComm(GameCommSystem *comm) {
    int i;
    GameCommLog *log = &comm->log;
    GameCommLogEntry *entry;

    for (i = 0; i < GAME_COMM_LOG_COUNT; i++) {
        entry = &log->entries[i];
        GFL_StringBufFree(entry->name1);
        GFL_StringBufFree(entry->name2);
    }
    GFL_HeapFree(comm);
}

void GameCommSystem_Main(GameCommSystem *comm) {
    GameCommSequence *seq;
    const GameCommFuncs *funcs;
    GameCommExitCallback callback;
    void *callbackArg;
    BOOL exitRequestAgain;

    if (comm == NULL || comm->commNumber == GAME_COMM_NO_NULL) {
        return;
    }
    seq = &comm->seq;
    funcs = &sGameCommFuncs[comm->commNumber];
    if (seq->changed == TRUE) {
        seq->subSequence = 0;
        seq->changed = FALSE;
    }
    switch (seq->seq) {
    case GAME_COMM_SEQUENCE_INIT:
        if (funcs->init != NULL) {
            comm->work = funcs->init(&seq->subSequence, comm->param);
        }
        comm->lastCommNumber = comm->commNumber;
        comm->counter = 0;
        GameComm_SetSequence(seq, GAME_COMM_SEQUENCE_INIT_WAIT);
        break;
    case GAME_COMM_SEQUENCE_INIT_WAIT:
        if (funcs->initWait == NULL || funcs->initWait(&seq->subSequence, comm->param, comm->work) == TRUE) {
            GameComm_SetSequence(seq, GAME_COMM_SEQUENCE_MAIN);
        }
        break;
    case GAME_COMM_SEQUENCE_MAIN:
        if (comm->exitRequest == TRUE) {
            comm->exitRequest = FALSE;
            GameComm_SetSequence(&comm->seq, GAME_COMM_SEQUENCE_EXIT);
        } else {
            funcs->main(&seq->subSequence, comm->param, comm->work);
        }
        break;
    case GAME_COMM_SEQUENCE_EXIT:
        if (funcs->exit != NULL) {
            if (funcs->exit(&seq->subSequence, comm->param, comm->work) == TRUE) {
                GameComm_SetSequence(seq, GAME_COMM_SEQUENCE_EXIT_WAIT);
            }
        } else {
            GameComm_SetSequence(seq, GAME_COMM_SEQUENCE_EXIT_WAIT);
        }
        break;
    case GAME_COMM_SEQUENCE_EXIT_WAIT:
        if (funcs->exitWait != NULL && funcs->exitWait(&seq->subSequence, comm->param, comm->work) != TRUE) {
            break;
        }
        GameComm_SetSequence(seq, GAME_COMM_SEQUENCE_END);
        // fallthrough
    case GAME_COMM_SEQUENCE_END:
        comm->work = NULL;
        comm->commNumber = GAME_COMM_NO_NULL;
        callback = comm->exitCallback;
        callbackArg = comm->exitCallbackArg;
        exitRequestAgain = comm->exitRequestAgain;
        comm->exitCallback = NULL;
        comm->exitCallbackArg = NULL;
        comm->exitRequestAgain = FALSE;
        if (callback != NULL) {
            callback(callbackArg, exitRequestAgain);
        }
        break;
    }
}

void GameCommSystem_FieldCreate(GameCommSystem *comm, Field *field) {
    void (*fieldCreate)(void *param, void *work, Field *field);

    if (comm->seq.seq != GAME_COMM_SEQUENCE_END) {
        fieldCreate = sGameCommFuncs[comm->commNumber].fieldCreate;
        if (fieldCreate != NULL) {
            fieldCreate(comm->param, comm->work, field);
        }
    }
}

void GameCommSystem_FieldDelete(GameCommSystem *comm, Field *field) {
    void (*fieldDelete)(void *param, void *work, Field *field);

    if (comm->seq.seq != GAME_COMM_SEQUENCE_END) {
        fieldDelete = sGameCommFuncs[comm->commNumber].fieldDelete;
        if (fieldDelete != NULL) {
            fieldDelete(comm->param, comm->work, field);
        }
    }
}

void GameCommSystem_Boot(GameCommSystem *comm, u8 commNumber, void *param) {
    comm->param = param;
    comm->exitRequestAgain = FALSE;
    comm->commNumber = commNumber;
    comm->exitCallback = NULL;
    comm->exitCallbackArg = NULL;
    MI_CpuFill8(&comm->seq, 0, sizeof(GameCommSequence));
    GameCommSystem_ClearUnk24(comm);
}

void GameCommSystem_ExitRequest(GameCommSystem *comm) {
    GameCommSystem_ExitRequestCallback(comm, NULL, NULL);
}

static void GameCommSystem_ExitRequestCallback(GameCommSystem *comm, GameCommExitCallback callback, void *callbackArg) {
    if (comm->seq.seq == GAME_COMM_SEQUENCE_MAIN) {
        GameComm_SetSequence(&comm->seq, GAME_COMM_SEQUENCE_EXIT);
        comm->exitCallback = callback;
        comm->exitCallbackArg = callbackArg;
    } else if (comm->seq.seq < GAME_COMM_SEQUENCE_MAIN) {
        // Still booting: GameCommSystem_Main exits when it reaches GAME_COMM_SEQUENCE_MAIN
        comm->exitRequest = TRUE;
        comm->exitCallback = callback;
        comm->exitCallbackArg = callbackArg;
    } else {
        comm->exitRequestAgain = TRUE;
        if (comm->exitCallback == NULL) {
            comm->exitCallback = callback;
            comm->exitCallbackArg = callbackArg;
        }
    }
}

u8 GameCommSystem_BootCheck(GameCommSystem *comm) {
    if (comm->commNumber != GAME_COMM_NO_NULL) {
        return comm->commNumber;
    }
    return GAME_COMM_NO_NULL;
}

BOOL GameCommSystem_IsTransitioning(GameCommSystem *comm) {
    if (comm->commNumber != GAME_COMM_NO_NULL && comm->seq.seq != GAME_COMM_SEQUENCE_MAIN) {
        return TRUE;
    }
    return FALSE;
}

void *GameCommSystem_GetWork(GameCommSystem *comm) {
    return comm->work;
}

GameData *getBasePlayerBlk(GameCommSystem *comm) {
    return comm->gameData;
}

u8 GameCommSystem_GetLastCommNumber(GameCommSystem *comm) {
    return comm->lastCommNumber;
}

void GameCommSystem_ClearCounter(GameCommSystem *comm) {
    comm->counter = 0;
}

u32 GameCommSystem_GetCounter(GameCommSystem *comm) {
    return comm->counter;
}

static void GameComm_SetSequence(GameCommSequence *seq, u8 next) {
    seq->seq = next;
    seq->changed = TRUE;
}

void GameCommSystem_SetInResearchGraph(GameCommSystem *comm, BOOL flag) {
    comm->inResearchGraph = flag;
}

void GameCommSystem_SetInFunfestMission(GameCommSystem *comm, BOOL flag) {
    comm->inFunfestMission = flag;
}

BOOL GameCommSystem_IsInResearchGraphOrMission(GameCommSystem *comm) {
    if (comm->inResearchGraph || comm->inFunfestMission) {
        return TRUE;
    }
    return FALSE;
}

static void GameCommSystem_ClearUnk24(GameCommSystem *comm) {
    MI_CpuFill8(comm->unk24, 0, sizeof(comm->unk24));
}

static void GameCommSystem_LogPlayers(GameCommSystem *comm, u32 netId1, u32 netId2, u32 beaconType) {
    GameCommLog *log = &comm->log;
    PlayerInfo *info1;
    PlayerInfo *info2;
    GameCommLogEntry *entry;

    if (netId1 == GameData_GetNetID(comm->gameData)) {
        info1 = GetGameDataPlayerInfo(comm->gameData);
    } else {
        info1 = GameData_GetPlayerInfoByNetID(comm->gameData, netId1);
    }
    if (netId2 == GameData_GetNetID(comm->gameData)) {
        info2 = GetGameDataPlayerInfo(comm->gameData);
    } else {
        info2 = GameData_GetPlayerInfoByNetID(comm->gameData, netId2);
    }
    if (PlayerInfo_IsNameEmpty(info1) == TRUE || PlayerInfo_IsNameEmpty(info2) == TRUE) {
        return;
    }

    entry = &log->entries[log->end];
    if (entry->valid == TRUE) {
        // The log is full: the oldest entry is overwritten
        log->start++;
    }
    entry->netId = netId1;
    entry->beaconType = beaconType;
    entry->valid = TRUE;
    textCopy(info1->name, entry->name1);
    entry->gender1 = getTrainerGender(info1);
    textCopy(info2->name, entry->name2);
    entry->gender2 = getTrainerGender(info2);
    log->end++;
    if (log->end >= GAME_COMM_LOG_COUNT) {
        log->end = 0;
    }
    if (log->start >= GAME_COMM_LOG_COUNT) {
        log->start = 0;
    }
}

void GameCommSystem_LogPassPowerReceived(GameCommSystem *comm, u32 netId1, u32 netId2) {
    u16 beaconType = netId1 == netId2 ? 0x27 : 0x26;

    GameCommSystem_LogPlayers(comm, netId1, netId2, beaconType);
}

void GameCommSystem_LogMissionJoined(GameCommSystem *comm) {
    u32 netId = GameData_GetNetID(comm->gameData);

    GameCommSystem_LogPlayers(comm, netId, netId, 0x37);
}
