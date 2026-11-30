#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_queue.h"
#include "gfl/net/net_ring_buffer.h"
#include "gfl/net/net_state.h"
#include "gfl/net/net_system.h"
#include "gfl/net/net_wm_icon.h"

// Packets between the machines: a header with a CRC, the size, the connected machines, flags and a sequence number,
// then commands from the send queue. Each machine's received commands go through a ring buffer to their handlers

// The packet header
#define PACKET_HEADER_SIZE 7
#define PACKET_CRC_LO 0
#define PACKET_CRC_HI 1
#define PACKET_SIZE 2
#define PACKET_CONNECT_BITS 3
#define PACKET_FLAGS 4
#define PACKET_SEQUENCE 5
// A packet with nothing to send
#define PACKET_FLAGS_NONE 0xff
#define PACKET_FLAG_FIRST 1
#define PACKET_FLAG_CONTINUED 2
// The size field holds the size less 0xff
#define PACKET_FLAG_LONG 8
// The size of a command that has not been read yet
#define NET_RECV_SIZE_UNKNOWN 0xffff

// Where a machine's commands are while they arrive
typedef struct {
    int pos;
    u8 *buffer;
    u16 remaining;
    u16 size;
    u16 command;
    u8 netId;
    u8 sender;
} NetRecvState;

typedef struct {
    u8 *sendData;
    u8 *sendRingData;
    u8 *mpSendData;
    u8 *mpRingData;
    u8 *recvData;
    u8 *serverRingData;
    u8 *recvTemp;
    NetRingBuffer sendRing;
    NetRingBuffer serverRing;
    NetRingBuffer mpRing;
    NetRingBuffer recvRings[GFL_NET_MACHINE_MAX];
    NetQueue sendQueue;
    NetQueue mpQueue;
    NetRecvState recvStates[GFL_NET_MACHINE_MAX];
    NetRecvState serverRecvState;
    // Whether the parent sends its MP packets (Wi-Fi turns it off while it waits)
    BOOL mpSendEnabled;
    int serverSends;
    // The packets sent to each machine that have not come back
    int sends[GFL_NET_MACHINE_MAX];
    u8 mpSequence;
    u8 sendSequence;
    u8 serverSequence;
    u8 recvSequence[GFL_NET_MACHINE_MAX];
    int recvSize;
    u16 connectBits;
    u8 padding1E6;
    // Set while the Wi-Fi is connected
    u8 wifiConnected;
    u8 padding1E8;
    u8 error;
    // Set by an error, which stops the sending and receiving
    u8 stopped;
    // Whether the last step of the data sharing went through
    u8 dataShareOk;
    // Set when the net system is to be freed once the connection ends (NetSystem_FreeWhenDone); never set in this build
    u8 freeWhenDone;
    // Set while a Wi-Fi packet is written and not yet sent
    u8 wifiPacketReady;
} NetSystem;

typedef struct {
    u8 sendState;
    u8 recvState;
} NetSystemState;

// The step of this machine's own packet: built and ready for the device, handed to it and waiting for the
// send-done callback, and idle, ready to build the next one
// 1 and 3 are unused
enum {
    NET_SYSTEM_PACKET_BUILT = 0,
    NET_SYSTEM_PACKET_SENT = 2,
    NET_SYSTEM_PACKET_IDLE = 4,
};

// The step of the parent's packet, which every machine writes as well: written and waiting to be sent, the send
// started (set back to written when it fails), the parent's packet read, and idle, ready to write the next one
enum {
    NET_SYSTEM_MP_SEND_WRITTEN = 1,
    NET_SYSTEM_MP_SEND_SENT,
    NET_SYSTEM_MP_SEND_RECEIVED,
    NET_SYSTEM_MP_SEND_IDLE,
};

// Records a network error, from the line it was found on
#define NET_ERROR(line)                                                                                                \
    do {                                                                                                               \
        GFLNetErrorInfo *err;                                                                                          \
        NetSystem_SetError();                                                                                          \
        err = NetState_GetErrorInfo();                                                                                 \
        if (!err->type) {                                                                                              \
            NetState_RecordError(err->code, err->errorType, err->error, line);                                         \
        }                                                                                                              \
    } while (0)

static void NetSystem_SetSendState(u8 state, int line);
static void NetRecvState_Reset(NetRecvState *state);
static int NetSystem_GetParentPacketSize(void);
static BOOL NetSystem_Alloc(int size, HeapID heapId, BOOL useSystemSize);
static void NetSystem_ResetBuffers(void);
static void NetSystem_ResetMachine(int netID);
static BOOL NetSystem_RecvInfraredCallback(u16 netId, u8 *data, u16 size);
static void NetSystem_OnConnectAsParent(int netId);
static void NetSystem_OnConnectAsChild(int netId);
static void NetSystem_FreeWhenDone(void);
static BOOL NetSystem_BuildSendPacket(BOOL server);
static void NetSystem_SendOwnPacket(void);
static void NetSystem_UpdateDataSharing(void);
static void NetSystem_UpdateInfrared(void);
static BOOL NetSystem_RecvInfraredPacket(u16 netId, u8 *data, u16 size);
static void NetSystem_SendInfraredPacket(u8 *data, int size);
static void NetSystem_UpdateWifiSend(void);
static void NetSystem_UpdateOwnSend(void);
static void NetSystem_UpdateMPSendStep(void);
static BOOL NetSystem_AllSendsReturned(void);
static void NetSystem_CountSends(void);
static void NetSystem_UpdateMPSend(void);
static BOOL NetSystem_RecvPacket(u16 netId, u8 *data, u16 size);
static BOOL NetSystem_RecvServerPacket(u16 netId, u8 *data, u16 size);
static BOOL NetSystem_OnSendDone(BOOL ok);
static BOOL NetSystem_OnMPSendDone(BOOL ok);
static BOOL NetSystem_WritePacket(u8 *packet, NetQueue *queue, int size, u8 seq);
static void NetSystem_DispatchCommand(int command, int size, void *data, NetRecvState *state);
static void NetSystem_ReadCommands(NetRingBuffer *ring, int netId, u8 *temp, NetRecvState *state, int size);
static void NetSystem_ReadServerRing(void);
static void NetSystem_ReadRecvRings(void);

static NetSystemState sState = { 4, 4 };

static NetSystem *sNetSystem;

static void NetSystem_SetSendState(u8 state, int line) {
    sState.sendState = state;
}

static void NetRecvState_Reset(NetRecvState *state) {
    state->command = 0;
    state->remaining = NET_RECV_SIZE_UNKNOWN;
    state->size = NET_RECV_SIZE_UNKNOWN;
    state->buffer = NULL;
    state->pos = 0;
}

// The size of the packet the parent sends
static int NetSystem_GetParentPacketSize(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    if (sys->aNetInit.bMPMode && sys->aNetInit.parentPacketSize) {
        return sys->aNetInit.parentPacketSize;
    }
    return GFL_NetGetMaxSendSize() * GFL_NetGetMaxConnectNumber();
}

static BOOL NetSystem_Alloc(int size, HeapID heapId, BOOL useSystemSize) {
    if (sNetSystem == NULL) {
        int machineMax = GFL_NetGetMaxConnectNumber();
        int sendSize = NetSystem_GetParentPacketSize();

        sNetSystem = GFL_HeapAllocate(heapId, sizeof(NetSystem), TRUE, "net_system.c", 221);
        if (useSystemSize) {
            sNetSystem->recvSize = sendSize + 0x40;
        } else {
            sNetSystem->recvSize = size + 0x40;
        }
        sNetSystem->serverRingData = GFL_HeapAllocate(heapId, sNetSystem->recvSize * 3, TRUE, "net_system.c", 230);
        sNetSystem->recvTemp = GFL_HeapAllocate(heapId, sNetSystem->recvSize * 2, TRUE, "net_system.c", 232);
        sNetSystem->recvData = GFL_HeapAllocate(heapId, machineMax * sNetSystem->recvSize, TRUE, "net_system.c", 233);
        sNetSystem->sendData = GFL_HeapAllocate(heapId, GFL_NetGetMaxSendSize(), TRUE, "net_system.c", 236);
        sNetSystem->sendRingData = GFL_HeapAllocate(heapId, 15 * GFL_NetGetMaxSendSize(), TRUE, "net_system.c", 237);
        sNetSystem->mpSendData = GFL_HeapAllocate(heapId, sendSize, TRUE, "net_system.c", 238);
        sNetSystem->mpRingData = GFL_HeapAllocate(heapId, sendSize * 2, TRUE, "net_system.c", 239);
        NetQueue_Init(&sNetSystem->sendQueue, 100, &sNetSystem->sendRing, heapId);
        NetQueue_Init(&sNetSystem->mpQueue, 180, &sNetSystem->mpRing, heapId);
        sNetSystem->mpSendEnabled = TRUE;
        NetSystem_ResetBuffers();
    }
    sNetSystem->connectBits = 0;
    sNetSystem->wifiConnected = 0;
    return TRUE;
}

static void NetSystem_ResetBuffers(void) {
    int i;
    int machineMax = GFL_NetGetMaxConnectNumber();
    int sendSize = NetSystem_GetParentPacketSize();
    int dataSize = GFL_NetGetMaxSendSize();

    MI_CpuFill8(sNetSystem->recvData, 0, sNetSystem->recvSize * machineMax);
    for (i = 0; i < machineMax; i++) {
        NetRingBuffer_Init(&sNetSystem->recvRings[i], sNetSystem->recvData + i * sNetSystem->recvSize,
                           sNetSystem->recvSize);
        sNetSystem->recvSequence[i] = 0;
    }
    MI_CpuFill8(sNetSystem->mpRingData, 0, (u32)sendSize * 2);
    NetRingBuffer_Init(&sNetSystem->mpRing, sNetSystem->mpRingData, sendSize * 2);
    for (i = 0; i < sendSize; i++) {
        sNetSystem->mpSendData[i] = 0;
    }
    MI_CpuFill8(sNetSystem->sendRingData, 0, (u32)dataSize * 15);
    NetRingBuffer_Init(&sNetSystem->sendRing, sNetSystem->sendRingData, dataSize * 15);
    sNetSystem->sendData[0] = 0xff;
    for (i = 1; i < dataSize; i++) {
        sNetSystem->sendData[i] = 0;
    }
    MI_CpuFill8(sNetSystem->serverRingData, 0, sNetSystem->recvSize * 3);
    NetRingBuffer_Init(&sNetSystem->serverRing, sNetSystem->serverRingData, sNetSystem->recvSize * 3);
    for (i = 0; i < GFL_NET_MACHINE_MAX; i++) {
        NetRecvState_Reset(&sNetSystem->recvStates[i]);
        sNetSystem->sends[i] = 0;
    }
    sNetSystem->serverSends = 0;
    NetRecvState_Reset(&sNetSystem->serverRecvState);
    NetSystem_SetSendState(NET_SYSTEM_MP_SEND_IDLE, 314);
    sState.recvState = NET_SYSTEM_PACKET_IDLE;
    NetQueue_Clear(&sNetSystem->sendQueue);
    NetQueue_Clear(&sNetSystem->mpQueue);
    sNetSystem->padding1E8 = 0;
    sNetSystem->dataShareOk = 1;
    sNetSystem->stopped = 0;
    sNetSystem->wifiPacketReady = 0;
}

static void NetSystem_ResetMachine(int netID) {
    GFL_ASSERT(netID < GFL_NET_MACHINE_MAX);
    sNetSystem->sends[netID] = 0;
    NetRingBuffer_Init(&sNetSystem->recvRings[netID], sNetSystem->recvData + netID * sNetSystem->recvSize,
                       sNetSystem->recvSize);
    sNetSystem->recvSequence[netID] = 0;
    NetRecvState_Reset(&sNetSystem->recvStates[netID]);
}

BOOL NetSystem_StartWireless(int size, HeapID heapId) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();

    NetSystem_Alloc(size, heapId, sys->aNetInit.bMPMode && sys->aNetInit.parentPacketSize);
    sys->pDevTable->init(ini->heapId, sys, 0, sys->devWork);
    sys->pDevTable->start(0);
    sys->pDevTable->setRecvCallback(NetSystem_RecvPacket);
    return TRUE;
}

int NetSystem_CanConnectFriend(int index) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    return sys->pDevTable->canConnectFriend(index);
}

static BOOL NetSystem_RecvInfraredCallback(u16 netId, u8 *data, u16 size) {
    return NetSystem_RecvInfraredPacket(netId, data, size);
}

BOOL NetSystem_StartInfrared(int changeTgid) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();

    ini->changeTgid = changeTgid;
    sys->pDevTable->setRecvCallback(NetSystem_RecvInfraredCallback);
    NetSystem_Alloc(0x80, ini->heapId, FALSE);
    NetSystem_ResetMachine(0);
    NetSystem_ResetMachine(1);
    NetSystem_ResetMachine(2);
    return TRUE;
}

static void NetSystem_OnConnectAsParent(int netId) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();

    NetSystem_ResetMachine(netId);
    if (ini->disconnectCallback != NULL) {
        ini->disconnectCallback(sys->devWork, netId);
    }
}

static void NetSystem_OnConnectAsChild(int netId) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();

    NetSystem_ResetMachine(netId);
    if (ini->disconnectCallback != NULL) {
        ini->disconnectCallback(sys->devWork, netId);
    }
}

int NetSystem_StartParent(int changeTgid, int size, int anyChannel, BOOL (*callback)(void)) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();
    BOOL useSystemSize;

    ini->changeTgid = changeTgid;
    sys->pDevTable->setDisconnectCallback(NetSystem_OnConnectAsParent);
    sys->pDevTable->setRecvCallback(NetSystem_RecvPacket);
    useSystemSize = sys->aNetInit.bMPMode && sys->aNetInit.parentPacketSize;
    NetSystem_Alloc(size, GFL_NetGetInitData()->heapId, useSystemSize);
    return sys->pDevTable->startParent(anyChannel, callback);
}

BOOL NetSystem_StartScan(int clearBeacons, int size) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    BOOL result;

    sys->pDevTable->setDisconnectCallback(NetSystem_OnConnectAsChild);
    result = sys->pDevTable->startScan(clearBeacons, 0);
    if (result == TRUE) {
        BOOL useSystemSize;

        sys->pDevTable->setRecvCallback(NetSystem_RecvServerPacket);
        useSystemSize = sys->aNetInit.bMPMode && sys->aNetInit.parentPacketSize;
        NetSystem_Alloc(size, GFL_NetGetInitData()->heapId, useSystemSize);
        sState.recvState = NET_SYSTEM_PACKET_IDLE;
    }
    return result;
}

BOOL NetSystem_StartSearch(int size) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    BOOL result;

    sys->pDevTable->setDisconnectCallback(NetSystem_OnConnectAsChild);
    result = sys->pDevTable->startSearch();
    if (result == TRUE) {
        sys->pDevTable->setRecvCallback(NetSystem_RecvServerPacket);
        NetSystem_Alloc(size, GFL_NetGetInitData()->heapId, FALSE);
        sState.recvState = NET_SYSTEM_PACKET_IDLE;
    }
    return result;
}

void NetSystem_HoldScan(int unused) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    if (sys->pDevTable != NULL) {
        sys->pDevTable->holdScan(unused);
    }
}

int NetSystem_StartChild(BOOL allocBuffers, const u8 *mac, int size, void (*callback)(void)) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *ini = GFL_NetGetInitData();

    sys->pDevTable->setRecvCallback(NetSystem_RecvServerPacket);
    if (allocBuffers) {
        BOOL useSystemSize = sys->aNetInit.bMPMode && sys->aNetInit.parentPacketSize;

        NetSystem_Alloc(size, GFL_NetGetInitData()->heapId, useSystemSize);
        sState.recvState = NET_SYSTEM_PACKET_IDLE;
    }
    return sys->pDevTable->startChild(allocBuffers, mac, 0, 0, callback);
}

void NetSystem_Free(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (sNetSystem != NULL) {
        GFL_HeapFree(sNetSystem->serverRingData);
        GFL_HeapFree(sNetSystem->recvTemp);
        GFL_HeapFree(sNetSystem->recvData);
        NetQueue_Free(&sNetSystem->mpQueue);
        NetQueue_Free(&sNetSystem->sendQueue);
        GFL_HeapFree(sNetSystem->sendData);
        GFL_HeapFree(sNetSystem->sendRingData);
        GFL_HeapFree(sNetSystem->mpSendData);
        GFL_HeapFree(sNetSystem->mpRingData);
        GFL_HeapFree(sNetSystem);
        sNetSystem = NULL;
    }
}

static void NetSystem_FreeWhenDone(void) {
    if (sNetSystem->freeWhenDone) {
        if (NetSystem_GetNetId() == 0) {
            if (NetSystem_GetChildBits() == 0) {
                NetSystem_Free();
            }
        } else {
            NetSystem_Free();
        }
    }
}

void NetSystem_ForgetMachine(u32 netId) {
    if (sNetSystem != NULL && netId < GFL_NET_MACHINE_MAX) {
        NetSystem_ResetMachine(netId);
    }
}

// Sends and receives, each frame
BOOL NetSystem_Update(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (sNetSystem == NULL) {
        if (sys != NULL) {
            sys->pDevTable->update(0);
        }
        return TRUE;
    }
    if (sys->pDevTable->getSignalLevel != NULL) {
        WmIcon_SetStrength(sys->pDevTable->getSignalLevel());
    }
    if (!sNetSystem->stopped && !NetSystem_HasError()) {
        if (!ini->bMPMode &&
            (ini->bNetType == GFL_NET_TYPE_WIRELESS || ini->bNetType == GFL_NET_TYPE_WIRELESS_LISTEN)) {
            NetSystem_UpdateDataSharing();
            NetSystem_ReadRecvRings();
        } else if (ini->bNetType == GFL_NET_TYPE_IRC || ini->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
            NetSystem_UpdateInfrared();
            NetSystem_ReadRecvRings();
        } else if (ini->bNetType == GFL_NET_TYPE_WIFI || ini->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
            NetSystem_UpdateWifiSend();
            NetSystem_ReadRecvRings();
        } else {
            NetSystem_UpdateOwnSend();
            NetSystem_ReadServerRing();
            if (!NetSystem_GetNetId() && NetSystem_IsMachineConnected(0) && ini->bMPMode) {
                NetSystem_UpdateMPSend();
            }
            if (!NetSystem_GetNetId()) {
                NetSystem_ReadRecvRings();
            }
        }
        if (ini->bNetType != GFL_NET_TYPE_WIFI && ini->bNetType != GFL_NET_TYPE_WIFI_LOBBY) {
            sys->pDevTable->update(sNetSystem->connectBits);
        }
        NetCommand_UpdateHugeSend();
        NetSystem_FreeWhenDone();
    } else {
        sys->pDevTable->update(0);
    }
    return TRUE;
}

void NetSystem_ResetBuffersIfAllocated(void) {
    if (sNetSystem != NULL) {
        NetSystem_ResetBuffers();
    }
}

// Writes the next packet to send
static BOOL NetSystem_BuildSendPacket(BOOL server) {
    BOOL result = FALSE;

    if (sState.recvState != NET_SYSTEM_PACKET_IDLE) {
        return result;
    }
    if (server) {
        NetSystem *net = sNetSystem;

        if (net->serverSends > 0) {
            return result;
        }
        if (NetSystem_WritePacket(net->sendData, &net->sendQueue, GFL_NetGetMaxSendSize(), net->sendSequence)) {
            sNetSystem->sendSequence++;
        }
        sState.recvState = NET_SYSTEM_PACKET_BUILT;
        result = TRUE;
    } else {
        NetSystem *net = sNetSystem;

        if (NetSystem_WritePacket(net->sendData, &net->sendQueue, GFL_NetGetMaxSendSize(), net->sendSequence)) {
            sNetSystem->sendSequence++;
            sState.recvState = NET_SYSTEM_PACKET_BUILT;
            result = TRUE;
        }
    }
    return result;
}

static void NetSystem_SendOwnPacket(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    int dataSize = GFL_NetGetMaxSendSize();

    if (sys->pDevTable->isConnected() && NetSystem_IsMachineConnected(NetSystem_GetNetId()) &&
        sState.recvState == NET_SYSTEM_PACKET_BUILT) {
        if (NetSystem_GetNetId() != 0) {
            if (sys->pDevTable->send(sNetSystem->sendData, dataSize, 0, NetSystem_OnSendDone)) {
                sState.recvState = NET_SYSTEM_PACKET_SENT;
                sNetSystem->serverSends++;
            }
        } else {
            sState.recvState = NET_SYSTEM_PACKET_SENT;
            NetSystem_OnSendDone(TRUE);
            NetSystem_RecvPacket(0, sNetSystem->sendData, dataSize);
            sNetSystem->serverSends++;
        }
    }
}

static void NetSystem_UpdateDataSharing(void) {
    int i;
    GFLNetSystem *sys = GFL_NetGetSystem();

    if (sys->pDevTable->isDataSharing()) {
        if (sNetSystem->dataShareOk) {
            NetSystem_BuildSendPacket(TRUE);
        }
        if (sys->pDevTable->stepDataSharing(sNetSystem->sendData) == TRUE) {
            int dataSize;
            int machineMax;

            sState.recvState = NET_SYSTEM_PACKET_IDLE;
            sNetSystem->dataShareOk = TRUE;
            dataSize = GFL_NetGetMaxSendSize();
            machineMax = GFL_NetGetMaxConnectNumber();
            for (i = 0; i < machineMax; i++) {
                NetSystem_RecvPacket(i, sys->pDevTable->getRecvData(i), dataSize);
            }
        } else {
            sNetSystem->dataShareOk = FALSE;
        }
    }
}

static void NetSystem_UpdateInfrared(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    if (NetQueue_IsEmpty(&sNetSystem->sendQueue)) {
        GFL_NetSendCommand(NetHandle_GetOwn(), 0x10, 0, NULL);
    }
    if (sys->pDevTable->poll != NULL) {
        sys->pDevTable->poll();
    }
    if (sys->pDevTable->isRunning() == TRUE) {
        int dataSize = GFL_NetGetMaxSendSize();

        if (sys->pDevTable->canSend() == TRUE && NetSystem_BuildSendPacket(FALSE)) {
            NetSystem_SendInfraredPacket(sNetSystem->sendData, dataSize);
            sState.recvState = NET_SYSTEM_PACKET_IDLE;
        }
    }
}

static BOOL NetSystem_RecvInfraredPacket(u16 netId, u8 *data, u16 size) {
    int crc;
    int len;

    GFL_NetGetInitData();
    GFL_NetGetMaxSendSize();
    if (data[PACKET_FLAGS] == PACKET_FLAGS_NONE) {
        return FALSE;
    }
    if (!sNetSystem->recvRings[netId].received && (data[PACKET_FLAGS] & PACKET_FLAG_CONTINUED)) {
        return FALSE;
    }
    crc = getCRC16(data + PACKET_SIZE, size - 2);
    if (data[PACKET_CRC_LO] != (u8)crc || (crc & 0xff00) >> 8 != data[PACKET_CRC_HI]) {
        return FALSE;
    }
    if (sNetSystem->recvSequence[netId] != 0 && (u8)(data[PACKET_SEQUENCE] - 1) != sNetSystem->recvSequence[netId]) {
        return FALSE;
    }
    sNetSystem->recvSequence[netId] = data[PACKET_SEQUENCE];
    len = data[PACKET_SIZE];
    if (data[PACKET_FLAGS] & PACKET_FLAG_LONG) {
        len += 0xff;
    }
    NetRingBuffer_Write(&sNetSystem->recvRings[netId], data + PACKET_HEADER_SIZE, len);
    sNetSystem->recvRings[netId].received = TRUE;
    return TRUE;
}

static void NetSystem_SendInfraredPacket(u8 *data, int size) {
    GFLNetSystem *sys;

    GFL_NetGetInitData();
    sys = GFL_NetGetSystem();
    if (!sys->pDevTable->isSendTurn() || !sys->pDevTable->isLinked()) {
        GFL_ASSERT(0);
        return;
    }
    if (sState.recvState == NET_SYSTEM_PACKET_BUILT) {
        sys->pDevTable->send(data, size, 0, NULL);
        NetSystem_RecvInfraredPacket(sys->pDevTable->getNetId(), data, size);
        NetSystem_SetSendState(NET_SYSTEM_MP_SEND_IDLE, 1036);
    }
}

static void NetSystem_UpdateWifiSend(void) {
    GFLNetSystem *sys;
    int dataSize;
    NetSystem *net;

    GFL_NetGetInitData();
    sys = GFL_NetGetSystem();
    dataSize = GFL_NetGetMaxSendSize();
    net = sNetSystem;
    if (net->wifiConnected) {
        if (!net->wifiPacketReady) {
            if (NetSystem_WritePacket(net->sendData, &net->sendQueue, GFL_NetGetMaxSendSize(), net->sendSequence)) {
                sNetSystem->wifiPacketReady = TRUE;
            }
        }
        if (sNetSystem->wifiPacketReady == TRUE) {
            if (sys->pDevTable->send(sNetSystem->sendData, dataSize, 0, NULL)) {
                sNetSystem->wifiPacketReady = FALSE;
            }
        }
    }
}

static void NetSystem_UpdateOwnSend(void) {
    GFLNetSystem *sys;

    GFL_NetGetInitData();
    sys = GFL_NetGetSystem();
    if (sys->pDevTable->isConnected() && NetSystem_IsMachineConnected(NetSystem_GetNetId())) {
        NetSystem_BuildSendPacket(TRUE);
        NetSystem_SendOwnPacket();
    }
}

static void NetSystem_UpdateMPSendStep(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    GFL_NetGetMaxConnectNumber();
    if (sState.sendState == NET_SYSTEM_MP_SEND_WRITTEN && NetSystem_CountConnected() > 1) {
        NetSystem_SetSendState(NET_SYSTEM_MP_SEND_SENT, 1130);
        if (sys->pDevTable->isConnected()) {
            if (!sys->pDevTable->send(sNetSystem->mpSendData, NetSystem_GetParentPacketSize(), 0,
                                      NetSystem_OnMPSendDone)) {
                NetSystem_SetSendState(NET_SYSTEM_MP_SEND_WRITTEN, 1134);
            }
        } else if (GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC ||
                   GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
            if (!sys->pDevTable->canSend()) {
                NetSystem_SetSendState(NET_SYSTEM_MP_SEND_WRITTEN, 1141);
            } else {
                if (sNetSystem->mpSendData[PACKET_SIZE] == 0) {
                    return;
                }
                sys->pDevTable->send(sNetSystem->mpSendData, GFL_NetGetMaxSendSize(), 100, NULL);
            }
        }
    }
    if (sState.sendState == NET_SYSTEM_MP_SEND_SENT) {
        NetSystem_CountSends();
        NetSystem_RecvServerPacket(0, sNetSystem->mpSendData, NetSystem_GetParentPacketSize());
        NetSystem_SetSendState(NET_SYSTEM_MP_SEND_RECEIVED, 1165);
    }
    if (!sys->pDevTable->isConnected() || GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC ||
        GFL_NetGetInitData()->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
        NetSystem_SetSendState(NET_SYSTEM_MP_SEND_IDLE, 1170);
    }
}

// Whether no machine has packets that have not come back
static BOOL NetSystem_AllSendsReturned(void) {
    int i;

    for (i = 0; i < GFL_NET_MACHINE_MAX; i++) {
        if (NetSystem_IsMachineConnected(i) && sNetSystem->sends[i] > 0) {
            return FALSE;
        }
    }
    return TRUE;
}

static void NetSystem_CountSends(void) {
    int i;
    int machineMax = GFL_NetGetMaxConnectNumber();

    for (i = 0; i < machineMax; i++) {
        if (NetSystem_IsMachineConnected(i)) {
            sNetSystem->sends[i]++;
        }
    }
}

static void NetSystem_UpdateMPSend(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *pNetIni = GFL_NetGetInitData();

    if (pNetIni->bNetType == GFL_NET_TYPE_WIFI || pNetIni->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
        if (!NetSystem_IsMachineConnected(0)) {
            return;
        }
        GFL_ASSERT(!pNetIni->bMPMode);
        if (sState.sendState == NET_SYSTEM_MP_SEND_IDLE && sNetSystem->mpSendEnabled && NetSystem_AllSendsReturned()) {
            NetSystem_SetSendState(NET_SYSTEM_MP_SEND_WRITTEN, 1242);
        }
        if (sState.sendState == NET_SYSTEM_MP_SEND_WRITTEN) {
            if (sys->pDevTable->send(sNetSystem->mpSendData, NetSystem_GetParentPacketSize(), 0, NULL)) {
                NetSystem_SetSendState(NET_SYSTEM_MP_SEND_IDLE, 1249);
                NetSystem_CountSends();
            }
        }
    } else if (pNetIni->bNetType == GFL_NET_TYPE_IRC || pNetIni->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
        if (sState.sendState == NET_SYSTEM_MP_SEND_IDLE) {
            NetSystem *net = sNetSystem;

            NetSystem_WritePacket(net->mpSendData, &net->mpQueue, NetSystem_GetParentPacketSize(), net->mpSequence);
            sNetSystem->mpSequence++;
            NetSystem_SetSendState(NET_SYSTEM_MP_SEND_WRITTEN, 1268);
        }
        NetSystem_UpdateMPSendStep();
    } else if (sys->pDevTable->isConnected() && NetSystem_AllSendsReturned()) {
        if (sState.sendState == NET_SYSTEM_MP_SEND_IDLE) {
            NetSystem *net = sNetSystem;

            NetSystem_WritePacket(net->mpSendData, &net->mpQueue, NetSystem_GetParentPacketSize(), net->mpSequence);
            sNetSystem->mpSequence++;
            NetSystem_SetSendState(NET_SYSTEM_MP_SEND_WRITTEN, 1281);
        }
        NetSystem_UpdateMPSendStep();
    }
}

static BOOL NetSystem_RecvPacket(u16 netId, u8 *data, u16 size) {
    int crc;
    int len;

    GFL_NetGetMaxSendSize();
    if (data == NULL) {
        return FALSE;
    }
    sNetSystem->sends[netId]--;
    if (netId == 0) {
        sNetSystem->connectBits = data[PACKET_CONNECT_BITS];
    }
    if (data[PACKET_FLAGS] == PACKET_FLAGS_NONE) {
        return FALSE;
    }
    if (!sNetSystem->recvRings[netId].received && (data[PACKET_FLAGS] & PACKET_FLAG_CONTINUED)) {
        return FALSE;
    }
    crc = getCRC16(data + PACKET_SIZE, size - 2);
    if (data[PACKET_CRC_LO] != (u8)crc || (crc & 0xff00) >> 8 != data[PACKET_CRC_HI]) {
        NET_ERROR(1010);
        return FALSE;
    }
    if (sNetSystem->recvSequence[netId] != 0 && (u8)(data[PACKET_SEQUENCE] - 1) != sNetSystem->recvSequence[netId]) {
        NET_ERROR(1011);
        return FALSE;
    }
    sNetSystem->recvSequence[netId] = data[PACKET_SEQUENCE];
    len = data[PACKET_SIZE];
    if (data[PACKET_FLAGS] & PACKET_FLAG_LONG) {
        len += 0xff;
    }
    NetRingBuffer_Write(&sNetSystem->recvRings[netId], data + PACKET_HEADER_SIZE, len);
    sNetSystem->recvRings[netId].received = TRUE;
    return TRUE;
}

static BOOL NetSystem_RecvServerPacket(u16 netId, u8 *data, u16 size) {
    int crc;
    int len;

    GFL_NetGetInitData();
    GFL_NetGetMaxSendSize();
    sNetSystem->serverSends--;
    if (data == NULL) {
        return FALSE;
    }
    if (netId == 0) {
        sNetSystem->connectBits = data[PACKET_CONNECT_BITS];
    }
    if (data[PACKET_FLAGS] == PACKET_FLAGS_NONE) {
        return FALSE;
    }
    if (!sNetSystem->serverRing.received && (data[PACKET_FLAGS] & PACKET_FLAG_CONTINUED)) {
        return FALSE;
    }
    crc = getCRC16(data + PACKET_SIZE, size - 2);
    if (data[PACKET_CRC_LO] != (u8)crc || (crc & 0xff00) >> 8 != data[PACKET_CRC_HI]) {
        NET_ERROR(1010);
        return FALSE;
    }
    sNetSystem->serverSequence = data[PACKET_SEQUENCE];
    len = data[PACKET_SIZE];
    if (data[PACKET_FLAGS] & PACKET_FLAG_LONG) {
        len += 0xff;
    }
    NetRingBuffer_Write(&sNetSystem->serverRing, data + PACKET_HEADER_SIZE, len);
    sNetSystem->serverRing.received = TRUE;
    return TRUE;
}

static BOOL NetSystem_OnSendDone(BOOL ok) {
    if (ok && sState.recvState == NET_SYSTEM_PACKET_SENT) {
        sState.recvState = NET_SYSTEM_PACKET_IDLE;
    } else {
        GFL_ASSERT(0);
    }
    return TRUE;
}

static BOOL NetSystem_OnMPSendDone(BOOL ok) {
    GFL_NetGetMaxSendSize();
    GFL_NetGetMaxConnectNumber();
    GFL_NetGetInitData();
    if (ok) {
        NetSystem_SetSendState(NET_SYSTEM_MP_SEND_IDLE, 1492);
    } else {
        GFL_ASSERT(0);
    }
    return TRUE;
}

static BOOL NetSystem_WritePacket(u8 *packet, NetQueue *queue, int size, u8 seq) {
    GFLNetInitData *ini = GFL_NetGetInitData();
    GFLNetSystem *sys = GFL_NetGetSystem();
    NetSendBuffer buffer;
    int len;
    int crc;

    MI_CpuFill8(packet, 0, size);
    packet[PACKET_FLAGS] = queue->pending == FALSE ? PACKET_FLAG_FIRST : PACKET_FLAG_CONTINUED;
    queue->pending = FALSE;
    packet[PACKET_CONNECT_BITS] = sys->pDevTable->getConnectBits();
    if (NetQueue_IsEmpty(queue) || ((ini->bNetType == GFL_NET_TYPE_IRC || ini->bNetType == GFL_NET_TYPE_IRC_WIRELESS) &&
                                    sys->pDevTable->isSendBlocked() == TRUE)) {
        packet[PACKET_FLAGS] = PACKET_FLAGS_NONE;
        return FALSE;
    }
    buffer.size = size - PACKET_HEADER_SIZE;
    buffer.ptr = packet + PACKET_HEADER_SIZE;
    if (!NetQueue_FillBuffer(queue, &buffer)) {
        queue->pending = TRUE;
    }
    if (buffer.size != NET_SEND_BUFFER_FULL) {
        len = size - buffer.size - PACKET_HEADER_SIZE;
    } else {
        len = size - PACKET_HEADER_SIZE;
    }
    if (len > 0xff) {
        packet[PACKET_FLAGS] |= PACKET_FLAG_LONG;
        // The low byte of len - 0xff
        len++;
    }
    packet[PACKET_SIZE] = len;
    packet[PACKET_SEQUENCE] = seq;
    crc = getCRC16(packet + PACKET_SIZE, size - 2);
    packet[PACKET_CRC_LO] = crc;
    packet[PACKET_CRC_HI] = (crc & 0xff00) >> 8;
    return TRUE;
}

// Queues a command to send to a machine, or every machine for GFL_NET_NETID_SERVER
BOOL NetSystem_QueueCommand(int command, u8 *data, int size, u32 unused, int dest, int netId, BOOL noCopy) {
    BOOL copy = TRUE;
    GFLNetInitData *ini;
    NetQueue *queue;

    if (noCopy) {
        copy = FALSE;
    }
    ini = GFL_NetGetInitData();
    if (sNetSystem == NULL) {
        return FALSE;
    }
    if (NetSystem_HasErrorChecked() || NetState_GetError()) {
        return FALSE;
    }
    if (!NetSystem_IsDataShareOk()) {
        return FALSE;
    }
    if (size >= sNetSystem->recvSize && copy == TRUE) {
        copy = FALSE;
    }
    if (ini->bMPMode && dest == GFL_NET_NETID_SERVER) {
        queue = &sNetSystem->mpQueue;
    } else {
        queue = &sNetSystem->sendQueue;
    }
    if (NetQueue_Push(queue, command, data, size, unused, copy, netId)) {
        return TRUE;
    }
    NET_ERROR(1012);
    return FALSE;
}

int NetSystem_GetSendRingUsed(void) {
    return NetRingBuffer_GetUsedSize(&sNetSystem->sendRing);
}

int NetSystem_GetMPRingUsed(void) {
    return NetRingBuffer_GetUsedSize(&sNetSystem->mpRing);
}

// Hands a command that has arrived to its handler, and for the server to the server's handler too
static void NetSystem_DispatchCommand(int command, int size, void *data, NetRecvState *state) {
    NetHandle *handle;

    GFL_NetGetInitData();
    handle = NetHandle_Get(NetSystem_GetNetId());
    NetCommand_Dispatch(state->netId, state->sender, command, size, data, handle);
    if (NetSystem_GetNetId() == 0) {
        handle = NetHandle_Get(GFL_NET_NETID_SERVER);
        if (command < 0x11) {
            NetCommand_Dispatch(state->netId, state->sender, command, size, data, handle);
        }
    }
    NetRecvState_Reset(state);
}

// Reads the commands that have arrived in a ring buffer
static void NetSystem_ReadCommands(NetRingBuffer *ring, int netId, u8 *temp, NetRecvState *state, int size) {
    u8 *dest;
    int start;
    int read;
    int copied;
    int command;
    int savedStart;

    GFL_NetGetInitData();
    if (NetRingBuffer_GetUsedSize(ring) == 0) {
        return;
    }
    do {
        command = state->command;
        if (command == 0) {
            command = NetRingBuffer_ReadU16(ring);
            if (command == 0) {
                GFL_ASSERT(0);
                continue;
            }
        }
        savedStart = ring->startPosition;
        state->command = command;
        if (state->size == NET_RECV_SIZE_UNKNOWN) {
            if (NetRingBuffer_GetUsedSize(ring) < 3) {
                ring->startPosition = savedStart;
                return;
            }
            u16 commandSize = NetRingBuffer_ReadU16(ring);

            state->remaining = commandSize;
            state->size = commandSize;
            state->netId = netId;
            state->sender = NetRingBuffer_ReadByte(ring);
        }
        start = ring->startPosition;
        if (NetCommand_HasBufferFunction(command) && NetCommand_IsForThisMachine(state->sender)) {
            if (state->buffer == NULL) {
                state->buffer = NetCommand_GetRecvBuffer(command, state->netId, state->size);
            }
            dest = state->buffer + state->pos;
        } else {
            state->buffer = temp;
            dest = temp;
        }
        if (!NetCommand_IsForThisMachine(state->sender)) {
            dest = NULL;
        }
        if (!NetCommand_HasBufferFunction(command)) {
            read = NetRingBuffer_Read(ring, temp, state->remaining, state->remaining);
        } else {
            read = NetRingBuffer_Read(ring, temp, state->remaining, size - PACKET_HEADER_SIZE);
        }
        copied = read;
        state->remaining -= (u16)read;
        if (state->size > state->pos) {
            copied = state->size - state->pos;
            if (copied > read) {
                copied = read;
            }
            if (dest != NULL) {
                MI_CpuCopy8(temp, dest, copied);
            }
        }
        state->pos += copied;
        if (state->remaining == 0) {
            NetSystem_DispatchCommand(command, state->size, state->buffer, state);
            continue;
        }
        if (NetCommand_HasCallback(command) && !NetCommand_HasBufferFunction(command) &&
            NetCommand_IsForThisMachine(state->sender)) {
            state->remaining += (u16)read;
            ring->startPosition = start;
        }
        return;
    } while (NetRingBuffer_GetUsedSize(ring) != 0);
}

static void NetSystem_ReadServerRing(void) {
    int i;

    if (sNetSystem != NULL) {
        NetRingBuffer_Commit(&sNetSystem->serverRing);
        for (i = 0; i < 4; i++) {
            NetSystem *net;

            if (NetRingBuffer_GetUsedSize(&sNetSystem->serverRing) <= 0) {
                break;
            }
            net = sNetSystem;
            NetSystem_ReadCommands(&net->serverRing, GFL_NET_NETID_SERVER, net->recvTemp, &net->serverRecvState,
                                   NetSystem_GetParentPacketSize());
        }
    }
}

static void NetSystem_ReadRecvRings(void) {
    int machineMax;
    int dataSize = GFL_NetGetMaxSendSize();
    int i;
    int j;

    if (sNetSystem != NULL) {
        machineMax = GFL_NetGetMaxConnectNumber();

        for (i = 0; i < machineMax; i++) {
            NetRingBuffer_Commit(&sNetSystem->recvRings[i]);
            for (j = 0; j < 4; j++) {
                if (NetRingBuffer_GetUsedSize(&sNetSystem->recvRings[i]) > 0) {
                    NetSystem *net = sNetSystem;

                    NetSystem_ReadCommands(&net->recvRings[i], i, net->recvTemp, &net->recvStates[i], dataSize);
                }
            }
        }
    }
}

BOOL NetSystem_IsMachineConnected(u16 netId) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (sNetSystem == NULL) {
        return FALSE;
    }
    if (ini->bNetType == GFL_NET_TYPE_WIFI || ini->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
        if (sNetSystem->wifiConnected && sys->pDevTable->getNetId() != -1) {
            if (netId == 0) {
                return TRUE;
            }
            if (netId == 1) {
                return TRUE;
            }
        }
        return FALSE;
    }
    if (ini->bNetType == GFL_NET_TYPE_IRC || ini->bNetType == GFL_NET_TYPE_IRC_WIRELESS) {
        if ((netId < 2 || netId == GFL_NET_NETID_SERVER) && sys->pDevTable->isConnected()) {
            return TRUE;
        }
        return FALSE;
    }
    if (!NetSystem_IsDeviceReady()) {
        return FALSE;
    }
    if (!sys->pDevTable->isConnected()) {
        return FALSE;
    }
    if (netId == NetSystem_GetNetId()) {
        return TRUE;
    }
    if (NetSystem_GetNetId() == 0 || !ini->bMPMode) {
        u16 bits = sys->pDevTable->getConnectBits();

        if ((1 << netId) & bits) {
            return TRUE;
        }
    } else {
        u16 bits = sNetSystem->connectBits;

        if (bits & (1 << netId)) {
            return TRUE;
        }
    }
    return FALSE;
}

int NetSystem_CountConnected(void) {
    int count = 0;
    int i;

    for (i = 0; i < GFL_NET_MACHINE_MAX; i++) {
        if (NetSystem_IsMachineConnected(i)) {
            count++;
        }
    }
    return count;
}

BOOL NetSystem_IsDeviceReady(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (sNetSystem != NULL && (ini->bNetType == GFL_NET_TYPE_WIFI || ini->bNetType == GFL_NET_TYPE_WIFI_LOBBY ||
                               ini->bNetType == GFL_NET_TYPE_IRC || ini->bNetType == GFL_NET_TYPE_IRC_WIRELESS)) {
        return TRUE;
    }
    return sys->pDevTable->isRunning();
}

u16 NetSystem_GetNetId(void) {
    if (sNetSystem != NULL) {
        GFLNetSystem *sys = GFL_NetGetSystem();
        GFLNetInitData *ini = GFL_NetGetInitData();

        if (ini->bNetType == GFL_NET_TYPE_WIFI || ini->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
            int netId = sys->pDevTable->getNetId();

            if (netId != -1) {
                return netId;
            }
        } else {
            return sys->pDevTable->getNetId();
        }
    }
    return 0;
}

u32 NetSystem_GetChildBits(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    return (u16)sys->pDevTable->getConnectBits() & 0xfffe;
}

BOOL NetSystem_HasError(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();

    if (sNetSystem != NULL && sNetSystem->error) {
        return TRUE;
    }
    if (sys->pDevTable->isError()) {
        return TRUE;
    }
    return FALSE;
}

BOOL NetSystem_HasErrorChecked(void) {
    GFLNetSystem *sys = GFL_NetGetSystem();
    BOOL error = FALSE;

    if (sys != NULL && sys->pDevTable != NULL) {
        error = sys->pDevTable->isError();
    }
    if (!error && sNetSystem != NULL && sNetSystem->error) {
        error = TRUE;
    }
    return error;
}

BOOL NetSystem_HasQueuedCommand(u16 command, int dest) {
    if (GFL_NetGetInitData()->bMPMode && dest == GFL_NET_NETID_SERVER) {
        return NetQueue_HasCommand(&sNetSystem->mpQueue, command);
    }
    return NetQueue_HasCommand(&sNetSystem->sendQueue, command);
}

BOOL NetSystem_IsSendQueueEmpty(void) {
    return NetQueue_IsEmpty(&sNetSystem->sendQueue);
}

void NetSystem_SetWifiConnected(u8 connected) {
    sNetSystem->wifiConnected = connected;
}

void NetSystem_SetMPSendEnabled(BOOL enabled) {
    GFLNetInitData *ini = GFL_NetGetInitData();

    if (ini->bNetType == GFL_NET_TYPE_WIFI || ini->bNetType == GFL_NET_TYPE_WIFI_LOBBY) {
        sNetSystem->mpSendEnabled = enabled;
        if (enabled) {
            sNetSystem->serverSends = 0;
            sNetSystem->sends[0] = 0;
            sNetSystem->sends[1] = 0;
        }
    }
}

void NetSystem_SetError(void) {
    sNetSystem->error = TRUE;
}

void NetSystem_ClearError(void) {
    sNetSystem->error = FALSE;
}

void NetSystem_Stop(void) {
    if (sNetSystem != NULL) {
        sNetSystem->stopped = TRUE;
    }
}

BOOL NetSystem_IsDataShareOk(void) {
    if (sNetSystem != NULL) {
        GFLNetInitData *ini = GFL_NetGetInitData();

        if (!ini->bMPMode &&
            (ini->bNetType == GFL_NET_TYPE_WIRELESS || ini->bNetType == GFL_NET_TYPE_WIRELESS_LISTEN)) {
            return sNetSystem->dataShareOk;
        }
    }
    return TRUE;
}

int NetSystem_ClampNetId(int netId) {
    if (netId >= GFL_NET_MACHINE_MAX) {
        netId = GFL_NET_NETID_SERVER;
    }
    return netId;
}
