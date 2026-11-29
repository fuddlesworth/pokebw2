// The ROM names this file livebattlematch_irc.c.
#include "types.h"
#include "communication/delivery/delivery_irc.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_version.h"
#include "wifi/battle_match/battle_match.h"
#include "wifi/battle_match/battle_match_live_battle_match_irc.h"
#include "wifi/device/device_net_device_irc.h"

enum {
    LIVE_IR_LINK_INIT = 0,
    LIVE_IR_LINK_WAIT_INIT = 1,
    LIVE_IR_LINK_REGISTER_COMMANDS = 2,
    LIVE_IR_LINK_CONNECT = 3,
    LIVE_IR_LINK_WAIT_CONNECT = 4,
    LIVE_IR_LINK_CONNECTED = 5,
    LIVE_IR_LINK_LOST = 6,
};

enum {
    LIVE_IR_CANCEL_START = 0,
    LIVE_IR_CANCEL_WAIT_END = 1,
    LIVE_IR_CANCEL_DONE = 2,
};

enum {
    LIVE_IR_END_START = 0,
    LIVE_IR_END_WAIT_END = 1,
    LIVE_IR_END_DONE = 2,
};

enum {
    LIVE_IR_DELIVERY_START = 0,
    LIVE_IR_DELIVERY_WAIT_RESULT = 1,
    LIVE_IR_DELIVERY_END = 2,
    LIVE_IR_DELIVERY_WAIT_END = 3,
};

enum {
    LIVE_IR_DELIVERY_END_START = 0,
    LIVE_IR_DELIVERY_END_WAIT_END = 1,
};

// The commands of the link, the game's command base 0x1f and a number
enum {
    LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA = 0x1f00,
    LIVEBATTLEMATCH_IRC_COMMAND_PARTY,
    LIVEBATTLEMATCH_IRC_COMMAND_UNUSED,
    LIVEBATTLEMATCH_IRC_COMMAND_READY,
};
#define LIVEBATTLEMATCH_IRC_COMMAND_NUMBER 4

#define LIVEBATTLEMATCH_IRC_BUFFER_SIZE 0x1000
// The code and size of the p_delivery's data: the competition's data of a Download Station
#define LIVEBATTLEMATCH_IRC_DELIVERY_CODE 0x30
#define LIVEBATTLEMATCH_IRC_DELIVERY_SIZE 0x160

struct LiveBattleMatchIrc {
    // The steps of whichever function is stepping the link
    u32 state;
    HeapID heapId;
    // Where the other machine's data arrives
    u8 buffer[LIVEBATTLEMATCH_IRC_BUFFER_SIZE];
    // Whether the data of each command came, until it is taken
    BOOL playerDataArrived;
    BOOL partyArrived;
    BOOL unusedArrived;
    BOOL readyArrived;
    DeliveryIrcWork *p_delivery; // the ROM's name, from its assert
    int deliveryResult;
};

static void LiveBattleMatchIrc_OnPlayerData(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *LiveBattleMatchIrc_GetBuffer(int netId, void *work, int size);
static void LiveBattleMatchIrc_OnParty(int netId, int size, const void *data, void *work, NetHandle *handle);
static void LiveBattleMatchIrc_OnUnused(int netId, int size, const void *data, void *work, NetHandle *handle);
static void LiveBattleMatchIrc_OnReady(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL LiveBattleMatchIrc_OnLinkChanged(int a, int b);

// clang-format off
static const NetCommand sLiveBattleMatchIrcCommands[LIVEBATTLEMATCH_IRC_COMMAND_NUMBER] = {
    {LiveBattleMatchIrc_OnPlayerData, LiveBattleMatchIrc_GetBuffer},
    {LiveBattleMatchIrc_OnParty, LiveBattleMatchIrc_GetBuffer},
    {LiveBattleMatchIrc_OnUnused, LiveBattleMatchIrc_GetBuffer},
    {LiveBattleMatchIrc_OnReady, LiveBattleMatchIrc_GetBuffer},
};

// clang-format on

// clang-format off
static const GFLNetInitData sLiveBattleMatchIrcNetInit = {
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    {0},
    NULL,
    NULL,
    0,
    {1, 0, 0, 0, 0x80, 0x13, 0, 0},
    HEAPID_USER,
    0xd,
    0xf,
    0x10,
    0xf0,
    0,
    2,
    0x64,
    0x10,
    1,
    0,
    GFL_NET_TYPE_IRC,
    1,
    GFL_NET_GAME_COMMAND_LIVE_BATTLE_IR,
    {0xff, 0xff, 0xff, 0xff},
    0,
    0,
};

// clang-format on

// Whether the other machine is still linked, which the link reports
static int sLiveBattleMatchIrcIsLinked = TRUE;

LiveBattleMatchIrc *LiveBattleMatchIrc_Create(GameData *gameData, HeapID heapId) {
    LiveBattleMatchIrc *irc = GFL_HeapAllocate(heapId, sizeof(LiveBattleMatchIrc), FALSE, "livebattlematch_irc.c", 142);

    MI_CpuFill8(irc, 0, sizeof(LiveBattleMatchIrc));
    irc->heapId = heapId;
    if (GFL_NetIsInitialized()) {
        NetCommand_AddTable(LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA, sLiveBattleMatchIrcCommands,
                            LIVEBATTLEMATCH_IRC_COMMAND_NUMBER, irc);
    }
    return irc;
}

void LiveBattleMatchIrc_Delete(LiveBattleMatchIrc *irc) {
    if (GFL_NetIsInitialized()) {
        NetCommand_RemoveTable(LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA);
    }
    GFL_HeapFree(irc);
}

void LiveBattleMatchIrc_Main(LiveBattleMatchIrc *irc) {
}

BOOL LiveBattleMatchIrc_CheckError(LiveBattleMatchIrc *irc) {
    if (GFL_NetErrorCheck()) {
        if (irc->p_delivery != NULL) {
            DeliveryIrc_End(irc->p_delivery);
            irc->p_delivery = NULL;
        }
        GFL_NetErrorShutdown();
        GFL_NetErrorShowScreen();
        GFL_NetErrorClear();
        return TRUE;
    }
    return FALSE;
}

BOOL LiveBattleMatchIrc_ResetLink(LiveBattleMatchIrc *irc) {
    irc->state = LIVE_IR_LINK_INIT;
    return TRUE;
}

int LiveBattleMatchIrc_StepLink(LiveBattleMatchIrc *irc) {
    switch (irc->state) {
    case LIVE_IR_LINK_INIT:
        GFL_NetInit(&sLiveBattleMatchIrcNetInit, NULL, NULL);
        sLiveBattleMatchIrcIsLinked = TRUE;
        irc->state = LIVE_IR_LINK_WAIT_INIT;
        break;
    case LIVE_IR_LINK_WAIT_INIT:
        if (GFL_NetIsInitialized()) {
            irc->state = LIVE_IR_LINK_REGISTER_COMMANDS;
        }
        break;
    case LIVE_IR_LINK_REGISTER_COMMANDS:
        NetCommand_AddTable(LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA, sLiveBattleMatchIrcCommands,
                            LIVEBATTLEMATCH_IRC_COMMAND_NUMBER, irc);
        NetDevIrc_SetPeerFilter(LiveBattleMatchIrc_OnLinkChanged);
        irc->state = LIVE_IR_LINK_CONNECT;
        break;
    case LIVE_IR_LINK_CONNECT:
        GFL_NetChangeoverConnect(NULL);
        irc->state = LIVE_IR_LINK_WAIT_CONNECT;
        break;
    case LIVE_IR_LINK_WAIT_CONNECT:
        if (GFL_NetGetNegotiatedCount() > 1) {
            irc->state = LIVE_IR_LINK_CONNECTED;
        }
        if (!sLiveBattleMatchIrcIsLinked) {
            irc->state = LIVE_IR_LINK_LOST;
        }
        break;
    case LIVE_IR_LINK_CONNECTED:
        NetDevIrc_SetPeerFilter(NULL);
        return LIVE_IR_RESULT_CONNECTED;
    case LIVE_IR_LINK_LOST:
        NetDevIrc_SetPeerFilter(NULL);
        return LIVE_IR_RESULT_LOST;
    }
    return LIVE_IR_RESULT_WAIT;
}

void LiveBattleMatchIrc_CancelLink(LiveBattleMatchIrc *irc) {
    if (irc->state >= LIVE_IR_LINK_REGISTER_COMMANDS) {
        NetCommand_RemoveTable(LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA);
    }
    NetDevIrc_SetPeerFilter(NULL);
    irc->state = LIVE_IR_CANCEL_START;
}

BOOL LiveBattleMatchIrc_StepCancel(LiveBattleMatchIrc *irc) {
    switch (irc->state) {
    case LIVE_IR_CANCEL_START:
        if (GFL_NetIsInitialized()) {
            GFL_NetExit(NULL);
            irc->state = LIVE_IR_CANCEL_WAIT_END;
        } else {
            irc->state = LIVE_IR_CANCEL_DONE;
        }
        break;
    case LIVE_IR_CANCEL_WAIT_END:
        if (GFL_NetIsEnded()) {
            irc->state = LIVE_IR_CANCEL_DONE;
        }
        break;
    case LIVE_IR_CANCEL_DONE:
        return TRUE;
    }
    return FALSE;
}

BOOL LiveBattleMatchIrc_ResetEnd(LiveBattleMatchIrc *irc) {
    irc->state = LIVE_IR_END_START;
    return TRUE;
}

BOOL LiveBattleMatchIrc_StepEnd(LiveBattleMatchIrc *irc) {
    switch (irc->state) {
    case LIVE_IR_END_START:
        NetCommand_RemoveTable(LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA);
        GFL_NetExit(NULL);
        irc->state = LIVE_IR_END_WAIT_END;
        break;
    case LIVE_IR_END_WAIT_END:
        if (GFL_NetIsEnded()) {
            irc->state = LIVE_IR_END_DONE;
        }
        break;
    case LIVE_IR_END_DONE:
        return TRUE;
    }
    return FALSE;
}

BOOL LiveBattleMatchIrc_SendPlayerData(LiveBattleMatchIrc *irc, WifiBattleMatchPlayer *data) {
    u8 partnerId = GFL_NetGetHandleNetId(NetHandle_GetOwn()) ? 0 : 1;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, partnerId, LIVEBATTLEMATCH_IRC_COMMAND_PLAYER_DATA,
                                       PokemonParty_GetSaveDataSize() + sizeof(WifiBattleMatchPlayer), data, TRUE, TRUE,
                                       TRUE);
}

BOOL LiveBattleMatchIrc_TakePlayerData(LiveBattleMatchIrc *irc, void **data) {
    BOOL arrived = irc->playerDataArrived;

    if (arrived) {
        irc->playerDataArrived = FALSE;
        *data = irc->buffer;
    }
    return arrived;
}

BOOL LiveBattleMatchIrc_SendParty(LiveBattleMatchIrc *irc, PokemonParty *party) {
    u8 partnerId = GFL_NetGetHandleNetId(NetHandle_GetOwn()) ? 0 : 1;
    NetHandle *handle = NetHandle_GetOwn();

    return GFL_NetSendCommandToMachine(handle, partnerId, LIVEBATTLEMATCH_IRC_COMMAND_PARTY,
                                       PokemonParty_GetSaveDataSize(), party, TRUE, TRUE, TRUE);
}

BOOL LiveBattleMatchIrc_TakeParty(LiveBattleMatchIrc *irc, PokemonParty *party) {
    BOOL arrived = irc->partyArrived;

    if (arrived) {
        irc->partyArrived = FALSE;
        MI_CpuCopy8(irc->buffer, party, PokemonParty_GetSaveDataSize());
    }
    return arrived;
}

BOOL LiveBattleMatchIrc_SendReady(LiveBattleMatchIrc *irc, const u32 *flag) {
    u8 partnerId = GFL_NetGetHandleNetId(NetHandle_GetOwn()) ? 0 : 1;

    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), partnerId, LIVEBATTLEMATCH_IRC_COMMAND_READY, sizeof(u32),
                                       flag, TRUE, TRUE, TRUE);
}

BOOL LiveBattleMatchIrc_TakeReady(LiveBattleMatchIrc *irc, u32 *flag) {
    BOOL arrived = irc->readyArrived;

    if (arrived) {
        irc->readyArrived = FALSE;
        MI_CpuCopy8(irc->buffer, flag, sizeof(u32));
    }
    return arrived;
}

void LiveBattleMatchIrc_StartDelivery(LiveBattleMatchIrc *p_work, TournamentEntry *buffer) {
    DeliveryIrcInit init;

    MI_CpuFill8(&init, 0, sizeof(DeliveryIrcInit));
    init.code = LIVEBATTLEMATCH_IRC_DELIVERY_CODE;
    init.data[0].datasize = LIVEBATTLEMATCH_IRC_DELIVERY_SIZE;
    init.data[0].pData = (u8 *)buffer;
    init.unk04 = 0;
    init.heapId = p_work->heapId;
    init.data[0].region = region;
    init.data[0].mask = LIVEBATTLEMATCH_VERSION_MASK;
    init.dataNumber = 1;
    // GFL_ASSERT written out: the game prints the names this code had before, for p_work (p_wk)
    if (!(p_work->p_delivery == NULL)) {
        GFL_DebugAssertFail("", 0, "p_wk->p_delivery == NULL");
    }
    p_work->p_delivery = DeliveryIrc_Init(&init);
    p_work->state = LIVE_IR_DELIVERY_START;
}

int LiveBattleMatchIrc_StepDelivery(LiveBattleMatchIrc *irc) {
    if (irc->p_delivery != NULL) {
        DeliveryIrc_Main(irc->p_delivery);
    }
    switch (irc->state) {
    case LIVE_IR_DELIVERY_START:
        DeliveryIrc_RecvStart(irc->p_delivery);
        irc->state++;
        break;
    case LIVE_IR_DELIVERY_WAIT_RESULT:
        irc->deliveryResult = DeliveryIrc_GetResult(irc->p_delivery);
        if (irc->deliveryResult != DELIVERY_IRC_RESULT_RUNNING) {
            irc->state++;
        }
        break;
    case LIVE_IR_DELIVERY_END:
        DeliveryIrc_End(irc->p_delivery);
        irc->p_delivery = NULL;
        irc->state++;
        break;
    case LIVE_IR_DELIVERY_WAIT_END:
        if (GFL_NetIsNotInitialized()) {
            switch (irc->deliveryResult) {
            case DELIVERY_IRC_RESULT_SUCCESS:
                return LIVE_IR_DELIVERY_RESULT_RECEIVED;
            case DELIVERY_IRC_RESULT_NO_DATA:
                return LIVE_IR_DELIVERY_RESULT_NO_DATA;
            case DELIVERY_IRC_RESULT_DAMAGED:
            default:
                return LIVE_IR_DELIVERY_RESULT_DAMAGED;
            }
        }
        break;
    }
    return LIVE_IR_DELIVERY_RESULT_WAIT;
}

void LiveBattleMatchIrc_ResetDeliveryEnd(LiveBattleMatchIrc *irc) {
    irc->state = LIVE_IR_DELIVERY_END_START;
}

BOOL LiveBattleMatchIrc_StepDeliveryEnd(LiveBattleMatchIrc *irc) {
    if (irc->p_delivery != NULL) {
        DeliveryIrc_Main(irc->p_delivery);
    }
    switch (irc->state) {
    case LIVE_IR_DELIVERY_END_START:
        if (irc->p_delivery != NULL) {
            DeliveryIrc_End(irc->p_delivery);
            irc->p_delivery = NULL;
        }
        irc->state++;
        break;
    case LIVE_IR_DELIVERY_END_WAIT_END:
        if (GFL_NetIsNotInitialized()) {
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void LiveBattleMatchIrc_OnPlayerData(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    LiveBattleMatchIrc *irc = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        irc->playerDataArrived = TRUE;
    }
}

static void LiveBattleMatchIrc_OnParty(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    LiveBattleMatchIrc *irc = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        irc->partyArrived = TRUE;
    }
}

static void LiveBattleMatchIrc_OnUnused(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    LiveBattleMatchIrc *irc = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        irc->unusedArrived = TRUE;
    }
}

static void LiveBattleMatchIrc_OnReady(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    LiveBattleMatchIrc *irc = arg;

    if (handle == NetHandle_GetOwn() && netId != GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        irc->readyArrived = TRUE;
    }
}

static void *LiveBattleMatchIrc_GetBuffer(int netId, void *data, int size) {
    LiveBattleMatchIrc *irc = data;

    if (netId == GFL_NetGetHandleNetId(NetHandle_GetOwn())) {
        GFL_ASSERT(0);
        return NULL;
    }
    return irc->buffer;
}

static BOOL LiveBattleMatchIrc_OnLinkChanged(int a, int b) {
    BOOL linked = a == b;

    sLiveBattleMatchIrcIsLinked = linked;
    return linked;
}
