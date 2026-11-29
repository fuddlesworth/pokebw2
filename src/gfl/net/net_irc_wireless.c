#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_irc_wireless.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "nitro/os.h"

// How many MAC addresses are collected over infrared
#define _COLLECTMAC_NUMBER 4
// The four machines of the games that change over, the multi battle and the musical, whose MAC addresses the
// infrared link collects
#define _FOUR_MACHINE_GAME_NUMBER 4

typedef struct {
    int num;
    u8 macs[_COLLECTMAC_NUMBER][8];
} NetIwCollectMac;

typedef struct {
    // The init data the networks are started with, the game's with the callbacks below swapped for this file's
    GFLNetInitData aNetInit;
    void *work;
    // The filter of the infrared machines to link with (NetIw_SetPeerFilter)
    GFLNetPeerFilter peerFilter;
    // The game's callbacks from its init data
    void *(*getBeaconData)(void *work);
    int (*getBeaconSize)(void *work);
    void (*exitCallback)(void *work);
    // Called once the wireless network is connected
    void (*connectCallback)(void *work);
    // Called when the infrared link changes, with whether it is up
    void (*linkChangedCallback)(void *work, BOOL linked);
    // Called when the infrared network has ended
    void (*irEndedCallback)(void *work);
    NetIwCollectMac collect;
    // The game's beacon data, which the beacons send after the collected MAC addresses
    u8 gameBeacon[0x4c];
    // Frames left to wait
    u8 timer;
    // Set from the infrared link until the wireless network starts, while the networks are switched
    u8 switchingToWireless;
    // Set when the network has connected and when it has ended
    u8 connected;
    u8 ended;
    // The game's MP mode and machine count, which the infrared network does not use
    u8 bMPMode;
    // This machine's ID once connected over infrared, 0 for the parent
    u8 netId;
    // The ID to use in place of netId, plus 1, or 0
    u8 netIdOverride;
    u8 maxConnectNumber;
    // How many machines linked over infrared
    u8 linkedCount;
    u8 state;
    // Set by NetIw_OverrideNetId
    u8 netIdOverridden;
    u8 gameCommandBase;
} NetIrcWireless;

// The steps of the changeover from the infrared link to the wireless one: the machines meet over infrared, swap
// the MAC addresses they collected, and start the wireless network to find each other's beacons by them
enum {
    // Waits for the infrared link to connect
    NETIW_STATE_WAIT_LINK,
    // Waits for the timing pair that the other machines answer
    NETIW_STATE_WAIT_LINK_TIMING,
    // Sends the base command that ends the infrared network: the parent sends the exit request, 1, which ends it; a
    // child sends 16, the base table's spare, which does nothing
    NETIW_STATE_SEND_EXIT,
    // Waits for the infrared network to end, and calls irEnded
    NETIW_STATE_WAIT_EXITED,
    // Starts the infrared link again, to exchange the collected MAC addresses
    NETIW_STATE_START_MAC_EXCHANGE,
    // Waits for it, sets the peer filter and connects the changeover
    NETIW_STATE_WAIT_MAC_EXCHANGE_STARTED,
    // Sends the MAC addresses it collected
    NETIW_STATE_SEND_MACS,
    // Sends the command that ends the exchange
    NETIW_STATE_SEND_MAC_EXCHANGE_EXIT,
    // Waits for it to end, and calls irEnded
    NETIW_STATE_WAIT_MAC_EXCHANGE_ENDED,
    // Starts the wireless network, with the game command base and the callbacks of its own
    NETIW_STATE_START_WIRELESS,
    // Waits for it; the parent serves, a four-machine child scans, and the others start as children
    NETIW_STATE_WAIT_WIRELESS_STARTED,
    // Finds the parent's beacon by the collected MAC addresses, and starts as its child
    NETIW_STATE_FIND_PARENT_BEACON,
    // Sends the negotiation
    NETIW_STATE_SEND_NEGOTIATION,
    // Waits for the machines to negotiate, and calls the connection callback
    NETIW_STATE_WAIT_NEGOTIATED,
    // Starts the infrared link again, for the next machine
    NETIW_STATE_START_LINK_AGAIN,
    // Waits for it, sets the peer filter and connects the changeover
    NETIW_STATE_WAIT_LINK_AGAIN_STARTED,
    // The link is connected: sends the timing pair and starts the changeover
    NETIW_STATE_LINK_AGAIN_CONNECTED,
    // Waits for the timing pair, then sends the command that ends the link
    NETIW_STATE_SEND_LINK_AGAIN_EXIT,
    // Waits for it, counts the machine, and repeats the link or goes on wireless
    NETIW_STATE_WAIT_LINK_AGAIN_ENDED,
};

static NetIrcWireless *NetIwSystem;

static void NetIw_ConnectedCallback(void *work);
static void NetIw_EndedCallback(void *work);
static void NetIw_SetState(NetIrcWireless *sys, int state);
static void *NetIw_GetBeaconData(void *work);
static int NetIw_GetBeaconSize(void *work);

const GFLNetInitData *NetIw_Start(const GFLNetInitData *pNetInit, void *work) {
    NetIrcWireless *sys;

    if (NetIwSystem != NULL && NetIwSystem->switchingToWireless == TRUE) {
        return pNetInit;
    }
    sys =
        GFL_HeapAllocate(HEAPID_TAIL(pNetInit->parentHeapId), sizeof(NetIrcWireless), TRUE, "net_irc_wireless.c", 114);
    sys->aNetInit = *pNetInit;
    sys->work = work;
    sys->exitCallback = pNetInit->endCallback;
    sys->getBeaconData = pNetInit->getBeaconData;
    sys->getBeaconSize = pNetInit->getBeaconSize;
    sys->aNetInit.bNetType = GFL_NET_TYPE_IRC;
    sys->aNetInit.endCallback = NetIw_EndedCallback;
    sys->aNetInit.getBeaconData = NetIw_GetBeaconData;
    sys->aNetInit.getBeaconSize = NetIw_GetBeaconSize;
    sys->bMPMode = sys->aNetInit.bMPMode;
    sys->aNetInit.bMPMode = FALSE;
    sys->maxConnectNumber = sys->aNetInit.maxConnectNumber;
    NetIwSystem = sys;
    GCTX_HIDBlockSleep(0x20);
    return &NetIwSystem->aNetInit;
}

void NetIw_Free(void) {
    if (NetIwSystem != NULL) {
        GCTX_HIDUnblockSleep(0x20);
        GFL_HeapFree(NetIwSystem);
        NetIwSystem = NULL;
    }
}

void NetIw_FreeIfIdle(void) {
    if (NetIwSystem != NULL && NetIwSystem->switchingToWireless == 0) {
        NetIw_Free();
    }
}

BOOL NetIw_IsRunning(void) {
    if (NetIwSystem != NULL) {
        return TRUE;
    }
    return FALSE;
}

void NetIw_SetPeerFilter(GFLNetPeerFilter filter) {
    NetIwSystem->peerFilter = filter;
}

void (*NetIw_SetCallbacks(void (*connected)(void *work), void (*linkChanged)(void *work, BOOL linked),
                          void (*irEnded)(void *work)))(void *work) {
    if (NetIwSystem == NULL) {
        return connected;
    }
    if (connected != NULL) {
        NetIwSystem->connectCallback = connected;
    }
    if (linkChanged != NULL) {
        NetIwSystem->linkChangedCallback = linkChanged;
    }
    if (irEnded != NULL) {
        NetIwSystem->irEndedCallback = irEnded;
    }
    return NetIw_ConnectedCallback;
}

void NetIw_AddCollectedMac(const u8 *mac) {
    int i;
    u8 empty[6];
    u8 *p = empty;

    if (NetIwSystem == NULL) {
        return;
    }
    for (i = 0; i < _COLLECTMAC_NUMBER; i++) {
        if (GFL_STD_MemCmp(mac, NetIwSystem->collect.macs[i], 6) == 0) {
            return;
        }
    }
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    *p++ = 0;
    for (i = 0; i < _COLLECTMAC_NUMBER; i++) {
        if (GFL_STD_MemCmp(empty, NetIwSystem->collect.macs[i], 6) == 0) {
            MI_CpuCopy8(mac, NetIwSystem->collect.macs[i], 6);
            NetIwSystem->collect.num = i;
            return;
        }
    }
    NetState_SetError(1);
}

void NetIw_GetCollectedMac(u8 *mac, int index) {
    if (NetIwSystem != NULL) {
        MI_CpuCopy8(NetIwSystem->collect.macs[index], mac, 6);
    } else {
        GFL_ASSERT(0);
    }
}

static void NetIw_ConnectedCallback(void *work) {
    if (NetIwSystem != NULL) {
        NetIwSystem->connected = TRUE;
        if (NetIwSystem->netIdOverride != 0) {
            NetIwSystem->netId = NetIwSystem->netIdOverride - 1;
        } else {
            NetIwSystem->netId = NetSystem_GetNetId();
        }
    }
}

static void NetIw_EndedCallback(void *work) {
    if (NetIwSystem != NULL) {
        NetIwSystem->ended = TRUE;
    }
}

static void NetIw_SetState(NetIrcWireless *sys, int state) {
    sys->state = state;
}

void NetIw_Update(void) {
    NetIrcWireless *sys = NetIwSystem;

    if (sys == NULL) {
        return;
    }
    switch (sys->state) {
    case NETIW_STATE_WAIT_LINK:
        if (sys->connected == TRUE) {
            sys->switchingToWireless = TRUE;
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 3, 0);
            NetIw_SetState(sys, NETIW_STATE_WAIT_LINK_TIMING);
        }
        break;
    case NETIW_STATE_WAIT_LINK_TIMING:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 3, 0)) {
            NetIw_SetState(sys, NETIW_STATE_SEND_EXIT);
        }
        break;
    case NETIW_STATE_SEND_EXIT:
        if (NetSystem_GetNetId() == 0) {
            if (GFL_NetSendCommand(NetHandle_GetOwn(), 1, 0, NULL)) {
                NetIw_SetState(sys, NETIW_STATE_WAIT_EXITED);
                sys->timer = 200;
            }
        } else if (GFL_NetSendCommand(NetHandle_GetOwn(), 16, 0, NULL)) {
            NetIw_SetState(sys, NETIW_STATE_WAIT_EXITED);
        }
        break;
    case NETIW_STATE_WAIT_EXITED:
        sys->timer--;
        if (GFL_NetIsNotInitialized()) {
            if (NetIwSystem->irEndedCallback != NULL) {
                NetIwSystem->irEndedCallback(NetIwSystem->work);
            }
            if (sys->netIdOverridden && sys->aNetInit.maxConnectNumber == _FOUR_MACHINE_GAME_NUMBER &&
                sys->netId == 0) {
                NetIw_SetState(sys, NETIW_STATE_START_LINK_AGAIN);
                sys->linkedCount++;
            } else if (sys->netId == 0 && sys->aNetInit.maxConnectNumber == _FOUR_MACHINE_GAME_NUMBER) {
                sys->linkedCount++;
                GFL_NetExit(NULL);
                sys->linkChangedCallback(sys->work, TRUE);
                NetIw_SetState(sys, NETIW_STATE_START_MAC_EXCHANGE);
            } else {
                sys->linkChangedCallback(sys->work, FALSE);
                NetIw_SetState(sys, NETIW_STATE_START_WIRELESS);
            }
        }
        if (sys->timer == 0) {
            GFL_NetExit(NULL);
        }
        break;
    case NETIW_STATE_START_MAC_EXCHANGE:
        if (!GFL_NetIsInitialized()) {
            sys->aNetInit.bNetType = GFL_NET_TYPE_IRC;
            sys->aNetInit.endCallback = NetIw_EndedCallback;
            if (sys->gameCommandBase != 0) {
                sys->aNetInit.gameCommandBase = sys->gameCommandBase;
            }
            sys->connected = FALSE;
            sys->ended = FALSE;
            GFL_NetInit(&sys->aNetInit, NULL, sys->work);
            NetIw_SetState(sys, NETIW_STATE_WAIT_MAC_EXCHANGE_STARTED);
        }
        break;
    case NETIW_STATE_WAIT_MAC_EXCHANGE_STARTED:
        if (GFL_NetIsInitialized() == TRUE) {
            GFL_NetGetSystem()->pDevTable->setPeerFilter(NetIwSystem->peerFilter);
            GFL_NetChangeoverConnect(NetIw_ConnectedCallback);
            NetIw_SetState(sys, NETIW_STATE_SEND_MACS);
        }
        break;
    case NETIW_STATE_SEND_MACS:
        if (sys->connected == TRUE) {
            sys->switchingToWireless = TRUE;
            if (GFL_NetSendCommand(NetHandle_GetOwn(), 9, sizeof(NetIwCollectMac), &NetIwSystem->collect)) {
                NetIw_SetState(sys, NETIW_STATE_SEND_MAC_EXCHANGE_EXIT);
            }
        }
        break;
    case NETIW_STATE_SEND_MAC_EXCHANGE_EXIT:
        if (sys->connected == TRUE && GFL_NetSendCommand(NetHandle_GetOwn(), 1, 0, NULL)) {
            GFL_NetSetTimeout(200);
            NetIw_SetState(sys, NETIW_STATE_WAIT_MAC_EXCHANGE_ENDED);
        }
        break;
    case NETIW_STATE_WAIT_MAC_EXCHANGE_ENDED:
        if (GFL_NetIsNotInitialized()) {
            if (NetIwSystem->irEndedCallback != NULL) {
                NetIwSystem->irEndedCallback(NetIwSystem->work);
            }
            NetIw_SetState(sys, NETIW_STATE_START_WIRELESS);
        }
        break;
    case NETIW_STATE_START_WIRELESS:
        if (GFL_NetIsNotInitialized()) {
            if (sys->gameCommandBase != 0) {
                sys->aNetInit.negotiationCommandBase = 0;
                sys->aNetInit.gameCommandBase = sys->gameCommandBase;
            }
            sys->aNetInit.bNetType = GFL_NET_TYPE_WIRELESS;
            sys->aNetInit.endCallback = sys->exitCallback;
            sys->aNetInit.bMPMode = sys->bMPMode;
            GFL_NetInit(&sys->aNetInit, NULL, sys->work);
            NetIwSystem->switchingToWireless = FALSE;
            NetIw_SetState(sys, NETIW_STATE_WAIT_WIRELESS_STARTED);
        }
        break;
    case NETIW_STATE_WAIT_WIRELESS_STARTED:
        if (GFL_NetIsInitialized() == TRUE) {
            if (sys->netId == 0) {
                GFL_NetStartServer();
                NetIw_SetState(sys, NETIW_STATE_SEND_NEGOTIATION);
            } else if (sys->aNetInit.maxConnectNumber == _FOUR_MACHINE_GAME_NUMBER) {
                GFL_NetStartScan();
                NetIw_SetState(sys, NETIW_STATE_FIND_PARENT_BEACON);
            } else {
                GFL_NetStartAsParent(sys->collect.macs[0]);
                NetIw_SetState(sys, NETIW_STATE_SEND_NEGOTIATION);
            }
        }
        break;
    case NETIW_STATE_FIND_PARENT_BEACON: {
        int index = 0;
        u8 mac[6];
        int i;

        // Find the beacon of the machine that collected this machine's MAC address
        OS_GetMacAddress(mac);
        for (;;) {
            NetIwCollectMac *collect = GFL_NetGetBeaconData(index);

            if (collect == NULL) {
                break;
            }
            for (i = 0; i < _COLLECTMAC_NUMBER; i++) {
                if (GFL_STD_MemCmp(mac, collect->macs[i], 6) == 0) {
                    GFL_NetStartAsChild(GFL_NetGetBeaconMac(index));
                    NetIw_SetState(sys, NETIW_STATE_SEND_NEGOTIATION);
                    break;
                }
            }
            index++;
        }
        break;
    }
    case NETIW_STATE_SEND_NEGOTIATION:
        if (sys->netId == 0) {
            if (NetHandle_CountNegotiated() != 0 && NetHandle_SendNegotiation() == TRUE) {
                NetIw_SetState(sys, NETIW_STATE_WAIT_NEGOTIATED);
            }
        } else if (NetHandle_SendNegotiation() == TRUE) {
            NetIw_SetState(sys, NETIW_STATE_WAIT_NEGOTIATED);
        }
        break;
    case NETIW_STATE_WAIT_NEGOTIATED:
        if (sys->netId != 0) {
            if (sys->connectCallback != NULL) {
                sys->connectCallback(sys->work);
            }
            NetIw_FreeIfIdle();
        } else if (NetHandle_CountNegotiated() >= sys->maxConnectNumber) {
            if (sys->connectCallback != NULL) {
                sys->connectCallback(sys->work);
            }
            NetIw_FreeIfIdle();
        }
        break;
    case NETIW_STATE_START_LINK_AGAIN:
        if (!GFL_NetIsInitialized()) {
            sys->aNetInit.bNetType = GFL_NET_TYPE_IRC;
            sys->aNetInit.endCallback = NetIw_EndedCallback;
            sys->connected = FALSE;
            sys->ended = FALSE;
            GFL_NetInit(&sys->aNetInit, NULL, sys->work);
            NetIw_SetState(sys, NETIW_STATE_WAIT_LINK_AGAIN_STARTED);
        }
        break;
    case NETIW_STATE_WAIT_LINK_AGAIN_STARTED:
        if (GFL_NetIsInitialized() == TRUE) {
            GFL_NetGetSystem()->pDevTable->setPeerFilter(NetIwSystem->peerFilter);
            GFL_NetChangeoverConnect(NetIw_ConnectedCallback);
            NetIw_SetState(sys, NETIW_STATE_LINK_AGAIN_CONNECTED);
        }
        break;
    case NETIW_STATE_LINK_AGAIN_CONNECTED:
        if (sys->connected == TRUE) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 3, 0);
            NetIwSystem->switchingToWireless = TRUE;
            NetIw_SetState(sys, NETIW_STATE_SEND_LINK_AGAIN_EXIT);
        }
        break;
    case NETIW_STATE_SEND_LINK_AGAIN_EXIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 3, 0) &&
            GFL_NetSendCommand(NetHandle_GetOwn(), 1, 0, NULL)) {
            NetIw_SetState(sys, NETIW_STATE_WAIT_LINK_AGAIN_ENDED);
            sys->timer = 200;
        }
        break;
    case NETIW_STATE_WAIT_LINK_AGAIN_ENDED:
        sys->timer--;
        if (GFL_NetIsNotInitialized() || sys->timer == 0) {
            if (NetIwSystem->irEndedCallback != NULL) {
                NetIwSystem->irEndedCallback(NetIwSystem->work);
            }
            if (sys->netIdOverridden && sys->linkedCount < _FOUR_MACHINE_GAME_NUMBER - 1) {
                sys->linkedCount++;
                if (sys->linkedCount >= _FOUR_MACHINE_GAME_NUMBER - 1) {
                    NetIw_SetState(sys, NETIW_STATE_START_WIRELESS);
                } else {
                    NetIw_SetState(sys, NETIW_STATE_START_LINK_AGAIN);
                }
            } else {
                NetIw_SetState(sys, NETIW_STATE_START_WIRELESS);
            }
        }
        break;
    }
}

static void *NetIw_GetBeaconData(void *work) {
    NetIrcWireless *sys = NetIwSystem;

    if (sys == NULL) {
        return NULL;
    }
    MI_CpuCopy8(sys->getBeaconData(work), sys->gameBeacon, sizeof(sys->gameBeacon));
    return &sys->collect;
}

static int NetIw_GetBeaconSize(void *work) {
    NetIrcWireless *sys = NetIwSystem;

    if (sys == NULL) {
        return 0;
    }
    return sys->getBeaconSize(work) + sizeof(NetIwCollectMac);
}

void NetIw_RecvCollectedMacs(int netId, int size, const void *data, void *work, NetHandle *handle) {
    NetIwCollectMac *pTemp = data;
    int i;
    int num;

    // clang-format off
    // GFL_ASSERT written out: the game prints the names this code had before, for _COLLECTMAC_NUMBER (_COLLECTMAC_NUM)
    if (!(pTemp->num<_COLLECTMAC_NUMBER)) {
        GFL_DebugAssertFail("", 0, "pTemp->num<_COLLECTMAC_NUM");
    }
    // clang-format on
    num = pTemp->num;
    if (num > _COLLECTMAC_NUMBER) {
        num = _COLLECTMAC_NUMBER;
    }
    for (i = 0; i < num; i++) {
        NetIw_AddCollectedMac(pTemp->macs[i]);
    }
}

BOOL NetIw_FinishCollecting(void) {
    if (NetIwSystem == NULL) {
        return FALSE;
    }
    if (NetIwSystem->state == NETIW_STATE_LINK_AGAIN_CONNECTED) {
        NetIwSystem->maxConnectNumber = NetIwSystem->linkedCount + 1;
        GFL_NetExit(NULL);
        NetIwSystem->state = NETIW_STATE_START_WIRELESS;
        return TRUE;
    }
    return FALSE;
}

void NetIw_OverrideNetId(int netId) {
    // GFL_ASSERT written out: the game prints the names this code had before, for NetIwSystem (NetIwSys)
    if (!(NetIwSystem)) {
        GFL_DebugAssertFail("", 0, "NetIwSys");
    }
    if (NetIwSystem != NULL) {
        NetIwSystem->netIdOverride = netId + 1;
        NetIwSystem->netIdOverridden = TRUE;
    }
}

u8 NetIw_GetLinkedCount(void) {
    if (NetIwSystem == NULL) {
        return 0;
    }
    return NetIwSystem->linkedCount;
}

void NetIw_SetGameCommandBase(int gameCommandBase) {
    // GFL_ASSERT written out: the game prints the names this code had before, for NetIwSystem (NetIwSys)
    if (!(NetIwSystem)) {
        GFL_DebugAssertFail("", 0, "NetIwSys");
    }
    if (NetIwSystem != NULL) {
        NetIwSystem->gameCommandBase = gameCommandBase;
    }
}
