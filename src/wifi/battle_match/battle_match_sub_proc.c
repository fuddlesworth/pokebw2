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

typedef struct {
    u32 state;
    PokemonParty *party;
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
static void WifiBattleMatchList_SetupPokemonList(WifiBattleMatchListParam *param, WifiBattleMatchListWork *work,
                                                 PokemonListParam *pokemonList);
static void WifiBattleMatchList_SetupStatus(WifiBattleMatchListParam *param, WifiBattleMatchListWork *work,
                                            PokemonStatusParam *status);
static BOOL WifiBattleMatchExchange_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchExchange_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchExchange_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WifiBattleMatchExchange_InitWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                             HeapID heapId);
static BOOL WifiBattleMatchExchange_MainWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                             u32 *state);
static void WifiBattleMatchExchange_ExitWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param);
static void WifiBattleMatchExchange_InitIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                            HeapID heapId);
static BOOL WifiBattleMatchExchange_MainIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                            u32 *state);
static void WifiBattleMatchExchange_ExitIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param);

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

static BOOL WifiBattleMatchList_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_BATTLE_MATCH_SUB_PROC, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchListWork), HEAPID_WIFI_BATTLE_MATCH_SUB_PROC);
    MI_CpuFill8(work, 0, sizeof(WifiBattleMatchListWork));
    work->param = *list;
    work->heapId = HEAPID_WIFI_BATTLE_MATCH_SUB_PROC;
    work->procManager = CreateGameProcManager(work->heapId);
    work->party = list->party;
    WifiBattleMatchList_SetupPokemonList(list, work, &work->pokemonList);
    WifiBattleMatchList_SetupStatus(list, work, &work->status);
    work->frames = 0;
    work->lastVBlankCount = OS_GetVBlankCount();
    work->state = 0;
    list->result = WIFIBATTLEMATCH_LIST_RESULT_PICKED;
    return TRUE;
}

static BOOL WifiBattleMatchList_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *work = data;
    u8 i;

    for (i = 0; i < PARTY_SIZE; i++) {
        if (work->pokemonList.picked[i] != 0) {
            PokemonParty_AddPkm(list->selected, PokemonParty_GetPkm(list->party, work->pokemonList.picked[i] - 1));
        }
    }
    NetSync_Exit((NetSyncWork *)&work->pokemonList);
    GFL_OvlUnload(OVERLAY_ID(164));
    FreeGameProcManager(work->procManager);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_BATTLE_MATCH_SUB_PROC);
    return TRUE;
}

static BOOL WifiBattleMatchList_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchListParam *list = param;
    WifiBattleMatchListWork *work = data;

    if (work->pokemonList.timerEnabled == TRUE && work->pokemonList.timeLeft != 0) {
        u32 vblankCount = OS_GetVBlankCount();
        work->frames += (u8)(vblankCount - work->lastVBlankCount);
        work->lastVBlankCount = vblankCount;
        if (work->frames > 60) {
            work->pokemonList.timeLeft--;
            work->frames -= 60;
        }
    }

    // A failed connection ends the screens
    if (GFL_NetIsInitialized()) {
        if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC) {
            if (GFL_NetErrorCheck()) {
                GFL_NetErrorMarkShown();
                list->result = WIFIBATTLEMATCH_LIST_RESULT_IRC_ERROR;
                work->pokemonList.forceExit = 1;
                work->status.forceExit = TRUE;
            }
        } else {
            switch (DWCWrapperCommon_CheckError(1, 1)) {
            case DWC_WRAPPER_RESULT_OK:
            case DWC_WRAPPER_RESULT_NET_ERROR:
                break;
            case DWC_WRAPPER_RESULT_TIMEOUT:
                list->result = WIFIBATTLEMATCH_LIST_RESULT_WIFI_TIMEOUT;
                work->pokemonList.forceExit = 1;
                work->status.forceExit = TRUE;
                break;
            case DWC_WRAPPER_RESULT_DISCONNECTED:
            case DWC_WRAPPER_RESULT_FAILED:
            default:
                list->result = WIFIBATTLEMATCH_LIST_RESULT_WIFI_ERROR;
                work->pokemonList.forceExit = 1;
                work->status.forceExit = TRUE;
                break;
            }
        }
    }

    switch (work->state) {
    case LIST_START_PARTY_LIST:
        GFL_OvlLoad(OVERLAY_ID(165));
        QueueGameProc(work->procManager, OVERLAY_NONE, &PARTY_LIST_PROC_FUNCTIONS, &work->pokemonList);
        work->state = LIST_WAIT_PARTY_LIST;
        break;
    case LIST_WAIT_PARTY_LIST:
        if (!GFL_ProcManagerUpdate(work->procManager)) {
            work->state = LIST_PARTY_LIST_DONE;
        }
        break;
    case LIST_PARTY_LIST_DONE:
        GFL_OvlUnload(OVERLAY_ID(165));
        if (work->pokemonList.result == 1) {
            work->status.partyIndex = work->pokemonList.index;
            work->state = LIST_START_STATUS;
        } else {
            return TRUE;
        }
        break;
    case LIST_START_STATUS:
        GFL_OvlLoad(OVERLAY_PSTATUS);
        QueueGameProc(work->procManager, OVERLAY_NONE, &PSTATUS_PROC_FUNCTIONS, &work->status);
        work->state = LIST_WAIT_STATUS;
        break;
    case LIST_WAIT_STATUS:
        if (work->pokemonList.timerEnabled == TRUE && work->pokemonList.timeLeft == 0) {
            work->status.forceExit = TRUE;
        }
        if (!GFL_ProcManagerUpdate(work->procManager)) {
            work->state = LIST_STATUS_DONE;
        }
        break;
    case LIST_STATUS_DONE:
        GFL_OvlUnload(OVERLAY_PSTATUS);
        if (!work->pokemonList.forceExit) {
            work->pokemonList.index = work->status.partyIndex;
            work->state = LIST_START_PARTY_LIST;
        } else {
            return TRUE;
        }
        break;
    }

    if (!work->pokemonList.forceExit) {
        NetSync_Update((NetSyncWork *)&work->pokemonList);
    }
    return FALSE;
}

static void WifiBattleMatchList_SetupPokemonList(WifiBattleMatchListParam *param, WifiBattleMatchListWork *work,
                                                 PokemonListParam *pokemonList) {
    Regulation *regulation = param->regulation;
    u8 i;

    GameData_GetSaveControl(param->gameData);
    PokemonListParam_Setup(pokemonList, param->gameData, PARTY_LIST_MODE_NETWORK_TEAM, work->party);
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

static void WifiBattleMatchList_SetupStatus(WifiBattleMatchListParam *param, WifiBattleMatchListWork *work,
                                            PokemonStatusParam *status) {
    SaveControl *save = GameData_GetSaveControl(param->gameData);
    PokemonDexSave *pokedex;

    GetGameDataPlayerInfo(param->gameData);
    pokedex = GameData_GetPokedex(param->gameData);
    status->party = work->party;
    status->gameData = param->gameData;
    status->trainerData = getTrainerDataBlkAddress(save);
    status->dataType = PSTATUS_DATA_PARTY;
    status->mode = PSTATUS_MODE_1;
    status->partyCount = PokemonParty_GetPkmCount(work->party);
    status->partyIndex = 0;
    status->page = PSTATUS_PAGE_INFO;
    status->slot = 0;
    status->result = 0;
    status->move = 0;
    status->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    status->fromFieldMenu = FALSE;
    status->forceExit = FALSE;
}

static BOOL WifiBattleMatchExchange_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchExchangeParam *exchange = param;
    WifiBattleMatchExchangeWork *work;
    HeapID heapId = HEAPID_WIFI_BATTLE_MATCH_SUB_PROC;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WIFI_BATTLE_MATCH_SUB_PROC, 0x10000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchExchangeWork), HEAPID_WIFI_BATTLE_MATCH_SUB_PROC);
    MI_CpuFill8(work, 0, sizeof(WifiBattleMatchExchangeWork));
    exchange->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_DONE;
    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        WifiBattleMatchExchange_InitWifi(work, exchange, heapId);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        WifiBattleMatchExchange_InitIrc(work, exchange, heapId);
        break;
    }
    return TRUE;
}

static BOOL WifiBattleMatchExchange_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchExchangeParam *exchange = param;

    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        WifiBattleMatchExchange_ExitWifi(data, exchange);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        WifiBattleMatchExchange_ExitIrc(data, exchange);
        break;
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_BATTLE_MATCH_SUB_PROC);
    return TRUE;
}

static BOOL WifiBattleMatchExchange_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchExchangeParam *exchange = param;
    BOOL done;

    switch (exchange->mode) {
    case WIFIBATTLEMATCH_EXCHANGE_WIFI:
        done = WifiBattleMatchExchange_MainWifi(data, exchange, state);
        break;
    case WIFIBATTLEMATCH_EXCHANGE_IRC:
        done = WifiBattleMatchExchange_MainIrc(data, exchange, state);
        break;
    }
    if (done) {
        return TRUE;
    }
    return FALSE;
}

static void WifiBattleMatchExchange_InitWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                             HeapID heapId) {
}

static BOOL WifiBattleMatchExchange_MainWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                             u32 *state) {
    if (GFL_NetIsInitialized()) {
        switch (DWCWrapperCommon_CheckError(1, 1)) {
        case DWC_WRAPPER_RESULT_OK:
            break;
        case DWC_WRAPPER_RESULT_DISCONNECTED:
        case DWC_WRAPPER_RESULT_TIMEOUT:
            param->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_DISCONNECTED_OR_TIMEOUT;
            return TRUE;
        case DWC_WRAPPER_RESULT_FAILED:
        case DWC_WRAPPER_RESULT_NET_ERROR:
        default:
            param->result = WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_ERROR;
            return TRUE;
        }
    }

    switch (*state) {
    case WIFI_TIMING1_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_START,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        (*state)++;
        break;
    case WIFI_TIMING1_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_START,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            (*state)++;
        }
        break;
    case WIFI_CREATE_LINK:
        GFL_OvlLoad(OVERLAY_ID(139));
        GFL_OvlLoad(OVERLAY_ID(189));
        GFL_OvlLoad(OVERLAY_ID(260));
        work->link = WifiBattleMatchNet_Create(param->netData, *param->gameData, 0, HEAPID_WIFI_BATTLE_MATCH_SUB_PROC);
        (*state)++;
        break;
    case WIFI_TIMING2_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_LINKED,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        (*state)++;
        break;
    case WIFI_TIMING2_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_LINKED,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            (*state)++;
        }
        break;
    case WIFI_SEND_PARTY:
        if (WifiBattleMatchNet_SendParty(work->link, param->party)) {
            (*state)++;
        }
        break;
    case WIFI_TAKE_PARTY:
        if (WifiBattleMatchNet_TakeParty(work->link, param->otherParty)) {
            (*state)++;
        }
        break;
    case WIFI_TIMING3_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_PARTIES_TAKEN,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        (*state)++;
        break;
    case WIFI_TIMING3_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_PARTIES_TAKEN,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            (*state)++;
        }
        break;
    case WIFI_DELETE_LINK:
        WifiBattleMatchNet_Delete(work->link);
        work->link = NULL;
        GFL_OvlUnload(OVERLAY_ID(260));
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_ID(139));
        (*state)++;
        break;
    case WIFI_TIMING4_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_UNLINKED,
                                 WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH);
        (*state)++;
        break;
    case WIFI_TIMING4_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), WIFI_BATTLE_MATCH_SYNC_EXCHANGE_UNLINKED,
                                       WIFI_BATTLE_MATCH_SYNC_TIMING_HIGH)) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void WifiBattleMatchExchange_ExitWifi(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param) {
    if (work->link != NULL) {
        WifiBattleMatchNet_Delete(work->link);
        GFL_OvlUnload(OVERLAY_ID(260));
        GFL_OvlUnload(OVERLAY_ID(189));
        GFL_OvlUnload(OVERLAY_ID(139));
    }
}

static void WifiBattleMatchExchange_InitIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                            HeapID heapId) {
    GFL_OvlLoad(OVERLAY_ID(261));
    work->link = LiveBattleMatchIrc_Create(*param->gameData, heapId);
}

static BOOL WifiBattleMatchExchange_MainIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param,
                                            u32 *state) {
    if (GFL_NetErrorCheck()) {
        GFL_NetErrorMarkShown();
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
        if (LiveBattleMatchIrc_SendParty(work->link, param->party)) {
            (*state)++;
        }
        break;
    case IRC_TAKE_PARTY:
        if (LiveBattleMatchIrc_TakeParty(work->link, param->otherParty)) {
            (*state)++;
        }
        break;
    case IRC_DONE:
        return TRUE;
    }
    LiveBattleMatchIrc_Main(work->link);
    return FALSE;
}

static void WifiBattleMatchExchange_ExitIrc(WifiBattleMatchExchangeWork *work, WifiBattleMatchExchangeParam *param) {
    LiveBattleMatchIrc_Delete(work->link);
    GFL_OvlUnload(OVERLAY_ID(261));
}
