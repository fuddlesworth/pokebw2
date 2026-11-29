// The ROM names this file net.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_irc_wireless.h"
#include "gfl/net/net_lower_data.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/save/save_backup_card.h"

// The infrared packets' size limit
#define GFL_NET_IRC_SEND_MAX 0x80

static struct {
    // The heap net.c makes its heaps under, once GFL_NetBoot has made it
    HeapID parentHeapId;
    // The offset of BG 1 of the main engine
    int bg1Y;
    GFLNetSystem *pNet;
    int bg1X;
} sNet;

static void GFL_NetFinishExit(void *work);
static void GFL_NetSetInitIconPosition(int x, int y);
static void GFL_NetRefreshIcon(void);

void GFL_NetBoot(int libraryHeapId, int unused, HeapID parentHeapId, HeapID heapId) {
    const GFLNetDevTable *pDevTable = NetDefine_LoadDevice(GFL_NET_TYPE_WIFI);

    if (pDevTable != NULL) {
        pDevTable->prepare(libraryHeapId, unused);
    }
    NetDefine_UnloadDevice(GFL_NET_TYPE_WIFI);
    if (parentHeapId != heapId) {
        sNet.parentHeapId = heapId;
        GFL_HeapCreateChild(parentHeapId, heapId, 0x9e80);
    }
    WmIcon_SetPosition(0, 0);
    WmIcon_Delete();
}

void GFL_NetInit(const GFLNetInitData *pNetInit, void (*callback)(void *work), void *work) {
    GFLNetSystem *pNet;

    if (sNet.parentHeapId != 0) {
        GFL_HeapCreateChild(sNet.parentHeapId, pNetInit->heapId, 0x7800);
    } else {
        GFL_HeapCreateChild(pNetInit->parentHeapId, pNetInit->heapId, 0x7800);
    }
    pNet = GFL_HeapAllocate(pNetInit->heapId, sizeof(GFLNetSystem), TRUE, "net.c", 106);
    sNet.pNet = pNet;
    pNet->rejectNegotiated = TRUE;
    pNet->pDevTable = NetDefine_LoadDevice(pNetInit->bNetType);
    GFL_ASSERT(pNet->pDevTable);
    if (pNetInit->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
        pNetInit = NetIw_Start(pNetInit, work);
    }
    MI_CpuCopy8(pNetInit, &pNet->aNetInit, sizeof(GFLNetInitData));
    switch (pNetInit->bNetType) {
    case GFL_NET_TYPE_WIFI:
    case GFL_NET_TYPE_WIFI_LOBBY:
    case GFL_NET_TYPE_WIFI_GTS:
        pNet->pDevTable->prepare(pNetInit->parentHeapId, 0);
        GFL_HeapCreateChild(pNetInit->parentHeapId, pNetInit->wifiHeapId | HEAPID_TAIL_BIT, pNetInit->wifiHeapSize);
        break;
    case GFL_NET_TYPE_IRC:
    case GFL_NET_TYPE_IRC_WIRELESS:
        GFL_ASSERT(pNetInit->maxSendSize <= GFL_NET_IRC_SEND_MAX);
        if (sNet.parentHeapId != 0) {
            GFL_HeapCreateChild(sNet.parentHeapId, pNetInit->ircHeapId, 0x1b00);
        } else {
            GFL_HeapCreateChild(pNetInit->parentHeapId, pNetInit->ircHeapId, 0x1b00);
        }
        break;
    case GFL_NET_TYPE_WIRELESS:
    case GFL_NET_TYPE_WIRELESS_LISTEN:
        break;
    default:
        GFL_ASSERT(0);
        return;
    }
    pNet->devWork = work;
    NetState_Start(pNetInit->heapId, callback);
    NetHandle_InitAll(pNet);
    NetCommand_Init(pNetInit->gameCommandBase << 8, pNetInit->commandTable, pNetInit->commandNumber, pNet->devWork,
                    pNetInit->heapId);
    if (pNetInit->bNetType != GFL_NET_TYPE_IRC && pNetInit->bNetType != GFL_NET_TYPE_IRC_WIRELESS) {
        BOOL isWifi = FALSE;

        if (pNetInit->bNetType == GFL_NET_TYPE_WIFI || pNetInit->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
            isWifi = TRUE;
        }
        WmIcon_Create(pNetInit->iconX, pNetInit->iconY, isWifi, pNetInit->heapId);
    }
}

BOOL GFL_NetIsInitialized(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet == NULL) {
        return FALSE;
    }
    return pNet->pDevTable->isRunning();
}

BOOL GFL_NetIsEnded(void) {
    if (GFL_NetGetSystem() == NULL) {
        return TRUE;
    }
    return FALSE;
}

static void GFL_NetFinishExit(void *work) {
    GFLNetSystem *pNet = GFL_NetGetSystem();
    HeapID heapId = pNet->aNetInit.heapId;
    HeapID wifiHeapId = pNet->aNetInit.wifiHeapId;
    HeapID ircHeapId = pNet->aNetInit.ircHeapId;
    u8 type = pNet->aNetInit.bNetType;

    if (pNet->exitCallback != NULL) {
        pNet->exitCallback(pNet->devWork);
    }
    if (pNet->aNetInit.endCallback != NULL) {
        pNet->aNetInit.endCallback(pNet->devWork);
    }
    NetHandle_FreeAll(pNet);
    NetDefine_UnloadDevice(type);
    GFL_HeapFree(pNet);
    sNet.pNet = NULL;
    switch (type) {
    case GFL_NET_TYPE_WIFI:
    case GFL_NET_TYPE_WIFI_LOBBY:
    case GFL_NET_TYPE_WIFI_GTS:
        GFL_HeapDelete(wifiHeapId);
        break;
    case GFL_NET_TYPE_IRC:
    case GFL_NET_TYPE_IRC_WIRELESS:
        GFL_HeapDelete(ircHeapId);
        break;
    case GFL_NET_TYPE_WIRELESS:
    case GFL_NET_TYPE_WIRELESS_LISTEN:
        break;
    default:
        GFL_ASSERT(0);
        return;
    }
    GFL_HeapDelete(heapId);
    GCTX_HIDUnblockSleep(4);
}

BOOL GFL_NetExit(void (*callback)(void *work)) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    NetIw_FreeIfIdle();
    if (pNet != NULL) {
        u8 type = pNet->aNetInit.bNetType;

        pNet->exitCallback = callback;
        if (type == GFL_NET_TYPE_WIFI) {
            NetState_EndWifi(GFL_NetFinishExit);
        } else {
            NetState_End(GFL_NetFinishExit);
        }
        WmIcon_Delete();
        return TRUE;
    }
    return FALSE;
}

void GFL_NetCancelEnd(void) {
    NetState_CancelEnd();
}

void *GFL_NetGetBeaconData(int index) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet == NULL) {
        return NULL;
    }
    return pNet->pDevTable->getBeaconData(index);
}

u8 *GFL_NetGetBeaconMac(int index) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    return pNet->pDevTable->getBeaconMac(index);
}

BOOL GFL_NetMainWhileWaiting(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    NetLdata_Update();
    NetIw_Update();
    if (NetState_Update()) {
        return TRUE;
    }
    if (pNet == NULL) {
        return TRUE;
    }
    WmIcon_Update();
    NetHandle_Update();
    NetSystem_Update();
    return NetSystem_IsDataShareOk();
}

void GFL_NetUpdateDevice(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (!NetState_Update() && pNet != NULL && pNet->pDevTable != NULL) {
        u8 type = GFL_NetGetInitData()->bNetType;

        if (type != GFL_NET_TYPE_WIFI && type != GFL_NET_TYPE_WIFI_LOBBY) {
            pNet->pDevTable->update(0);
        }
    }
}

void GFL_NetStartAsParent(const u8 *mac) {
    NetState_ConnectMac(mac, TRUE);
}

void GFL_NetStartAsChild(const u8 *mac) {
    NetState_ConnectMac(mac, FALSE);
}

void GFL_NetStartScan(void) {
    NetState_StartScan();
}

void GFL_NetStartServer(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    switch (pNet->aNetInit.bNetType) {
    case GFL_NET_TYPE_WIFI:
    case GFL_NET_TYPE_WIFI_LOBBY:
        NetState_ConnectWifiAny();
        break;
    case GFL_NET_TYPE_WIRELESS:
    case GFL_NET_TYPE_WIRELESS_LISTEN:
        NetState_StartParent(pNet->aNetInit.heapId);
        break;
    }
}

void GFL_NetIwChangeoverConnect(void (*callback)(void *work), void (*linkChanged)(void *work, BOOL linked),
                                void (*irEnded)(void *work)) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (NetIw_IsRunning() == TRUE) {
        callback = NetIw_SetCallbacks(callback, linkChanged, irEnded);
    }
    NetState_StartChangeover(pNet->aNetInit.heapId, callback, 1);
}

void GFL_NetIwSetGameCommandBase(int gameCommandBase) {
    NetIw_SetGameCommandBase(gameCommandBase);
}

void GFL_NetIwGetCollectedMac(u8 *mac, int index) {
    NetIw_GetCollectedMac(mac, index);
}

void GFL_NetIwSetPeerFilter(GFLNetPeerFilter filter) {
    NetIw_SetPeerFilter(filter);
}

void GFL_NetIwFree(void) {
    NetIw_Free();
}

void GFL_NetChangeoverConnect(void (*callback)(void *work)) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    NetState_StartChangeover(pNet->aNetInit.heapId, callback, 1);
}

void GFL_NetStartSearch(int unused) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    NetState_StartSearch();
}

void GFL_NetHoldScan(int unused) {
    if (GFL_NetIsInitialized()) {
        NetSystem_HoldScan(unused);
    }
}

void GFL_NetSetChangeoverMode(int mode, int useParentMac, const u8 *mac) {
    NetState_SetChangeoverMode(mode, useParentMac, mac);
}

BOOL GFL_NetIwFinishCollecting(void) {
    return NetIw_FinishCollecting();
}

void GFL_NetIwOverrideNetId(int netId) {
    NetIw_OverrideNetId(netId);
}

u8 GFL_NetIwGetLinkedCount(void) {
    return NetIw_GetLinkedCount();
}

void GFL_NetSetTimeout(int frames) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->pDevTable != NULL) {
        pNet->pDevTable->setTimeout(frames);
    }
}

u8 GFL_NetGetHandleNetId(NetHandle *handle) {
    return NetHandle_GetNetId(handle);
}

int GFL_NetGetNegotiatedCount(void) {
    return NetHandle_CountNegotiated();
}

BOOL GFL_NetIsNegotiated(u8 netId) {
    if (GFL_NetGetSystem() == NULL) {
        return FALSE;
    }
    return NetHandle_IsNegotiated(NetHandle_Get(netId));
}

void GFL_NetSetAcceptConnect(NetHandle *handle, int accept) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->pDevTable->setAcceptConnect != NULL) {
        pNet->pDevTable->setAcceptConnect(accept);
    }
}

BOOL GFL_NetIsNotInitialized(void) {
    if (sNet.pNet == NULL) {
        return TRUE;
    }
    if (!GFL_NetGetSystem()->pDevTable->isRunning()) {
        return TRUE;
    }
    return FALSE;
}

static void GFL_NetSetInitIconPosition(int x, int y) {
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (ini != NULL) {
        ini->iconX = x;
        ini->iconY = y;
    }
}

BOOL GFL_NetIsInfrared(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet != NULL &&
        (pNet->aNetInit.bNetType == GFL_NET_TYPE_IRC || pNet->aNetInit.bNetType == GFL_NET_TYPE_IRC_WIRELESS)) {
        return TRUE;
    }
    return FALSE;
}

BOOL GFL_NetIsWifi(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet != NULL &&
        (pNet->aNetInit.bNetType == GFL_NET_TYPE_WIFI || pNet->aNetInit.bNetType == GFL_NET_TYPE_WIFI_LOBBY)) {
        return TRUE;
    }
    return FALSE;
}

static void GFL_NetRefreshIcon(void) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (getLockIDStatus() == TRUE) {
        GFL_ASSERT(0);
        return;
    }
    if (pNet != NULL && ini->bNetType != GFL_NET_TYPE_IRC) {
        BOOL isWifi = FALSE;

        if (pNet->aNetInit.bNetType == GFL_NET_TYPE_WIFI || pNet->aNetInit.bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
            isWifi = TRUE;
        }
        WmIcon_Create(pNet->aNetInit.iconX, pNet->aNetInit.iconY, isWifi, pNet->aNetInit.heapId);
    } else {
        WmIcon_Delete();
    }
}

void GFL_NetSetIconScreen(BOOL top, HeapID heapId) {
    GFL_NetSetInitIconPosition(240, 0);
    WmIcon_SetScreen(top, heapId);
    GFL_NetRefreshIcon();
}

BOOL GFL_NetIsParent(void) {
    BOOL ret = FALSE;

    if (NetSystem_GetNetId() == 0) {
        ret = TRUE;
    }
    return ret;
}

BOOL GFL_NetIsHandleNegotiated(NetHandle *handle) {
    if (handle->state == NET_HANDLE_STATE_NEGOTIATED) {
        return TRUE;
    }
    return FALSE;
}

BOOL GFL_NetSendCommand(NetHandle *handle, int command, u16 size, const void *data) {
    GFLNetInitData *ini = GFL_NetGetInitData();

    return NetSystem_QueueCommand(command, (u8 *)data, size, 0, NetHandle_GetNetId(handle), 0xff, FALSE);
}

BOOL GFL_NetSendCommandToMachine(NetHandle *handle, u8 sendID, u16 command, u32 size, const void *data, u32 unused,
                                 BOOL noDuplicate, BOOL noCopy) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    u8 dest = 0xff;

    if (!GFL_NetIsHandleNegotiated(handle) && command >= GFL_NET_COMMAND_BASE_COUNT) {
        return FALSE;
    }
    if (noDuplicate && NetSystem_HasQueuedCommand(command, NetHandle_GetNetId(handle))) {
        return FALSE;
    }
    if (sendID != GFL_NET_NETID_SERVER) {
        GFL_ASSERT(sendID < 7);
        dest = 1 << sendID;
    }
    return NetSystem_QueueCommand(command, (u8 *)data, size, unused, NetHandle_GetNetId(handle), dest, noCopy);
}

BOOL GFL_NetSendCommandToBits(NetHandle *handle, int dest, u16 command, int size, const void *data, u32 unused,
                              BOOL noDuplicate, BOOL noCopy) {
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (!GFL_NetIsHandleNegotiated(handle) && command >= GFL_NET_COMMAND_BASE_COUNT) {
        return FALSE;
    }
    if (noDuplicate && NetSystem_HasQueuedCommand(command, NetHandle_GetNetId(handle))) {
        return FALSE;
    }
    return NetSystem_QueueCommand(command, (u8 *)data, size, unused, NetHandle_GetNetId(handle), dest, noCopy);
}

BOOL GFL_NetIsSendQueueEmpty(NetHandle *handle) {
    return NetSystem_IsSendQueueEmpty();
}

void GFL_NetSendTiming(NetHandle *handle, u16 timing) {
    NetHandle_SendTiming(handle, timing);
}

BOOL GFL_NetIsTimingRecv(NetHandle *handle, u16 timing) {
    return NetHandle_IsTimingRecv(handle, timing);
}

void GFL_NetSetGameCommandBase(u8 gameCommandBase, u8 unused) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    GFL_NetGetInitData()->gameCommandBase = gameCommandBase;
    NetHandle_SetNegotiationCommandBase(NetHandle_Get(GFL_NET_NETID_SERVER), gameCommandBase);
}

u8 GFL_NetGetGameCommandBase(void) {
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (ini != NULL) {
        return ini->gameCommandBase;
    }
    return 0;
}

int GFL_NetGetUserData(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->aNetInit.getUserData != NULL) {
        return pNet->aNetInit.getUserData(pNet->devWork);
    }
    return 0;
}

int GFL_NetGetFriendData(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->aNetInit.getFriendData != NULL) {
        return pNet->aNetInit.getFriendData(pNet->devWork);
    }
    return 0;
}

u8 GflNet_GetFriendListNumber(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    return pNet->aNetInit.unk62;
}

void GFL_NetSetMPSendEnabled(BOOL enabled) {
    NetSystem_SetMPSendEnabled(enabled);
}

void *GFL_NetGetWork(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet != NULL) {
        return pNet->devWork;
    }
    return NULL;
}

void GFL_NetSetWork(void *work) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet != NULL) {
        pNet->devWork = work;
    }
}

int GFL_NetGetMaxConnectNumber(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    // GFL_ASSERT written out: the game prints the names this code had before, for maxConnectNumber (maxConnectNum)
    if (!(pNet->aNetInit.maxConnectNumber <= GFL_NET_MACHINE_MAX)) {
        GFL_DebugAssertFail("", 0, "pNet->aNetInit.maxConnectNum <= GFL_NET_MACHINE_MAX");
    }
    return pNet->aNetInit.maxConnectNumber;
}

int GFL_NetGetMaxSendSize(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    return pNet->aNetInit.maxSendSize;
}

u16 GFL_NetGetParentPacketSize(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    GFL_ASSERT(pNet);
    return pNet->aNetInit.parentPacketSize;
}

void GFL_NetNotifyChildConnect(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->aNetInit.childConnectCallback != NULL) {
        pNet->aNetInit.childConnectCallback(pNet->devWork);
    }
}

void GFL_NetNotifyFatalError(int error) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->aNetInit.fatalErrorCallback != NULL) {
        pNet->aNetInit.fatalErrorCallback(NetHandle_GetOwn(), error, pNet->devWork);
    }
}

void GFL_NetNotifyError(int error) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet->aNetInit.errorCallback != NULL) {
        pNet->aNetInit.errorCallback(NetHandle_GetOwn(), error, pNet->devWork);
    }
}

GFLNetSystem *GFL_NetGetSystem(void) {
    return sNet.pNet;
}

GFLNetInitData *GFL_NetGetInitData(void) {
    if (sNet.pNet != NULL) {
        return &sNet.pNet->aNetInit;
    }
    return NULL;
}

void GflNet_SetAutoExit(u8 autoExit) {
    NetState_SetAutoExit(autoExit);
}

void GFL_NetSetDisconnectError(BOOL isError) {
    NetState_SetDisconnectError(isError);
}

// Allocates 32-byte aligned memory, keeping the allocation just before it for GFL_NetFreeAligned32
void *allocConfigDSSoftwareFeature(HeapID heapId, u32 size, const char *file, u16 line) {
    void *mem = GFL_HeapAllocate(heapId, ((size + sizeof(void *) + 32) & ~31) + 32, TRUE, file, line);
    void **aligned = (void **)(((u32)mem + 32) & ~31);

    aligned[-1] = mem;
    return aligned;
}

void GFL_NetFreeAligned32(void *ptr) {
    if (ptr != NULL) {
        GFL_HeapFree(((void **)ptr)[-1]);
    }
}

void GFL_NetSetBG1Offset(int x, int y) {
    sNet.bg1X = x;
    sNet.bg1Y = y;
}

void GFL_NetGetBG1Offset(int *x, int *y) {
    *x = sNet.bg1X;
    *y = sNet.bg1Y;
}

void GFL_NetSetInitData(const GFLNetInitData *pNetInit) {
    MI_CpuCopy8(pNetInit, &GFL_NetGetSystem()->aNetInit, sizeof(GFLNetInitData));
}

void GFL_NetClearCallbacks(void) {
    GFLNetSystem *pNet = GFL_NetGetSystem();

    if (pNet != NULL) {
        pNet->aNetInit.endCallback = NULL;
        pNet->aNetInit.getBeaconSize = NULL;
    }
}

BOOL GFL_NetHasError(void) {
    return NetSystem_HasErrorChecked();
}

void GFL_NetMoveIcon(int x, int y) {
    WmIcon_SetPosition(x, y);
    GFL_NetRefreshIcon();
}

void GFL_NetResetIconPosition(void) {
    WmIcon_SetPosition(0, 0);
    GFL_NetRefreshIcon();
}

void GFL_NetSetRejectNegotiated(BOOL reject) {
    if (sNet.pNet != NULL) {
        if (reject == TRUE) {
            sNet.pNet->rejectNegotiated = TRUE;
        } else {
            sNet.pNet->rejectNegotiated = FALSE;
        }
    }
}
