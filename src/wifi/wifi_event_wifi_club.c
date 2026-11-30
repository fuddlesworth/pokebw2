// The ROM names this file event_wificlub.c.
#include "types.h"
#include "app/ui/ui_scene.h"
#include "battle/battle_proc.h"
#include "battle/client/client_net.h"
#include "battle/select/select.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "constants/sound.h"
#include "demo/evolution/evolution_demo.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_regulation.h"
#include "system/battle/battle_setup.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/net/net_wifi_list.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_ringtone_system.h"
#include "system/sound/sound_system.h"
#include "wifi/battle_match/battle_match_status.h"
#include "wifi/login/login.h"
#include "wifi/wifi_club.h"
#include "wifi/wifi_event_wifi_club.h"

// 3 is never set
enum {
    STEP_SAVE_BGM = 0,
    STEP_CLOSE_FIELD = 1,
    STEP_START = 2,
    STEP_NET_END_WAIT = 4,
    STEP_OPEN_FIELD = 5,
    STEP_ENTRANCE_TRANSITION = 6,
    STEP_DONE = 7,
    STEP_CLEAR_LOGIN = 8,
    STEP_LOGIN = 9,
    STEP_LOGIN_WAIT = 10,
    STEP_LOGOUT = 30,
    STEP_LOGOUT_WAIT = 31,
    STEP_CLUB = 11,
    STEP_CLUB_RESULT = 12,
    STEP_BATTLE_SELECT = 13,
    STEP_BATTLE_SELECT_RESULT = 14,
    STEP_BATTLE_SYNC = 15,
    STEP_BATTLE_START = 16,
    STEP_BATTLE_END = 17,
    STEP_TRADE_INIT = 18,
    STEP_TRADE = 19,
    STEP_TRADE_RESULT = 20,
    STEP_EVOLVE = 21,
    STEP_EVOLVE_END = 22,
    STEP_XTRANSCEIVER = 23,
    STEP_XTRANSCEIVER_END = 24,
    STEP_NET_EXIT = 28,
    STEP_NET_EXIT_WAIT = 29,
    STEP_LEAVE = 25,
    STEP_LEAVE_2 = 26,
    STEP_LEAVE_3 = 27,
};

typedef struct {
    u8 battleMode;
    u16 nextState;
} WifiClubMode;

typedef struct {
    GameEvent *event;
    GameSystem *gsys;
    Field *field;
    void *self;
    u32 unk10;
    BOOL useTransitions;
    u32 unk18;
    GameProcManager *procManager;
    BattleSelectParam select;
    CommXtransceiverParam xtransceiver;
    WifiClubData *club;
    PokemonTradeParam trade;
    GameData *gameData;
    WifiList *wifiList;
    WifiLoginParam login;
    WifiLogoutParam logout;
    BattleSetup *battleSetup;
    BattlePlayers players;
    u8 unk130[4];
    GameRecords *records;
    BattleParam battle;
    PokemonParty *party;
    u32 unk16C;
    u16 bgm;
    u8 battleMode;
} EventWifiClub;

void EventWifiClub_Free(EventWifiClub *work);
GameEventReturnCode EventWifiClub_Callback(GameEvent *event, u32 *state, void *data);
void EventWifiClub_Init(GameEvent *event, GameSystem *gsys, Field *field, BOOL useTransitions);

void EventWifiClub_SetupBattle(EventWifiClub *work, u32 mode);
void EventWifiClub_SetupBattleSelect(EventWifiClub *work, GameData *gameData, u32 unused);
void EventWifiClub_SetBattleParty(EventWifiClub *work, GameData *gameData, u32 unused);
void EventWifiClub_ResetForLogin(EventWifiClub *work);

static WifiClubMode sWifiClubModes[16] = {
    { 0, STEP_LEAVE },          { 0, STEP_LOGIN },          { 0, STEP_LEAVE },          { 0, STEP_LEAVE },
    { 0, STEP_LEAVE },          { 0, STEP_XTRANSCEIVER },   { 0, STEP_TRADE_INIT },     { 7, STEP_BATTLE_SELECT },
    { 8, STEP_BATTLE_SELECT },  { 9, STEP_BATTLE_SELECT },  { 10, STEP_BATTLE_SELECT }, { 11, STEP_BATTLE_SELECT },
    { 12, STEP_BATTLE_SELECT }, { 13, STEP_BATTLE_SELECT }, { 14, STEP_BATTLE_SELECT }, { 0, STEP_LEAVE },
};

void EventWifiClub_SetupBattle(EventWifiClub *work, u32 mode) {
    GameData *gameData = GSYS_GetGameData(work->gsys);
    u8 launcher = work->club->launcher;
    u32 rule;

    if (launcher) {
        Regulation_SetParam(work->club->regulation, REGULATION_PARAM_LAUNCHER, TRUE);
    } else {
        Regulation_SetParam(work->club->regulation, REGULATION_PARAM_LAUNCHER, FALSE);
    }

    switch (mode) {
    case WIFICLUB_BATTLE_SINGLE_FLAT:
        rule = 1;
        if (launcher) {
            rule = 3;
        }
        break;
    case WIFICLUB_BATTLE_SINGLE:
        rule = 0;
        if (launcher) {
            rule = 2;
        }
        break;
    case WIFICLUB_BATTLE_DOUBLE_FLAT:
        rule = 5;
        if (launcher) {
            rule = 7;
        }
        break;
    case WIFICLUB_BATTLE_DOUBLE:
        rule = 4;
        if (launcher) {
            rule = 6;
        }
        break;
    case WIFICLUB_BATTLE_TRIPLE_FLAT:
        rule = 9;
        if (launcher) {
            rule = 11;
        }
        break;
    case WIFICLUB_BATTLE_TRIPLE:
        rule = 8;
        if (launcher) {
            rule = 10;
        }
        break;
    case WIFICLUB_BATTLE_ROTATION_FLAT:
        rule = 13;
        if (launcher) {
            rule = 15;
        }
        break;
    case WIFICLUB_BATTLE_ROTATION:
        rule = 12;
        if (launcher) {
            rule = 14;
        }
        break;
    }
    work->battle.rule = rule;
    work->battle.counter = 0;

    switch (mode) {
    case WIFICLUB_BATTLE_SINGLE:
    case WIFICLUB_BATTLE_SINGLE_FLAT:
        BattleSetup_SetNet1v1Single(work->battleSetup, gameData, NetHandle_GetOwn(), 1, HEAPID_GAME_EVENT);
        break;
    case WIFICLUB_BATTLE_DOUBLE:
    case WIFICLUB_BATTLE_DOUBLE_FLAT:
        BattleSetup_SetNet1v1Double(work->battleSetup, gameData, NetHandle_GetOwn(), 1, HEAPID_GAME_EVENT);
        break;
    case WIFICLUB_BATTLE_TRIPLE:
    case WIFICLUB_BATTLE_TRIPLE_FLAT:
        BattleSetup_SetNetTriple(work->battleSetup, gameData, NetHandle_GetOwn(), 1, HEAPID_GAME_EVENT);
        break;
    case WIFICLUB_BATTLE_ROTATION:
    case WIFICLUB_BATTLE_ROTATION_FLAT:
        BattleSetup_SetNetRotation(work->battleSetup, gameData, NetHandle_GetOwn(), 1, HEAPID_GAME_EVENT);
        break;
    }

    BattleSetup_AllocRecordBuffer(work->battleSetup, 1);
    BattleSetup_ApplyRegulation(work->battleSetup, work->club->regulation, HEAPID_GAME_EVENT);
    PokemonRegulation_ApplyLevelToParty(work->club->regulation, work->club->parties[0]);
    PokemonRegulation_ApplyLevelToParty(work->club->regulation, work->club->parties[1]);
    work->battleSetup->records = GameData_GetRecords(GSYS_GetGameData(work->gsys));
}

void EventWifiClub_SetupBattleSelect(EventWifiClub *work, GameData *gameData, u32 unused) {
    u32 netId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u32 otherNetId = 1 - netId;
    PlayerInfo *other = GameData_GetPlayerInfoByNetID(gameData, otherNetId);
    BattleSelectParam *select = &work->select;

    select->regulation = work->club->regulation;
    select->party = work->club->parties[netId];
    select->otherName = GetPlayerName(other);
    select->otherGender = getTrainerGender(other);
    select->otherParty = work->club->parties[otherNetId];
    select->gameData = gameData;
    select->padding18 = 0;
    PokemonParty_Init(work->party);
    select->pickedParty = work->party;
    select->parties[0] = work->club->parties[0];
    select->parties[1] = work->club->parties[1];
}

void EventWifiClub_SetBattleParty(EventWifiClub *work, GameData *gameData, u32 unused) {
    BattleSetup_SetParty(work->battleSetup, work->party, 0);
}

// Resets the volume before logging in again
void EventWifiClub_ResetForLogin(EventWifiClub *work) {
    GFL_SoundPlayerSetVolumeEx(SND_VOLUME_MAX, SND_PLAYER_MASK_ALL);
    PokemonVoice_SetMasterVolume(SND_VOLUME_MAX);
    work->login.mode = WIFILOGIN_MODE_RETRY;
}

GameEventReturnCode EventWifiClub_Callback(GameEvent *event, u32 *state, void *data) {
    EventWifiClub *work = data;
    GameSystem *gsys = work->gsys;
    u32 seq = *state;

    switch (seq) {
    case STEP_SAVE_BGM:
        work->bgm = GFL_SoundBGMGetID();
        GFL_SoundBGMFadeOut(6);
        (*state)++;
        break;
    case STEP_CLOSE_FIELD:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
            work->unk10 = 0;
            GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, work->field));
            (*state)++;
        }
        break;
    case STEP_START:
        GFL_SoundSetVolumeControlCallbacks();
        *state = STEP_CLEAR_LOGIN;
        break;
    case STEP_NET_END_WAIT:
        if (GFL_NetIsEnded()) {
            (*state)++;
            EventWifiClub_Free(work);
            PokemonVoice_ResetMasterVolume();
            GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
            GFL_SoundBGMFadeIn(60);
        }
        break;
    case STEP_OPEN_FIELD:
        RingtoneSystem_RestoreLidCallbacks();
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_ENTRANCE_TRANSITION:
        if (work->useTransitions) {
            GameEvent_ChainNext(
                event, CallFieldMapEntranceInTransition(gsys, work->field, FIELD_TRANSITION_FADE_BLACK, 0, 1, 0, 0));
        }
        (*state)++;
        break;
    case STEP_DONE:
        return GAMEEVENT_DONE;
    case STEP_CLEAR_LOGIN:
        MI_CpuFill8(&work->login, 0, sizeof(WifiLoginParam));
        *state = STEP_LOGIN;
        work->login.mode = WIFILOGIN_MODE_NORMAL;
        break;
    case STEP_LOGIN:
        work->login.gameData = GSYS_GetGameData(gsys);
        work->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        work->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->login.serviceId = WIFILOGIN_SERVICE_WIFI_CLUB;
        work->login.keepBgm = 1;
        GFL_SoundBGMPlay(SEQ_BGM_WIFI_ACCESS, SND_CHANNEL_MASK_ALL);
        work->procManager = CreateGameProcManager(HEAPID_GAME_EVENT);
        QueueGameProc(work->procManager, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->login);
        work->club->mode = WIFICLUB_MODE_LEAVE;
        *state = STEP_LOGIN_WAIT;
        break;
    case STEP_LOGIN_WAIT:
        if (GFL_ProcManagerUpdate(work->procManager)) {
            GFL_NetErrorShow(0);
            return GAMEEVENT_CONTINUE;
        }
        FreeGameProcManager(work->procManager);
        if (work->login.result == WIFILOGIN_RESULT_FAILED) {
            GFL_SoundBGMFadeOut(6);
            *state = STEP_LEAVE;
        } else if (!WifiList_CountFriends(GameData_GetWifiList(work->gameData))) {
            *state = STEP_LOGOUT;
        } else if (work->login.result == WIFILOGIN_RESULT_OK) {
            *state = STEP_CLUB;
            GFL_SoundBGMFadeOut(6);
        } else {
            GFL_SoundBGMFadeOut(6);
            *state = STEP_LEAVE;
        }
        break;
    case STEP_LOGOUT:
        work->logout.gameData = GSYS_GetGameData(gsys);
        work->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
        work->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
        work->logout.keepBgm = 1;
        work->logout.wipeFlags = 0;
        work->logout.callback = 0;
        work->logout.callbackData = 0;
        work->procManager = CreateGameProcManager(HEAPID_GAME_EVENT);
        QueueGameProc(work->procManager, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->logout);
        (*state)++;
        break;
    case STEP_LOGOUT_WAIT:
        if (GFL_ProcManagerUpdate(work->procManager)) {
            GFL_NetErrorShow(0);
            return GAMEEVENT_CONTINUE;
        }
        FreeGameProcManager(work->procManager);
        GFL_SoundBGMFadeOut(6);
        *state = STEP_NET_END_WAIT;
        break;
    case STEP_CLUB:
        GFL_OvlLoad(OVERLAY_WIFICLUB_MAIN);
        GFL_OvlLoad(OVERLAY_APP_UI);
        WIFI_STATUS_SetMyMac(work->club->buffer);
        if (work->battleSetup != NULL) {
            BattleSetup_Free(work->battleSetup);
            work->battleSetup = NULL;
        }
        GSYS_QueueProcAsEvent(work->event, OVERLAY_WIFICLUB, &WIFICLUB_PROC_FUNCTIONS, work->club);
        (*state)++;
        break;
    case STEP_CLUB_RESULT:
        *state = sWifiClubModes[work->club->mode].nextState;
        if (work->club->mode == WIFICLUB_MODE_LOGIN) {
            work->login.mode = WIFILOGIN_MODE_RETRY;
            EventWifiClub_ResetForLogin(work);
        }
        work->battleMode = sWifiClubModes[work->club->mode].battleMode;
        GFL_OvlUnload(OVERLAY_APP_UI);
        GFL_OvlUnload(OVERLAY_WIFICLUB_MAIN);
        break;
    case STEP_BATTLE_SELECT:
        EventWifiClub_SetupBattleSelect(work, GSYS_GetGameData(gsys), seq);
        work->battleSetup = BattleSetup_Create(HEAPID_GAME_EVENT);
        EventWifiClub_SetupBattle(work, work->club->mode);
        GSYS_QueueProcAsEvent(work->event, OVERLAY_BATTLE_SELECT, &BATTLE_SELECT_PROC_FUNCTIONS, &work->select);
        (*state)++;
        break;
    case STEP_BATTLE_SELECT_RESULT:
        if (work->select.result == 1) {
            if (GFL_NetIsInitialized()) {
                work->club->connectionResult = WIFICLUB_CONNECTION_NONE;
                *state = STEP_CLUB;
            } else {
                EventWifiClub_ResetForLogin(work);
                *state = STEP_LOGIN;
            }
        } else {
            EventWifiClub_SetBattleParty(work, GSYS_GetGameData(gsys), seq);
            GFL_OvlLoad(OVERLAY_BATTLE_MAIN);
            NetCommand_AddTable(0x100, BATTLE_NET_COMMANDS, 9, 0);
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 100, 10);
            (*state)++;
        }
        break;
    case STEP_BATTLE_SYNC:
        if (!GFL_NetIsInitialized() || GFL_NetErrorCheck()) {
            GFL_NetErrorShutdown();
            GFL_NetErrorShowScreen();
            EventWifiClub_ResetForLogin(work);
            *state = STEP_LOGIN;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 100, 10)) {
            (*state)++;
        }
        break;
    case STEP_BATTLE_START: {
        int i;

        GFL_SoundBGMPlay(SEQ_BGM_VS_TRAINER_WIFI, SND_CHANNEL_MASK_ALL);
        work->players.demoType = 1;
        if (GFL_NetGetHandleNetId(NetHandle_GetOwn()) == 0) {
            for (i = 0; i < 2; i++) {
                work->players.players[i].info = GameData_GetPlayerInfoByNetID(GSYS_GetGameData(gsys), i);
                work->players.players[i].party = work->club->parties[i];
            }
        } else {
            u8 order[2] = { 1, 0 };

            for (i = 0; i < 2; i++) {
                work->players.players[order[i]].info = GameData_GetPlayerInfoByNetID(GSYS_GetGameData(gsys), i);
                work->players.players[order[i]].party = work->club->parties[i];
            }
        }
        work->battle.gameData = GSYS_GetGameData(work->gsys);
        work->battle.setup = work->battleSetup;
        work->battle.players = &work->players;
        work->battle.markNetErrorShown = TRUE;
        work->records = GameData_GetRecords(GSYS_GetGameData(work->gsys));
        GFL_OvlUnload(OVERLAY_BATTLE_MAIN);
        GSYS_QueueProcAsEvent(work->event, OVERLAY_BATTLE, &EVENT_MAKE_BATTLE_PROC_FUNCTIONS, &work->battle);
        (*state)++;
        break;
    }
    case STEP_BATTLE_END:
        if (!GFL_NetIsInitialized()) {
            EventWifiClub_ResetForLogin(work);
            *state = STEP_LOGIN;
        } else {
            if (work->players.result == 0) {
                WifiList_AddFriendRecord(GameData_GetWifiList(GSYS_GetGameData(work->gsys)),
                                         work->club->friendIndex - 1, 1, 0, 0);
            } else if (work->players.result == 1) {
                WifiList_AddFriendRecord(GameData_GetWifiList(GSYS_GetGameData(work->gsys)),
                                         work->club->friendIndex - 1, 0, 1, 0);
            }
            NetCommand_RemoveTable(0x100);
            *state = STEP_CLUB;
        }
        break;
    case STEP_TRADE_INIT:
        work->trade.next = 0;
        work->trade.friendIndex = work->club->friendIndex;
        (*state)++;
        break;
    case STEP_TRADE:
        work->trade.gameData = GSYS_GetGameData(gsys);
        GSYS_QueueProcAsEvent(work->event, OVERLAY_POKEMON_TRADE, &POKEMON_TRADE_WIFICLUB_PROC_FUNCTIONS, &work->trade);
        (*state)++;
        break;
    case STEP_TRADE_RESULT:
        switch (work->trade.next) {
        case TRADE_NEXT_EVOLVE:
            *state = STEP_EVOLVE;
            break;
        case TRADE_NEXT_NEGOTIATE:
            work->club->mode = WIFICLUB_MODE_LOGIN;
            *state = STEP_CLUB;
            break;
        default:
            *state = STEP_CLUB;
            break;
        }
        if (!GFL_NetIsInitialized()) {
            EventWifiClub_ResetForLogin(work);
            *state = STEP_LOGIN;
        }
        break;
    case STEP_EVOLVE: {
        EvolutionDemoParam *evolution =
            GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(EvolutionDemoParam), FALSE, "event_wificlub.c", 582);

        evolution->gameData = GSYS_GetGameData(work->gsys);
        evolution->party = work->trade.party;
        evolution->species = work->trade.evolveSpecies;
        evolution->partyIndex = 0;
        evolution->method = work->trade.evolveMethod;
        evolution->fromField = 1;
        evolution->canCancel = FALSE;
        work->trade.evolution = evolution;
        GSYS_QueueProcAsEvent(work->event, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS, evolution);
        *state = STEP_EVOLVE_END;
        break;
    }
    case STEP_EVOLVE_END:
        GFL_HeapFree(work->trade.evolution);
        work->trade.next = TRADE_NEXT_EVOLVE;
        *state = STEP_TRADE;
        if (!GFL_NetIsInitialized()) {
            EventWifiClub_ResetForLogin(work);
            *state = STEP_LOGIN;
        }
        break;
    case STEP_XTRANSCEIVER:
        work->xtransceiver.gameData = GSYS_GetGameData(gsys);
        work->xtransceiver.startMode = COMM_XTRANSCEIVER_START_EXISTING;
        GSYS_QueueProcAsEvent(work->event, OVERLAY_COMM_XTRANSCEIVER, &COMM_XTRANSCEIVER_PROC_FUNCTIONS,
                              &work->xtransceiver);
        (*state)++;
        break;
    case STEP_XTRANSCEIVER_END:
        if (!GFL_NetIsInitialized()) {
            EventWifiClub_ResetForLogin(work);
            *state = STEP_LOGIN;
        } else {
            *state = STEP_CLUB;
        }
        break;
    case STEP_NET_EXIT:
        GFL_NetExit(0);
        *state = STEP_NET_EXIT_WAIT;
        break;
    case STEP_NET_EXIT_WAIT:
        if (GFL_NetIsNotInitialized()) {
            *state = STEP_NET_END_WAIT;
        }
        break;
    case STEP_LEAVE:
    case STEP_LEAVE_2:
    case STEP_LEAVE_3:
        *state = STEP_NET_END_WAIT;
        break;
    }
    return GAMEEVENT_CONTINUE;
}

void EventWifiClub_Free(EventWifiClub *work) {
    if (work->battleSetup != NULL) {
        BattleSetup_Free(work->battleSetup);
        work->battleSetup = NULL;
    }
    GFL_HeapFree(work->club->parties[0]);
    GFL_HeapFree(work->club->parties[1]);
    GFL_HeapFree(work->club->regulation);
    GFL_HeapFree(work->party);
    GFL_HeapFree(work->club->buffer);
    GFL_HeapFree(work->club);
}

void EventWifiClub_Init(GameEvent *event, GameSystem *gsys, Field *field, BOOL useTransitions) {
    EventWifiClub *work;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->field = field;
    work->event = event;
    work->useTransitions = useTransitions;
    work->club = GFL_HeapAllocate(HEAPID_TAIL(HEAPID_GAME_EVENT), sizeof(WifiClubData), TRUE, "event_wificlub.c", 683);
    work->club->buffer = GFL_HeapAllocate(HEAPID_TAIL(HEAPID_GAME_EVENT), 0x20, TRUE, "event_wificlub.c", 684);
    work->club->gameData = GSYS_GetGameData(work->gsys);
    work->club->save = GameData_GetSaveControl(work->club->gameData);
    work->club->voiceChatEnabled = 1;
    work->club->connectionResult = WIFICLUB_CONNECTION_NONE;
    work->gameData = work->club->gameData;
    work->wifiList = GameData_GetWifiList(work->gameData);
    work->club->mode = WIFICLUB_MODE_LEAVE;
    work->party = PokemonParty_Create(HEAPID_TAIL(HEAPID_GAME_EVENT));
    work->trade.party = work->party;
    work->self = work;
    work->bgm = GFL_SoundBGMGetID();
    work->club->parties[0] = PokemonParty_Create(HEAPID_TAIL(HEAPID_USER));
    work->club->parties[1] = PokemonParty_Create(HEAPID_TAIL(HEAPID_USER));
    work->club->regulation = Regulation_Create(HEAPID_TAIL(HEAPID_USER));
    work->club->launcherChoice = 1;
}

GameEvent *EventWifiClub_Create(GameSystem *gsys, Field *field, BOOL useTransitions) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventWifiClub_Callback, sizeof(EventWifiClub));

    EventWifiClub_Init(event, gsys, field, useTransitions);
    return event;
}

// Called through GameEvent_CreateOverlayDelegate, by the NetConnectWiFiClub script command
GameEvent *EventWifiClub_CreateFromArgs(GameSystem *gsys, void *data) {
    EventWifiClubArgs *args = data;

    return EventWifiClub_Create(gsys, args->field, args->useTransitions);
}
