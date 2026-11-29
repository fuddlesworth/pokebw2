// The ROM names this file event_gtsnego.c.
#include "types.h"
#include "communication/gts/gts_event_gts_negotiation.h"
#include "communication/gts/gts_negotiation.h"
#include "communication/pokemon_trade/pokemon_trade.h"
#include "demo/evolution/evolution_demo.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_field_event.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "wifi/login/login.h"

typedef struct {
    u32 bgm;
    s32 timeout;
    u8 buffer[0x174];
    GameSystem *gsys;
    u32 unk180;
    GtsNegotiationParam negotiation;
    PokemonTradeParam trade;
    WifiLoginParam login;
    WifiLogoutParam logout;
    PokemonParty *party;
    u32 unk3B0;
} EventGtsNegotiation;

enum {
    STEP_SAVE_BGM = 0,
    STEP_CLOSE_FIELD,
    STEP_LOGIN,
    STEP_LOGIN_WAIT,
    STEP_NEGOTIATE,
    STEP_NEGOTIATE_WAIT,
    STEP_TRADE,
    STEP_TRADE_WAIT,
    STEP_WAIT_PARTNER,
    STEP_DISCONNECT,
    STEP_EVOLVE,
    STEP_EVOLVE_WAIT,
    STEP_LOGOUT,
    STEP_LOGOUT_WAIT,
    STEP_CLEANUP,
    STEP_OPEN_FIELD_WAIT,
    STEP_DONE,
};

GameEventReturnCode EventGtsNegotiation_Callback(GameEvent *event, u32 *state, void *data);
EventGtsNegotiation *EventGtsNegotiation_Init(GameEvent *event, GameSystem *gsys, Field *field, u32 unk3B0);

GameEventReturnCode EventGtsNegotiation_Callback(GameEvent *event, u32 *state, void *data) {
    EventGtsNegotiation *work = data;
    GameSystem *gsys = work->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);

    switch (*state) {
    case STEP_SAVE_BGM:
        work->bgm = GFL_SoundBGMGetID();
        GFL_SoundBGMFadeOut(6);
        (*state)++;
        break;
    case STEP_CLOSE_FIELD:
        // Wait for the comm system to shut down
        if (!GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
            GameEvent_ChainNext(event, CreateFieldCloseEvent(gsys, field));
            (*state)++;
        }
        break;
    case STEP_LOGIN:
        work->login.buffer = work->buffer;
        work->login.serviceId = WIFILOGIN_SERVICE_GTS_NEGOTIATION;
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &work->login);
        (*state)++;
        break;
    case STEP_LOGIN_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->login.result == WIFILOGIN_RESULT_OK) {
                (*state)++;
            } else {
                *state = STEP_CLEANUP;
            }
        }
        break;
    case STEP_NEGOTIATE:
        work->negotiation.result = 0;
        GSYS_QueueProc(gsys, OVERLAY_GTS_NEGOTIATION, &GTS_NEGOTIATION_PROC_FUNCTIONS, &work->negotiation);
        (*state)++;
        break;
    case STEP_NEGOTIATE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (work->negotiation.result == GTS_NEGOTIATION_RESULT_EXIT) {
                *state = STEP_LOGOUT;
            } else if (work->negotiation.result == GTS_NEGOTIATION_RESULT_RETRY_LOGIN) {
                work->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else {
                work->trade.next = 0;
                (*state)++;
            }
        }
        break;
    case STEP_TRADE:
        work->trade.gameData = gameData;
        work->trade.negotiation = &work->negotiation;
        work->trade.buffer = work->buffer;
        GSYS_QueueProc(gsys, OVERLAY_POKEMON_TRADE, &POKEMON_TRADE_PROC_FUNCTIONS, &work->trade);
        (*state)++;
        break;
    case STEP_TRADE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (!GFL_NetIsInitialized()) {
                work->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else if (work->trade.next == TRADE_NEXT_NEGOTIATE) {
                *state = STEP_NEGOTIATE;
            } else if (work->trade.next == TRADE_NEXT_EVOLVE) {
                *state = STEP_EVOLVE;
            } else {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 1, 12);
                GflNet_SetAutoExit(FALSE);
                GFL_NetSetDisconnectError(FALSE);
                work->timeout = 100;
                *state = STEP_WAIT_PARTNER;
            }
        }
        break;
    case STEP_WAIT_PARTNER:
        work->timeout--;
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 1, 12)) {
            *state = STEP_DISCONNECT;
        }
        if (work->timeout < 0) {
            *state = STEP_DISCONNECT;
        }
        break;
    case STEP_DISCONNECT:
        NetState_WifiDisconnect(1);
        *state = STEP_NEGOTIATE;
        break;
    case STEP_EVOLVE: {
        EvolutionDemoParam *evolution =
            GFL_HeapAllocate(HEAPID_GAME_EVENT, sizeof(EvolutionDemoParam), FALSE, "event_gtsnego.c", 204);

        evolution->gameData = work->trade.gameData;
        evolution->party = work->party;
        evolution->species = work->trade.evolveSpecies;
        evolution->partyIndex = 0;
        evolution->method = work->trade.evolveMethod;
        evolution->fromField = 1;
        evolution->canCancel = FALSE;
        work->trade.evolution = evolution;
        GSYS_QueueProc(gsys, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS, evolution);
        (*state)++;
        break;
    }
    case STEP_EVOLVE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            GFL_HeapFree(work->trade.evolution);
            if (!GFL_NetIsInitialized()) {
                work->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else {
                work->trade.next = TRADE_NEXT_EVOLVE;
                *state = STEP_TRADE;
            }
        }
        break;
    case STEP_LOGOUT:
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &work->logout);
        (*state)++;
        break;
    case STEP_LOGOUT_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            (*state)++;
        }
        break;
    case STEP_CLEANUP:
        GFL_HeapFree(work->negotiation.playerInfo);
        GFL_HeapFree(work->negotiation.playerInfo2);
        GFL_HeapFree(work->party);
        GFL_SoundBGMPlay(work->bgm, SND_CHANNEL_MASK_ALL);
        GFL_SoundBGMFadeIn(60);
        GameEvent_ChainNext(event, EventFieldOpen_CreateHeadless(gsys));
        (*state)++;
        break;
    case STEP_OPEN_FIELD_WAIT:
        (*state)++;
        break;
    case STEP_DONE:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}

EventGtsNegotiation *EventGtsNegotiation_Init(GameEvent *event, GameSystem *gsys, Field *field, u32 unk3B0) {
    EventGtsNegotiation *work;
    PlayerInfo *playerInfo;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    work = GameEvent_GetData(event);
    work->gsys = gsys;
    work->unk3B0 = unk3B0;
    work->party = PokemonParty_Create(HEAPID_GAME_EVENT);
    work->trade.party = work->party;
    MI_CpuFill8(&work->negotiation, 0, sizeof(GtsNegotiationParam));
    work->negotiation.gameData = GSYS_GetGameData(gsys);
    work->negotiation.playerInfo =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, PlayerInfo_GetSize(), TRUE, "event_gtsnego.c", 291);
    work->negotiation.playerInfo2 =
        GFL_HeapAllocate(HEAPID_GAME_EVENT, PlayerInfo_GetSize(), TRUE, "event_gtsnego.c", 292);
    playerInfo = GetGameDataPlayerInfo(GSYS_GetGameData(gsys));
    MI_CpuCopy8(playerInfo, work->negotiation.playerInfo, PlayerInfo_GetSize());

    MI_CpuFill8(&work->login, 0, sizeof(WifiLoginParam));
    work->login.gameData = GSYS_GetGameData(gsys);
    work->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    work->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    work->logout.gameData = GSYS_GetGameData(gsys);
    work->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    work->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    return work;
}

GameEvent *EventGtsNegotiation_Create(GameSystem *gsys, Field *field) {
    GameEvent *event = GameEvent_Create(gsys, NULL, EventGtsNegotiation_Callback, sizeof(EventGtsNegotiation));

    EventGtsNegotiation_Init(event, gsys, field, 0);
    return event;
}

// Called through GameEvent_CreateOverlayDelegate, by the NetConnectGTSNegotiation script command, which passes the
// field instead of a pointer to arguments
GameEvent *EventGtsNegotiation_CreateFromArgs(GameSystem *gsys, void *field) {
    return EventGtsNegotiation_Create(gsys, field);
}
