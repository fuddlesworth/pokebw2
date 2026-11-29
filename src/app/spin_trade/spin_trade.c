// The ROM names this file guru2.c.
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "app/spin_trade/spin_trade.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"

// spin_trade.c, which the ROM names: the proc of the Union Room's Spin Trade. It runs the receipt screen, where the
// group gathers, the party list on which each member picks an Egg, and the main screen with the disc. Names are ours

typedef struct SpinTradeCallWork SpinTradeCallWork;

struct SpinTradeCallWork {
    int seq;
    int partyIndex;
    SpinTradeParam *param;
    SpinTradeProcWork *g2p;
    GameData *gameData;
    u32 padding14;
    PokemonListParam *pokemonList;
    PokemonStatusParam *pokemonStatus;
    GameProcManager *procManager;
};

enum {
    SPIN_TRADE_SEQUENCE_START_RECEIPT,
    SPIN_TRADE_SEQUENCE_WAIT_RECEIPT,
    SPIN_TRADE_SEQUENCE_WAIT_POKEMON_LIST,
    SPIN_TRADE_SEQUENCE_WAIT_POKEMON_STATUS,
    SPIN_TRADE_SEQUENCE_WAIT_MAIN,
    SPIN_TRADE_SEQUENCE_END,
};

// The party list's mode for picking an Egg
#define SPIN_TRADE_PARTY_LIST_MODE 0x15

static BOOL SpinTradeProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL SpinTradeProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL SpinTradeProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static SpinTradeProcWork *SpinTradeProcWork_Create(SpinTradeParam *param, u32 heapId);
static void SpinTradeProcWork_Free(SpinTradeProcWork *g2p);
static BOOL SpinTradeProcWork_IsReceiptDone(SpinTradeProcWork *g2p);
static BOOL SpinTradeSequence_StartReceipt(SpinTradeCallWork *work);
static PokemonListParam *SpinTrade_CreatePokemonListParam(SpinTradeCallWork *work, u32 mode, u32 index);
static BOOL SpinTradeSequence_WaitReceipt(SpinTradeCallWork *work);
static BOOL SpinTradeSequence_WaitPokemonList(SpinTradeCallWork *work);
static BOOL SpinTradeSequence_WaitPokemonStatus(SpinTradeCallWork *work);
static BOOL SpinTradeSequence_WaitMain(SpinTradeCallWork *work);
static BOOL SpinTradeSequence_End(SpinTradeCallWork *work);

static const GameProcFunctions sMainProcFunctions = {
    SpinTradeMain_Init,
    SpinTradeMain_Main,
    SpinTradeMain_Exit,
};

static const GameProcFunctions sReceiptProcFunctions = {
    SpinTradeReceipt_Init,
    SpinTradeReceipt_Main,
    SpinTradeReceipt_Exit,
};

static BOOL (*const sSpinTradeSequenceFuncs[])(SpinTradeCallWork *work) = {
    SpinTradeSequence_StartReceipt,      SpinTradeSequence_WaitReceipt, SpinTradeSequence_WaitPokemonList,
    SpinTradeSequence_WaitPokemonStatus, SpinTradeSequence_WaitMain,    SpinTradeSequence_End,
};

const GameProcFunctions SPIN_TRADE_PROC_FUNCTIONS = {
    SpinTradeProc_Init,
    SpinTradeProc_Main,
    SpinTradeProc_Exit,
};

static BOOL SpinTradeProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeParam *g2param = param;
    SpinTradeCallWork *work;

    work = GFL_ProcInitSubsystem(proc, sizeof(SpinTradeCallWork), HEAPID_GAME_EVENT);
    MI_CpuFill8(work, 0, sizeof(SpinTradeCallWork));
    work->gameData = g2param->gameData;
    work->param = g2param;
    work->procManager = CreateGameProcManager(HEAPID_USER);
    return TRUE;
}

static BOOL SpinTradeProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeCallWork *work = data;

    switch (GFL_ProcManagerUpdate(work->procManager)) {
    case PROCMGR_DONE:
        if (sSpinTradeSequenceFuncs[work->seq](work) == TRUE) {
            return TRUE;
        }
        break;
    case PROCMGR_RUNNING:
        break;
    case PROCMGR_PROC_ENDED:
        break;
    }
    return FALSE;
}

static BOOL SpinTradeProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    SpinTradeCallWork *work = data;

    FreeGameProcManager(work->procManager);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static SpinTradeProcWork *SpinTradeProcWork_Create(SpinTradeParam *param, u32 heapId) {
    SpinTradeProcWork *g2p;

    g2p = GFL_HeapAllocate(heapId, sizeof(SpinTradeProcWork), FALSE, "guru2.c", 0xab);
    MI_CpuFill8(g2p, 0, sizeof(SpinTradeProcWork));
    g2p->param = param;
    g2p->g2c = SpinTradeComm_Create(g2p, heapId);
    return g2p;
}

static void SpinTradeProcWork_Free(SpinTradeProcWork *g2p) {
    SpinTradeComm_End(g2p->g2c);
    SpinTradeComm_Free(g2p->g2c);
    GFL_HeapFree(g2p);
}

static BOOL SpinTradeProcWork_IsReceiptDone(SpinTradeProcWork *g2p) {
    return g2p->receiptDone;
}

static BOOL SpinTradeSequence_StartReceipt(SpinTradeCallWork *work) {
    work->g2p = SpinTradeProcWork_Create(work->param, HEAPID_GAME_EVENT);
    work->seq = SPIN_TRADE_SEQUENCE_WAIT_RECEIPT;
    QueueGameProc(work->procManager, OVERLAY_NONE, &sReceiptProcFunctions, work->g2p);
    return FALSE;
}

static PokemonListParam *SpinTrade_CreatePokemonListParam(SpinTradeCallWork *work, u32 mode, u32 index) {
    PokemonListParam *pokemonList;
    int i;

    pokemonList = PokemonListParam_Create(work->gameData, mode, GameData_GetParty(work->gameData), HEAPID_GAME_EVENT);
    pokemonList->index = index;
    for (i = 0; i < PokemonParty_GetPkmCount(pokemonList->party); i++) {
        PokemonParty_GetPkm(pokemonList->party, i);
    }
    return pokemonList;
}

static BOOL SpinTradeSequence_WaitReceipt(SpinTradeCallWork *work) {
    if (!SpinTradeProcWork_IsReceiptDone(work->g2p)) {
        work->seq = SPIN_TRADE_SEQUENCE_END;
    } else {
        GflNet_SetAutoExit(TRUE);
        work->pokemonList = SpinTrade_CreatePokemonListParam(work, SPIN_TRADE_PARTY_LIST_MODE, 0);
        QueueGameProc(work->procManager, OVERLAY_ID(165), &PARTY_LIST_PROC_FUNCTIONS, work->pokemonList);
        work->g2p->state = SPIN_TRADE_PROC_STATE_POKEMON_LIST;
        work->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_LIST;
    }
    return FALSE;
}

static BOOL SpinTradeSequence_WaitPokemonList(SpinTradeCallWork *work) {
    u32 result = work->pokemonList->result;
    u32 index = work->pokemonList->index;

    GFL_HeapFree(work->pokemonList);
    if (result == PARTY_LIST_RESULT_SUMMARY) {
        PokemonDexSave *pokedex;
        PokemonParty *party;

        GetGameDataPlayerInfo(work->gameData);
        pokedex = GameData_GetPokedex(work->gameData);
        work->pokemonStatus = GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(PokemonStatusParam), FALSE, "guru2.c", 0x147);
        MI_CpuFill8(work->pokemonStatus, 0, sizeof(PokemonStatusParam));
        party = GameData_GetParty(work->gameData);
        work->pokemonStatus->party = party;
        work->pokemonStatus->gameData = work->gameData;
        work->pokemonStatus->dataType = PSTATUS_DATA_PARTY;
        work->pokemonStatus->partyCount = PokemonParty_GetPkmCount(party);
        work->pokemonStatus->partyIndex = 0;
        work->pokemonStatus->mode = PSTATUS_MODE_1;
        work->pokemonStatus->move = 0;
        work->pokemonStatus->page = PSTATUS_PAGE_INFO;
        work->pokemonStatus->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
        work->partyIndex = index;
        work->pokemonStatus->partyIndex = index;
        QueueGameProc(work->procManager, OVERLAY_ID(207), &PSTATUS_PROC_FUNCTIONS, work->pokemonStatus);
        work->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_STATUS;
    } else {
        work->g2p->partyIndex = index;
        QueueGameProc(work->procManager, OVERLAY_NONE, &sMainProcFunctions, work->g2p);
        work->g2p->state = SPIN_TRADE_PROC_STATE_MAIN;
        work->seq = SPIN_TRADE_SEQUENCE_WAIT_MAIN;
    }
    return FALSE;
}

static BOOL SpinTradeSequence_WaitPokemonStatus(SpinTradeCallWork *work) {
    u8 index = work->pokemonStatus->partyIndex;

    GFL_HeapFree(work->pokemonStatus);
    work->pokemonList = SpinTrade_CreatePokemonListParam(work, SPIN_TRADE_PARTY_LIST_MODE, index);
    QueueGameProc(work->procManager, OVERLAY_ID(165), &PARTY_LIST_PROC_FUNCTIONS, work->pokemonList);
    work->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_LIST;
    return FALSE;
}

static BOOL SpinTradeSequence_WaitMain(SpinTradeCallWork *work) {
    work->seq = SPIN_TRADE_SEQUENCE_END;
    return FALSE;
}

static BOOL SpinTradeSequence_End(SpinTradeCallWork *work) {
    SpinTradeProcWork_Free(work->g2p);
    return TRUE;
}
