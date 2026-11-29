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
    PokeParty *party;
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
    EventGtsNegotiation *wk = data;
    GameSystem *gsys = wk->gsys;
    GameData *gameData = GSYS_GetGameData(gsys);
    Field *field = GSYS_GetField(gsys);

    switch (*state) {
    case STEP_SAVE_BGM:
        wk->bgm = GFL_SoundBGMGetID();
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
        wk->login.buffer = wk->buffer;
        wk->login.serviceId = WIFILOGIN_SERVICE_GTS_NEGOTIATION;
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGIN_PROC_FUNCTIONS, &wk->login);
        (*state)++;
        break;
    case STEP_LOGIN_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (wk->login.result == WIFILOGIN_RESULT_OK) {
                (*state)++;
            } else {
                *state = STEP_CLEANUP;
            }
        }
        break;
    case STEP_NEGOTIATE:
        wk->negotiation.result = 0;
        GSYS_QueueProc(gsys, OVERLAY_GTS_NEGOTIATION, &GTS_NEGOTIATION_PROC_FUNCTIONS, &wk->negotiation);
        (*state)++;
        break;
    case STEP_NEGOTIATE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (wk->negotiation.result == GTS_NEGOTIATION_RESULT_EXIT) {
                *state = STEP_LOGOUT;
            } else if (wk->negotiation.result == GTS_NEGOTIATION_RESULT_RETRY_LOGIN) {
                wk->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else {
                wk->trade.next = 0;
                (*state)++;
            }
        }
        break;
    case STEP_TRADE:
        wk->trade.gameData = gameData;
        wk->trade.negotiation = &wk->negotiation;
        wk->trade.buffer = wk->buffer;
        GSYS_QueueProc(gsys, OVERLAY_POKEMON_TRADE, &POKEMON_TRADE_PROC_FUNCTIONS, &wk->trade);
        (*state)++;
        break;
    case STEP_TRADE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            if (!GFL_NetIsInitialized()) {
                wk->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else if (wk->trade.next == TRADE_NEXT_NEGOTIATE) {
                *state = STEP_NEGOTIATE;
            } else if (wk->trade.next == TRADE_NEXT_EVOLVE) {
                *state = STEP_EVOLVE;
            } else {
                NetHandle_SendTimingPair(NetHandle_GetOwn(), 1, 12);
                GflNet_SetAutoExit(FALSE);
                GFL_NetSetDisconnectError(FALSE);
                wk->timeout = 100;
                *state = STEP_WAIT_PARTNER;
            }
        }
        break;
    case STEP_WAIT_PARTNER:
        wk->timeout--;
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 1, 12)) {
            *state = STEP_DISCONNECT;
        }
        if (wk->timeout < 0) {
            *state = STEP_DISCONNECT;
        }
        break;
    case STEP_DISCONNECT:
        NetState_WifiDisconnect(1);
        *state = STEP_NEGOTIATE;
        break;
    case STEP_EVOLVE: {
        EvolutionDemoParam *evolution =
            GFL_HeapAllocate(HEAPID_GAMEEVENT, sizeof(EvolutionDemoParam), FALSE, "event_gtsnego.c", 204);

        evolution->gameData = wk->trade.gameData;
        evolution->party = wk->party;
        evolution->species = wk->trade.evolveSpecies;
        evolution->partyIndex = 0;
        evolution->method = wk->trade.evolveMethod;
        evolution->fromField = 1;
        evolution->canCancel = FALSE;
        wk->trade.evolution = evolution;
        GSYS_QueueProc(gsys, OVERLAY_EVOLUTION_DEMO, &EVOLUTION_DEMO_PROC_FUNCTIONS, evolution);
        (*state)++;
        break;
    }
    case STEP_EVOLVE_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            GFL_HeapFree(wk->trade.evolution);
            if (!GFL_NetIsInitialized()) {
                wk->login.mode = WIFILOGIN_MODE_RETRY;
                *state = STEP_LOGIN;
            } else {
                wk->trade.next = TRADE_NEXT_EVOLVE;
                *state = STEP_TRADE;
            }
        }
        break;
    case STEP_LOGOUT:
        GSYS_QueueProc(gsys, OVERLAY_WIFILOGIN, &WIFILOGOUT_PROC_FUNCTIONS, &wk->logout);
        (*state)++;
        break;
    case STEP_LOGOUT_WAIT:
        if (!GSYS_GetProcManagerState(gsys)) {
            (*state)++;
        }
        break;
    case STEP_CLEANUP:
        GFL_HeapFree(wk->negotiation.playerInfo);
        GFL_HeapFree(wk->negotiation.playerInfo2);
        GFL_HeapFree(wk->party);
        GFL_SoundBGMPlay(wk->bgm, SND_CHANNEL_MASK_ALL);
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
    EventGtsNegotiation *wk;
    PlayerInfo *playerInfo;

    if (GameCommSystem_BootCheck(GSYS_GetGameCommSystem(gsys))) {
        GameCommSystem_ExitRequest(GSYS_GetGameCommSystem(gsys));
    }

    wk = GameEvent_GetData(event);
    wk->gsys = gsys;
    wk->unk3B0 = unk3B0;
    wk->party = PokemonParty_Create(HEAPID_GAMEEVENT);
    wk->trade.party = wk->party;
    MI_CpuFill8(&wk->negotiation, 0, sizeof(GtsNegotiationParam));
    wk->negotiation.gameData = GSYS_GetGameData(gsys);
    wk->negotiation.playerInfo = GFL_HeapAllocate(HEAPID_GAMEEVENT, PlayerInfo_GetSize(), TRUE, "event_gtsnego.c", 291);
    wk->negotiation.playerInfo2 =
        GFL_HeapAllocate(HEAPID_GAMEEVENT, PlayerInfo_GetSize(), TRUE, "event_gtsnego.c", 292);
    playerInfo = GetGameDataPlayerInfo(GSYS_GetGameData(gsys));
    MI_CpuCopy8(playerInfo, wk->negotiation.playerInfo, PlayerInfo_GetSize());

    MI_CpuFill8(&wk->login, 0, sizeof(WifiLoginParam));
    wk->login.gameData = GSYS_GetGameData(gsys);
    wk->login.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    wk->login.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    wk->logout.gameData = GSYS_GetGameData(gsys);
    wk->logout.displayStyle = WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT;
    wk->logout.messageStyle = WIFILOGIN_MESSAGE_STYLE_GAME_SYNC;
    return wk;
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
