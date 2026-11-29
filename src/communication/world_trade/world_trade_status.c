// The ROM names this file worldtrade_status.c.
#include "types.h"
#include "app/pokemon_status/pokemon_status.h"
#include "communication/world_trade/world_trade_local.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "system/game/game_system.h"

// The Global Trade Station's summary screen of a Pokémon in the boxes, which runs overlay 207's summary. The names
// are ours, guessed

int WorldTrade_Status_Init(WorldTradeWork *wk, int seq) {
    PokemonStatusParam *status;

    WorldTrade_ExitGraphics(wk);
    wk->subProcParam =
        GFL_HeapAllocate(HEAPID_WORLDTRADE, sizeof(PokemonStatusParam), FALSE, "worldtrade_status.c", 76);
    MI_CpuFill8(wk->subProcParam, 0, sizeof(PokemonStatusParam));
    status = wk->subProcParam;
    status->trainerData = wk->param->config;
    status->gameData = GSYS_GetGameData(wk->param->gsys);
    if (WorldTrade_GetPPorPPP(wk->boxTrayNumber)) {
        status->partyCount = WorldTrade_GetBoxPokemonNumber(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber);
    } else {
        status->partyCount = 30;
    }
    status->partyIndex = wk->boxCursorPosition;
    status->mode = PSTATUS_MODE_1;
    status->move = 0;
    status->page = PSTATUS_PAGE_INFO;
    status->isNationalDex = wk->param->isNationalDex;
    status->fromFieldMenu = FALSE;
    if (WorldTrade_GetPPorPPP(wk->boxTrayNumber)) {
        status->party = wk->param->myparty;
        status->dataType = PSTATUS_DATA_PARTY;
    } else {
        status->party =
            (PokeParty *)WorldTrade_GetPokemonPtr(wk->param->myparty, wk->param->mybox, wk->boxTrayNumber, 0);
        status->dataType = PSTATUS_DATA_BOX;
    }
    QueueGameProc(wk->procManager, OVERLAY_PSTATUS, &PSTATUS_PROC_FUNCTIONS, status);
    wk->subprocFlag = 1;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Status_Main(WorldTradeWork *wk, int seq) {
    int ret = WT_SEQUENCE_MAIN;

    if (!wk->procResult) {
        WorldTrade_SubProcessChange(wk, WORLDTRADE_MYBOX, wk->subProcessMode);
        ret = WT_SEQUENCE_FADEOUT;
    }
    return ret;
}

int WorldTrade_Status_End(WorldTradeWork *wk, int seq) {
    wk->boxCursorPosition = ((PokemonStatusParam *)wk->subProcParam)->partyIndex;
    GFL_HeapFree(wk->subProcParam);
    WorldTrade_InitGraphics(wk);
    WorldTrade_SubProcessUpdate(wk);
    return WT_SEQUENCE_INIT;
}
