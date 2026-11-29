#include "types.h"
#include "communication/delivery/delivery_beacon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "wifi/device/device_net_wh_pipe.h"

// A beacon of the data
typedef struct {
    u16 crc;
    // The two bytes that align seed to its word boundary
    u16 padding2;
    // The seed of the data's encryption
    u32 seed;
    u8 data[DELIVERY_BEACON_ONCE_NUMBER];
    // Which of the beacons this is, from 1, and how many there are
    u8 index;
    u8 count;
    // Ties the beacons of one delivery together: once one is taken, those of another set are dropped
    u8 setId;
    u8 region;
    u32 mask;
} DeliveryBeaconData;

typedef void (*DeliveryBeaconSequence)(void *work);

struct DeliveryBeaconWork {
    DeliveryInit aInit;
    DeliveryBeaconData beacons[7][DELIVERY_BEACON_MAX_NUMBER];
    int sendIndex;
    // The setId of the beacons taken, 0xff until the first one
    u8 setId;
    DeliveryBeaconSequence seq;
};

static void DeliveryBeacon_OnDisconnect(void *work, int netId);
static void DeliveryBeacon_RecvDummy(int netId, int size, const void *data, void *work, NetHandle *handle);
static void DeliveryBeacon_OnNegotiation(void *work, int netId);
static void DeliveryBeacon_OnNetEnd(void *work);
static void *DeliveryBeacon_GetSendBeacon(void *work);
static int DeliveryBeacon_GetBeaconSize(void *work);
static BOOL DeliveryBeacon_IsMatchingBeacon(u32 a, u32 b);
static void DeliveryBeacon_SetSequence(DeliveryBeaconWork *pWork, DeliveryBeaconSequence seq);
static void DeliveryBeacon_SetSequenceWithLine(DeliveryBeaconWork *pWork, DeliveryBeaconSequence seq, u32 line);
static void DeliveryBeacon_SequenceIdle(void *work);
static void DeliveryBeacon_CheckDataSize(DeliveryBeaconWork *pWork);
static BOOL DeliveryBeacon_IsAllReceived(DeliveryBeaconWork *pWork);
static void DeliveryBeacon_SequenceReceive(void *work);
static void DeliveryBeacon_DecryptData(DeliveryBeaconWork *pWork);
static void DeliveryBeacon_SequenceStartNet(void *work);
static void DeliveryBeacon_OnNetInit(void *work);

static const NetCommand sDeliveryBeaconCommands[] = {
    { DeliveryBeacon_RecvDummy, NULL },
};

// clang-format off
static GFLNetInitData sDeliveryBeaconNetInit = {
    sDeliveryBeaconCommands,
    NELEMS(sDeliveryBeaconCommands),
    DeliveryBeacon_OnDisconnect,
    DeliveryBeacon_OnNegotiation,
    NULL,
    NULL,
    DeliveryBeacon_GetSendBeacon,
    DeliveryBeacon_GetBeaconSize,
    DeliveryBeacon_IsMatchingBeacon,
    NULL,
    NULL,
    DeliveryBeacon_OnNetEnd,
    NULL,
    {0},
    NULL,
    NULL,
    0,
    {1, 0, 0, 0, 0x80, 0x13, 0, 0},
    HEAPID_USER,
    0xd,
    0xf,
    0xd,
    0xf0,
    0,
    1,
    0x58,
    0x10,
    1,
    0,
    GFL_NET_TYPE_WIRELESS,
    1,
    5,
    {0x2c, 1, 0, 0},
    0x1f4,
    0,
};

// clang-format on

static void DeliveryBeacon_OnDisconnect(void *work, int netId) {
}

static void DeliveryBeacon_RecvDummy(int netId, int size, const void *data, void *work, NetHandle *handle) {
}

static void DeliveryBeacon_OnNegotiation(void *work, int netId) {
}

static void DeliveryBeacon_OnNetEnd(void *work) {
}

// The beacon to send
static void *DeliveryBeacon_GetSendBeacon(void *work) {
    DeliveryBeaconWork *pWork = work;
    int index = pWork->sendIndex % DELIVERY_BEACON_MAX_NUMBER;
    int dataIndex = pWork->sendIndex / DELIVERY_BEACON_MAX_NUMBER;

    if (dataIndex >= pWork->aInit.dataNumber) {
        pWork->sendIndex = 0;
        dataIndex = 0;
    }
    return &pWork->beacons[dataIndex][index];
}

static int DeliveryBeacon_GetBeaconSize(void *work) {
    return sizeof(DeliveryBeaconData);
}

static BOOL DeliveryBeacon_IsMatchingBeacon(u32 a, u32 b) {
    if (a == b) {
        return TRUE;
    }
    return FALSE;
}

static void DeliveryBeacon_SetSequence(DeliveryBeaconWork *pWork, DeliveryBeaconSequence seq) {
    pWork->seq = seq;
}

static void DeliveryBeacon_SetSequenceWithLine(DeliveryBeaconWork *pWork, DeliveryBeaconSequence seq, u32 line) {
    DeliveryBeacon_SetSequence(pWork, seq);
}

static void DeliveryBeacon_SequenceIdle(void *work) {
}

DeliveryBeaconWork *DeliveryBeacon_Init(const DeliveryInit *init) {
    DeliveryBeaconWork *pWork =
        GFL_HeapAllocate(init->heapId, sizeof(DeliveryBeaconWork), TRUE, "delivery_beacon.c", 295);

    MI_CpuCopy8(init, &pWork->aInit, sizeof(DeliveryInit));
    return pWork;
}

// File metadata for failed assertions.
static char sDeliveryBeaconAssertFileName[] = "";

static void DeliveryBeacon_CheckDataSize(DeliveryBeaconWork *pWork) {
    if (pWork->aInit.data[0].datasize != 0) {
        // The assert's text is the game's, spacing included
        // clang-format off
        // GFL_ASSERT written out: the game prints the names this code had before, for DELIVERY_BEACON_MAX_NUMBER (DELIVERY_BEACON_MAX_NUM), DELIVERY_BEACON_ONCE_NUMBER (DELIVERY_BEACON_ONCE_NUM)
        if (!(pWork->aInit.data[0].datasize < (DELIVERY_BEACON_MAX_NUMBER*DELIVERY_BEACON_ONCE_NUMBER))) {
            GFL_DebugAssertFail(sDeliveryBeaconAssertFileName, 0, "pWork->aInit.data[0].datasize < (DELIVERY_BEACON_MAX_NUM*DELIVERY_BEACON_ONCE_NUM)");
        }
        // clang-format on
    }
}

// Whether every beacon has come
static BOOL DeliveryBeacon_IsAllReceived(DeliveryBeaconWork *pWork) {
    int i;
    int count = pWork->beacons[0][0].count;

    if (count == 0) {
        return FALSE;
    }
    for (i = 0; i < count; i++) {
        if (count != pWork->beacons[0][i].count) {
            return FALSE;
        }
    }
    return TRUE;
}

// Takes the beacons that have come
static void DeliveryBeacon_SequenceReceive(void *work) {
    DeliveryBeaconWork *pWork = work;
    int i;
    int index;
    DeliveryBeaconData *beacon;
    u16 crc;

    for (i = 0; i < 16; i++) {
        beacon = NetWhpipe_GetBeaconData(i);
        if (beacon == NULL) {
            continue;
        }
        if (beacon->region != pWork->aInit.data[0].region) {
            NetWhpipe_RemoveBeacon(i);
        } else if ((beacon->mask & pWork->aInit.data[0].mask) == 0) {
            NetWhpipe_RemoveBeacon(i);
        } else if (beacon->setId != pWork->setId && pWork->setId != 0xff) {
            NetWhpipe_RemoveBeacon(i);
        } else {
            index = beacon->index - 1;
            if (index < DELIVERY_BEACON_MAX_NUMBER && pWork->beacons[0][index].index == 0) {
                crc = getCRC16(beacon->data, DELIVERY_BEACON_ONCE_NUMBER);
                if (crc != beacon->crc) {
                    NetWhpipe_RemoveBeacon(i);
                } else {
                    if (pWork->setId == 0xff) {
                        pWork->setId = beacon->setId;
                    }
                    NetWhpipe_SetScanTarget(i);
                    MI_CpuCopy8(beacon, &pWork->beacons[0][index], sizeof(DeliveryBeaconData));
                    NetWhpipe_RemoveAllBeacons();
                }
            }
        }
    }
}

// Decrypts the beacons' data into the buffer
static void DeliveryBeacon_DecryptData(DeliveryBeaconWork *pWork) {
    int i;
    DeliveryBeaconData *beacon;
    u16 pos;

    for (i = 0; i < DELIVERY_BEACON_MAX_NUMBER; i++) {
        pos = i * DELIVERY_BEACON_ONCE_NUMBER;
        beacon = &pWork->beacons[0][i];
        decryptData(beacon->data, DELIVERY_BEACON_ONCE_NUMBER, beacon->seed);
        if (pWork->aInit.data[0].datasize > pos + DELIVERY_BEACON_ONCE_NUMBER) {
            MI_CpuCopy8(beacon->data, pWork->aInit.data[0].pData + i * DELIVERY_BEACON_ONCE_NUMBER,
                        DELIVERY_BEACON_ONCE_NUMBER);
        } else {
            MI_CpuCopy8(beacon->data, pWork->aInit.data[0].pData + i * DELIVERY_BEACON_ONCE_NUMBER,
                        pWork->aInit.data[0].datasize - pos);
        }
    }
}

static void DeliveryBeacon_SequenceStartNet(void *work) {
    GFL_NetStartScan();
    DeliveryBeacon_SetSequenceWithLine(work, DeliveryBeacon_SequenceReceive, 471);
}

static void DeliveryBeacon_OnNetInit(void *work) {
    DeliveryBeacon_SetSequenceWithLine(work, DeliveryBeacon_SequenceStartNet, 477);
}

BOOL DeliveryBeacon_RecvStart(DeliveryBeaconWork *pWork) {
    if (GFL_NetIsInitialized()) {
        return FALSE;
    }
    sDeliveryBeaconNetInit.gameCommandBase = pWork->aInit.code;
    pWork->setId = 0xff;
    DeliveryBeacon_CheckDataSize(pWork);
    GFL_NetInit(&sDeliveryBeaconNetInit, DeliveryBeacon_OnNetInit, pWork);
    DeliveryBeacon_SetSequenceWithLine(pWork, DeliveryBeacon_SequenceIdle, 498);
    return TRUE;
}

BOOL DeliveryBeacon_IsAnyReceived(DeliveryBeaconWork *pWork) {
    int i;

    for (i = 0; i < DELIVERY_BEACON_MAX_NUMBER; i++) {
        if (pWork->beacons[0][i].count != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL DeliveryBeacon_IsReceiveDone(DeliveryBeaconWork *work) {
    BOOL done = DeliveryBeacon_IsAllReceived(work);

    if (done) {
        DeliveryBeacon_DecryptData(work);
    }
    return done;
}

void DeliveryBeacon_Main(DeliveryBeaconWork *pWork) {
    pWork->seq(pWork);
}

void DeliveryBeacon_End(DeliveryBeaconWork *work) {
    GFL_HeapFree(work);
    GFL_NetExit(NULL);
}
