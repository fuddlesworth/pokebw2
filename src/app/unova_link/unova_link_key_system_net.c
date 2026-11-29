// The ROM names this file key_system_net.c.
#include "types.h"
#include "app/multiboot_parent/multiboot_parent_data_convert_system.h"
#include "app/unova_link/unova_link.h"
#include "dwc/dwc.h"
#include "dwc/error.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_gf_overlay.h"
#include "system/game/game_data.h"
#include "system/player/player_my_status.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_nhttp_wrapper.h"

// Phases of KeySystemNet_SequenceConnect.
enum {
    KEY_NET_CONNECT_STEP_INIT = 0,
    KEY_NET_CONNECT_STEP_WAIT_NET_INIT = 1,
    KEY_NET_CONNECT_STEP_WAIT_CONNECTION = 2,
    KEY_NET_CONNECT_STEP_START_SYNC = 3,
    KEY_NET_CONNECT_STEP_WAIT_SYNC = 4,
    KEY_NET_CONNECT_STEP_CONNECTED = 5,
    KEY_NET_CONNECT_STEP_WAIT_SHUTDOWN = 6,
};

// Phases of KeySystemNet_SequenceDisconnect.
enum {
    KEY_NET_DISCONNECT_STEP_START = 0,
    KEY_NET_DISCONNECT_STEP_WAIT_SYNC = 1,
    KEY_NET_DISCONNECT_STEP_SHUTDOWN = 2,
    KEY_NET_DISCONNECT_STEP_WAIT_SHUTDOWN = 3,
    KEY_NET_DISCONNECT_STEP_IDLE = 4,
};

// Phases of KeySystemNet_SequenceSend.
enum {
    KEY_NET_SEND_STEP_START_SYNC = 0,
    KEY_NET_SEND_STEP_WAIT_START_SYNC = 1,
    KEY_NET_SEND_STEP_SEND = 2,
    KEY_NET_SEND_STEP_WAIT_RECEIVE = 3,
    KEY_NET_SEND_STEP_START_END_SYNC = 4,
    KEY_NET_SEND_STEP_WAIT_END_SYNC = 5,
    KEY_NET_SEND_STEP_CONNECTED = 6,
};

// Phases of KeySystemNet_SequenceCancel.
enum {
    KEY_NET_CANCEL_STEP_EXIT_IF_INITIALIZED = 0,
    KEY_NET_CANCEL_STEP_WAIT_SHUTDOWN = 1,
    KEY_NET_CANCEL_STEP_IDLE = 2,
};

// Phases of KeySystemNet_SequenceSync.
enum {
    KEY_NET_SYNC_STEP_SEND = 0,
    KEY_NET_SYNC_STEP_WAIT_SYNC = 1,
    KEY_NET_SYNC_STEP_INCREMENT_COUNT = 2,
    KEY_NET_SYNC_STEP_CONNECTED = 3,
};

// Phases of KeySystemNet_SequenceOv181Start.
enum {
    KEY_NET_DISTRIBUTE_STEP_SET_GAME_INFO = 0,
    KEY_NET_DISTRIBUTE_STEP_DISTRIBUTE = 1,
    KEY_NET_DISTRIBUTE_STEP_WAIT_DISTRIBUTION = 2,
    KEY_NET_DISTRIBUTE_STEP_WAIT_CANCEL = 3,
    KEY_NET_DISTRIBUTE_STEP_IDLE = 4,
};

// Phases of KeySystemNet_SequenceOv181End.
enum {
    KEY_NET_RECEIVE_STEP_CONNECT = 0,
    KEY_NET_RECEIVE_STEP_WAIT_CONNECTION = 1,
    KEY_NET_RECEIVE_STEP_TAKE_DATA = 2,
};

// Phases of KeySystemNet_SequenceWifiPost.
enum {
    KEY_NET_WIFI_SAVE_STEP_SEND = 0,
    KEY_NET_WIFI_SAVE_STEP_START = 1,
    KEY_NET_WIFI_SAVE_STEP_WAIT_RESPONSE = 2,
    KEY_NET_WIFI_SAVE_STEP_CLEANUP = 3,
};

// Phases of KeySystemNet_SequenceWifiGet.
enum {
    KEY_NET_WIFI_STATUS_STEP_SEND = 0,
    KEY_NET_WIFI_STATUS_STEP_START = 1,
    KEY_NET_WIFI_STATUS_STEP_WAIT_RESPONSE = 2,
    KEY_NET_WIFI_STATUS_STEP_CLEANUP = 3,
};

// HTTP response status values, separate from wrapper result numbers.
enum {
    KEY_HTTP_STATUS_BAD_GATEWAY = 502,
    KEY_HTTP_STATUS_SERVICE_UNAVAILABLE = 503,
};

// Unova Link's connections: the local wireless one of the Key System, the link of overlay 181 and Wi-Fi, each run as a
// sequence of steps that the other files request

#define NET_BUFFER_SIZE 0x100
#define NET_COMMAND_BASE 0x3700
// Frames before the wireless connection gives up
#define NET_TIMEOUT 3600

struct KeySystemNet {
    void *buffer;
    // KEY_SYSTEM_NET_MODE_*
    u32 mode;
    GameData *gameData;
    u8 received[NET_BUFFER_SIZE];
    KeySystemNetRequest request;
    BOOL hasReceived;
    KeySystemSequence *seq;
    u32 count;
    u32 timer;
    NHttpRap *http;
    MBDataConv *ov181Work;
    u16 heapId;
    BOOL error;
    u32 errorCode;
    BOOL cancel;
    BOOL noErrorCheck;
    void (*errorCallback)(void *work);
    void *errorCallbackWork;
};

static void KeySystemNet_SequenceIdle(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceConnect(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceDisconnect(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceConnected(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceSend(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceCancel(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceSync(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceOv181Start(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceOv181End(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceWifiPost(KeySystemSequence *seq, int *state, void *work);
static void KeySystemNet_SequenceWifiGet(KeySystemSequence *seq, int *state, void *work);
static void *KeySystemNet_GetBeacon(void *work);
static int KeySystemNet_GetBeaconSize(void *work);
static BOOL KeySystemNet_CheckBeacon(u32 gameId, u32 value);
static void KeySystemNet_OnConnect(void *work);
static void KeySystemNet_OnStart(void *work, BOOL repeatInfrared);
static void KeySystemNet_OnInfraredEnded(void *work);
static void KeySystemNet_Receive(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL KeySystemNet_CanRequest(KeySystemNet *net, unsigned int request);
static void KeySystemNet_Stop(KeySystemNet *net);
static void KeySystemNet_OnError(KeySystemNet *net);
static void KeySystemNet_OnWifiError(void *work, int code, int errorType, int error);

static const NetCommand sKeySystemNetCommands[] = {
    { KeySystemNet_Receive, NULL },
};

// The requests that each mode allows
static const u8 sModeRequests[KEY_SYSTEM_NET_MODE_COUNT][KEY_SYSTEM_NET_REQUEST_COUNT] = {
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { TRUE, TRUE, TRUE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, TRUE, TRUE },
};

// The requests that each step allows, in KeySystemNet_GetState's order
static const u8 sStateRequests[KEY_SYSTEM_NET_STATE_COUNT][KEY_SYSTEM_NET_REQUEST_COUNT] = {
    { TRUE, FALSE, FALSE, FALSE, FALSE, TRUE, TRUE, TRUE, TRUE },
    { FALSE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, TRUE, FALSE, TRUE, TRUE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    // Canceling allows a second cancel
    { FALSE, FALSE, TRUE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
    { FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE, FALSE },
};

static GFLNetInitData sNetInitData = {
    NULL,
    0,
    NULL,
    NULL,
    NULL,
    NULL,
    KeySystemNet_GetBeacon,
    KeySystemNet_GetBeaconSize,
    KeySystemNet_CheckBeacon,
    NULL,
    NULL,
    NULL,
    NULL,
    { 0 },
    NULL,
    NULL,
    0,
    { 1, 0, 0, 0, 0x80, 0x13, 0, 0 },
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
    GFL_NET_TYPE_IRC_WIRELESS,
    1,
    NET_COMMAND_BASE >> 8,
    { 0xfe, 0xff, 0, 0 },
    0,
    0,
};

static u32 sBeacon;

KeySystemNet *KeySystemNet_Create(GameData **gameData, HeapID heapId) {
    KeySystemNet *net = GFL_HeapAllocate(heapId, sizeof(KeySystemNet), TRUE, "key_system_net.c", 240);

    net->gameData = *gameData;
    net->heapId = heapId;
    net->seq = KeySystemSequence_Create(1, net, KeySystemNet_SequenceIdle, heapId);
    return net;
}

void KeySystemNet_Free(KeySystemNet *net) {
    KeySystemNet_Stop(net);
    KeySystemSequence_Free(net->seq);
    GFL_HeapFree(net);
}

void KeySystemNet_Update(KeySystemNet *net) {
    KeySystemSequence_Run(net->seq);
    if (net->mode == KEY_SYSTEM_NET_MODE_OV181 && net->ov181Work != NULL) {
        MBDataConv_Update(net->ov181Work);
    }
}

void KeySystemNet_SetMode(KeySystemNet *net, u32 mode) {
    if (net->mode != mode) {
        KeySystemNet_Stop(net);
        net->mode = mode;
        switch (mode) {
        case KEY_SYSTEM_NET_MODE_WIRELESS:
            break;
        case KEY_SYSTEM_NET_MODE_OV181:
            GFL_OvlLoad(OVERLAY_ID(181));
            net->ov181Work = MBDataConv_Create(HEAPID_USER);
            break;
        case KEY_SYSTEM_NET_MODE_WIFI:
            GFL_OvlLoad(OVERLAY_ID(189));
            DWCRap_SetErrorFunc(KeySystemNet_OnWifiError, net);
            break;
        }
    }
}

void KeySystemNet_Request(KeySystemNet *net, u32 request, const void *params) {
    KeySystemSequenceFunction func;

    KeySystemNet_CanRequest(net, request);
    if (params != NULL) {
        // BUG: The parameters are smaller than the union, so this reads past them on the caller's stack
        MI_CpuCopy8(params, &net->request, sizeof(KeySystemNetRequest));
    }
    switch (request) {
    case KEY_SYSTEM_NET_REQUEST_CONNECT:
        func = KeySystemNet_SequenceConnect;
        break;
    case KEY_SYSTEM_NET_REQUEST_DISCONNECT:
        func = KeySystemNet_SequenceDisconnect;
        break;
    case KEY_SYSTEM_NET_REQUEST_CANCEL:
        net->cancel = TRUE;
        return;
    case KEY_SYSTEM_NET_REQUEST_SEND:
        func = KeySystemNet_SequenceSend;
        break;
    case KEY_SYSTEM_NET_REQUEST_SYNC:
        func = KeySystemNet_SequenceSync;
        break;
    case KEY_SYSTEM_NET_REQUEST_OV181_START:
        func = KeySystemNet_SequenceOv181Start;
        break;
    case KEY_SYSTEM_NET_REQUEST_OV181_END:
        func = KeySystemNet_SequenceOv181End;
        break;
    case KEY_SYSTEM_NET_REQUEST_WIFI_POST:
        func = KeySystemNet_SequenceWifiPost;
        break;
    case KEY_SYSTEM_NET_REQUEST_WIFI_GET:
        func = KeySystemNet_SequenceWifiGet;
        break;
    default:
        return;
    }
    KeySystemSequence_Set(net->seq, func);
}

u32 KeySystemNet_GetState(KeySystemNet *net) {
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceIdle)) {
        return KEY_SYSTEM_NET_STATE_IDLE;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceConnect)) {
        return KEY_SYSTEM_NET_STATE_CONNECTING;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceDisconnect)) {
        return KEY_SYSTEM_NET_STATE_DISCONNECTING;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceConnected)) {
        return KEY_SYSTEM_NET_STATE_CONNECTED;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceSend)) {
        return KEY_SYSTEM_NET_STATE_SENDING;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceSync)) {
        return KEY_SYSTEM_NET_STATE_SYNCING;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceCancel)) {
        return KEY_SYSTEM_NET_STATE_CANCELING;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceOv181Start)) {
        return KEY_SYSTEM_NET_STATE_OV181;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceOv181End)) {
        return KEY_SYSTEM_NET_STATE_OV181_END;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceWifiPost)) {
        return KEY_SYSTEM_NET_STATE_WIFI_POST;
    }
    if (KeySystemSequence_IsCurrent(net->seq, KeySystemNet_SequenceWifiGet)) {
        return KEY_SYSTEM_NET_STATE_WIFI_GET;
    }
    return KEY_SYSTEM_NET_STATE_IDLE;
}

BOOL KeySystemNet_GetReceived(KeySystemNet *net, void *dest, u32 size) {
    if (net->hasReceived) {
        if (dest != NULL) {
            MI_CpuCopy8(net->received, dest, size);
        }
        return TRUE;
    }
    return FALSE;
}

u32 KeySystemNet_CheckError(KeySystemNet *net) {
    if (GameData_CheckEventsPaused(net->gameData)) {
        return KEY_SYSTEM_NET_ERROR_NONE;
    }
    if (net->noErrorCheck) {
        return KEY_SYSTEM_NET_ERROR_NONE;
    }
    switch (net->mode) {
    case KEY_SYSTEM_NET_MODE_WIRELESS:
    case KEY_SYSTEM_NET_MODE_OV181:
        if (net->error) {
            GFL_NetErrorRecordWifi(14);
            KeySystemNet_OnError(net);
            GFL_NetErrorShowScreen();
            return KEY_SYSTEM_NET_ERROR;
        }
        if (GFL_NetErrorCheck()) {
            KeySystemNet_OnError(net);
            GFL_NetErrorShowScreen();
            return KEY_SYSTEM_NET_ERROR;
        }
        break;
    case KEY_SYSTEM_NET_MODE_WIFI:
        if (net->error) {
            GFL_NetErrorRecordWifi(net->errorCode);
            KeySystemNet_OnError(net);
            GFL_NetErrorShowScreen();
            return KEY_SYSTEM_NET_ERROR;
        }
        if (GFL_NetErrorCheck()) {
            switch (NetState_GetErrorInfo()->errorType) {
            case DWC_ETYPE_LIGHT:
            case DWC_ETYPE_SHOW_ERROR:
            case DWC_ETYPE_SHUTDOWN_FM:
            case DWC_ETYPE_SHUTDOWN_GHTTP:
            case DWC_ETYPE_SHUTDOWN_ND:
            case DWC_ETYPE_DISCONNECT:
                KeySystemNet_OnError(net);
                GFL_NetErrorShowScreen();
                return KEY_SYSTEM_NET_ERROR;
            case DWC_ETYPE_FATAL:
                GFL_NetErrorAbort();
                return KEY_SYSTEM_NET_ERROR;
            }
        }
        break;
    }
    return KEY_SYSTEM_NET_ERROR_NONE;
}

void KeySystemNet_Reset(KeySystemNet *net) {
    KeySystemNet_Stop(net);
    switch (net->mode) {
    case KEY_SYSTEM_NET_MODE_WIRELESS:
    case KEY_SYSTEM_NET_MODE_OV181:
        GFL_NetIwFree();
        GFL_NetErrorShutdown();
        GFL_NetErrorClear();
        KeySystemSequence_Set(net->seq, KeySystemNet_SequenceIdle);
        break;
    case KEY_SYSTEM_NET_MODE_WIFI:
        GFL_NetErrorShutdown();
        GFL_NetErrorClear();
        NetState_ClearWifiError();
        DWC_ClearError();
        KeySystemSequence_Set(net->seq, KeySystemNet_SequenceIdle);
        break;
    }
    net->error = FALSE;
    net->errorCode = 0;
    net->mode = KEY_SYSTEM_NET_MODE_NONE;
}

void KeySystemNet_SetBuffer(KeySystemNet *net, void *buffer) {
    net->buffer = buffer;
}

void KeySystemNet_SetNoErrorCheck(KeySystemNet *net, BOOL noErrorCheck) {
    net->noErrorCheck = noErrorCheck;
}

void KeySystemNet_SetErrorCallback(KeySystemNet *net, void (*callback)(void *work), void *work) {
    net->errorCallback = callback;
    net->errorCallbackWork = work;
}

static void KeySystemNet_SequenceIdle(KeySystemSequence *seq, int *state, void *work) {
}

static void KeySystemNet_SequenceConnect(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;

    KeySystemNet_GetRequest(net);
    switch (*state) {
    case KEY_NET_CONNECT_STEP_INIT:
        net->count = 0;
        net->cancel = FALSE;
        GFL_NetInit(&sNetInitData, NULL, net);
        net->timer = 0;
        (*state)++;
        break;
    case KEY_NET_CONNECT_STEP_WAIT_NET_INIT:
        if (net->cancel) {
            KeySystemSequence_Set(seq, KeySystemNet_SequenceCancel);
            return;
        }
        if (GFL_NetIsInitialized()) {
            GFL_NetSetIconScreen(TRUE, HEAPID_KEY_SYSTEM);
            GFL_NetIwChangeoverConnect(KeySystemNet_OnConnect, KeySystemNet_OnStart, KeySystemNet_OnInfraredEnded);
            (*state)++;
        }
        break;
    case KEY_NET_CONNECT_STEP_WAIT_CONNECTION:
        if (net->cancel) {
            KeySystemSequence_Set(seq, KeySystemNet_SequenceCancel);
            return;
        }
        if (net->timer++ >= NET_TIMEOUT) {
            net->timer = 0;
            GFL_NetIwFree();
            GFL_NetExit(NULL);
            *state = KEY_NET_CONNECT_STEP_WAIT_SHUTDOWN;
        }
        break;
    case KEY_NET_CONNECT_STEP_START_SYNC:
        net->timer = 0;
        NetCommand_AddTable(NET_COMMAND_BASE, sKeySystemNetCommands, 1, net);
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 10, NET_COMMAND_BASE >> 8);
        GflNet_SetAutoExit(TRUE);
        GFL_NetSetDisconnectError(TRUE);
        (*state)++;
        break;
    case KEY_NET_CONNECT_STEP_WAIT_SYNC:
        if (net->timer++ >= NET_TIMEOUT) {
            net->timer = 0;
            NetCommand_RemoveTable(NET_COMMAND_BASE);
            GFL_NetIwFree();
            GFL_NetExit(NULL);
            *state = KEY_NET_CONNECT_STEP_WAIT_SHUTDOWN;
        } else if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 10, NET_COMMAND_BASE >> 8)) {
            (*state)++;
        }
        break;
    case KEY_NET_CONNECT_STEP_CONNECTED:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceConnected);
        break;
    case KEY_NET_CONNECT_STEP_WAIT_SHUTDOWN:
        if (GFL_NetIsEnded()) {
            KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        }
        break;
    }
}

static void KeySystemNet_SequenceDisconnect(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case KEY_NET_DISCONNECT_STEP_START:
        if (GFL_NetGetNegotiatedCount() > 0) {
            NetHandle_SendTimingPair(NetHandle_GetOwn(), 13, NET_COMMAND_BASE >> 8);
            (*state)++;
        } else {
            *state = KEY_NET_DISCONNECT_STEP_SHUTDOWN;
        }
        break;
    case KEY_NET_DISCONNECT_STEP_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 13, NET_COMMAND_BASE >> 8)) {
            GflNet_SetAutoExit(FALSE);
            GFL_NetSetDisconnectError(FALSE);
            (*state)++;
        }
        break;
    case KEY_NET_DISCONNECT_STEP_SHUTDOWN:
        NetCommand_RemoveTable(NET_COMMAND_BASE);
        GFL_NetIwFree();
        GFL_NetExit(NULL);
        (*state)++;
        break;
    case KEY_NET_DISCONNECT_STEP_WAIT_SHUTDOWN:
        if (GFL_NetIsEnded()) {
            (*state)++;
        }
        break;
    case KEY_NET_DISCONNECT_STEP_IDLE:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void KeySystemNet_SequenceConnected(KeySystemSequence *seq, int *state, void *work) {
}

static void KeySystemNet_SequenceSend(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;
    KeySystemNetRequest *request = KeySystemNet_GetRequest(net);

    switch (*state) {
    case KEY_NET_SEND_STEP_START_SYNC:
        net->hasReceived = FALSE;
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 11, NET_COMMAND_BASE >> 8);
        (*state)++;
        break;
    case KEY_NET_SEND_STEP_WAIT_START_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 11, NET_COMMAND_BASE >> 8)) {
            (*state)++;
        }
        break;
    case KEY_NET_SEND_STEP_SEND:
        if (GFL_NetSendCommand(NetHandle_GetOwn(), NET_COMMAND_BASE, request->send.size, request->send.data)) {
            (*state)++;
        }
        break;
    case KEY_NET_SEND_STEP_WAIT_RECEIVE:
        if (net->hasReceived) {
            (*state)++;
        }
        break;
    case KEY_NET_SEND_STEP_START_END_SYNC:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 12, NET_COMMAND_BASE >> 8);
        (*state)++;
        break;
    case KEY_NET_SEND_STEP_WAIT_END_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 12, NET_COMMAND_BASE >> 8)) {
            (*state)++;
        }
        break;
    case KEY_NET_SEND_STEP_CONNECTED:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceConnected);
        break;
    }
}

static void KeySystemNet_SequenceCancel(KeySystemSequence *seq, int *state, void *work) {
    switch (*state) {
    case KEY_NET_CANCEL_STEP_EXIT_IF_INITIALIZED:
        if (GFL_NetIsInitialized()) {
            GFL_NetExit(NULL);
            *state = KEY_NET_CANCEL_STEP_WAIT_SHUTDOWN;
        } else {
            *state = KEY_NET_CANCEL_STEP_IDLE;
        }
        break;
    case KEY_NET_CANCEL_STEP_WAIT_SHUTDOWN:
        if (GFL_NetIsEnded()) {
            *state = KEY_NET_CANCEL_STEP_IDLE;
        }
        break;
    case KEY_NET_CANCEL_STEP_IDLE:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void KeySystemNet_SequenceSync(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;

    switch (*state) {
    case KEY_NET_SYNC_STEP_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), (u8)(net->count + 20), NET_COMMAND_BASE >> 8);
        (*state)++;
        break;
    case KEY_NET_SYNC_STEP_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), (u8)(net->count + 20), NET_COMMAND_BASE >> 8)) {
            (*state)++;
        }
        break;
    case KEY_NET_SYNC_STEP_INCREMENT_COUNT:
        net->count++;
        (*state)++;
        break;
    case KEY_NET_SYNC_STEP_CONNECTED:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceConnected);
        break;
    }
}

static void KeySystemNet_SequenceOv181Start(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;
    KeySystemNetRequest *request = KeySystemNet_GetRequest(net);

    switch (*state) {
    case KEY_NET_DISTRIBUTE_STEP_SET_GAME_INFO:
        request->ov181.result = KEY_NET_DISTRIBUTION_RESULT_UNSET;
        MBDataConv_SetGameInfo(net->ov181Work, request->ov181.text, request->ov181.title);
        (*state)++;
        break;
    case KEY_NET_DISTRIBUTE_STEP_DISTRIBUTE:
        MBDataConv_Request(net->ov181Work, MB_DATACONV_REQUEST_DISTRIBUTE);
        (*state)++;
        break;
    case KEY_NET_DISTRIBUTE_STEP_WAIT_DISTRIBUTION:
        if (MBDataConv_IsIdle(net->ov181Work)) {
            request->ov181.result = KEY_NET_DISTRIBUTION_RESULT_COMPLETED;
            *state = KEY_NET_DISTRIBUTE_STEP_IDLE;
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            MBDataConv_Request(net->ov181Work, MB_DATACONV_REQUEST_CANCEL);
            *state = KEY_NET_DISTRIBUTE_STEP_WAIT_CANCEL;
        }
        break;
    case KEY_NET_DISTRIBUTE_STEP_WAIT_CANCEL:
        if (MBDataConv_IsIdle(net->ov181Work)) {
            request->ov181.result = KEY_NET_DISTRIBUTION_RESULT_CANCELED;
            *state = KEY_NET_DISTRIBUTE_STEP_IDLE;
        }
        break;
    case KEY_NET_DISTRIBUTE_STEP_IDLE:
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void KeySystemNet_SequenceOv181End(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;
    KeySystemNetRequest *request = KeySystemNet_GetRequest(net);

    switch (*state) {
    case KEY_NET_RECEIVE_STEP_CONNECT:
        request->ov181End.done = FALSE;
        MBDataConv_Request(net->ov181Work, MB_DATACONV_REQUEST_CONNECT);
        (*state)++;
        break;
    case KEY_NET_RECEIVE_STEP_WAIT_CONNECTION:
        if (MBDataConv_IsIdle(net->ov181Work)) {
            (*state)++;
        }
        break;
    case KEY_NET_RECEIVE_STEP_TAKE_DATA:
        request->ov181End.done = TRUE;
        request->ov181End.result = MBDataConv_GetResult(net->ov181Work);
        request->ov181End.data = MBDataConv_GetReceivedData(net->ov181Work);
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void KeySystemNet_SequenceWifiPost(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;
    KeySystemNetRequest *request = KeySystemNet_GetRequest(net);
    int status;
    void *response;

    switch (*state) {
    case KEY_NET_WIFI_SAVE_STEP_SEND:
        net->hasReceived = FALSE;
        request->wifi.result = KEY_NET_WIFI_RESULT_UNSET;
        net->http =
            NHttpRap_Create(net->heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(net->gameData)), net->buffer);
        NHttpRap_SetAnswerBuffer(net->http, request->wifi.buffer, request->wifi.size);
        if (NHttpRap_SendRequestWithId(NHTTP_RAP_REQUEST_SAVEDATA_GET_BW, request->wifi.id, net->http)) {
            *state = KEY_NET_WIFI_SAVE_STEP_START;
        }
        net->timer = 0;
        break;
    case KEY_NET_WIFI_SAVE_STEP_START:
        if (!NHttpRap_StartRequest(net->http)) {
            *state = KEY_NET_WIFI_SAVE_STEP_WAIT_RESPONSE;
        } else {
            GFL_ASSERT(0);
            request->wifi.result = KEY_NET_WIFI_RESULT_REQUEST_ERROR;
            *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
        }
        break;
    case KEY_NET_WIFI_SAVE_STEP_WAIT_RESPONSE:
        status = NHttpRap_GetStatus(net->http);
        switch (status) {
        case KEY_HTTP_STATUS_SERVICE_UNAVAILABLE:
            net->error = TRUE;
            net->errorCode = 0x3e;
            request->wifi.result = KEY_NET_WIFI_RESULT_HTTP_ERROR;
            *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
            return;
        case KEY_HTTP_STATUS_BAD_GATEWAY:
            net->error = TRUE;
            net->errorCode = 0x3f;
            request->wifi.result = KEY_NET_WIFI_RESULT_HTTP_ERROR;
            *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
            return;
        }
        if (status >= 400) {
            net->error = TRUE;
            net->errorCode = 0x3c;
            request->wifi.result = KEY_NET_WIFI_RESULT_HTTP_ERROR;
            *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
        } else {
            status = NHttpRap_Poll(net->http);
            if (status == 0) {
                response = NHttpRap_GetAnswer(net->http);
                switch (*(int *)response) {
                case 0:
                    *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
                    request->wifi.result = KEY_NET_WIFI_RESULT_OK;
                    net->hasReceived = TRUE;
                    break;
                case 8:
                    *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
                    request->wifi.result = KEY_NET_WIFI_RESULT_INVALID_ID;
                    break;
                case 10:
                    *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
                    request->wifi.result = KEY_NET_WIFI_RESULT_WRONG_GAME;
                    break;
                case 5:
                    *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
                    request->wifi.result = KEY_NET_WIFI_RESULT_NEEDS_GAME_SYNC;
                    break;
                default:
                    net->error = TRUE;
                    net->errorCode = GFL_NetErrorGetServerMessage(*(int *)response);
                    request->wifi.result = KEY_NET_WIFI_RESULT_SERVER_ERROR;
                    *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
                    break;
                }
            } else if (status != NHTTP_STATUS_RUNNING) {
                request->wifi.result = KEY_NET_WIFI_RESULT_REQUEST_ERROR;
                *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
            }
            if (net->timer++ > 36000) {
                net->error = 2;
                net->errorCode = 13;
                *state = KEY_NET_WIFI_SAVE_STEP_CLEANUP;
            }
        }
        break;
    case KEY_NET_WIFI_SAVE_STEP_CLEANUP:
        NHttpRap_ResetAnswerBuffer(net->http);
        if (net->http != NULL) {
            NHttpRap_EndRequest(net->http);
            NHttpRap_Destroy(net->http);
            net->http = NULL;
        }
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void KeySystemNet_SequenceWifiGet(KeySystemSequence *seq, int *state, void *work) {
    KeySystemNet *net = work;
    KeySystemNetRequest *request = KeySystemNet_GetRequest(net);
    int *response;
    int status;

    switch (*state) {
    case KEY_NET_WIFI_STATUS_STEP_SEND:
        net->hasReceived = FALSE;
        request->wifiGet.result = KEY_NET_WIFI_RESULT_UNSET;
        net->http =
            NHttpRap_Create(net->heapId, PlayerInfo_GetProfileId(GetGameDataPlayerInfo(net->gameData)), net->buffer);
        if (NHttpRap_SendRequest(NHTTP_RAP_REQUEST_ACCOUNT_PLAYSTATUS, net->http)) {
            *state = KEY_NET_WIFI_STATUS_STEP_START;
        }
        break;
    case KEY_NET_WIFI_STATUS_STEP_START:
        if (!NHttpRap_StartRequest(net->http)) {
            *state = KEY_NET_WIFI_STATUS_STEP_WAIT_RESPONSE;
        } else {
            request->wifiGet.result = KEY_NET_WIFI_RESULT_REQUEST_ERROR;
            *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
        }
        break;
    case KEY_NET_WIFI_STATUS_STEP_WAIT_RESPONSE:
        status = NHttpRap_Poll(net->http);
        if (status == 0) {
            response = NHttpRap_GetAnswer(net->http);
            switch (NHttpRap_GetStatus(net->http)) {
            case KEY_HTTP_STATUS_SERVICE_UNAVAILABLE:
                net->error = TRUE;
                net->errorCode = 0x3e;
                request->wifiGet.result = KEY_NET_WIFI_RESULT_HTTP_ERROR;
                *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
                return;
            case KEY_HTTP_STATUS_BAD_GATEWAY:
                net->error = TRUE;
                net->errorCode = 0x3f;
                request->wifiGet.result = KEY_NET_WIFI_RESULT_HTTP_ERROR;
                *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
                return;
            }
            if (*response == 0) {
                // Never read, but the original sets it
                u32 unused[2] = { 0, 0 };

                // Account play status is a u16 at byte offset 0x80 in the response
                response += 0x20;
                request->wifiGet.playStatus = *(u16 *)response;
                *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
                request->wifiGet.result = KEY_NET_WIFI_RESULT_OK;
            } else {
                net->error = TRUE;
                net->errorCode = GFL_NetErrorGetServerMessage(*response);
                request->wifiGet.result = KEY_NET_WIFI_RESULT_SERVER_ERROR;
                *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
            }
        } else if (status != NHTTP_STATUS_RUNNING) {
            request->wifiGet.result = KEY_NET_WIFI_RESULT_REQUEST_ERROR;
            *state = KEY_NET_WIFI_STATUS_STEP_CLEANUP;
        }
        break;
    case KEY_NET_WIFI_STATUS_STEP_CLEANUP:
        if (net->http != NULL) {
            NHttpRap_EndRequest(net->http);
            NHttpRap_Destroy(net->http);
            net->http = NULL;
        }
        KeySystemSequence_Set(seq, KeySystemNet_SequenceIdle);
        break;
    }
}

static void *KeySystemNet_GetBeacon(void *work) {
    return &sBeacon;
}

static int KeySystemNet_GetBeaconSize(void *work) {
    return sizeof(sBeacon);
}

static BOOL KeySystemNet_CheckBeacon(u32 gameId, u32 value) {
    if (gameId == value) {
        return TRUE;
    }
    return FALSE;
}

static void KeySystemNet_OnConnect(void *work) {
    KeySystemNet *net = work;

    if (net->timer < NET_TIMEOUT) {
        KeySystemSequence_AddState(net->seq, 1);
    }
}

static void KeySystemNet_OnStart(void *work, BOOL repeatInfrared) {
}

static void KeySystemNet_OnInfraredEnded(void *work) {
    KeySystemNetRequest *request = KeySystemNet_GetRequest(work);

    if (request->callback.func != NULL) {
        request->callback.func(request->callback.arg);
    }
}

static void KeySystemNet_Receive(int netId, int size, const void *data, void *work, NetHandle *handle) {
    KeySystemNet *net = work;

    if (handle == NetHandle_GetOwn() && netId != NetSystem_GetNetId() && size < NET_BUFFER_SIZE) {
        net->hasReceived = TRUE;
        MI_CpuCopy8(data, net->received, size);
    }
}

KeySystemNetRequest *KeySystemNet_GetRequest(KeySystemNet *net) {
    return &net->request;
}

static BOOL KeySystemNet_CanRequest(KeySystemNet *net, unsigned int request) {
    u32 state = KeySystemNet_GetState(net);
    BOOL allowed = FALSE;

    if (sStateRequests[state][request] && sModeRequests[net->mode][request]) {
        allowed = TRUE;
    }
    return allowed;
}

static void KeySystemNet_Stop(KeySystemNet *net) {
    KeySystemNet_SetErrorCallback(net, NULL, NULL);
    switch (net->mode) {
    case KEY_SYSTEM_NET_MODE_OV181:
        if (net->ov181Work != NULL) {
            MBDataConv_Delete(net->ov181Work);
            net->ov181Work = NULL;
            GFL_OvlUnload(OVERLAY_ID(181));
        }
        break;
    case KEY_SYSTEM_NET_MODE_WIFI:
        DWCRap_SetErrorFunc(NULL, NULL);
        if (net->http != NULL) {
            NHttpRap_EndRequest(net->http);
            NHttpRap_Destroy(net->http);
            net->http = NULL;
        }
        GFL_OvlUnload(OVERLAY_ID(189));
        break;
    }
}

static void KeySystemNet_OnError(KeySystemNet *net) {
    if (net->errorCallback != NULL) {
        net->errorCallback(net->errorCallbackWork);
    }
}

static void KeySystemNet_OnWifiError(void *work, int code, int errorType, int error) {
    KeySystemNet *net = work;

    if (errorType == DWC_ETYPE_SHUTDOWN_FM || errorType == DWC_ETYPE_DISCONNECT) {
        if (net->http != NULL) {
            NHttpRap_EndRequest(net->http);
            NHttpRap_Destroy(net->http);
            net->http = NULL;
        }
    }
}
