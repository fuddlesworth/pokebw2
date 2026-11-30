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
static void BattleSelect_SetupPokemonList(BattleSelectParam *param, BattleSelectWork *work,
                                          PokemonListParam *pokemonList);
static void BattleSelect_SetupStatus(BattleSelectParam *param, BattleSelectWork *work, PokemonStatusParam *status);

static const NetCommand sBattleSelectNetCommands[] = {
    { BattleSelect_RecvParty, BattleSelect_GetPartyBuffer },
};

const GameProcFunctions BATTLE_SELECT_PROC_FUNCTIONS = {
    BattleSelect_Init,
    BattleSelect_Main,
    BattleSelect_Exit,
};

static void *BattleSelect_GetPartyBuffer(int netId, void *data, int size) {
    BattleSelectWork *work = data;
    return work->param.parties[netId];
}

static void BattleSelect_RecvParty(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    if (handle != NetHandle_GetOwn()) {
        return;
    }
    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        return;
    }
}

static BOOL BattleSelect_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BattleSelectWork *work = GFL_ProcInitSubsystem(proc, sizeof(BattleSelectWork), HEAPID_GAME_EVENT);
    MI_CpuFill8(work, 0, sizeof(BattleSelectWork));
    work->param = *(BattleSelectParam *)param;
    work->heapId = HEAPID_GAME_EVENT;
    work->procManager = CreateGameProcManager(work->heapId);
    NetCommand_AddTable(BATTLE_SELECT_NET_COMMAND_BASE, sBattleSelectNetCommands, NELEMS(sBattleSelectNetCommands),
                        work);
    BattleSelect_SetupPokemonList(param, work, &work->pokemonList);
    BattleSelect_SetupStatus(param, work, &work->status);
    work->frames = 0;
    work->lastVBlankCount = OS_GetVBlankCount();
    work->state = STEP_OPEN_LIST;
    return TRUE;
}

static BOOL BattleSelect_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BattleSelectWork *work = data;
    NetSync_Exit((NetSyncWork *)&work->pokemonList);
    GFL_OvlUnload(OVERLAY_ID(164));
    FreeGameProcManager(work->procManager);
    GFL_ProcReleaseSubsystem(proc);
    return TRUE;
}

static BOOL BattleSelect_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BattleSelectWork *work = data;
    BattleSelectParam *select = param;
    u8 i;

    if (work->pokemonList.timerEnabled == TRUE && work->pokemonList.timeLeft != 0) {
        u32 vblankCount = OS_GetVBlankCount();
        work->frames += (u8)(vblankCount - work->lastVBlankCount);
        work->lastVBlankCount = vblankCount;
        if (work->frames > 60) {
            work->pokemonList.timeLeft--;
            work->frames -= 60;
        }
    }
    NetSync_Update((NetSyncWork *)&work->pokemonList);

    switch (work->state) {
    case STEP_OPEN_LIST:
        GFL_OvlLoad(OVERLAY_ID(165));
        QueueGameProc(work->procManager, OVERLAY_NONE, &PARTY_LIST_PROC_FUNCTIONS, &work->pokemonList);
        work->state = STEP_LIST;
        break;
    case STEP_LIST:
        if (!GFL_ProcManagerUpdate(work->procManager)) {
            work->state = STEP_LIST_DONE;
        }
        break;
    case STEP_LIST_DONE:
        GFL_OvlUnload(OVERLAY_ID(165));
        if (work->pokemonList.result == 1) {
            work->status.partyIndex = work->pokemonList.index;
            work->state = STEP_OPEN_STATUS;
        } else {
            select->result = 0;
            work->state = STEP_COPY_PICKED;
        }
        break;
    case STEP_COPY_PICKED:
        for (i = 0; i < PARTY_SIZE; i++) {
            if (work->pokemonList.picked[i] != 0) {
                PokemonParty_AddPkm(select->pickedParty,
                                    PokemonParty_GetPkm(select->party, work->pokemonList.picked[i] - 1));
            }
        }
        work->state = STEP_SEND;
        break;
    case STEP_SEND:
        if (GFL_NetSendCommandToMachine(NetHandle_GetOwn(), 0xff, BATTLE_SELECT_NET_COMMAND_BASE,
                                        PokemonParty_GetSaveDataSize(), select->pickedParty, 0, FALSE, TRUE)) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 20, 0x2f);
            work->state = STEP_WAIT_SYNC;
        }
        break;
    case STEP_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 20, 0x2f)) {
            return TRUE;
        }
        break;
    case STEP_OPEN_STATUS:
        GFL_OvlLoad(OVERLAY_PSTATUS);
        QueueGameProc(work->procManager, OVERLAY_NONE, &PSTATUS_PROC_FUNCTIONS, &work->status);
        work->state = STEP_STATUS;
        break;
    case STEP_STATUS:
        if (work->pokemonList.timerEnabled == TRUE && work->pokemonList.timeLeft == 0) {
            work->status.forceExit = TRUE;
        }
        if (GFL_NetErrorCheck()) {
            work->status.forceExit = TRUE;
        }
        if (!GFL_ProcManagerUpdate(work->procManager)) {
            work->state = STEP_STATUS_DONE;
        }
        break;
    case STEP_STATUS_DONE:
        GFL_OvlUnload(OVERLAY_PSTATUS);
        work->pokemonList.index = work->status.partyIndex;
        work->state = STEP_OPEN_LIST;
        break;
    }

    // Outside the screens, a lost connection ends the selection
    if (GFL_NetIsInitialized() && work->state != STEP_LIST && work->state != STEP_LIST_DONE &&
        work->state != STEP_STATUS && work->state != STEP_STATUS_DONE) {
        if (DWCWrapperCommon_CheckError(1, 1)) {
            select->result = 1;
            return TRUE;
        }
    }
    return FALSE;
}

static void BattleSelect_SetupPokemonList(BattleSelectParam *param, BattleSelectWork *work,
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

static void BattleSelect_SetupStatus(BattleSelectParam *param, BattleSelectWork *work, PokemonStatusParam *status) {
    SaveControl *save = GameData_GetSaveControl(param->gameData);
    PokemonDexSave *pokedex;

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
