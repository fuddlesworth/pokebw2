// wifibattlematch_sys.c, in overlay 290 (named by its embedded string): the Battle Competition. It runs a chain of the
// overlays that make it up, each with a function that makes its parameters and one that reads what it left

#include "types.h"
#include "app/battle_recorder/battle_recorder_record_select.h"
#include "app/battle_recorder/battle_recorder_tool.h"
#include "battle/battle_proc.h"
#include "battle/client/client_net.h"
#include "constants/pokemon.h"
#include "constants/regulations.h"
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
#include "wifi/battle_match/battle_match_net.h"
#include "wifi/battle_match/battle_match_sub_proc.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/login/login.h"

// What the chain runs, by the number that WifiBattleMatchSystem_ChainSetNext gets
enum {
    STEP_CHAMPIONSHIP,
    STEP_NET,
    STEP_TEAM_LIST,
    STEP_BATTLE,
    STEP_LOGIN,
    STEP_TEAM_EXCHANGE,
    STEP_RESULT,
    STEP_LOGOUT,
    STEP_REPLAY,
    STEP_COUNT,
};

// The chain's modes: the Wi-Fi competition, the infrared competition, and rating/free random matchups.
enum {
    MATCH_MODE_WIFI_COMPETITION = 0,
    MATCH_MODE_LIVE_COMPETITION = 1,
    MATCH_MODE_RATING = 2,
    MATCH_MODE_FREE = 3,
};

// The outer proc's steps.
enum {
    MATCH_RUN_CHAIN = 0,
    MATCH_END = 1,
};

// The steps that run each entry of sWifiBattleMatchSystemSteps.
enum {
    CHAIN_SELECT_STEP = 0,
    CHAIN_CREATE_PROC = 1,
    CHAIN_RUN_PROC = 2,
    CHAIN_FINISH_PROC = 3,
    CHAIN_SELECT_NEXT = 4,
    CHAIN_END = 5,
};

// First single-battle record mode of each group; the rule and launcher add the offset.
// The random matchups' are the base + the battle type, as BATTLE_RECORD_MODE_RANDOM_MATCHUP_*
enum {
    RECORD_MODE_FREE_SINGLE = 23,
    RECORD_MODE_RATING_SINGLE = 28,
    RECORD_MODE_COMPETITION_SINGLE = 33,
};

#define CHAIN_NO_NEXT_STEP 0xff

typedef struct WifiBattleMatchSystem WifiBattleMatchSystem;
typedef struct WifiBattleMatchChain WifiBattleMatchChain;

// Makes the parameters of a step, which the chain frees or the step's finish function does
typedef void *(*WifiBattleMatchCreateFunction)(WifiBattleMatchChain *chain, HeapID heapId, WifiBattleMatchSystem *sys);
// Reads what the step left, and returns TRUE once it is done
typedef BOOL (*WifiBattleMatchFinishFunction)(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);

typedef struct {
    s32 overlayId;
    const GameProcFunctions *functions;
    WifiBattleMatchCreateFunction create;
    WifiBattleMatchFinishFunction finish;
} WifiBattleMatchStep;

struct WifiBattleMatchChain {
    GameProcManager *procManager;
    void *procParam;
    HeapID heapId;
    WifiBattleMatchSystem *sys;
    const WifiBattleMatchStep *steps;
    u32 stepCount;
    // The step that ran last, the one to run next and the one running
    u8 previous;
    u8 next;
    u8 current;
    u8 state;
    u32 procResult;
};

struct WifiBattleMatchSystem {
    BOOL ownsGameData;
    WifiBattleMatchParam param;
    WifiBattleMatchChain *chain;
    // A MATCH_MODE_*: the two competitions, then rating and free random matchups
    u32 mode;
    u32 result;
    BOOL endAfterLogout;
    WifiBattleMatchPlayer *player;
    WifiBattleMatchPlayer *otherPlayer;
    // The team picked, the other player's team, and the parties they pick from
    PokemonParty *party;
    PokemonParty *otherParty;
    PokemonParty *pickParty;
    PokemonParty *otherPickParty;
    u8 loginBuffer[0x174];
    WifiBattleMatchBattleResult battleResult;
    u32 recordRequestCooldown;
    WifiBattleMatchReport report;
    BOOL relogin;
    WifiBattleMatchLinkAccount account;
    WifiBattleMatchLinkRanking ranking;
    WifiBattleMatchLinkRatings ratings;
    WifiBattleMatchNetData netData;
    u32 recordSaveIndex;
    BOOL opponentNameRejected;
};

static BOOL WifiBattleMatchSystem_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchSystem_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WifiBattleMatchSystem_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void *WifiBattleMatchSystem_CreateChampionshipParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                           WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishChampionship(WifiBattleMatchChain *chain, void *param,
                                                     WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateNetParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                  WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishNet(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateListParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                   WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishList(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateBattleParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishBattle(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateLoginParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                    WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishLogin(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateExchangeParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                       WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishExchange(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateResultParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishResult(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateLogoutParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishLogout(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void *WifiBattleMatchSystem_CreateReplayParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys);
static BOOL WifiBattleMatchSystem_FinishReplay(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys);
static void WifiBattleMatchSystem_AllocPlayers(WifiBattleMatchSystem *sys, HeapID heapId);
static void WifiBattleMatchSystem_FreePlayers(WifiBattleMatchSystem *sys);
static void WifiBattleMatchSystem_BuildReport(WifiBattleMatchReport *report, PokemonParty *party,
                                              PokemonParty *otherParty, WifiBattleMatchPlayer *otherPlayer,
                                              Regulation *regulation, u32 cupId, BattleSetup *setup,
                                              WifiBattleMatchBattleResult *battleResult, u32 unk10);
static void WifiBattleMatchSystem_CountAlive(const BattleSetup *setup, u8 *own, u8 *other);
static void WifiBattleMatchSystem_GetHpPercents(const BattleSetup *setup, u8 *own, u8 *other);
static WifiBattleMatchChain *WifiBattleMatchSystem_ChainCreate(const WifiBattleMatchStep *steps, u32 stepCount,
                                                               WifiBattleMatchSystem *sys, HeapID heapId);
static void WifiBattleMatchSystem_ChainFree(WifiBattleMatchChain *work);
static BOOL WifiBattleMatchSystem_ChainUpdate(WifiBattleMatchChain *chain);
static u32 WifiBattleMatchSystem_ChainGetResult(WifiBattleMatchChain *chain);
static u8 WifiBattleMatchSystem_ChainGetPrevious(WifiBattleMatchChain *chain);
static void WifiBattleMatchSystem_ChainSetNext(WifiBattleMatchChain *chain, u8 step);
static void WifiBattleMatchSystem_ChainEnd(WifiBattleMatchChain *chain);
const GameProcFunctions WIFIBATTLEMATCH_PROC_FUNCTIONS = {
    WifiBattleMatchSystem_Init,
    WifiBattleMatchSystem_Main,
    WifiBattleMatchSystem_Exit,
};

// clang-format off
static const WifiBattleMatchStep sWifiBattleMatchSystemSteps[STEP_COUNT] = {
    { OVERLAY_ID(261), &BATTLE_CHAMPIONSHIP_FLOW_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateChampionshipParam,
      WifiBattleMatchSystem_FinishChampionship },
    { OVERLAY_ID(260), &WIFIBATTLEMATCH_LINK_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateNetParam, WifiBattleMatchSystem_FinishNet },
    { OVERLAY_ID(263), &WIFIBATTLEMATCH_LIST_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateListParam,
      WifiBattleMatchSystem_FinishList },
    { OVERLAY_NONE, &WIFIBATTLEMATCH_BATTLE_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateBattleParam, WifiBattleMatchSystem_FinishBattle },
    { OVERLAY_ID(190), &WIFILOGIN_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateLoginParam, WifiBattleMatchSystem_FinishLogin },
    { OVERLAY_ID(263), &WIFIBATTLEMATCH_EXCHANGE_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateExchangeParam,
      WifiBattleMatchSystem_FinishExchange },
    { OVERLAY_ID(306), &BattleRecordSelectProcFunctions, WifiBattleMatchSystem_CreateResultParam, WifiBattleMatchSystem_FinishResult },
    { OVERLAY_ID(190), &WIFILOGOUT_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateLogoutParam,
      WifiBattleMatchSystem_FinishLogout },
    { OVERLAY_NONE, &BATTLE_PROC_FUNCTIONS, WifiBattleMatchSystem_CreateReplayParam, WifiBattleMatchSystem_FinishReplay },
};

// clang-format on

static BOOL WifiBattleMatchSystem_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchParam *matchParam = param;
    WifiBattleMatchSystem *sys;
    WifiBattleMatchPlayer *player;
    PokemonParty *party;
    HeapID parentHeapId;

    switch (matchParam->startFrom) {
    case START_FIELD:
        parentHeapId = HEAPID_USER;
        break;
    case START_TITLE:
        parentHeapId = HEAPID_USER;
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    GFL_HeapCreateChild(parentHeapId, HEAPID_WIFI_BATTLE_MATCH, 0x8000);
    sys = GFL_ProcInitSubsystem(proc, sizeof(WifiBattleMatchSystem), HEAPID_WIFI_BATTLE_MATCH);
    MI_CpuFill8(sys, 0, sizeof(WifiBattleMatchSystem));
    MI_CpuCopy8(matchParam, &sys->param, sizeof(WifiBattleMatchParam));
    sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_INITIAL;
    if (sys->param.gameData == NULL) {
        sys->param.gameData = GameData_Create(HEAPID_USER);
        sys->ownsGameData = TRUE;
    }
    sys->party = PokemonParty_Create(HEAPID_WIFI_BATTLE_MATCH);
    sys->otherParty = PokemonParty_Create(HEAPID_WIFI_BATTLE_MATCH);
    sys->pickParty = PokemonParty_Create(HEAPID_WIFI_BATTLE_MATCH);
    sys->otherPickParty = PokemonParty_Create(HEAPID_WIFI_BATTLE_MATCH);
    BattleRecord_Init(HEAPID_WIFI_BATTLE_MATCH);
    WifiBattleMatchSystem_AllocPlayers(sys, HEAPID_WIFI_BATTLE_MATCH);
    sys->chain =
        WifiBattleMatchSystem_ChainCreate(sWifiBattleMatchSystemSteps, STEP_COUNT, sys, HEAPID_WIFI_BATTLE_MATCH);
    switch (sys->param.startFrom) {
    case START_TITLE:
        sys->mode = MATCH_MODE_WIFI_COMPETITION;
        WifiBattleMatchSystem_ChainSetNext(sys->chain, STEP_CHAMPIONSHIP);
        break;
    case START_FIELD:
        sys->mode = MATCH_MODE_RATING;
        WifiBattleMatchSystem_ChainSetNext(sys->chain, STEP_LOGIN);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    player = sys->player;
    switch (sys->param.teamSource) {
    case WIFIBATTLEMATCH_TEAM_PARTY:
        party = GameData_GetParty(sys->param.gameData);
        MI_CpuCopy8(party, player->partyData, PokemonParty_GetSaveDataSize());
        break;
    case WIFIBATTLEMATCH_TEAM_BATTLE_BOX:
        party = convertBoxedPokemonSetToParty(getBattleBox(GameData_GetSaveControl(sys->param.gameData)),
                                              HEAPID_TAIL(HEAPID_WIFI_BATTLE_MATCH));
        MI_CpuCopy8(party, player->partyData, PokemonParty_GetSaveDataSize());
        GFL_HeapFree(party);
        break;
    }
    return TRUE;
}

static BOOL WifiBattleMatchSystem_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchSystem *sys = data;

    WifiBattleMatchSystem_ChainFree(sys->chain);
    WifiBattleMatchSystem_FreePlayers(sys);
    freeVSPlayerBlkClearPtr();
    GFL_HeapFree(sys->otherPickParty);
    GFL_HeapFree(sys->pickParty);
    GFL_HeapFree(sys->otherParty);
    GFL_HeapFree(sys->party);
    if (sys->ownsGameData) {
        GameData_Free(sys->param.gameData);
    }
    if (sys->param.startFrom != START_FIELD) {
        OS_ResetSystem(0);
    }
    if (sys->param.freeParam != 0) {
        GFL_HeapFree(param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WIFI_BATTLE_MATCH);
    GFL_SoundBGMStopImmediate();
    return TRUE;
}

static BOOL WifiBattleMatchSystem_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WifiBattleMatchSystem *sys = data;
    u32 result;

    switch (*state) {
    case MATCH_RUN_CHAIN:
        if (WifiBattleMatchSystem_ChainUpdate(sys->chain)) {
            *state = MATCH_END;
        }
        if (sys->recordRequestCooldown != 0) {
            sys->recordRequestCooldown--;
        }
        result = WifiBattleMatchSystem_ChainGetResult(sys->chain);
        if (result == PROCMGR_PROC_ENDED || result == PROCMGR_DONE) {
            GFL_NetErrorShow(0);
        }
        break;
    case MATCH_END:
        return TRUE;
    }
    return FALSE;
}

static void *WifiBattleMatchSystem_CreateChampionshipParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                           WifiBattleMatchSystem *sys) {
    BattleChampionshipFlowParam *param =
        GFL_HeapAllocate(heapId, sizeof(BattleChampionshipFlowParam), FALSE, "wifibattlematch_sys.c", 591);

    MI_CpuFill8(param, 0, sizeof(BattleChampionshipFlowParam));
    param->gameData = sys->param.gameData;
    param->playerData = sys->player;
    param->partnerData = sys->otherPlayer;
    param->matchResult = &sys->battleResult;
    switch (WifiBattleMatchSystem_ChainGetPrevious(chain)) {
    case STEP_LOGIN:
    case STEP_LOGOUT:
        param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_REWARD;
        break;
    case STEP_REPLAY:
        param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_LIVE_MENU;
        break;
    case STEP_BATTLE:
        param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_LIVE_AFTER_MATCH;
        break;
    case STEP_RESULT:
        param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_LIVE_QUIT;
        break;
    case STEP_CHAMPIONSHIP:
        param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_MENU;
        break;
    default:
        if (sys->battleResult.disconnected) {
            param->mode = BATTLE_CHAMPIONSHIP_FLOW_MODE_LIVE_MENU;
        } else {
            GFL_ASSERT(0);
        }
        break;
    }
    if (GFL_SoundBGMGetID() != SEQ_BGM_WCS) {
        GFL_SoundBGMPlay(SEQ_BGM_WCS, SND_CHANNEL_MASK_ALL);
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishChampionship(WifiBattleMatchChain *chain, void *param,
                                                     WifiBattleMatchSystem *sys) {
    BattleChampionshipFlowParam *championship = param;

    switch (championship->result) {
    case BATTLE_CHAMPIONSHIP_FLOW_RESULT_EXIT:
        WifiBattleMatchSystem_ChainEnd(chain);
        break;
    case BATTLE_CHAMPIONSHIP_FLOW_RESULT_WIFI:
        sys->mode = MATCH_MODE_WIFI_COMPETITION;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGIN);
        break;
    case LIVE_FLOW_RESULT_BATTLE:
        sys->mode = MATCH_MODE_LIVE_COMPETITION;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_TEAM_LIST);
        break;
    case LIVE_FLOW_RESULT_RECORDED:
        sys->mode = MATCH_MODE_LIVE_COMPETITION;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_RESULT);
        break;
    case LIVE_FLOW_RESULT_REPLAY:
        sys->mode = MATCH_MODE_LIVE_COMPETITION;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_REPLAY);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    GFL_HeapFree(championship);
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateNetParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                  WifiBattleMatchSystem *sys) {
    WifiBattleMatchLinkParam *param =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchLinkParam), FALSE, "wifibattlematch_sys.c", 704);

    MI_CpuFill8(param, 0, sizeof(WifiBattleMatchLinkParam));
    param->param = &sys->param;
    param->result = sys->result;
    param->mode = sys->mode - MATCH_MODE_RATING;
    param->player = sys->player;
    param->otherPlayer = sys->otherPlayer;
    param->loginBuffer = sys->loginBuffer;
    param->recordRequestCooldown = &sys->recordRequestCooldown;
    param->report = &sys->report;
    param->netData = &sys->netData;
    param->recordSaveIndex = &sys->recordSaveIndex;
    param->battleResult = &sys->battleResult;
    param->account = &sys->account;
    param->ranking = &sys->ranking;
    param->ratings = &sys->ratings;
    param->opponentNameRejected = &sys->opponentNameRejected;
    param->record = RecordSave_GetRndMatchData(getRecordBlkAddress(GameData_GetSaveControl(sys->param.gameData)));
    if (GFL_SoundBGMGetID() != SEQ_BGM_WCS) {
        GFL_SoundBGMPlay(SEQ_BGM_WCS, SND_CHANNEL_MASK_ALL);
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishNet(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    WifiBattleMatchLinkParam *net = param;

    switch (net->mode) {
    case LINK_MODE_RATING:
        sys->mode = MATCH_MODE_RATING;
        break;
    case LINK_MODE_FREE:
        sys->mode = MATCH_MODE_FREE;
        break;
    case 2:
        break;
    case LINK_MODE_QUIT:
        sys->mode = MATCH_MODE_FREE;
        break;
    }
    switch (net->action) {
    case WIFIBATTLEMATCH_LINK_ACTION_TEAM_LIST:
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_TEAM_LIST);
        break;
    case WIFIBATTLEMATCH_LINK_ACTION_RESULT:
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_RESULT);
        break;
    case WIFIBATTLEMATCH_LINK_ACTION_RELOGIN:
        sys->relogin = TRUE;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGIN);
        break;
    case 4:
        sys->endAfterLogout = TRUE;
        // fall through
    case WIFIBATTLEMATCH_LINK_ACTION_LOGOUT:
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGOUT);
        break;
    default:
        GFL_ASSERT(0);
        break;
    }
    GFL_HeapFree(net);
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateListParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                   WifiBattleMatchSystem *sys) {
    WifiBattleMatchListParam *param;
    WifiBattleMatchPlayer *otherPlayer;
    u32 fileId;

    PokemonParty_Init(sys->party);
    PokemonParty_Init(sys->otherParty);
    param = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchListParam), FALSE, "wifibattlematch_sys.c", 815);
    MI_CpuFill8(param, 0, sizeof(WifiBattleMatchListParam));
    if (sys->mode - MATCH_MODE_RATING <= 1) {
        switch (sys->param.battleType) {
        case WIFI_BATTLE_MATCH_RULE_SINGLE:
            fileId = REGULATION_RANDOM_MATCHUP_SINGLE;
            break;
        case WIFI_BATTLE_MATCH_RULE_DOUBLE:
            fileId = REGULATION_RANDOM_MATCHUP_DOUBLE;
            break;
        case WIFI_BATTLE_MATCH_RULE_TRIPLE:
            fileId = REGULATION_RANDOM_MATCHUP_TRIPLE;
            break;
        case WIFI_BATTLE_MATCH_RULE_ROTATION:
            fileId = REGULATION_RANDOM_MATCHUP_ROTATION;
            break;
        case WIFI_BATTLE_MATCH_RULE_SHOOTER:
            fileId = REGULATION_RANDOM_MATCHUP_LAUNCHER;
            break;
        default:
            GFL_ASSERT(0);
            break;
        }
        param->regulation = PokemonRegulation_LoadNew(fileId, heapId);
    } else if (sys->mode == MATCH_MODE_WIFI_COMPETITION) {
        param->regulation = TournamentEntry_GetRegulation(
            TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(sys->param.gameData)), 0));
    } else if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        param->regulation = TournamentEntry_GetRegulation(
            TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(sys->param.gameData)), 1));
    } else {
        GFL_ASSERT(0);
    }
    param->selected = sys->party;
    param->gameData = sys->param.gameData;
    PokemonParty_Copy((PokemonParty *)sys->player->partyData, sys->pickParty);
    PokemonRegulation_ApplyLevelToParty(param->regulation, sys->pickParty);
    param->party = sys->pickParty;
    otherPlayer = sys->otherPlayer;
    PokemonParty_Copy((PokemonParty *)otherPlayer->partyData, sys->otherPickParty);
    PokemonRegulation_ApplyLevelToParty(param->regulation, sys->otherPickParty);
    param->otherName = GetPlayerName(&otherPlayer->info);
    param->otherParty = sys->otherPickParty;
    param->otherGender = getTrainerGender(&otherPlayer->info);
    return param;
}

static BOOL WifiBattleMatchSystem_FinishList(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    WifiBattleMatchListParam *list = param;

    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        switch (list->result) {
        case WIFIBATTLEMATCH_LIST_RESULT_PICKED:
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_TEAM_EXCHANGE);
            break;
        case WIFIBATTLEMATCH_LIST_RESULT_IRC_ERROR:
            sys->battleResult.disconnected = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
            break;
        }
    } else {
        switch (list->result) {
        case WIFIBATTLEMATCH_LIST_RESULT_PICKED:
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_TEAM_EXCHANGE);
            break;
        case WIFIBATTLEMATCH_LIST_RESULT_WIFI_ERROR:
            sys->relogin = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGIN);
            break;
        case WIFIBATTLEMATCH_LIST_RESULT_WIFI_TIMEOUT:
            sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_CANCELLED;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
            break;
        }
    }
    if (sys->mode - MATCH_MODE_RATING <= 1) {
        GFL_HeapFree(list->regulation);
    }
    GFL_HeapFree(list);
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateBattleParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys) {
    WifiBattleMatchBattleParam *param;
    Regulation *regulation;
    TournamentBlock *tournament;
    TournamentEntry *entry;
    BOOL ownsRegulation = FALSE;
    u32 fileId;
    u32 battleType;
    int launcher;
    u32 value;
    u32 idleEffects;
    BattlePlayer *player;

    tournament = getTournamentBlockAddress(GameData_GetSaveControl(sys->param.gameData));
    param = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchBattleParam), FALSE, "wifibattlematch_sys.c", 992);
    fileId = REGULATION_RANDOM_MATCHUP_DOUBLE;
    MI_CpuFill8(param, 0, sizeof(WifiBattleMatchBattleParam));
    param->gameData = sys->param.gameData;
    clearVSPlayer();
    MI_CpuFill8(&sys->battleResult, 0, sizeof(WifiBattleMatchBattleResult));
    param->players = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchPlayers), FALSE, "wifibattlematch_sys.c", 1003);
    MI_CpuFill8(param->players, 0, sizeof(WifiBattleMatchPlayers));
    param->players->records = GameData_GetRecords(sys->param.gameData);
    param->players->competition = 0;
    player = &param->players->base.players[0];
    player->info = &sys->player->info;
    player->party = sys->party;
    player->battleRecordVersion = sys->player->battleRecordVersion;
    player = &param->players->base.players[1];
    player->info = &sys->otherPlayer->info;
    player->party = sys->otherParty;
    player->battleRecordVersion = sys->otherPlayer->battleRecordVersion;
    param->setup = BattleSetup_Create(heapId);
    GFL_OvlLoad(OVERLAY_ID(167));
    if (sys->mode - MATCH_MODE_RATING <= 1) {
        switch (sys->param.battleType) {
        default:
        case WIFI_BATTLE_MATCH_RULE_SINGLE:
            fileId = REGULATION_RANDOM_MATCHUP_SINGLE;
            BattleSetup_SetNet1v1Single(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case WIFI_BATTLE_MATCH_RULE_DOUBLE:
            BattleSetup_SetNet1v1Double(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case WIFI_BATTLE_MATCH_RULE_TRIPLE:
            fileId = REGULATION_RANDOM_MATCHUP_TRIPLE;
            BattleSetup_SetNetTriple(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case WIFI_BATTLE_MATCH_RULE_ROTATION:
            fileId = REGULATION_RANDOM_MATCHUP_ROTATION;
            BattleSetup_SetNetRotation(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case WIFI_BATTLE_MATCH_RULE_SHOOTER:
            fileId = REGULATION_RANDOM_MATCHUP_LAUNCHER;
            BattleSetup_SetNetTriple(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        }
        regulation = PokemonRegulation_LoadNew(fileId, heapId);
        ownsRegulation = TRUE;
    } else if (sys->mode == MATCH_MODE_WIFI_COMPETITION) {
        regulation = TournamentEntry_GetRegulation(TournamentBlock_GetEntry(tournament, 0));
        switch (Regulation_GetParam(regulation, REGULATION_PARAM_BATTLE_TYPE)) {
        case REGULATION_BATTLE_SINGLE:
            BattleSetup_SetNet1v1Single(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_DOUBLE:
            BattleSetup_SetNet1v1Double(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_TRIPLE:
            BattleSetup_SetNetTriple(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_ROTATION:
            BattleSetup_SetNetRotation(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        default:
            BattleSetup_SetNet1v1Single(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        }
    } else if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        regulation = TournamentEntry_GetRegulation(TournamentBlock_GetEntry(tournament, 1));
        switch (Regulation_GetParam(regulation, REGULATION_PARAM_BATTLE_TYPE)) {
        case REGULATION_BATTLE_SINGLE:
            BattleSetup_SetNet1v1Single(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_DOUBLE:
            BattleSetup_SetNet1v1Double(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_TRIPLE:
            BattleSetup_SetNetTriple(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        case REGULATION_BATTLE_ROTATION:
            BattleSetup_SetNetRotation(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        default:
            BattleSetup_SetNet1v1Single(param->setup, sys->param.gameData, NetHandle_GetOwn(), 2, heapId);
            break;
        }
    } else {
        GFL_ASSERT(0);
    }
    if (sys->mode == MATCH_MODE_FREE) {
        battleType = sys->param.battleType + RECORD_MODE_FREE_SINGLE;
    } else if (sys->mode == MATCH_MODE_RATING) {
        battleType = sys->param.battleType + RECORD_MODE_RATING_SINGLE;
    } else {
        launcher = Regulation_GetParam(regulation, REGULATION_PARAM_LAUNCHER);
        value = Regulation_GetParam(regulation, REGULATION_PARAM_BATTLE_TYPE);
        if (launcher >= 2) {
            launcher = 1;
        }
        battleType = value * 2 + RECORD_MODE_COMPETITION_SINGLE + launcher;
    }
    param->players->base.rule = battleType;
    if (sys->mode - MATCH_MODE_RATING <= 1) {
        param->setup->fieldSituation.bgm = SEQ_BGM_VS_TRAINER_WIFI;
        param->setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
    } else if (sys->mode == MATCH_MODE_WIFI_COMPETITION) {
        entry = TournamentBlock_GetEntry(tournament, 0);
        value = TournamentEntry_GetField(entry, TOURNAMENT_FIELD_VARIANT);
        idleEffects = Regulation_GetParam(TournamentEntry_GetRegulation(entry), REGULATION_PARAM_IDLE_EFFECTS);
        if (value == 1) {
            param->setup->fieldSituation.bgm = SEQ_BGM_VS_WCS;
            param->setup->fieldSituation.windowBgm = SEQ_BGM_WIN5;
        } else {
            param->setup->fieldSituation.bgm = SEQ_BGM_VS_SUBWAY_TRAINER;
            param->setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
        }
        if (idleEffects - 2 <= 1) {
            param->setup->fieldSituation.env.terrain = 0xe;
            param->setup->fieldSituation.env.bgType = 0x12;
            param->players->competition = 1;
        }
    } else if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        entry = TournamentBlock_GetEntry(tournament, 1);
        value = TournamentEntry_GetField(entry, TOURNAMENT_FIELD_VARIANT);
        idleEffects = Regulation_GetParam(TournamentEntry_GetRegulation(entry), REGULATION_PARAM_IDLE_EFFECTS);
        if (value == 1) {
            param->setup->fieldSituation.bgm = SEQ_BGM_VS_WCS;
            param->setup->fieldSituation.windowBgm = SEQ_BGM_WIN5;
        } else {
            param->setup->fieldSituation.bgm = SEQ_BGM_VS_SUBWAY_TRAINER;
            param->setup->fieldSituation.windowBgm = SEQ_BGM_WIN2;
        }
        if (idleEffects - 2 <= 1) {
            param->setup->fieldSituation.env.terrain = 0xe;
            param->setup->fieldSituation.env.bgType = 0x12;
            param->players->competition = 1;
        }
    }
    BattleSetup_SetParty(param->setup, sys->party, 0);
    BattleSetup_ApplyRegulation(param->setup, regulation, HEAPID_TAIL(heapId));
    if (sys->opponentNameRejected) {
        param->setup->hideOpponentNames = 1;
    }
    BattleSetup_AllocRecordBuffer(param->setup, heapId);
    GFL_OvlUnload(OVERLAY_ID(167));
    if (ownsRegulation) {
        GFL_HeapFree(regulation);
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishBattle(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    WifiBattleMatchBattleParam *battle = param;
    BattleSetup *setup = battle->setup;
    u32 result = battle->result;
    Regulation *regulation;
    TournamentEntry *entry;
    u32 value;
    u8 aliveOther;
    u8 aliveOwn;
    u8 hpPercent;

    sys->battleResult.battleStyle = setup->battleStyle;
    sys->battleResult.result = setup->result;
    sys->battleResult.ownCommandCheckError = setup->commandCheckError;
    sys->battleResult.result = setup->result;
    WifiBattleMatchSystem_CountAlive(battle->setup, &aliveOwn, &aliveOther);
    sys->battleResult.aliveOwn = aliveOwn;
    sys->battleResult.aliveOther = aliveOther;
    WifiBattleMatchSystem_GetHpPercents(battle->setup, &hpPercent, &sys->battleResult.otherHpPercent);
    BattleRecord_LoadToolOverlay();
    BattleRecordTool_StoreSetup(battle->setup);
    BattleRecord_UnloadToolOverlay();
    if (sys->mode == MATCH_MODE_WIFI_COMPETITION) {
        entry = TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(sys->param.gameData)), 0);
        regulation = TournamentEntry_GetRegulation(entry);
        value = TournamentEntry_GetField(entry, TOURNAMENT_FIELD_CUP_ID);
        if (result == WIFIBATTLEMATCH_BATTLE_RESULT_FINISHED) {
            WifiBattleMatchSystem_BuildReport(&sys->report, sys->party, sys->otherParty, sys->otherPlayer, regulation,
                                              value, setup, &sys->battleResult, 0);
        }
    } else if (sys->mode == MATCH_MODE_RATING) {
        regulation = PokemonRegulation_LoadNew(sys->param.battleType + REGULATION_RANDOM_MATCHUP_SINGLE,
                                               HEAPID_WIFI_BATTLE_MATCH);
        if (result == WIFIBATTLEMATCH_BATTLE_RESULT_FINISHED) {
            WifiBattleMatchSystem_BuildReport(&sys->report, sys->party, sys->otherParty, sys->otherPlayer, regulation,
                                              0, setup, &sys->battleResult, 2);
        }
        GFL_HeapFree(regulation);
    }
    BattleSetup_Free(battle->setup);
    GFL_HeapFree(battle->players);
    GFL_HeapFree(battle);
    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        switch (result) {
        case WIFIBATTLEMATCH_BATTLE_RESULT_FINISHED:
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
            break;
        case WIFIBATTLEMATCH_BATTLE_RESULT_IRC_ERROR:
            sys->battleResult.disconnected = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
            break;
        }
    } else {
        switch (result) {
        case WIFIBATTLEMATCH_BATTLE_RESULT_FINISHED:
            sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_BATTLE_FINISHED;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
            break;
        case WIFIBATTLEMATCH_BATTLE_RESULT_ERROR:
            sys->relogin = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGIN);
            break;
        case WIFIBATTLEMATCH_BATTLE_RESULT_WIFI_TIMEOUT:
            sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_CANCELLED;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
            break;
        }
    }
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateLoginParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                    WifiBattleMatchSystem *sys) {
    WifiLoginParam *param = GFL_HeapAllocate(heapId, sizeof(WifiLoginParam), FALSE, "wifibattlematch_sys.c", 1415);
    u32 serviceId;

    MI_CpuFill8(param, 0, sizeof(WifiLoginParam));
    param->gameData = sys->param.gameData;
    param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    param->buffer = sys->loginBuffer;
    if (sys->param.startFrom == START_TITLE) {
        serviceId = WIFILOGIN_SERVICE_WIFI_BATTLE_MATCH;
    } else {
        serviceId = WIFILOGIN_SERVICE_RANDOM_MATCHUP;
    }
    param->serviceId = serviceId;
    if (sys->relogin) {
        sys->relogin = FALSE;
        param->mode = WIFILOGIN_MODE_RETRY;
    } else {
        param->mode = WIFILOGIN_MODE_NORMAL;
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishLogin(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    WifiLoginParam *login = param;
    u32 result = login->result;

    GFL_HeapFree(login);
    switch (result) {
    case WIFILOGIN_RESULT_OK:
        sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_INITIAL;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
        break;
    case WIFILOGIN_RESULT_FAILED:
        if (sys->param.startFrom == START_TITLE) {
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
        } else {
            WifiBattleMatchSystem_ChainEnd(chain);
        }
        break;
    }
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateExchangeParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                       WifiBattleMatchSystem *sys) {
    WifiBattleMatchExchangeParam *param =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchExchangeParam), FALSE, "wifibattlematch_sys.c", 1499);

    MI_CpuFill8(param, 0, sizeof(WifiBattleMatchExchangeParam));
    param->gameData = &sys->param.gameData;
    param->party = sys->party;
    param->otherParty = sys->otherParty;
    param->netData = &sys->netData;
    param->recordSaveIndex = &sys->recordSaveIndex;
    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        param->mode = WIFIBATTLEMATCH_EXCHANGE_IRC;
    } else {
        param->mode = WIFIBATTLEMATCH_EXCHANGE_WIFI;
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishExchange(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    WifiBattleMatchExchangeParam *exchange = param;
    u32 result = exchange->result;

    GFL_HeapFree(exchange);
    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        switch (result) {
        case WIFIBATTLEMATCH_EXCHANGE_RESULT_DONE:
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_BATTLE);
            break;
        case WIFIBATTLEMATCH_EXCHANGE_RESULT_IRC_ERROR:
            sys->battleResult.disconnected = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
            break;
        }
    } else {
        switch (result) {
        case WIFIBATTLEMATCH_EXCHANGE_RESULT_DONE:
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_BATTLE);
            break;
        case WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_ERROR:
            sys->relogin = TRUE;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_LOGIN);
            break;
        case WIFIBATTLEMATCH_EXCHANGE_RESULT_WIFI_DISCONNECTED_OR_TIMEOUT:
            sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_CANCELLED;
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
            break;
        }
    }
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateResultParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys) {
    BattleRecordSelectParam *param =
        GFL_HeapAllocate(heapId, sizeof(BattleRecordSelectParam), FALSE, "wifibattlematch_sys.c", 1590);
    u32 battleType;
    u32 index;
    u32 value;
    int launcher;
    Regulation *regulation = NULL;

    MI_CpuFill8(param, 0, sizeof(BattleRecordSelectParam));
    if (sys->mode == MATCH_MODE_FREE) {
        battleType = sys->param.battleType + RECORD_MODE_FREE_SINGLE;
    } else if (sys->mode == MATCH_MODE_RATING) {
        battleType = sys->param.battleType + RECORD_MODE_RATING_SINGLE;
    } else {
        if (sys->mode == MATCH_MODE_WIFI_COMPETITION) {
            index = 0;
        } else if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
            index = 1;
        } else {
            GFL_ASSERT(0);
        }
        regulation = TournamentEntry_GetRegulation(
            TournamentBlock_GetEntry(getTournamentBlockAddress(GameData_GetSaveControl(sys->param.gameData)), index));
        launcher = Regulation_GetParam(regulation, REGULATION_PARAM_LAUNCHER);
        value = Regulation_GetParam(regulation, REGULATION_PARAM_BATTLE_TYPE);
        if (launcher >= 2) {
            launcher = 1;
        }
        battleType = value * 2 + RECORD_MODE_COMPETITION_SINGLE + launcher;
    }
    param->gameData = sys->param.gameData;
    param->compatible = TRUE;
    param->comm = FALSE;
    param->mode = battleType;
    param->counter = 0;
    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        param->recorded = TRUE;
    } else {
        param->recorded = (sys->battleResult.ownCommandCheckError != 0 || sys->battleResult.otherCommandCheckError != 0)
                              ? FALSE
                              : TRUE;
    }
    if (BattleRecord_IsVersionSupported(sys->otherPlayer->battleRecordVersion)) {
        param->compatible = TRUE;
    } else {
        param->compatible = FALSE;
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishResult(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    GFL_HeapFree(param);
    if (sys->mode == MATCH_MODE_LIVE_COMPETITION) {
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
    } else {
        sys->result = WIFI_BATTLE_MATCH_LINK_RESULT_RESULT_SHOWN;
        WifiBattleMatchSystem_ChainSetNext(chain, STEP_NET);
    }
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateLogoutParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys) {
    WifiLogoutParam *param = GFL_HeapAllocate(heapId, sizeof(WifiLogoutParam), FALSE, "wifibattlematch_sys.c", 1713);

    MI_CpuFill8(param, 0, sizeof(WifiLogoutParam));
    param->gameData = sys->param.gameData;
    param->displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    param->messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    if (sys->endAfterLogout) {
        param->wipeFlags = 0x12;
    }
    return param;
}

static BOOL WifiBattleMatchSystem_FinishLogout(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    switch (sys->mode) {
    case MATCH_MODE_WIFI_COMPETITION:
        if (sys->endAfterLogout != 0) {
            WifiBattleMatchSystem_ChainEnd(chain);
        } else {
            WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
        }
        break;
    case MATCH_MODE_LIVE_COMPETITION:
        GFL_ASSERT(0);
        break;
    case MATCH_MODE_RATING:
    case MATCH_MODE_FREE:
        WifiBattleMatchSystem_ChainEnd(chain);
        break;
    }
    GFL_HeapFree(param);
    return TRUE;
}

static void *WifiBattleMatchSystem_CreateReplayParam(WifiBattleMatchChain *chain, HeapID heapId,
                                                     WifiBattleMatchSystem *sys) {
    BattleSetup *setup = GFL_HeapAllocate(heapId, sizeof(BattleSetup), FALSE, "wifibattlematch_sys.c", 1779);

    MI_CpuFill8(setup, 0, sizeof(BattleSetup));
    GFL_OvlLoad(OVERLAY_ID(167));
    BattleSetup_Reset(setup);
    BattleSetup_InitForRecord(setup, sys->param.gameData, heapId);
    GFL_OvlUnload(OVERLAY_ID(167));
    BattleRecord_LoadToolOverlay();
    BattleRecordTool_LoadSetup(setup, BATTLE_RECORD_TOOL_SOURCE_VIDEO, heapId);
    BattleRecord_UnloadToolOverlay();
    GFL_OvlLoad(OVERLAY_ID(167));
    GFL_SoundBGMStopImmediate();
    GFL_SoundBGMPlay(setup->fieldSituation.bgm, SND_CHANNEL_MASK_ALL);
    return setup;
}

static BOOL WifiBattleMatchSystem_FinishReplay(WifiBattleMatchChain *chain, void *param, WifiBattleMatchSystem *sys) {
    BattleSetup *setup = param;

    GFL_SoundBGMStopImmediate();
    GFL_HeapFree(setup->playerInfo[0]);
    BattleSetup_FreeForRecord(setup);
    GFL_HeapFree(setup);
    GFL_OvlUnload(OVERLAY_ID(167));
    WifiBattleMatchSystem_ChainSetNext(chain, STEP_CHAMPIONSHIP);
    return TRUE;
}

static inline void WifiBattleMatchSystem_MemClear(void *dest, u32 size) {
    MI_CpuFill8(dest, 0, size);
}

static void WifiBattleMatchSystem_AllocPlayers(WifiBattleMatchSystem *sys, HeapID heapId) {
    sys->player = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchPlayer) + PokemonParty_GetSaveDataSize(), FALSE,
                                   "wifibattlematch_sys.c", 1836);
    WifiBattleMatchSystem_MemClear(sys->player, sizeof(WifiBattleMatchPlayer) + PokemonParty_GetSaveDataSize());
    sys->otherPlayer = GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchPlayer) + PokemonParty_GetSaveDataSize(), FALSE,
                                        "wifibattlematch_sys.c", 1838);
    WifiBattleMatchSystem_MemClear(sys->otherPlayer, sizeof(WifiBattleMatchPlayer) + PokemonParty_GetSaveDataSize());
}

static void WifiBattleMatchSystem_FreePlayers(WifiBattleMatchSystem *sys) {
    GFL_HeapFree(sys->player);
    GFL_HeapFree(sys->otherPlayer);
}

static void WifiBattleMatchSystem_BuildReport(WifiBattleMatchReport *report, PokemonParty *party,
                                              PokemonParty *otherParty, WifiBattleMatchPlayer *otherPlayer,
                                              Regulation *regulation, u32 cupId, BattleSetup *setup,
                                              WifiBattleMatchBattleResult *battleResult, u32 unk10) {
    RTCDate date;
    RTCTime time;
    u8 alive[2];
    PartyPkm *pkm;
    BOOL ret;
    int i;

    MI_CpuFill8(report, 0, sizeof(WifiBattleMatchReport));
    report->profileId = PlayerInfo_GetProfileId(&otherPlayer->info);
    report->gsid = otherPlayer->gsid;
    for (i = 0; i < PokemonParty_GetPkmCount(otherParty); i++) {
        pkm = PokemonParty_GetPkm(otherParty, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            report->species[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            report->forms[i] = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            report->levels[i] = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            report->genders[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
        }
    }
    for (i = 0; i < PokemonParty_GetPkmCount(party); i++) {
        pkm = PokemonParty_GetPkm(party, i);
        if (PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES_VALID, NULL)) {
            report->ownSpecies[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
            report->ownForms[i] = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
            report->ownLevels[i] = PokemonParty_GetParam(pkm, PKM_PARAM_LEVEL, NULL);
            report->ownGenders[i] = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
        }
    }
    ret = DWC_GetDateTime(&date, &time);
    GFL_ASSERT(ret);
    report->year = date.year;
    report->month = date.month;
    report->day = date.day;
    report->hour = time.hour;
    report->minute = time.minute;
    report->cupId = cupId;
    report->result = setup->result;
    WifiBattleMatchSystem_CountAlive(setup, &alive[0], &alive[1]);
    report->aliveOwn = alive[0];
    report->aliveOther = alive[1];
    report->battleType = Regulation_GetParam(regulation, REGULATION_PARAM_BATTLE_TYPE);
    report->launcher = Regulation_GetParam(regulation, REGULATION_PARAM_LAUNCHER);
}

static void WifiBattleMatchSystem_CountAlive(const BattleSetup *setup, u8 *own, u8 *other) {
    int i;
    u32 client;
    u32 index;
    int j;
    int count;

    *own = 0;
    *other = 0;
    client = setup->fieldSituation.playerClientId & 1;
    for (i = 0; i <= 1; i++) {
        if ((i & 1) == client) {
            if (client) {
                index = (i & 2) + 1;
            } else {
                index = i & 2;
            }
            count = PokemonParty_GetPkmCount(setup->party[index]);
            for (j = 0; j < count; j++) {
                if (setup->monStatus[index][j] != COMM_BATTLE_DEMO_POKEMON_FAINTED) {
                    (*own)++;
                }
            }
        } else {
            if (client) {
                index = i & 2;
            } else {
                index = (i & 2) + 1;
            }
            count = PokemonParty_GetPkmCount(setup->party[index]);
            for (j = 0; j < count; j++) {
                if (setup->monStatus[index][j] != COMM_BATTLE_DEMO_POKEMON_FAINTED) {
                    (*other)++;
                }
            }
        }
    }
}

static void WifiBattleMatchSystem_GetHpPercents(const BattleSetup *setup, u8 *own, u8 *other) {
    int i;
    u32 client = setup->fieldSituation.playerClientId & 1;
    u32 index;

    *own = 0;
    *other = 0;
    for (i = 0; i <= 1; i++) {
        if ((i & 1) == client) {
            if (client) {
                index = (i & 2) + 1;
            } else {
                index = i & 2;
            }
            *own = setup->hpPercent[index];
        } else {
            if (client) {
                index = i & 2;
            } else {
                index = (i & 2) + 1;
            }
            *other = setup->hpPercent[index];
        }
    }
}

static WifiBattleMatchChain *WifiBattleMatchSystem_ChainCreate(const WifiBattleMatchStep *steps, u32 stepCount,
                                                               WifiBattleMatchSystem *sys, HeapID heapId) {
    WifiBattleMatchChain *chain =
        GFL_HeapAllocate(heapId, sizeof(WifiBattleMatchChain), FALSE, "wifibattlematch_sys.c", 2117);

    MI_CpuFill8(chain, 0, sizeof(WifiBattleMatchChain));
    chain->procManager = CreateGameProcManager(heapId);
    chain->sys = sys;
    chain->steps = steps;
    chain->stepCount = stepCount;
    chain->heapId = heapId;
    return chain;
}

static void WifiBattleMatchSystem_ChainFree(WifiBattleMatchChain *work) {
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(work->procParam == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_proc_param == NULL");
    }
    FreeGameProcManager(work->procManager);
    GFL_HeapFree(work);
}

static BOOL WifiBattleMatchSystem_ChainUpdate(WifiBattleMatchChain *chain) {
    const WifiBattleMatchStep *step;

    switch (chain->state) {
    case CHAIN_SELECT_STEP:
        chain->previous = chain->current;
        chain->current = chain->next;
        chain->state = CHAIN_CREATE_PROC;
        break;
    case CHAIN_CREATE_PROC:
        step = &chain->steps[chain->current];
        if (step->create != NULL) {
            chain->procParam = step->create(chain, chain->heapId, chain->sys);
        } else {
            chain->procParam = NULL;
        }
        QueueGameProc(chain->procManager, chain->steps[chain->current].overlayId,
                      chain->steps[chain->current].functions, chain->procParam);
        chain->state = CHAIN_RUN_PROC;
        break;
    case CHAIN_RUN_PROC:
        chain->procResult = GFL_ProcManagerUpdate(chain->procManager);
        if (chain->procResult == PROCMGR_DONE) {
            chain->state = CHAIN_FINISH_PROC;
        }
        break;
    case CHAIN_FINISH_PROC:
        step = &chain->steps[chain->current];
        if (step->finish != NULL) {
            if (!step->finish(chain, chain->procParam, chain->sys)) {
                break;
            }
            chain->procParam = NULL;
            chain->state = CHAIN_SELECT_NEXT;
        } else {
            chain->state = CHAIN_SELECT_NEXT;
        }
        break;
    case CHAIN_SELECT_NEXT:
        if (chain->next == CHAIN_NO_NEXT_STEP) {
            chain->state = CHAIN_END;
        } else {
            chain->state = CHAIN_SELECT_STEP;
        }
        break;
    case CHAIN_END:
        return TRUE;
    }
    return FALSE;
}

static u32 WifiBattleMatchSystem_ChainGetResult(WifiBattleMatchChain *chain) {
    return chain->procResult;
}

static u8 WifiBattleMatchSystem_ChainGetPrevious(WifiBattleMatchChain *chain) {
    return chain->previous;
}

static void WifiBattleMatchSystem_ChainSetNext(WifiBattleMatchChain *chain, u8 step) {
    chain->next = step;
}

static void WifiBattleMatchSystem_ChainEnd(WifiBattleMatchChain *chain) {
    chain->next = CHAIN_NO_NEXT_STEP;
}
