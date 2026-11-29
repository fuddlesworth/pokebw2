#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "wifi/battle_match/battle_match_live_battle_match_irc.h"
#include "wifi/battle_match/battle_match_net.h"
#include "wifi/battle_match/battle_match_sub_proc.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/net/net_sync.h"

#define HEAPID_WIFIBATTLEMATCH_SUBPROC 0x58

typedef struct {
    u32 state;
    PokeParty *party;
    PokemonListParam pokemonList;
    PokemonStatusParam status;
    // Frames counted toward the next second of the party list's time limit
    u8 frames;
    u32 lastVBlankCount;
    GameProcManager *procManager;
    WifiBattleMatchListParam param;
    HeapID heapId;
} WifiBattleMatchListWork;

typedef struct {
    // A WifiBattleMatchNet or a LiveBattleMatchIrc, by the mode
    void *link;
} WifiBattleMatchExchangeWork;

// The steps of WifiBattleMatchList_Main, and of the exchange of the teams over Wi-Fi and over infrared
enum {
    LIST_START_PARTY_LIST,
    LIST_WAIT_PARTY_LIST,
    LIST_PARTY_LIST_DONE,
    LIST_START_STATUS,
    LIST_WAIT_STATUS,
    LIST_STATUS_DONE,
};

enum {
    WIFI_TIMING1_SEND,
    WIFI_TIMING1_WAIT,
    WIFI_CREATE_LINK,
    WIFI_TIMING2_SEND,
    WIFI_TIMING2_WAIT,
    WIFI_SEND_PARTY,
    WIFI_TAKE_PARTY,
    WIFI_TIMING3_SEND,
    WIFI_TIMING3_WAIT,
    WIFI_DELETE_LINK,
    WIFI_TIMING4_SEND,
    WIFI_TIMING4_WAIT,
};

enum {
    IRC_START,
    IRC_TIMING_SEND,
    IRC_TIMING_WAIT,
    IRC_SEND_PARTY,
    IRC_TAKE_PARTY,
    IRC_DONE,
};

static BOOL WifiBattleMatchList_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchList_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchList_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WifiBattleMatchList_SetupPokemonList(WifiBattleMatchListParam *param, WifiBattleMatchListWork *wk,
                                                 PokemonListParam *pokemonList);
static void WifiBattleMatchList_SetupStatus(WifiBattleMatchListParam *param, WifiBattleMatchListWork *wk,
                                            PokemonStatusParam *status);
static BOOL WifiBattleMatchExchange_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchExchange_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchExchange_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WifiBattleMatchExchange_InitWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                             HeapID heapId);
static BOOL WifiBattleMatchExchange_MainWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                             u32 *state);
static void WifiBattleMatchExchange_ExitWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param);
static void WifiBattleMatchExchange_InitIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                            HeapID heapId);
static BOOL WifiBattleMatchExchange_MainIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                            u32 *state);
static void WifiBattleMatchExchange_ExitIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param);

const GameProcFunctions WIFIBATTLEMATCH_LIST_PROC_FUNCTIONS = {
    WifiBattleMatchList_Init,
    WifiBattleMatchList_Main,
    WifiBattleMatchList_Exit,
};

const GameProcFunctions WIFIBATTLEMATCH_EXCHANGE_PROC_FUNCTIONS = {
    WifiBattleMatchExchange_Init,
    WifiBattleMatchExchange_Main,
    WifiBattleMatchExchange_Exit,
};

static BOOL WifiBattleMatchList_Init(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *wk;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFIBATTLEMATCH_SUBPROC, 0x30000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchListWork), HEAPID_WIFIBATTLEMATCH_SUBPROC);
    MI_CpuFill8(wk, 0, sizeof(WifiBattleMatchListWork));
    wk->param = *list;
    wk->heapId = HEAPID_WIFIBATTLEMATCH_SUBPROC;
    wk->procManager = CreateGameProcManager(wk->heapId);
    wk->party = list->party;
    WifiBattleMatchList_SetupPokemonList(list, wk, &wk->pokemonList);
    WifiBattleMatchList_SetupStatus(list, wk, &wk->status);
    wk->frames = 0;
    wk->lastVBlankCount = OS_GetVBlankCount();
    wk->state = 0;
    list->result = WIFIBATTLEMATCH_LIST_RESULT_PICKED;
    return TRUE;
}

static BOOL WifiBattleMatchList_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *wk = work;
    u8 i;

    for (i = 0; i < 6; i++) {
        if (wk->pokemonList.picked[i] != 0) {
            PokemonParty_AddPkm(list->selected, PokemonParty_GetPkm(list->party, wk->pokemonList.picked[i] - 1));
        }
    }
    NetSync_Exit((NetSyncWork *)&wk->pokemonList);
    GFL_OvlUnload(OVERLAY_ID(164));
    FreeGameProcManager(wk->procManager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFIBATTLEMATCH_SUBPROC);
    return TRUE;
}

static BOOL WifiBattleMatchList_Main(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *wk = work;

    if (wk->pokemonList.timerEnabled == TRUE && wk->pokemonList.timeLeft != 0) {
        u32 vblankCount = OS_GetVBlankCount();
        wk->frames += (u8)(vblankCount - wk->lastVBlankCount);
        wk->lastVBlankCount = vblankCount;
        if (wk->frames > 60) {
            wk->pokemonList.timeLeft--;
            wk->frames -= 60;
        }
    }

    // A failed connection ends the screens
    if (GFL_NetIsInitialized()) {
        if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC) {
            if (GFL_NetErrCheck()) {
                GFL_NetErrMarkShown();
                list->result = WIFIBATTLEMATCH_LIST_RESULT_IRC_ERROR;
                wk->pokemonList.forceExit = 1;
                wk->status.forceExit = TRUE;
            }
        } else {
            switch (DWCRapCommon_CheckError(1, 1)) {
            case DWCRAP_RESULT_OK:
            case DWCRAP_RESULT_NET_ERROR:
                break;
            case DWCRAP_RESULT_TIMEOUT:
                list->result = WIFIBATTLEMATCH_LIST_RESULT_WIFI_TIMEOUT;
                wk->pokemonList.forceExit = 1;
                wk->status.forceExit = TRUE;
                break;
            case DWCRAP_RESULT_DISCONNECTED:
            case DWCRAP_RESULT_FAILED:
            default:
                list->result = WIFIBATTLEMATCH_LIST_RESULT_WIFI_ERROR;
                wk->pokemonList.forceExit = 1;
                wk->status.forceExit = TRUE;
                break;
            }
        }
    }

    switch (wk->state) {
    case LIST_START_PARTY_LIST:
        GFL_OvlLoad(OVERLAY_ID(165));
        QueueGameProc(wk->procManager, OVERLAY_NONE, &PARTY_LIST_PROC_FUNCTIONS, &wk->pokemonList);
        wk->state = LIST_WAIT_PARTY_LIST;
        break;
    case LIST_WAIT_PARTY_LIST:
        if (!GFL_ProcManagerUpdate(wk->procManager)) {
            wk->state = LIST_PARTY_LIST_DONE;
        }
        break;
    case LIST_PARTY_LIST_DONE:
        GFL_OvlUnload(OVERLAY_ID(165));
        if (wk->pokemonList.result == 1) {
            wk->status.partyIndex = wk->pokemonList.index;
            wk->state = LIST_START_STATUS;
        } else {
            return TRUE;
        }
        break;
    case LIST_START_STATUS:
        GFL_OvlLoad(OVERLAY_PSTATUS);
        QueueGameProc(wk->procManager, OVERLAY_NONE, &PSTATUS_PROC_FUNCTIONS, &wk->status);
        wk->state = LIST_WAIT_STATUS;
        break;
    case LIST_WAIT_STATUS:
        if (wk->pokemonList.timerEnabled == TRUE && wk->pokemonList.timeLeft == 0) {
            wk->status.forceExit = TRUE;
        }
        if (!GFL_ProcManagerUpdate(wk->procManager)) {
            wk->state = LIST_STATUS_DONE;
        }
        break;
    case LIST_STATUS_DONE:
        GFL_OvlUnload(OVERLAY_PSTATUS);
        if (!wk->pokemonList.forceExit) {
            wk->pokemonList.index = wk->status.partyIndex;
            wk->state = LIST_START_PARTY_LIST;
        } else {
            return TRUE;
        }
        break;
    }

    if (!wk->pokemonList.forceExit) {
        NetSync_Update((NetSyncWork *)&wk->pokemonList);
    }
    return FALSE;
}

static void WifiBattleMatchList_SetupPokemonList(WifiBattleMatchListParam *param, WifiBattleMatchListWork *wk,
                                                 PokemonListParam *pokemonList) {
    Regulation *regulation = param->regulation;
    u8 i;

    GameData_GetSaveControl(param->gameData);
    PokemonListParam_Setup(pokemonList, param->gameData, PARTY_LIST_MODE_NETWORK_TEAM, wk->party);
    pokemonList->regulation = regulation;
    switch (regulation->battleType) {
    case REGULATION_BATTLE_SINGLE:
        pokemonList->unk48 = 0;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case REGULATION_BATTLE_DOUBLE:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case REGULATION_BATTLE_TRIPLE:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case REGULATION_BATTLE_ROTATION:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case REGULATION_BATTLE_MULTI:
        pokemonList->unk48 = 2;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_THREE_TEAMS;
        break;
    }
    pokemonList->item = 0;
    pokemonList->move = 0;
    pokemonList->moveSlot = 0;
    pokemonList->index = 0;
    pokemonList->result = 0;
    for (i = 0; i < 6; i++) {
        pokemonList->picked[i] = 0;
    }
    pokemonList->unk64 = 0;
    pokemonList->learnIndex = 0;
    pokemonList->unk68 = 0;
    pokemonList->partners[1].party = param->otherParty;
    pokemonList->partners[1].name = param->otherName;
    pokemonList->partners[1].gender = param->otherGender;
    pokemonList->showPartners = regulation->showPartners;
    if (regulation->timeLimit != 0) {
        pokemonList->timerEnabled = TRUE;
        pokemonList->timeLeft = regulation->timeLimit;
    } else {
        pokemonList->timerEnabled = FALSE;
        pokemonList->timeLeft = 0;
    }
    GFL_OvlLoad(OVERLAY_ID(164));
    NetSync_Init((NetSyncWork *)pokemonList);
}

static void WifiBattleMatchList_SetupStatus(WifiBattleMatchListParam *param, WifiBattleMatchListWork *wk,
                                            PokemonStatusParam *status) {
    SaveControl *save = GameData_GetSaveControl(param->gameData);
    PokeDexSave *pokedex;

    GetGameDataPlayerInfo(param->gameData);
    pokedex = GameData_GetPokedex(param->gameData);
    status->party = wk->party;
    status->gameData = param->gameData;
    status->trainerData = getTrainerDataBlkAddress(save);
    status->dataType = PSTATUS_DATA_PARTY;
    status->mode = PSTATUS_MODE_1;
    status->partyCount = PokemonParty_GetPkmCount(wk->party);
    status->partyIndex = 0;
    status->page = PSTATUS_PAGE_INFO;
    status->slot = 0;
    status->result = 0;
    status->move = 0;
    status->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    status->fromFieldMenu = FALSE;
    status->forceExit = FALSE;
}

static BOOL WifiBattleMatchExchange_Init(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchExchangeParam *exchange = param;
    WifiBattleMatchExchangeWork *wk;
    HeapID heapId = HEAPID_WIFIBATTLEMATCH_SUBPROC;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFIBATTLEMATCH_SUBPROC, 0x10000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchExchangeWork), HEAPID_WIFIBATTLEMATCH_SUBPROC);
    MI_CpuFill8(wk, 0, sizeof(WifiBattleMatchExchangeWork));
    exchange->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_DONE;
    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        WifiBattleMatchExchange_InitWifi(wk, exchange, heapId);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        WifiBattleMatchExchange_InitIrc(wk, exchange, heapId);
        break;
    }
    return TRUE;
}

static BOOL WifiBattleMatchExchange_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchExchangeParam *exchange = param;

    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        WifiBattleMatchExchange_ExitWifi(work, exchange);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        WifiBattleMatchExchange_ExitIrc(work, exchange);
        break;
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFIBATTLEMATCH_SUBPROC);
    return TRUE;
}

static BOOL WifiBattleMatchExchange_Main(GameProc *proc, u32 *state, void *param, void *work) {
    WifiBattleMatchExchangeParam *exchange = param;
    BOOL done;

    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        done = WifiBattleMatchExchange_MainWifi(work, exchange, state);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        done = WifiBattleMatchExchange_MainIrc(work, exchange, state);
        break;
    }
    if (done) {
        return TRUE;
    }
    return FALSE;
}

static void WifiBattleMatchExchange_InitWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                             HeapID heapId) {
}

static BOOL WifiBattleMatchExchange_MainWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                             u32 *state) {
    if (GFL_NetIsInitialized()) {
        switch (DWCRapCommon_CheckError(1, 1)) {
        case DWCRAP_RESULT_OK:
            break;
        case DWCRAP_RESULT_DISCONNECTED:
        case DWCRAP_RESULT_TIMEOUT:
            param->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_DISCONNECTED_OR_TIMEOUT;
            return TRUE;
        case DWCRAP_RESULT_FAILED:
        case DWCRAP_RESULT_NET_ERROR:
        default:
            param->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_ERROR;
            return TRUE;
        }
    }

    switch (*state) {
    case WIFI_TIMING1_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x10, 0x24);
        (*state)++;
        break;
    case WIFI_TIMING1_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x10, 0x24)) {
            (*state)++;
        }
        break;
    case WIFI_CREATE_LINK:
        GFL_OvlLoad(OVERLAY_ID(139));
        GFL_OvlLoad(OVERLAY_ID(189));
        GFL_OvlLoad(OVERLAY_ID(260));
        wk->link = WifiBattleMatchNet_Create(param->netData, *param->gameData, 0, HEAPID_WIFIBATTLEMATCH_SUBPROC);
        (*state)++;
        break;
    case WIFI_TIMING2_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 0x24);
        (*state)++;
        break;
    case WIFI_TIMING2_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 0x24)) {
            (*state)++;
        }
        break;
    case WIFI_SEND_PARTY:
        if (WifiBattleMatchNet_SendParty(wk->link, param->party)) {
            (*state)++;
        }
        break;
    case WIFI_TAKE_PARTY:
        if (WifiBattleMatchNet_TakeParty(wk->link, param->otherParty)) {
            (*state)++;
        }
        break;
    case WIFI_TIMING3_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x12, 0x24);
        (*state)++;
        break;
    case WIFI_TIMING3_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x12, 0x24)) {
            (*state)++;
        }
        break;
    case WIFI_DELETE_LINK:
        WifiBattleMatchNet_Delete(wk->link);
        wk->link = NULL;
        GFL_OvlUnload(OVERLAY_ID(260));
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_ID(139));
        (*state)++;
        break;
    case WIFI_TIMING4_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x13, 0x24);
        (*state)++;
        break;
    case WIFI_TIMING4_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x13, 0x24)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void WifiBattleMatchExchange_ExitWifi(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param) {
    if (wk->link != NULL) {
        WifiBattleMatchNet_Delete(wk->link);
        GFL_OvlUnload(OVERLAY_ID(260));
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_ID(139));
    }
}

static void WifiBattleMatchExchange_InitIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                            HeapID heapId) {
    GFL_OvlLoad(OVERLAY_ID(261));
    wk->link = LiveBattleMatchIrc_Create(*param->gameData, heapId);
}

static BOOL WifiBattleMatchExchange_MainIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param,
                                            u32 *state) {
    if (GFL_NetErrCheck()) {
        GFL_NetErrMarkShown();
        param->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_IRC_ERROR;
        return TRUE;
    }

    switch (*state) {
    case IRC_START:
        (*state)++;
        break;
    case IRC_TIMING_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0x11, 0x1f);
        (*state)++;
        break;
    case IRC_TIMING_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0x11, 0x1f)) {
            (*state)++;
        }
        break;
    case IRC_SEND_PARTY:
        if (LiveBattleMatchIrc_SendParty(wk->link, param->party)) {
            (*state)++;
        }
        break;
    case IRC_TAKE_PARTY:
        if (LiveBattleMatchIrc_TakeParty(wk->link, param->otherParty)) {
            (*state)++;
        }
        break;
    case IRC_DONE:
        return TRUE;
    }
    LiveBattleMatchIrc_Main(wk->link);
    return FALSE;
}

static void WifiBattleMatchExchange_ExitIrc(WifiBattleMatchExchangeWork *wk, WifiBattleMatchExchangeParam *param) {
    LiveBattleMatchIrc_Delete(wk->link);
    GFL_OvlUnload(OVERLAY_ID(261));
}
