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
static BOOL SpinTradeSequence_StartReceipt(SpinTradeCallWork *wk);
static PokemonListParam *SpinTrade_CreatePokemonListParam(SpinTradeCallWork *wk, u32 mode, u32 index);
static BOOL SpinTradeSequence_WaitReceipt(SpinTradeCallWork *wk);
static BOOL SpinTradeSequence_WaitPokemonList(SpinTradeCallWork *wk);
static BOOL SpinTradeSequence_WaitPokemonStatus(SpinTradeCallWork *wk);
static BOOL SpinTradeSequence_WaitMain(SpinTradeCallWork *wk);
static BOOL SpinTradeSequence_End(SpinTradeCallWork *wk);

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

static BOOL (*const sSpinTradeSequenceFuncs[])(SpinTradeCallWork *wk) = {
    SpinTradeSequence_StartReceipt,      SpinTradeSequence_WaitReceipt, SpinTradeSequence_WaitPokemonList,
    SpinTradeSequence_WaitPokemonStatus, SpinTradeSequence_WaitMain,    SpinTradeSequence_End,
};

const GameProcFunctions SPIN_TRADE_PROC_FUNCTIONS = {
    SpinTradeProc_Init,
    SpinTradeProc_Main,
    SpinTradeProc_Exit,
};

static BOOL SpinTradeProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    SpinTradeParam *g2param = param;
    SpinTradeCallWork *wk;

    wk = GFL_ProcInitSubsystem(proc, sizeof(SpinTradeCallWork), HEAPID_GAMEEVENT);
    MI_CpuFill8(wk, 0, sizeof(SpinTradeCallWork));
    wk->gameData = g2param->gameData;
    wk->param = g2param;
    wk->procManager = CreateGameProcManager(HEAPID_USER);
    return TRUE;
}

static BOOL SpinTradeProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    SpinTradeCallWork *wk = work;

    switch (GFL_ProcManagerUpdate(wk->procManager)) {
    case PROCMGR_DONE:
        if (sSpinTradeSequenceFuncs[wk->seq](wk) == TRUE) {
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

static BOOL SpinTradeProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    SpinTradeCallWork *wk = work;

    FreeGameProcManager(wk->procManager);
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

static BOOL SpinTradeSequence_StartReceipt(SpinTradeCallWork *wk) {
    wk->g2p = SpinTradeProcWork_Create(wk->param, HEAPID_GAMEEVENT);
    wk->seq = SPIN_TRADE_SEQUENCE_WAIT_RECEIPT;
    QueueGameProc(wk->procManager, OVERLAY_NONE, &sReceiptProcFunctions, wk->g2p);
    return FALSE;
}

static PokemonListParam *SpinTrade_CreatePokemonListParam(SpinTradeCallWork *wk, u32 mode, u32 index) {
    PokemonListParam *pokemonList;
    int i;

    pokemonList = PokemonListParam_Create(wk->gameData, mode, GameData_GetParty(wk->gameData), HEAPID_GAMEEVENT);
    pokemonList->index = index;
    for (i = 0; i < PokemonParty_GetPkmCount(pokemonList->party); i++) {
        PokemonParty_GetPkm(pokemonList->party, i);
    }
    return pokemonList;
}

static BOOL SpinTradeSequence_WaitReceipt(SpinTradeCallWork *wk) {
    if (!SpinTradeProcWork_IsReceiptDone(wk->g2p)) {
        wk->seq = SPIN_TRADE_SEQUENCE_END;
    } else {
        GflNet_SetAutoExit(TRUE);
        wk->pokemonList = SpinTrade_CreatePokemonListParam(wk, SPIN_TRADE_PARTY_LIST_MODE, 0);
        QueueGameProc(wk->procManager, OVERLAY_ID(165), &PARTY_LIST_PROC_FUNCTIONS, wk->pokemonList);
        wk->g2p->state = SPIN_TRADE_PROC_STATE_POKEMON_LIST;
        wk->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_LIST;
    }
    return FALSE;
}

static BOOL SpinTradeSequence_WaitPokemonList(SpinTradeCallWork *wk) {
    u32 result = wk->pokemonList->result;
    u32 index = wk->pokemonList->index;

    GFL_HeapFree(wk->pokemonList);
    if (result == PARTY_LIST_RESULT_SUMMARY) {
        PokeDexSave *pokedex;
        PokeParty *party;

        GetGameDataPlayerInfo(wk->gameData);
        pokedex = GameData_GetPokedex(wk->gameData);
        wk->pokemonStatus = GFL_HeapAllocate(HEAPID_GAMEEVENT, sizeof(PokemonStatusParam), FALSE, "guru2.c", 0x147);
        MI_CpuFill8(wk->pokemonStatus, 0, sizeof(PokemonStatusParam));
        party = GameData_GetParty(wk->gameData);
        wk->pokemonStatus->party = party;
        wk->pokemonStatus->gameData = wk->gameData;
        wk->pokemonStatus->dataType = PSTATUS_DATA_PARTY;
        wk->pokemonStatus->partyCount = PokemonParty_GetPkmCount(party);
        wk->pokemonStatus->partyIndex = 0;
        wk->pokemonStatus->mode = PSTATUS_MODE_1;
        wk->pokemonStatus->move = 0;
        wk->pokemonStatus->page = PSTATUS_PAGE_INFO;
        wk->pokemonStatus->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
        wk->partyIndex = index;
        wk->pokemonStatus->partyIndex = index;
        QueueGameProc(wk->procManager, OVERLAY_ID(207), &PSTATUS_PROC_FUNCTIONS, wk->pokemonStatus);
        wk->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_STATUS;
    } else {
        wk->g2p->partyIndex = index;
        QueueGameProc(wk->procManager, OVERLAY_NONE, &sMainProcFunctions, wk->g2p);
        wk->g2p->state = SPIN_TRADE_PROC_STATE_MAIN;
        wk->seq = SPIN_TRADE_SEQUENCE_WAIT_MAIN;
    }
    return FALSE;
}

static BOOL SpinTradeSequence_WaitPokemonStatus(SpinTradeCallWork *wk) {
    u8 index = wk->pokemonStatus->partyIndex;

    GFL_HeapFree(wk->pokemonStatus);
    wk->pokemonList = SpinTrade_CreatePokemonListParam(wk, SPIN_TRADE_PARTY_LIST_MODE, index);
    QueueGameProc(wk->procManager, OVERLAY_ID(165), &PARTY_LIST_PROC_FUNCTIONS, wk->pokemonList);
    wk->seq = SPIN_TRADE_SEQUENCE_WAIT_POKEMON_LIST;
    return FALSE;
}

static BOOL SpinTradeSequence_WaitMain(SpinTradeCallWork *wk) {
    wk->seq = SPIN_TRADE_SEQUENCE_END;
    return FALSE;
}

static BOOL SpinTradeSequence_End(SpinTradeCallWork *wk) {
    SpinTradeProcWork_Free(wk->g2p);
    return TRUE;
}
