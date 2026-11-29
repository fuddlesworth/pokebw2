#include "battle/select/select.h"
#include "types.h"
#include "app/party_list/party_list.h"
#include "app/pokemon_status/pokemon_status.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "nitro/os.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_pokedex.h"
#include "system/save_data/save_data_save_control.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/net/net_sync.h"

// The net command that sends the team picked, after the party list's commands
#define BATTLE_SELECT_NET_COMMAND_BASE 0x2f00

// The steps of the selection, in wk->state
enum {
    STEP_OPEN_LIST,
    STEP_LIST,
    STEP_LIST_DONE,
    STEP_OPEN_STATUS,
    STEP_STATUS,
    STEP_STATUS_DONE,
    STEP_COPY_PICKED,
    STEP_SEND,
    STEP_WAIT_SYNC,
};

typedef struct {
    u32 state;
    PokemonListParam pokemonList;
    PokemonStatusParam status;
    // Frames counted toward the next second of the party list's time limit
    u8 frames;
    u32 lastVBlankCount;
    GameProcManager *procManager;
    BattleSelectParam param;
    HeapID heapId;
} BattleSelectWork;

static void *BattleSelect_GetPartyBuffer(int netId, void *work, int size);
static void BattleSelect_RecvParty(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL BattleSelect_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleSelect_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BattleSelect_Main(GameProc *proc, u32 *state, void *param, void *work);
static void BattleSelect_SetupPokemonList(BattleSelectParam *param, BattleSelectWork *wk,
                                          PokemonListParam *pokemonList);
static void BattleSelect_SetupStatus(BattleSelectParam *param, BattleSelectWork *wk, PokemonStatusParam *status);

static const NetCommand sBattleSelectNetCommands[] = {
    { BattleSelect_RecvParty, BattleSelect_GetPartyBuffer },
};

const GameProcFunctions BATTLE_SELECT_PROC_FUNCTIONS = {
    BattleSelect_Init,
    BattleSelect_Main,
    BattleSelect_Exit,
};

static void *BattleSelect_GetPartyBuffer(int netId, void *work, int size) {
    BattleSelectWork *wk = work;
    return wk->param.parties[netId];
}

static void BattleSelect_RecvParty(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
}

static BOOL BattleSelect_Init(GameProc *proc, u32 *state, void *param, void *work) {
    BattleSelectWork *wk = GFL_ProcInitSubsystem(proc, sizeof(BattleSelectWork), HEAPID_GAMEEVENT);
    MI_CpuFill8(wk, 0, sizeof(BattleSelectWork));
    wk->param = *(BattleSelectParam *)param;
    wk->heapId = HEAPID_GAMEEVENT;
    wk->procManager = CreateGameProcManager(wk->heapId);
    NetCommand_AddTable(BATTLE_SELECT_NET_COMMAND_BASE, sBattleSelectNetCommands, NELEMS(sBattleSelectNetCommands), wk);
    BattleSelect_SetupPokemonList(param, wk, &wk->pokemonList);
    BattleSelect_SetupStatus(param, wk, &wk->status);
    wk->frames = 0;
    wk->lastVBlankCount = OS_GetVBlankCount();
    wk->state = STEP_OPEN_LIST;
    return TRUE;
}

static BOOL BattleSelect_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    BattleSelectWork *wk = work;
    NetSync_Exit((NetSyncWork *)&wk->pokemonList);
    GFL_OvlUnload(OVERLAY_ID(164));
    FreeGameProcManager(wk->procManager);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleSelect_Main(GameProc *proc, u32 *state, void *param, void *work) {
    BattleSelectWork *wk = work;
    BattleSelectParam *select = param;
    u8 i;

    if (wk->pokemonList.timerEnabled == TRUE && wk->pokemonList.timeLeft != 0) {
        u32 vblankCount = OS_GetVBlankCount();
        wk->frames += (u8)(vblankCount - wk->lastVBlankCount);
        wk->lastVBlankCount = vblankCount;
        if (wk->frames > 60) {
            wk->pokemonList.timeLeft--;
            wk->frames -= 60;
        }
    }
    NetSync_Update((NetSyncWork *)&wk->pokemonList);

    switch (wk->state) {
    case STEP_OPEN_LIST:
        GFL_OvlLoad(OVERLAY_ID(165));
        QueueGameProc(wk->procManager, OVERLAY_NONE, &PARTY_LIST_PROC_FUNCTIONS, &wk->pokemonList);
        wk->state = STEP_LIST;
        break;
    case STEP_LIST:
        if (!GFL_ProcManagerUpdate(wk->procManager)) {
            wk->state = STEP_LIST_DONE;
        }
        break;
    case STEP_LIST_DONE:
        GFL_OvlUnload(OVERLAY_ID(165));
        if (wk->pokemonList.result == 1) {
            wk->status.partyIndex = wk->pokemonList.index;
            wk->state = STEP_OPEN_STATUS;
        } else {
            select->result = 0;
            wk->state = STEP_COPY_PICKED;
        }
        break;
    case STEP_COPY_PICKED:
        for (i = 0; i < 6; i++) {
            if (wk->pokemonList.picked[i] != 0) {
                PokemonParty_AddPkm(select->pickedParty,
                                    PokemonParty_GetPkm(select->party, wk->pokemonList.picked[i] - 1));
            }
        }
        wk->state = STEP_SEND;
        break;
    case STEP_SEND:
        if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, BATTLE_SELECT_NET_COMMAND_BASE,
                                        PokemonParty_GetSaveDataSize(), select->pickedParty, 0, FALSE, TRUE)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 20, 0x2f);
            wk->state = STEP_WAIT_SYNC;
        }
        break;
    case STEP_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 20, 0x2f)) {
            return TRUE;
        }
        break;
    case STEP_OPEN_STATUS:
        GFL_OvlLoad(OVERLAY_PSTATUS);
        QueueGameProc(wk->procManager, OVERLAY_NONE, &PSTATUS_PROC_FUNCTIONS, &wk->status);
        wk->state = STEP_STATUS;
        break;
    case STEP_STATUS:
        if (wk->pokemonList.timerEnabled == TRUE && wk->pokemonList.timeLeft == 0) {
            wk->status.forceExit = TRUE;
        }
        if (GFL_NetErrCheck()) {
            wk->status.forceExit = TRUE;
        }
        if (!GFL_ProcManagerUpdate(wk->procManager)) {
            wk->state = STEP_STATUS_DONE;
        }
        break;
    case STEP_STATUS_DONE:
        GFL_OvlUnload(OVERLAY_PSTATUS);
        wk->pokemonList.index = wk->status.partyIndex;
        wk->state = STEP_OPEN_LIST;
        break;
    }

    // Outside the screens, a lost connection ends the selection
    if (GFL_NetIsInitialized() && wk->state != STEP_LIST && wk->state != STEP_LIST_DONE && wk->state != STEP_STATUS &&
        wk->state != STEP_STATUS_DONE) {
        if (DWCRapCommon_CheckError(1, 1)) {
            select->result = 1;
            return TRUE;
        }
    }
    return FALSE;
}

static void BattleSelect_SetupPokemonList(BattleSelectParam *param, BattleSelectWork *wk,
                                          PokemonListParam *pokemonList) {
    Regulation *regulation = param->regulation;
    u8 i;

    GameData_GetSaveControl(param->gameData);
    PokemonListParam_Setup(pokemonList, param->gameData, PARTY_LIST_MODE_NETWORK_TEAM, param->party);
    PokemonRegulation_ApplyLevelToParty(regulation, pokemonList->party);
    pokemonList->regulation = regulation;
    switch (regulation->battleType) {
    case 0:
        pokemonList->unk48 = 0;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case 1:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case 2:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case 3:
        pokemonList->unk48 = 1;
        pokemonList->partnerLayout = PARTY_LIST_PARTNER_LAYOUT_ONE_TEAM;
        break;
    case 4:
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
    pokemonList->battleMessage = 0;
    GFL_OvlLoad(OVERLAY_ID(164));
    NetSync_Init((NetSyncWork *)pokemonList);
}

static void BattleSelect_SetupStatus(BattleSelectParam *param, BattleSelectWork *wk, PokemonStatusParam *status) {
    SaveControl *save = GameData_GetSaveControl(param->gameData);
    PokeDexSave *pokedex;

    GetGameDataPlayerInfo(param->gameData);
    pokedex = GameData_GetPokedex(param->gameData);
    status->party = param->party;
    status->gameData = param->gameData;
    status->trainerData = getTrainerDataBlkAddress(save);
    status->dataType = PSTATUS_DATA_PARTY;
    status->mode = PSTATUS_MODE_1;
    status->partyCount = PokemonParty_GetPkmCount(param->party);
    status->partyIndex = 0;
    status->page = PSTATUS_PAGE_INFO;
    status->slot = 0;
    status->result = 0;
    status->move = 0;
    status->isNationalDex = PokemonDex_IsNationalObtained(pokedex);
    status->fromFieldMenu = FALSE;
    status->forceExit = FALSE;
}
