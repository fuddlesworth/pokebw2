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

int WorldTrade_Status_Init(WorldTradeWork *work, int seq) {
    PokemonStatusParam *status;

    WorldTrade_ExitGraphics(work);
    work->subProcParam =
        GFL_HeapAllocate(HEAPID_WORLD_TRADE, sizeof(PokemonStatusParam), FALSE, "worldtrade_status.c", 76);
    MI_CpuFill8(work->subProcParam, 0, sizeof(PokemonStatusParam));
    status = work->subProcParam;
    status->trainerData = work->param->config;
    status->gameData = GSYS_GetGameData(work->param->gsys);
    if (WorldTrade_GetPPorPPP(work->boxTrayNumber)) {
        status->partyCount =
            WorldTrade_GetBoxPokemonNumber(work->param->myParty, work->param->myBox, work->boxTrayNumber);
    } else {
        status->partyCount = 30;
    }
    status->partyIndex = work->boxCursorPosition;
    status->mode = PSTATUS_MODE_1;
    status->move = 0;
    status->page = PSTATUS_PAGE_INFO;
    status->isNationalDex = work->param->isNationalDex;
    status->fromFieldMenu = FALSE;
    if (WorldTrade_GetPPorPPP(work->boxTrayNumber)) {
        status->party = work->param->myParty;
        status->dataType = PSTATUS_DATA_PARTY;
    } else {
        status->party =
            (PokemonParty *)WorldTrade_GetPokemonPtr(work->param->myParty, work->param->myBox, work->boxTrayNumber, 0);
        status->dataType = PSTATUS_DATA_BOX;
    }
    QueueGameProc(work->procManager, OVERLAY_PSTATUS, &PSTATUS_PROC_FUNCTIONS, status);
    work->subprocFlag = 1;
    return WT_SEQUENCE_FADEIN;
}

int WorldTrade_Status_Main(WorldTradeWork *work, int seq) {
    int ret = WT_SEQUENCE_MAIN;

    if (!work->procResult) {
        WorldTrade_SubProcessChange(work, WORLD_TRADE_MY_BOX, work->subProcessMode);
        ret = WT_SEQUENCE_FADEOUT;
    }
    return ret;
}

int WorldTrade_Status_End(WorldTradeWork *work, int seq) {
    work->boxCursorPosition = ((PokemonStatusParam *)work->subProcParam)->partyIndex;
    GFL_HeapFree(work->subProcParam);
    WorldTrade_InitGraphics(work);
    WorldTrade_SubProcessUpdate(work);
    return WT_SEQUENCE_INIT;
}
