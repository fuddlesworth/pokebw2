// net_devwifi.c is the name from the ROM's own string. The GFL net's device for Wi-Fi: each slot of its table passes
// the call on to dwc_rap.c or dwc_rapcommon.c. The names are ours: each function is named after the slot it fills
// (net.h's GFLNetDevTable), and those of the slots isVoiceChatEnabled and getLastNetId after the dwc_rap.c function
// they return.

#include "types.h"
#include "dwc/connectinet.h"
#include "dwc/error.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_net_device_wifi.h"

typedef struct {
    GFLNetInitData *pNetInit;
    u32 padding4;
} NetDevWifiWork;

static NetDevWifiWork *sNetDevWifiWork;

static void NetDevWifi_Prepare(int heapId, int unused);
static BOOL NetDevWifi_Init(HeapID heapId, GFLNetSystem *sys, BOOL (*callback)(BOOL success), void *work);
static BOOL NetDevWifi_Start(void (*callback)(BOOL ok));
static int NetDevWifi_Update(u16 connectBits);
static BOOL NetDevWifi_Disconnect(int requestClose, int unused);
static BOOL NetDevWifi_Exit(void (*callback)(BOOL ok));
static BOOL NetDevWifi_StartMatch(int key, int numEntry, int useQuery, int unused);
static BOOL NetDevWifi_ConnectFriend(int friendIndex, int numEntry, int twoEntries);
static BOOL NetDevWifi_Close(BOOL requestClose, int unused);
static BOOL NetDevWifi_Send(u8 *data, int size, int unused, GFLNetSendDoneFunction callback);
static BOOL NetDevWifi_SetRecvCallback(GFLNetRecvFunction callback);
static BOOL NetDevWifi_IsRunning(void);
static BOOL NetDevWifi_IsConnected(void);
static BOOL NetDevWifi_IsEnded(void);
static BOOL NetDevWifi_IsIdle(void);
static int NetDevWifi_GetConnectBits(void);
static int NetDevWifi_GetNetId(void);
static int NetDevWifi_GetSignalLevel(void);
static BOOL NetDevWifi_IsError(void);
static void NetDevWifi_SetDisconnectError(int report);
static int NetDevWifi_CanConnectFriend(int index);
static int NetDevWifi_IsVoiceChatEnabled(void);
static int NetDevWifi_GetLastNetId(void);
static BOOL NetDevWifi_IsLinked(void);
static void NetDevWifi_SetAcceptConnect(int accept);

static GFLNetDevTable sNetDevWifiTable = {
    .prepare = NetDevWifi_Prepare,
    .init = NetDevWifi_Init,
    .start = NetDevWifi_Start,
    .update = NetDevWifi_Update,
    .disconnect = NetDevWifi_Disconnect,
    .end = NetDevWifi_Exit,
    .startMatch = NetDevWifi_StartMatch,
    .connectFriend = NetDevWifi_ConnectFriend,
    .close = NetDevWifi_Close,
    .send = NetDevWifi_Send,
    .setRecvCallback = NetDevWifi_SetRecvCallback,
    .isRunning = NetDevWifi_IsRunning,
    .isConnected = NetDevWifi_IsConnected,
    .isEnded = NetDevWifi_IsEnded,
    .isIdle = NetDevWifi_IsIdle,
    .getConnectBits = NetDevWifi_GetConnectBits,
    .getNetId = NetDevWifi_GetNetId,
    .getSignalLevel = NetDevWifi_GetSignalLevel,
    .isError = NetDevWifi_IsError,
    .setDisconnectError = NetDevWifi_SetDisconnectError,
    .canConnectFriend = NetDevWifi_CanConnectFriend,
    .isVoiceChatEnabled = NetDevWifi_IsVoiceChatEnabled,
    .getLastNetId = NetDevWifi_GetLastNetId,
    .isLinked = NetDevWifi_IsLinked,
    .setAcceptConnect = NetDevWifi_SetAcceptConnect,
};

static void NetDevWifi_Prepare(int heapId, int unused) {
    DWCWrapperCommon_StartLibrary(heapId);
}

static BOOL NetDevWifi_Init(HeapID heapId, GFLNetSystem *sys, BOOL (*callback)(BOOL success), void *work) {
    GFLNetInitData *pNetInit;

    if (sNetDevWifiWork != NULL) {
        return FALSE;
    }
    pNetInit = GFL_NetGetInitData();
    DWCWrapperCommon_Create(pNetInit->wifiHeapId, pNetInit->wifiHeapSize);
    sNetDevWifiWork = GFL_HeapAllocate(heapId, sizeof(NetDevWifiWork), TRUE, "net_devwifi.c", 186);
    sNetDevWifiWork->pNetInit = &sys->aNetInit;
    return TRUE;
}

static BOOL NetDevWifi_Start(void (*callback)(BOOL ok)) {
    BOOL result = DWCWrapper_Init((DWCUserData *)GFL_NetGetUserData(), (DWCFriendData *)GFL_NetGetFriendData());

    if (callback != NULL) {
        callback(TRUE);
    }
    return result;
}

static int NetDevWifi_Update(u16 connectBits) {
    return DWCWrapper_Process(connectBits);
}

static BOOL NetDevWifi_Disconnect(int requestClose, int unused) {
    if (DWCWrapper_RequestClose(requestClose == 0)) {
        DWCWrapper_ResetToReady();
        return TRUE;
    }
    DWCWrapper_Process(requestClose);
    return TRUE;
}

static BOOL NetDevWifi_Exit(void (*callback)(BOOL ok)) {
    if (sNetDevWifiWork != NULL) {
        DWCWrapper_Shutdown();
        if (callback != NULL) {
            callback(TRUE);
        }
        GFL_HeapFree(sNetDevWifiWork);
        sNetDevWifiWork = NULL;
    }
    DWCWrapperCommon_Delete();
    return TRUE;
}

static BOOL NetDevWifi_StartMatch(int key, int numEntry, int useQuery, int unused) {
    return DWCWrapper_StartMatch((const char *)key, numEntry, useQuery, unused);
}

static BOOL NetDevWifi_ConnectFriend(int friendIndex, int numEntry, int twoEntries) {
    return DWCWrapper_Connect(friendIndex, numEntry, twoEntries);
}

static BOOL NetDevWifi_Close(BOOL requestClose, int unused) {
    if (DWCWrapper_RequestClose(requestClose == 0)) {
        DWCWrapper_ResetToReady();
        return TRUE;
    }
    return FALSE;
}

static BOOL NetDevWifi_Send(u8 *data, int size, int unused, GFLNetSendDoneFunction callback) {
    if (DWCWrapper_Send(data, size)) {
        if (callback != NULL) {
            callback(TRUE);
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL NetDevWifi_SetRecvCallback(GFLNetRecvFunction callback) {
    DWCWrapper_SetRecvFuncs(callback, callback);
    return TRUE;
}

static BOOL NetDevWifi_IsRunning(void) {
    return DWCWrapper_IsInitialized();
}

static BOOL NetDevWifi_IsConnected(void) {
    if (DWCWrapper_GetNetId() != -1) {
        return TRUE;
    }
    return FALSE;
}

static BOOL NetDevWifi_IsEnded(void) {
    BOOL result = DWCWrapper_IsEnding();

    if (!DWCWrapper_IsInitialized()) {
        result |= TRUE;
    }
    return result;
}

static BOOL NetDevWifi_IsIdle(void) {
    return DWCWrapper_IsReady();
}

static int NetDevWifi_GetConnectBits(void) {
    return DWC_GetAIDBitmap();
}

static int NetDevWifi_GetNetId(void) {
    return DWCWrapper_GetNetId();
}

static int NetDevWifi_GetSignalLevel(void) {
    return 3 - DWC_GetLinkLevel();
}

static BOOL NetDevWifi_IsError(void) {
    int code;
    DWCErrorType type;
    GFLNetErrorInfo *info;
    int result = DWC_GetLastErrorEx(&code, &type);

    if (result != 0) {
        NetState_RecordError(code, type, result, 0);
    }
    if (result == 0) {
        return 0;
    }
    if (code == 0) {
        return -10000;
    }
    info = NetState_GetErrorInfo();
    return info->type != 0 ? info->type : code;
}

static void NetDevWifi_SetDisconnectError(int report) {
    DWCWrapper_SetReportError(report);
}

static int NetDevWifi_CanConnectFriend(int index) {
    if (DWCWrapper_GetFriendStatus(index) == DWC_WRAPPER_FRIEND_STATUS_JOINABLE) {
        return TRUE;
    }
    return FALSE;
}

static int NetDevWifi_IsVoiceChatEnabled(void) {
    return DWCWrapper_IsVoiceChatEnabled();
}

static int NetDevWifi_GetLastNetId(void) {
    return DWCWrapper_GetLastNetId();
}

static void NetDevWifi_SetAcceptConnect(int accept) {
    DWCWrapper_SetAcceptConnect(accept);
}

static BOOL NetDevWifi_IsLinked(void) {
    return DWCWrapper_IsConnected();
}

const GFLNetDevTable *NetDevWifi_GetTable(void) {
    return &sNetDevWifiTable;
}
