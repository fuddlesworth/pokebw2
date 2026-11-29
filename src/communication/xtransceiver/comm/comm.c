// The ROM names this file ctvt_comm.c.
#include "communication/xtransceiver/comm/comm.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm_call.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_game.h"
#include "communication/xtransceiver/comm/comm_microphone.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/comm/comm_talk.h"
#include "communication/xtransceiver/xtransceiver_comm_xtransceiver.h"
#include "communication/xtransceiver/xtransceiver_draw_system.h"
#include "communication/xtransceiver/xtransceiver_ima_adpcm.h"
#include "constants/version.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_lower_data.h"
#include "system/game/game_data.h"
#include "system/game/game_dsi.h"
#include "system/player/player_my_status.h"
#include "twl/ssp.h"
#include "wifi/device/device_wireless_scan.h"

// The Xtransceiver's communication over the wireless connection: the connection itself, the members of the call,
// their pictures, sent as JPEG, the voice of whoever talks, the strokes of the drawing mode and the minigames' data

#define XTRANSCEIVER_COMM_COMM_MEMBERS 4
#define XTRANSCEIVER_COMM_COMM_PICTURE_BUFFERS 3
#define XTRANSCEIVER_COMM_COMM_PICTURE_SIZE 0xc000
#define XTRANSCEIVER_COMM_COMM_VOICE_BUFFER_SIZE 0xc800
#define XTRANSCEIVER_COMM_COMM_VOICE_CHUNK_SIZE 0x800
#define XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE 64
// The most strokes in one command
#define XTRANSCEIVER_COMM_COMM_DRAW_SEND_MAX 8
// How long an invitation stands, in frames
#define XTRANSCEIVER_COMM_COMM_INVITE_FRAMES 1200
#define XTRANSCEIVER_COMM_COMM_JPEG_QUALITY 70

// The game's commands, from XTRANSCEIVER_COMM_COMM_COMMAND_BASE
#define XTRANSCEIVER_COMM_COMM_COMMAND_BASE 0x2000
enum {
    XTRANSCEIVER_COMM_COMM_COMMAND_PACKET = XTRANSCEIVER_COMM_COMM_COMMAND_BASE,
    XTRANSCEIVER_COMM_COMM_COMMAND_VOICE,
    XTRANSCEIVER_COMM_COMM_COMMAND_DRAW,
    XTRANSCEIVER_COMM_COMM_COMMAND_INFO,
    XTRANSCEIVER_COMM_COMM_COMMAND_GAME_COMMAND,
    XTRANSCEIVER_COMM_COMM_COMMAND_GAME_PACKET,
    XTRANSCEIVER_COMM_COMM_COMMAND_GAME_DATA,
    XTRANSCEIVER_COMM_COMM_COMMAND_END,
};

#define XTRANSCEIVER_COMM_COMM_SEND_ALL 0xff

// The steps of the connection
enum {
    XTRANSCEIVER_COMM_NET_IDLE,
    XTRANSCEIVER_COMM_NET_INIT,
    XTRANSCEIVER_COMM_NET_WAIT_INIT,
    XTRANSCEIVER_COMM_NET_WAIT_CONNECT,
    XTRANSCEIVER_COMM_NET_WAIT_NEGOTIATION,
    XTRANSCEIVER_COMM_NET_ADD_COMMANDS,
    XTRANSCEIVER_COMM_NET_WAIT_SYNC,
    XTRANSCEIVER_COMM_NET_CONNECTED,
    XTRANSCEIVER_COMM_NET_EXIT,
    XTRANSCEIVER_COMM_NET_SEND_END_SYNC,
    XTRANSCEIVER_COMM_NET_WAIT_END_SYNC,
    XTRANSCEIVER_COMM_NET_WAIT_EXIT,
    XTRANSCEIVER_COMM_NET_DONE,
};

// The steps of receiving a member's picture
enum {
    XTRANSCEIVER_COMM_PICTURE_NONE,
    XTRANSCEIVER_COMM_PICTURE_SEND_READY,
    XTRANSCEIVER_COMM_PICTURE_WAIT_START,
    XTRANSCEIVER_COMM_PICTURE_WAIT_END,
    XTRANSCEIVER_COMM_PICTURE_DONE,
};

typedef struct {
    BOOL active;
    BOOL infoReceived;
    BOOL infoApplied;
    BOOL isSelf;
    BOOL wantsToTalk;
    u8 pictureBuffer;
    int pictureState;
    XtransceiverCommCommMemberInfo info;
} XtransceiverCommCommMember;

typedef struct {
    u32 value;
    u8 type;
} XtransceiverCommCommPacket;

// What a scan finds: the rest is not used
typedef struct {
    u8 unk0[10];
    u8 mac[6];
} XtransceiverCommCommScanInfo;

struct XtransceiverCommComm {
    u32 state;
    u8 memberCount;
    int netState;
    XtransceiverCommCommBeacon beacon;
    XtransceiverCommCommMemberInfo selfInfo;
    XtransceiverCommCommMember members[XTRANSCEIVER_COMM_COMM_MEMBERS];
    void *pictureBuffers[XTRANSCEIVER_COMM_COMM_PICTURE_BUFFERS];
    u8 pictureBufferMask;
    int connectType;
    int nextConnectType;
    u8 parentMac[6];
    // The members to send the own picture to, and those ready for it
    u8 photoTargetMask;
    u8 photoReadyMask;
    BOOL photoSending;
    void *jpegWork;
    void *photoRaw;
    void *photoJpeg;
    BOOL voiceBusy;
    BOOL voiceReady;
    u16 voiceSize;
    u32 voiceSpeed;
    XtransceiverCommVoicePacket *voicePacket;
    s16 *voiceBuffer;
    u8 drawWriteIndex;
    u8 drawReadIndex;
    DrawCommand drawQueue[XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE];
    u8 talker;
    u16 gameCommand;
    XtransceiverCommGamePacket gamePacket;
    XtransceiverCommGameData gameData;
    BOOL sendGameCommand;
    BOOL sendGamePacket;
    BOOL sendGameData;
    // The character of each member in the minigames, which the host shuffles and sends with
    // XTRANSCEIVER_COMM_PACKET_GAME_STARTING
    u8 gameCharacters[4];
    BOOL talkRequestsChanged;
    BOOL sendInfo;
    BOOL sendZoom;
    BOOL zoom;
    // Whether the strokes and the voice may be sent, which the others allow with XTRANSCEIVER_COMM_PACKET_ALLOW_DRAW
    // and XTRANSCEIVER_COMM_PACKET_ALLOW_VOICE. Both start TRUE, nothing clears them and nothing asks for the packets
    // to be sent
    BOOL canSendDraw;
    BOOL sendAllowDraw;
    BOOL canSendVoice;
    BOOL sendAllowVoice;
    u16 inviteTimer;
    BOOL sendTalker;
    u8 nextTalker;
    CommXtransceiverWork *sys;
};

static void XtransceiverCommComm_InitNet(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void *XtransceiverCommComm_GetBeaconData(void *work);
static int XtransceiverCommComm_GetBeaconSize(void *work);
static BOOL XtransceiverCommComm_CheckBeacon(u32 gameId, u32 value);
static BOOL XtransceiverCommComm_FilterInvited(const void *data, void *work);
static BOOL XtransceiverCommComm_FilterCall(const void *data, void *work);
static BOOL XtransceiverCommComm_FilterNone(const void *data, void *work);
static void XtransceiverCommComm_UpdateTalk(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_SetScanTime(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_UpdateMembers(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_ClearMember(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                             XtransceiverCommCommMember *member);
static void XtransceiverCommComm_UpdateMember(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                              XtransceiverCommCommMember *member, u8 netId);
static BOOL XtransceiverCommComm_IsMemberTalking(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                                 XtransceiverCommCommMember *member, u8 netId);
static void XtransceiverCommComm_RecvPacket(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *XtransceiverCommComm_GetVoiceBuffer(int netId, void *work, int size);
static void XtransceiverCommComm_RecvVoice(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL XtransceiverCommComm_SendDraw(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_RecvDraw(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL XtransceiverCommComm_SendInfo(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_RecvInfo(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *XtransceiverCommComm_GetInfoBuffer(int netId, void *work, int size);
static void XtransceiverCommComm_UpdateGame(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static BOOL XtransceiverCommComm_SendGameCommand(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_RecvGameCommand(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL XtransceiverCommComm_SendGamePacket(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_RecvGamePacket(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL XtransceiverCommComm_SendGameData(CommXtransceiverWork *sys, XtransceiverCommComm *comm);
static void XtransceiverCommComm_RecvGameData(int netId, int size, const void *data, void *work, NetHandle *handle);

static const NetCommand sXtransceiverCommCommCommands[] = {
    { XtransceiverCommComm_RecvPacket, NULL },
    { XtransceiverCommComm_RecvVoice, XtransceiverCommComm_GetVoiceBuffer },
    { XtransceiverCommComm_RecvDraw, NULL },
    { XtransceiverCommComm_RecvInfo, XtransceiverCommComm_GetInfoBuffer },
    { XtransceiverCommComm_RecvGameCommand, NULL },
    { XtransceiverCommComm_RecvGamePacket, NULL },
    { XtransceiverCommComm_RecvGameData, NULL },
};

static const GFLNetInitData sXtransceiverCommCommNetInitData = {
    sXtransceiverCommCommCommands,
    NELEMS(sXtransceiverCommCommCommands),
    NULL,
    NULL,
    NULL,
    NULL,
    XtransceiverCommComm_GetBeaconData,
    XtransceiverCommComm_GetBeaconSize,
    XtransceiverCommComm_CheckBeacon,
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
    0xd,
    0xf0,
    0,
    XTRANSCEIVER_COMM_COMM_MEMBERS,
    0x6e,
    0x10,
    1,
    0,
    GFL_NET_TYPE_WIRELESS,
    1,
    XTRANSCEIVER_COMM_COMM_COMMAND_BASE >> 8,
    { 0x2c, 1, 0, 0 },
    0,
    0,
};

XtransceiverCommComm *XtransceiverCommComm_Create(CommXtransceiverWork *sys, HeapID heapId) {
    u8 i, j;
    XtransceiverCommComm *comm = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommComm), TRUE, "ctvt_comm.c", 307);

    comm->sys = sys;
    comm->netState = XTRANSCEIVER_COMM_NET_IDLE;
    comm->memberCount = 1;
    comm->photoReadyMask = 0;
    comm->connectType = 0;
    comm->nextConnectType = 0;
    comm->inviteTimer = 0;
    for (i = 0; i < XTRANSCEIVER_COMM_COMM_MEMBERS; i++) {
        XtransceiverCommComm_ClearMember(sys, comm, &comm->members[i]);
    }
    for (i = 0; i < XTRANSCEIVER_COMM_COMM_PICTURE_BUFFERS; i++) {
        if (!CommXtransceiver_IsLaunchModeCall(sys) || i == 0) {
            comm->pictureBuffers[i] =
                allocConfigDSSoftwareFeature(heapId, XTRANSCEIVER_COMM_COMM_PICTURE_SIZE, "ctvt_comm.c", 326);
        }
    }
    comm->jpegWork = allocConfigDSSoftwareFeature(
        heapId, SSP_GetJpegEncoderBufferSize(128, 192, SSP_JPEG_OUTPUT_YUV444, SSP_JPEG_RGB555), "ctvt_comm.c", 331);
    comm->photoRaw = allocConfigDSSoftwareFeature(heapId, XTRANSCEIVER_COMM_COMM_PICTURE_SIZE, "ctvt_comm.c", 333);
    comm->photoJpeg = allocConfigDSSoftwareFeature(heapId, XTRANSCEIVER_COMM_COMM_PICTURE_SIZE, "ctvt_comm.c", 334);
    comm->pictureBufferMask = 0;
    comm->photoTargetMask = 0;
    comm->photoSending = FALSE;
    comm->voiceBusy = FALSE;
    comm->voiceReady = FALSE;
    comm->voicePacket = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommVoicePacket), TRUE, "ctvt_comm.c", 341);
    comm->voiceBuffer = GFL_HeapAllocate(heapId, XTRANSCEIVER_COMM_COMM_VOICE_BUFFER_SIZE, TRUE, "ctvt_comm.c", 342);
    comm->drawWriteIndex = 0;
    comm->drawReadIndex = 0;
    comm->talker = XTRANSCEIVER_COMM_COMM_NONE;
    comm->talkRequestsChanged = FALSE;
    comm->sendInfo = FALSE;
    comm->sendZoom = FALSE;
    comm->zoom = FALSE;
    comm->sendTalker = FALSE;
    comm->canSendDraw = TRUE;
    comm->sendAllowDraw = FALSE;
    comm->canSendVoice = TRUE;
    comm->sendAllowVoice = FALSE;
    comm->nextTalker = XTRANSCEIVER_COMM_COMM_NONE;
    comm->sendGameCommand = FALSE;
    comm->sendGamePacket = FALSE;
    comm->sendGameData = FALSE;

    PlayerInfo_Copy(GetGameDataPlayerInfo(CommXtransceiver_GetParam(sys)->gameData), &comm->beacon.player);
    comm->beacon.memberCount = 1;
    for (i = 0; i < 3; i++) {
        for (j = 0; j < 6; j++) {
            comm->beacon.inviteMacs[i][j] = 0xff;
        }
    }
    comm->beacon.cameraEnabled = CommXtransceiver_IsCameraEnabled();
    comm->beacon.inviteOnly = FALSE;
    PlayerInfo_Copy(GetGameDataPlayerInfo(CommXtransceiver_GetParam(sys)->gameData),
                    (PlayerInfo *)comm->selfInfo.playerInfo);
    comm->selfInfo.cameraEnabled = CommXtransceiver_IsCameraEnabled();
    comm->selfInfo.canExchangePhotos = canPlayerExchangePhotos();
    comm->state = 1;
    NetLdata_Init(heapId, FALSE);
    return comm;
}

void XtransceiverCommComm_Delete(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    u8 i;

    GFL_HeapFree(comm->voiceBuffer);
    GFL_HeapFree(comm->voicePacket);
    GFL_NetFreeAligned32(comm->photoRaw);
    GFL_NetFreeAligned32(comm->photoJpeg);
    GFL_NetFreeAligned32(comm->jpegWork);
    for (i = 0; i < XTRANSCEIVER_COMM_COMM_PICTURE_BUFFERS; i++) {
        if (!CommXtransceiver_IsLaunchModeCall(sys) || i == 0) {
            GFL_NetFreeAligned32(comm->pictureBuffers[i]);
        }
    }
    GFL_HeapFree(comm);
}

void XtransceiverCommComm_Update(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    u8 i, j;

    CommXtransceiver_GetHeapId(sys);
    switch (comm->netState) {
    case XTRANSCEIVER_COMM_NET_IDLE:
        if (comm->nextConnectType != 0) {
            if (comm->nextConnectType == XTRANSCEIVER_COMM_CONNECT_EXISTING) {
                GFL_NetSetMPSendEnabled(FALSE);
                comm->netState = XTRANSCEIVER_COMM_NET_ADD_COMMANDS;
                comm->connectType = comm->nextConnectType;
            } else {
                comm->netState = XTRANSCEIVER_COMM_NET_INIT;
            }
        }
        break;
    case XTRANSCEIVER_COMM_NET_INIT:
        XtransceiverCommComm_InitNet(sys, comm);
        comm->netState = XTRANSCEIVER_COMM_NET_WAIT_INIT;
        break;
    case XTRANSCEIVER_COMM_NET_WAIT_INIT:
        if (GFL_NetIsInitialized() == TRUE) {
            switch (comm->nextConnectType) {
            case XTRANSCEIVER_COMM_CONNECT_PARENT:
                GFL_NetStartScan();
                comm->netState = XTRANSCEIVER_COMM_NET_CONNECTED;
                break;
            case XTRANSCEIVER_COMM_CONNECT_SCAN:
                GFL_NetStartServer();
                WH_SetScanFilter(XtransceiverCommComm_FilterInvited);
                comm->netState = XTRANSCEIVER_COMM_NET_WAIT_CONNECT;
                break;
            case XTRANSCEIVER_COMM_CONNECT_MAC:
                if (comm->connectType == XTRANSCEIVER_COMM_CONNECT_PARENT) {
                    XtransceiverCommComm_ClearMember(sys, comm, &comm->members[0]);
                }
                GFL_NetStartAsParent(comm->parentMac);
                comm->netState = XTRANSCEIVER_COMM_NET_WAIT_CONNECT;
                break;
            }
            comm->connectType = comm->nextConnectType;
        }
        break;
    case XTRANSCEIVER_COMM_NET_WAIT_CONNECT:
        if (NetHandle_SendNegotiation() == TRUE) {
            comm->netState = XTRANSCEIVER_COMM_NET_WAIT_NEGOTIATION;
        }
        if (comm->connectType != comm->nextConnectType) {
            comm->netState = XTRANSCEIVER_COMM_NET_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_NET_WAIT_NEGOTIATION:
        if (NetHandle_IsNegotiated(NetHandle_GetOwn()) == TRUE) {
            comm->netState = XTRANSCEIVER_COMM_NET_CONNECTED;
        }
        if (comm->connectType != comm->nextConnectType) {
            comm->netState = XTRANSCEIVER_COMM_NET_EXIT;
        }
        break;
    case XTRANSCEIVER_COMM_NET_ADD_COMMANDS: {
        NetHandle *handle = NetHandle_GetOwn();

        NetCommand_AddTable(XTRANSCEIVER_COMM_COMM_COMMAND_BASE, sXtransceiverCommCommCommands,
                            NELEMS(sXtransceiverCommCommCommands), comm);
        NetHandle_SendTimingPair(handle, 8, 32);
        comm->netState = XTRANSCEIVER_COMM_NET_WAIT_SYNC;
        break;
    }
    case XTRANSCEIVER_COMM_NET_WAIT_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 8, 32) == TRUE) {
            comm->netState = XTRANSCEIVER_COMM_NET_CONNECTED;
        }
        break;
    case XTRANSCEIVER_COMM_NET_CONNECTED:
        if (CommXtransceiver_GetMode(sys) == COMM_XTRANSCEIVER_MODE_GAME) {
            XtransceiverCommComm_UpdateGame(sys, comm);
        } else {
            XtransceiverCommComm_UpdateTalk(sys, comm);
        }
        if (comm->connectType != comm->nextConnectType) {
            comm->netState = XTRANSCEIVER_COMM_NET_EXIT;
        }
        if (comm->connectType == XTRANSCEIVER_COMM_CONNECT_PARENT) {
            XtransceiverCommComm_SetScanTime(sys, comm);
        }
        break;
    case XTRANSCEIVER_COMM_NET_EXIT:
        GFL_NetExit(NULL);
        comm->netState = XTRANSCEIVER_COMM_NET_WAIT_EXIT;
        break;
    case XTRANSCEIVER_COMM_NET_WAIT_EXIT:
        if (GFL_NetIsEnded() == TRUE) {
            if (comm->nextConnectType == XTRANSCEIVER_COMM_CONNECT_DISCONNECT) {
                comm->netState = XTRANSCEIVER_COMM_NET_DONE;
            } else {
                comm->netState = XTRANSCEIVER_COMM_NET_INIT;
            }
        }
        break;
    case XTRANSCEIVER_COMM_NET_SEND_END_SYNC:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 9, 32);
        comm->netState = XTRANSCEIVER_COMM_NET_WAIT_END_SYNC;
        break;
    case XTRANSCEIVER_COMM_NET_WAIT_END_SYNC:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 9, 32) == TRUE) {
            NetCommand_RemoveTable(XTRANSCEIVER_COMM_COMM_COMMAND_BASE);
            comm->netState = XTRANSCEIVER_COMM_NET_DONE;
        }
        if (GFL_NetErrorCheck()) {
            NetCommand_RemoveTable(XTRANSCEIVER_COMM_COMM_COMMAND_BASE);
            comm->netState = XTRANSCEIVER_COMM_NET_DONE;
        }
        break;
    }

    if (comm->inviteTimer != 0) {
        comm->inviteTimer--;
        if (comm->inviteTimer == 0) {
            for (i = 0; i < 3; i++) {
                for (j = 0; j < 6; j++) {
                    comm->beacon.inviteMacs[i][j] = 0xff;
                }
            }
            comm->beacon.inviteOnly = FALSE;
        }
    }
}

static void XtransceiverCommComm_InitNet(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    GFLNetInitData init = sXtransceiverCommCommNetInitData;

    CommXtransceiver_GetHeapId(sys);
    GFL_NetInit(&init, NULL, comm);
    GFL_NetSetDisconnectError(FALSE);
}

void XtransceiverCommComm_Disconnect(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    if (comm->memberCount <= 1) {
        if (comm->connectType == XTRANSCEIVER_COMM_CONNECT_EXISTING) {
            comm->netState = XTRANSCEIVER_COMM_NET_DONE;
            NetCommand_RemoveTable(XTRANSCEIVER_COMM_COMM_COMMAND_BASE);
        } else {
            GFL_NetExit(NULL);
            comm->netState = XTRANSCEIVER_COMM_NET_WAIT_EXIT;
        }
    } else if (comm->connectType == XTRANSCEIVER_COMM_CONNECT_EXISTING) {
        comm->netState = XTRANSCEIVER_COMM_NET_SEND_END_SYNC;
    } else {
        comm->netState = XTRANSCEIVER_COMM_NET_EXIT;
    }
    comm->nextConnectType = XTRANSCEIVER_COMM_CONNECT_DISCONNECT;
}

BOOL XtransceiverCommComm_IsDone(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    if (comm->netState == XTRANSCEIVER_COMM_NET_DONE) {
        return TRUE;
    }
    return FALSE;
}

void XtransceiverCommComm_SetNextConnectType(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int type) {
    comm->nextConnectType = type;
}

int XtransceiverCommComm_GetConnectType(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return comm->connectType;
}

void XtransceiverCommComm_SetParentMac(CommXtransceiverWork *sys, XtransceiverCommComm *comm, const u8 *mac) {
    u8 i;

    for (i = 0; i < 6; i++) {
        comm->parentMac[i] = mac[i];
    }
}

BOOL XtransceiverCommComm_IsConnected(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    if (comm->netState == XTRANSCEIVER_COMM_NET_CONNECTED) {
        return TRUE;
    }
    return FALSE;
}

static void *XtransceiverCommComm_GetBeaconData(void *work) {
    XtransceiverCommComm *comm = work;

    return &comm->beacon;
}

static int XtransceiverCommComm_GetBeaconSize(void *work) {
    return sizeof(XtransceiverCommCommBeacon);
}

static BOOL XtransceiverCommComm_CheckBeacon(u32 gameId, u32 value) {
    if (value == 0x20 || value == 3) {
        return TRUE;
    }
    return FALSE;
}

static BOOL XtransceiverCommComm_FilterInvited(const void *data, void *work) {
    const XtransceiverCommCommScanInfo *info = data;
    XtransceiverCommComm *comm = work;

    if (comm->beacon.inviteOnly == FALSE) {
        return TRUE;
    }
    return XtransceiverCommComm_IsInvited(&comm->beacon, info->mac);
}

static BOOL XtransceiverCommComm_FilterCall(const void *data, void *work) {
    const XtransceiverCommCommScanInfo *info = data;
    XtransceiverCommComm *comm = work;
    BOOL invited;

    if (XtransceiverCommCall_IsBlackWhite(comm->sys, CommXtransceiver_GetCall(comm->sys), info->mac)) {
        return FALSE;
    }
    invited = XtransceiverCommComm_IsInvited(&comm->beacon, info->mac);
    if (invited == TRUE) {
        XtransceiverCommTalk_AddNewMember(CommXtransceiver_GetTalk(comm->sys));
    }
    return invited;
}

static BOOL XtransceiverCommComm_FilterNone(const void *data, void *work) {
    return FALSE;
}

static void XtransceiverCommComm_UpdateTalk(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    u8 i;
    XtransceiverCommTalk *talk;
    BOOL alone;
    BOOL wasNotAlone;

    if (comm->connectType == XTRANSCEIVER_COMM_CONNECT_PARENT) {
        if (comm->members[0].active == FALSE) {
            XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

            comm->members[0].active = TRUE;
            comm->members[0].infoReceived = TRUE;
            comm->members[0].infoApplied = TRUE;
            comm->members[0].isSelf = TRUE;
            comm->members[0].wantsToTalk = FALSE;
            comm->members[0].pictureBuffer = XTRANSCEIVER_COMM_COMM_NONE;
            comm->members[0].pictureState = XTRANSCEIVER_COMM_PICTURE_NONE;
            comm->members[0].info = comm->selfInfo;
            comm->beacon.memberCount = 1;
            comm->memberCount = 1;
            XtransceiverCommCamera_Redraw(sys, camera, FALSE, FALSE);
        }
    } else {
        u8 count = GFL_NetGetNegotiatedCount();

        if (comm->memberCount != count) {
            XtransceiverCommComm_UpdateMembers(sys, comm);
            CommXtransceiver_ClearNameWindows(sys);
            if (comm->memberCount < count && selfNetId == 0) {
                comm->sendZoom = TRUE;
                comm->zoom = CommXtransceiver_IsZoomed(sys);
            }
            comm->sendInfo = TRUE;
            comm->memberCount = count;
            comm->beacon.memberCount = count;
        }
    }

    for (i = 0; i < XTRANSCEIVER_COMM_COMM_MEMBERS; i++) {
        XtransceiverCommComm_UpdateMember(sys, comm, &comm->members[i], i);
    }

    talk = CommXtransceiver_GetTalk(sys);
    alone = TRUE;
    wasNotAlone = XtransceiverCommTalk_IsNotAlone(talk);
    for (i = 0; i < XTRANSCEIVER_COMM_COMM_MEMBERS; i++) {
        if (XtransceiverCommComm_IsMemberTalking(sys, comm, &comm->members[i], i)) {
            alone = FALSE;
        }
    }
    if (alone == FALSE) {
        XtransceiverCommTalk_SetNotAlone(talk, TRUE);
    } else {
        XtransceiverCommTalk_SetNotAlone(talk, FALSE);
    }
    // alone is the opposite of notAlone, so equal values mean the state changed
    if (alone == wasNotAlone && selfNetId == 0) {
        XtransceiverCommTalk_SetNotAloneChanged(CommXtransceiver_GetTalk(sys), TRUE);
    }

    if (comm->memberCount > 1) {
        if (comm->photoSending == TRUE) {
            if (NetLdata_IsSendDone() == TRUE) {
                comm->photoSending = FALSE;
            }
        } else if (comm->photoTargetMask == (comm->photoTargetMask & comm->photoReadyMask) &&
                   comm->photoTargetMask != 0 && CommXtransceiver_IsPictureLocked(sys) == FALSE) {
            CommXtransceiver_SetPictureLocked(sys, TRUE);
            if (CommXtransceiver_IsEnding(sys) == FALSE) {
                XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);
                void *picture = XtransceiverCommCamera_GetOwnPicture(sys, camera);
                u32 size = XtransceiverCommCamera_GetPictureSize(sys, camera);
                u32 jpegSize;
                u16 width;

                MIi_CpuCopy32(picture, comm->photoRaw, size);
                width = XtransceiverCommCamera_GetWidth(sys, camera);
                jpegSize =
                    SSP_StartJpegEncoder(comm->photoRaw, comm->photoJpeg, size, comm->jpegWork, width,
                                         XtransceiverCommCamera_GetHeight(sys, camera),
                                         XTRANSCEIVER_COMM_COMM_JPEG_QUALITY, SSP_JPEG_OUTPUT_YUV444, SSP_JPEG_RGB555);
                if (jpegSize != 0) {
                    NetLdata_StartSend(comm->photoJpeg, jpegSize, comm->photoTargetMask, FALSE);
                    comm->photoReadyMask = 0;
                    comm->photoSending = TRUE;
                }
            }
            CommXtransceiver_SetPictureLocked(sys, FALSE);
        }

        if (comm->drawWriteIndex != comm->drawReadIndex && comm->canSendDraw == TRUE) {
            XtransceiverCommComm_SendDraw(sys, comm);
        }
        if (comm->sendAllowDraw == TRUE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_ALLOW_DRAW, 0) == TRUE) {
            comm->sendAllowDraw = FALSE;
        }
        if (comm->sendAllowVoice == TRUE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_ALLOW_VOICE, 0) == TRUE) {
            comm->sendAllowVoice = FALSE;
        }
        if (comm->sendInfo == TRUE && XtransceiverCommComm_SendInfo(sys, comm) == TRUE) {
            comm->sendInfo = FALSE;
        }
    }

    if (selfNetId == 0) {
        if (comm->sendZoom == TRUE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_ZOOM, comm->zoom) == TRUE) {
            comm->sendZoom = FALSE;
        }
        if (comm->talkRequestsChanged == TRUE) {
            BOOL found = FALSE;
            u8 netId;

            for (netId = 0; netId < XTRANSCEIVER_COMM_COMM_MEMBERS; netId++) {
                if (comm->members[netId].wantsToTalk == TRUE) {
                    if (comm->nextTalker == XTRANSCEIVER_COMM_COMM_NONE) {
                        comm->nextTalker = netId;
                    }
                    found = TRUE;
                    comm->members[netId].wantsToTalk = FALSE;
                }
            }
            if (!found) {
                comm->nextTalker = XTRANSCEIVER_COMM_COMM_NONE;
            }
            if (comm->nextTalker != comm->talker) {
                comm->sendTalker = TRUE;
            }
            comm->talkRequestsChanged = FALSE;
        }
        if (comm->nextTalker != XTRANSCEIVER_COMM_COMM_NONE && comm->members[comm->nextTalker].active == FALSE) {
            comm->nextTalker = XTRANSCEIVER_COMM_COMM_NONE;
            comm->sendTalker = TRUE;
            comm->talkRequestsChanged = FALSE;
        }
        if (comm->sendTalker == TRUE &&
            XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_TALKER, comm->nextTalker) == TRUE) {
            comm->sendTalker = FALSE;
        }
    }
}

static void XtransceiverCommComm_SetScanTime(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    WH_SetScanTime(5);
}

static void XtransceiverCommComm_UpdateMembers(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    u8 count = 0;
    BOOL changed = FALSE;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    u8 netId;
    u8 i;

    for (netId = 0; netId < XTRANSCEIVER_COMM_COMM_MEMBERS; netId++) {
        if (GFL_NetIsNegotiated(netId) == TRUE) {
            if (comm->members[netId].active == FALSE) {
                XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

                comm->members[netId].active = TRUE;
                if (netId == selfNetId) {
                    comm->members[netId].isSelf = TRUE;
                } else {
                    for (i = 0; i < XTRANSCEIVER_COMM_COMM_PICTURE_BUFFERS; i++) {
                        u32 bit = 1 << i;

                        if (!(comm->pictureBufferMask & bit)) {
                            NetLdata_SetRecvBuffer(XTRANSCEIVER_COMM_COMM_PICTURE_SIZE, netId, heapId,
                                                   comm->pictureBuffers[i]);
                            comm->pictureBufferMask |= bit;
                            comm->members[netId].pictureBuffer = i;
                            break;
                        }
                    }
                    comm->photoTargetMask |= 1 << netId;
                    comm->members[netId].pictureState = XTRANSCEIVER_COMM_PICTURE_SEND_READY;
                    XtransceiverCommTalk_ClearNewMembers(CommXtransceiver_GetTalk(sys));
                }
                XtransceiverCommCamera_MarkWindow(sys, camera, netId);
                changed = TRUE;
            }
            count++;
        } else if (comm->members[netId].active == TRUE) {
            comm->members[netId].active = FALSE;
            if (comm->members[netId].isSelf == FALSE) {
                NetLdata_FreeRecvBuffer(netId);
                comm->pictureBufferMask -= 1 << comm->members[netId].pictureBuffer;
            }
            if (comm->talker == netId) {
                comm->voiceBusy = FALSE;
            }
            changed = TRUE;
            comm->photoTargetMask -= changed << netId;
            XtransceiverCommComm_ClearMember(sys, comm, &comm->members[netId]);
        }
    }
    if (changed == TRUE) {
        CommXtransceiver_SetMemberCount(sys, count);
        CommXtransceiver_SetSelfIndex(sys, selfNetId);
    }
    XtransceiverCommCamera_Redraw(sys, CommXtransceiver_GetCamera(sys), FALSE, TRUE);
}

BOOL XtransceiverCommComm_IsInvited(const XtransceiverCommCommBeacon *beacon, const u8 *mac) {
    u8 i, j;

    for (i = 0; i < 3; i++) {
        BOOL same = TRUE;

        for (j = 0; j < 6; j++) {
            if (beacon->inviteMacs[i][j] != mac[j]) {
                same = FALSE;
                break;
            }
        }
        if (same == TRUE) {
            return TRUE;
        }
    }
    return FALSE;
}

static void XtransceiverCommComm_ClearMember(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                             XtransceiverCommCommMember *member) {
    member->isSelf = FALSE;
    member->active = FALSE;
    member->infoReceived = FALSE;
    member->infoApplied = FALSE;
    member->wantsToTalk = FALSE;
    member->pictureBuffer = XTRANSCEIVER_COMM_COMM_NONE;
    member->pictureState = XTRANSCEIVER_COMM_PICTURE_NONE;
    MI_CpuFill8(&member->info, 0, sizeof(XtransceiverCommCommMemberInfo));
}

static void XtransceiverCommComm_UpdateMember(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                              XtransceiverCommCommMember *member, u8 netId) {
    XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

    if (member->active == FALSE || member->isSelf == TRUE) {
        return;
    }
    if (member->infoApplied == FALSE && member->infoReceived == TRUE) {
        if (!CommXtransceiver_IsLaunchModeCall(sys)) {
            CommXtransceiver_SavePeerRecord(sys, &member->info);
        }
        member->infoApplied = TRUE;
    }
    switch (member->pictureState) {
    case XTRANSCEIVER_COMM_PICTURE_NONE:
        break;
    case XTRANSCEIVER_COMM_PICTURE_SEND_READY:
        if (XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_READY, 0) == TRUE) {
            member->pictureState = XTRANSCEIVER_COMM_PICTURE_WAIT_START;
        }
        break;
    case XTRANSCEIVER_COMM_PICTURE_WAIT_START:
        if (NetLdata_IsRecvDone(netId) == FALSE) {
            XtransceiverCommCamera_ClearDirty(sys, camera, netId);
            member->pictureState = XTRANSCEIVER_COMM_PICTURE_WAIT_END;
        }
        break;
    case XTRANSCEIVER_COMM_PICTURE_WAIT_END:
        if (NetLdata_IsRecvDone(netId) == TRUE) {
            void *picture = XtransceiverCommCamera_GetPicture(sys, camera, netId);
            s16 size[2];

            size[1] = XtransceiverCommCamera_GetWidth(sys, camera);
            size[0] = XtransceiverCommCamera_GetHeight(sys, camera);
            SSP_StartJpegDecoder(NetLdata_GetRecvBuffer(netId), NetLdata_GetRecvSize(netId), picture, &size[1],
                                 &size[0], 0);
            XtransceiverCommCamera_SetDirty(sys, camera, netId);
            member->pictureState = XTRANSCEIVER_COMM_PICTURE_SEND_READY;
        }
        break;
    case XTRANSCEIVER_COMM_PICTURE_DONE:
        break;
    }
}

// The caller passes the member's net ID too, which this does not use
static BOOL XtransceiverCommComm_IsMemberTalking(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                                 XtransceiverCommCommMember *member, u8 netId) {
    u8 version;

    CommXtransceiver_GetCamera(sys);
    if (member->active == FALSE) {
        return FALSE;
    }
    if (member->infoReceived == FALSE) {
        return FALSE;
    }
    if (member->isSelf == TRUE) {
        return FALSE;
    }
    version = PlayerInfo_GetVersion((PlayerInfo *)member->info.playerInfo);
    if (version == VERSION_WHITE2 || version == VERSION_BLACK2) {
        return FALSE;
    }
    return TRUE;
}

void XtransceiverCommComm_SendZoom(CommXtransceiverWork *sys, XtransceiverCommComm *comm, BOOL zoomed) {
    if (XtransceiverCommComm_SendPacket(sys, comm, XTRANSCEIVER_COMM_PACKET_ZOOM, zoomed) == FALSE) {
        comm->sendZoom = TRUE;
        comm->zoom = zoomed;
    }
}

BOOL XtransceiverCommComm_SendPacket(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type, u32 value) {
    NetHandle *handle = NetHandle_GetOwn();
    XtransceiverCommCommPacket packet;

    packet.type = type;
    packet.value = value;
    return GFL_NetSendCommandToMachine(handle, XTRANSCEIVER_COMM_COMM_SEND_ALL, XTRANSCEIVER_COMM_COMM_COMMAND_PACKET,
                                       sizeof(XtransceiverCommCommPacket), &packet, TRUE, FALSE, FALSE);
}

BOOL XtransceiverCommComm_SendPacketAll(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type, u32 value) {
    NetHandle *handle = NetHandle_GetOwn();
    XtransceiverCommCommPacket packet;

    packet.type = type;
    packet.value = value;
    return GFL_NetSendCommandToMachine(handle, XTRANSCEIVER_COMM_COMM_SEND_ALL, XTRANSCEIVER_COMM_COMM_COMMAND_PACKET,
                                       sizeof(XtransceiverCommCommPacket), &packet, TRUE, TRUE, FALSE);
}

BOOL XtransceiverCommComm_SendPacketData(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 type,
                                         const void *value) {
    NetHandle *handle = NetHandle_GetOwn();
    XtransceiverCommCommPacket packet;

    packet.type = type;
    MI_CpuCopy8(value, &packet.value, sizeof(packet.value));
    return GFL_NetSendCommandToMachine(handle, XTRANSCEIVER_COMM_COMM_SEND_ALL, XTRANSCEIVER_COMM_COMM_COMMAND_PACKET,
                                       sizeof(XtransceiverCommCommPacket), &packet, TRUE, FALSE, FALSE);
}

static void XtransceiverCommComm_RecvPacket(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    const XtransceiverCommCommPacket *packet = data;
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    switch (packet->type) {
    case XTRANSCEIVER_COMM_PACKET_READY:
        if (netId != selfNetId) {
            comm->photoReadyMask |= 1 << netId;
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_TALKER: {
        u32 talker = packet->value;

        comm->talker = talker;
        if (talker != XTRANSCEIVER_COMM_COMM_NONE) {
            CommXtransceiver_PlaceSlotMarker(comm->sys, talker);
        } else {
            XtransceiverCommMicrophone *mic = CommXtransceiver_GetMicrophone(comm->sys);

            CommXtransceiver_HideSlotMarker(comm->sys);
            XtransceiverCommMicrophone_StopPlaying(mic);
        }
        break;
    }
    case XTRANSCEIVER_COMM_PACKET_DRAW_INDEX:
        DrawSystem_SetWriteIndex(CommXtransceiver_GetDrawSystem(comm->sys), packet->value);
        CommXtransceiver_SetInputLocked(comm->sys, FALSE);
        break;
    case XTRANSCEIVER_COMM_PACKET_ZOOM: {
        XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(comm->sys);
        BOOL zoomed = packet->value;

        if (zoomed != CommXtransceiver_IsZoomed(comm->sys)) {
            CommXtransceiver_SetZoomed(comm->sys, zoomed);
            XtransceiverCommCamera_Redraw(comm->sys, camera, TRUE, FALSE);
        }
        break;
    }
    case XTRANSCEIVER_COMM_PACKET_ALLOW_DRAW:
        if (netId != selfNetId) {
            comm->canSendDraw = TRUE;
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_ALLOW_VOICE:
        if (netId != selfNetId) {
            comm->canSendVoice = TRUE;
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_REQUEST_TALK:
        if (selfNetId == 0) {
            comm->members[netId].wantsToTalk = TRUE;
            comm->talkRequestsChanged = TRUE;
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_PLAY_VOICE: {
        XtransceiverCommMicrophone *mic = CommXtransceiver_GetMicrophone(comm->sys);

        // The voice was decoded into voiceBuffer, but the packet buffer is what is played
        if (netId == selfNetId) {
            XtransceiverCommMicrophone_Play(mic, comm->voicePacket, comm->voiceSize, 0, comm->voiceSpeed);
        } else {
            XtransceiverCommMicrophone_Play(mic, comm->voicePacket, comm->voiceSize, 127, comm->voiceSpeed);
        }
        break;
    }
    case XTRANSCEIVER_COMM_PACKET_CANCEL_TALK:
        if (selfNetId == 0) {
            comm->members[netId].wantsToTalk = FALSE;
            comm->talkRequestsChanged = TRUE;
        }
        CommXtransceiver_HideSlotMarker(comm->sys);
        break;
    case XTRANSCEIVER_COMM_PACKET_TALK_DONE:
        if (netId == comm->talker) {
            comm->talkRequestsChanged = TRUE;
        }
        CommXtransceiver_HideSlotMarker(comm->sys);
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_INVITE:
        if (selfNetId != 0) {
            XtransceiverCommTalk *talk = CommXtransceiver_GetTalk(comm->sys);

            XtransceiverCommGame_SetType(CommXtransceiver_GetGame(comm->sys), packet->value);
            XtransceiverCommTalk_SetGameInvited(talk, TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_JOIN:
        if (selfNetId == 0) {
            XtransceiverCommTalk_SetJoined(CommXtransceiver_GetTalk(comm->sys), netId);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_CANCEL_REQUEST:
        if (selfNetId == 0) {
            XtransceiverCommTalk_SetGameCancelRequested(CommXtransceiver_GetTalk(comm->sys), TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_STARTING:
        if (selfNetId != 0) {
            XtransceiverCommTalk_SetGameStarting(CommXtransceiver_GetTalk(comm->sys), TRUE);
        }
        if (netId == 0) {
            MI_CpuCopy8(packet, comm->gameCharacters, sizeof(comm->gameCharacters));
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_CANCEL:
        if (selfNetId != 0) {
            XtransceiverCommTalk_SetGameCancelled(CommXtransceiver_GetTalk(comm->sys), TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_READY:
        if (selfNetId == 0) {
            XtransceiverCommTalk_SetReady(CommXtransceiver_GetTalk(comm->sys), netId);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_GAME_START:
        if (selfNetId != 0) {
            XtransceiverCommTalk_SetGameStart(CommXtransceiver_GetTalk(comm->sys), TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_PACKET_EXIT:
        CommXtransceiver_SetEndRequested(comm->sys, TRUE);
        break;
    }
}

BOOL XtransceiverCommComm_SendVoice(CommXtransceiverWork *sys, XtransceiverCommComm *comm,
                                    XtransceiverCommVoicePacket *packet) {
    BOOL sent =
        GFL_NetSendCommandToMachine(NetHandle_GetOwn(), XTRANSCEIVER_COMM_COMM_SEND_ALL,
                                    XTRANSCEIVER_COMM_COMM_COMMAND_VOICE, packet->size + 8, packet, TRUE, FALSE, TRUE);

    if (sent) {
        comm->voiceBusy = TRUE;
    }
    return sent;
}

static void *XtransceiverCommComm_GetVoiceBuffer(int netId, void *work, int size) {
    XtransceiverCommComm *comm = work;

    comm->voiceBusy = TRUE;
    MIi_CpuClear32(0, comm->voicePacket, sizeof(XtransceiverCommVoicePacket));
    return comm->voicePacket;
}

static void XtransceiverCommComm_RecvVoice(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    XtransceiverCommMicrophone *mic = CommXtransceiver_GetMicrophone(comm->sys);
    XtransceiverCommVoicePacket *packet = comm->voicePacket;
    s8 *voice = packet->data;

    GFL_NetGetHandleNetId(NetHandle_GetOwn());
    if (packet->chunk == 0) {
        Adpcm_ResetDecoder();
        MIi_CpuClear32(0, comm->voiceBuffer, XTRANSCEIVER_COMM_COMM_VOICE_BUFFER_SIZE);
    }
    XtransceiverCommMicrophone_Decode(
        mic, voice, (s16 *)((u8 *)comm->voiceBuffer + packet->chunk * XTRANSCEIVER_COMM_COMM_VOICE_CHUNK_SIZE),
        packet->size);
    if (packet->isLast == TRUE) {
        // The playback speeds, 1.0 at 0x8000
        u16 speeds[] = { 0x4000, 0x5000, 0x6000, 0x7000, 0x8000, 0x9000, 0xa000, 0xb000, 0xc000 };

        comm->voiceSpeed = speeds[packet->speed];
        comm->voiceReady = TRUE;
        comm->voiceSize = packet->playSize;
    }
    comm->voiceBusy = FALSE;
}

static BOOL XtransceiverCommComm_SendDraw(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    NetHandle *handle = NetHandle_GetOwn();
    u8 count;
    BOOL sent;

    if (comm->drawReadIndex > comm->drawWriteIndex) {
        count = XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE - comm->drawReadIndex;
    } else {
        count = comm->drawWriteIndex - comm->drawReadIndex;
    }
    if (count > XTRANSCEIVER_COMM_COMM_DRAW_SEND_MAX) {
        count = XTRANSCEIVER_COMM_COMM_DRAW_SEND_MAX;
    }
    if (count != 0) {
        sent = GFL_NetSendCommandToMachine(handle, XTRANSCEIVER_COMM_COMM_SEND_ALL, XTRANSCEIVER_COMM_COMM_COMMAND_DRAW,
                                           count * sizeof(DrawCommand), &comm->drawQueue[comm->drawReadIndex], TRUE,
                                           TRUE, FALSE);
        if (sent) {
            comm->drawReadIndex += count;
            if (comm->drawReadIndex >= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE) {
                comm->drawReadIndex -= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE;
            }
        }
        return sent;
    }
    return TRUE;
}

static void XtransceiverCommComm_RecvDraw(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    DrawSystem *drawSystem = CommXtransceiver_GetDrawSystem(comm->sys);
    u8 count = size / sizeof(DrawCommand);
    u8 i;

    GFL_NetGetHandleNetId(NetHandle_GetOwn());
    for (i = 0; i < count; i++) {
        DrawSystem_AddCommand(drawSystem, (const DrawCommand *)data + i);
    }
}

static BOOL XtransceiverCommComm_SendInfo(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    XtransceiverCommCommMemberInfo *info = XtransceiverCommComm_GetSelfInfo(sys, comm);

    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), XTRANSCEIVER_COMM_COMM_SEND_ALL,
                                       XTRANSCEIVER_COMM_COMM_COMMAND_INFO, sizeof(XtransceiverCommCommMemberInfo),
                                       info, TRUE, TRUE, TRUE);
}

static void XtransceiverCommComm_RecvInfo(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;

    if (comm->members[netId].infoReceived == FALSE) {
        comm->members[netId].infoReceived = TRUE;
        CommXtransceiver_ClearNameWindows(comm->sys);
    }
}

static void *XtransceiverCommComm_GetInfoBuffer(int netId, void *work, int size) {
    XtransceiverCommComm *comm = work;

    return XtransceiverCommComm_GetMemberInfo(comm->sys, comm, netId);
}

static void XtransceiverCommComm_UpdateGame(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    XtransceiverCommGame *game = CommXtransceiver_GetGame(sys);
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    BOOL packetSent = FALSE;

    u8 count = GFL_NetGetNegotiatedCount();

    if (comm->memberCount != count) {
        CommXtransceiver_SetErrorShown(sys);
        return;
    }
    if (selfNetId == 0 && XtransceiverCommGame_IsPlaying(game) == TRUE) {
        comm->gamePacket.frame = XtransceiverCommGame_GetHostFrame(game);
    }
    if (comm->memberCount > 1) {
        if (comm->sendGameCommand == TRUE && XtransceiverCommComm_SendGameCommand(sys, comm) == TRUE) {
            comm->sendGameCommand = FALSE;
        }
        if (comm->sendGamePacket == TRUE && XtransceiverCommComm_SendGamePacket(sys, comm) == TRUE) {
            comm->sendGamePacket = FALSE;
            packetSent = TRUE;
        }
        if (comm->sendGameData == TRUE && XtransceiverCommComm_SendGameData(sys, comm) == TRUE) {
            comm->sendGameData = FALSE;
        }
    }
    if (selfNetId == 0 && XtransceiverCommGame_IsPlaying(game) == TRUE && packetSent == FALSE) {
        comm->gamePacket.type = 2;
        XtransceiverCommComm_SendGamePacket(sys, comm);
    }
}

void XtransceiverCommComm_QueueGameCommand(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u16 command) {
    comm->sendGameCommand = TRUE;
    comm->gameCommand = command;
}

static BOOL XtransceiverCommComm_SendGameCommand(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), XTRANSCEIVER_COMM_COMM_SEND_ALL,
                                       XTRANSCEIVER_COMM_COMM_COMMAND_GAME_COMMAND, sizeof(comm->gameCommand),
                                       &comm->gameCommand, TRUE, FALSE, FALSE);
}

static void XtransceiverCommComm_RecvGameCommand(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    const u16 *command = data;
    XtransceiverCommGame *game = CommXtransceiver_GetGame(comm->sys);
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    switch (*command) {
    case XTRANSCEIVER_COMM_GAME_COMMAND_JOIN:
        if (selfNetId == 0) {
            XtransceiverCommGame_SetJoined(game, netId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_COMMAND_CHILD_QUIT:
        if (selfNetId == 0) {
            XtransceiverCommGame_SetChildQuit(game, TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_COMMAND_ALL_JOINED:
        if (selfNetId != 0) {
            XtransceiverCommGame_SetAllJoined(game, TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_COMMAND_HOST_QUIT:
        if (selfNetId != 0) {
            XtransceiverCommGame_SetHostQuit(game, TRUE);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_COMMAND_READY:
        if (selfNetId == 0) {
            XtransceiverCommGame_SetReady(game, netId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_COMMAND_REPLAY:
        if (selfNetId != 0) {
            XtransceiverCommGame_SetReplayStarted(game, TRUE);
        }
        break;
    }
}

void XtransceiverCommComm_QueueGamePacket(XtransceiverCommComm *comm, XtransceiverCommGamePacket packet, u8 type) {
    u8 i;

    comm->sendGamePacket = TRUE;
    if (type == XTRANSCEIVER_COMM_GAME_PACKET_GROW_BALLOONS && packet.frame == comm->gamePacket.frame) {
        packet.mask |= comm->gamePacket.mask;
    }
    if (type == XTRANSCEIVER_COMM_GAME_PACKET_HITS && packet.frame == comm->gamePacket.frame) {
        for (i = 0; i < 4; i++) {
            if (!(packet.mask & (1 << i))) {
                packet.values[i] = comm->gamePacket.values[i];
            }
        }
        packet.mask |= comm->gamePacket.mask;
    }
    comm->gamePacket = packet;
    comm->gamePacket.type = type;
}

static BOOL XtransceiverCommComm_SendGamePacket(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    BOOL sent = GFL_NetSendCommandToMachine(NetHandle_GetOwn(), XTRANSCEIVER_COMM_COMM_SEND_ALL,
                                            XTRANSCEIVER_COMM_COMM_COMMAND_GAME_PACKET,
                                            sizeof(XtransceiverCommGamePacket), &comm->gamePacket, TRUE, TRUE, FALSE);

    if (sent) {
        MI_CpuFill8(&comm->gamePacket, 0, sizeof(XtransceiverCommGamePacket));
    }
    return sent;
}

static void XtransceiverCommComm_RecvGamePacket(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    const XtransceiverCommGamePacket *packet = data;
    XtransceiverCommGame *game = CommXtransceiver_GetGame(comm->sys);
    u8 selfNetId = GFL_NetGetHandleNetId(NetHandle_GetOwn());

    if (CommXtransceiver_IsErrorShown(comm->sys) == TRUE) {
        return;
    }
    if (netId == 0 && XtransceiverCommGame_IsPlaying(game) == TRUE) {
        XtransceiverCommGame_SetFrame(game, packet->frame);
    }
    switch (packet->type) {
    case XTRANSCEIVER_COMM_GAME_PACKET_SPAWN_TARGET:
        XtransceiverCommGame_SpawnTarget(game, packet->target);
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_SEED:
        if (netId == 0) {
            XtransceiverCommGame_SetSeed(game, packet->value);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_TOUCH:
        if (selfNetId == 0 && XtransceiverCommGame_IsPlaying(game) == TRUE) {
            XtransceiverCommGame_CheckTouch(comm, game, packet, netId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_HITS:
        XtransceiverCommGame_ApplyHits(game, packet, packet->mask);
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_PUMP:
        if (selfNetId == 0) {
            XtransceiverCommGame_CountPump(comm, game, FALSE, netId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_PUMP_BIG:
        if (selfNetId == 0) {
            XtransceiverCommGame_CountPump(comm, game, TRUE, netId);
        }
        break;
    case XTRANSCEIVER_COMM_GAME_PACKET_GROW_BALLOONS:
        if (netId == 0 && XtransceiverCommGame_IsPlaying(game) == TRUE) {
            XtransceiverCommGame_PumpBalloons(game, packet->mask);
        }
        break;
    }
}

void XtransceiverCommComm_QueueGameData(XtransceiverCommComm *comm, XtransceiverCommGameData data) {
    comm->sendGameData = TRUE;
    comm->gameData = data;
}

void XtransceiverCommComm_ScanInvited(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    WH_SetScanFilter(XtransceiverCommComm_FilterCall);
}

void XtransceiverCommComm_ScanAll(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    WH_SetScanFilter(XtransceiverCommComm_FilterInvited);
}

void XtransceiverCommComm_ScanNone(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    WH_SetScanFilter(XtransceiverCommComm_FilterNone);
}

void XtransceiverCommComm_ResetSession(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    u8 i;

    for (i = 0; i < XTRANSCEIVER_COMM_COMM_MEMBERS; i++) {
        XtransceiverCommComm_ClearMember(sys, comm, &comm->members[i]);
    }
    comm->memberCount = 1;
    comm->pictureBufferMask = 0;
    comm->photoSending = FALSE;
    comm->voiceBusy = FALSE;
    comm->voiceReady = FALSE;
    comm->drawWriteIndex = 0;
    comm->drawReadIndex = 0;
    comm->talkRequestsChanged = FALSE;
    comm->sendInfo = FALSE;
    comm->sendZoom = FALSE;
    comm->zoom = FALSE;
    comm->sendTalker = FALSE;
    comm->canSendDraw = TRUE;
    comm->sendAllowDraw = FALSE;
    comm->canSendVoice = TRUE;
    comm->sendAllowVoice = FALSE;
    comm->nextTalker = XTRANSCEIVER_COMM_COMM_NONE;
    WH_SetScanFilter(XtransceiverCommComm_FilterInvited);
    XtransceiverCommComm_UpdateMembers(sys, comm);
}

static BOOL XtransceiverCommComm_SendGameData(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), XTRANSCEIVER_COMM_COMM_SEND_ALL,
                                       XTRANSCEIVER_COMM_COMM_COMMAND_GAME_DATA, sizeof(XtransceiverCommGameData),
                                       &comm->gameData, TRUE, TRUE, FALSE);
}

static void XtransceiverCommComm_RecvGameData(int netId, int size, const void *data, void *work, NetHandle *handle) {
    XtransceiverCommComm *comm = work;
    XtransceiverCommGame *game = CommXtransceiver_GetGame(comm->sys);

    GFL_NetGetHandleNetId(NetHandle_GetOwn());
    if (netId == 0) {
        XtransceiverCommGame_SetScores(game, data);
    }
}

void XtransceiverCommComm_StartSync(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int no) {
    NetHandle_SendTimingPair(NetHandle_GetOwn(), no, 32);
}

BOOL XtransceiverCommComm_IsSynced(CommXtransceiverWork *sys, XtransceiverCommComm *comm, int no) {
    return NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), no, 32);
}

u8 XtransceiverCommComm_GetSelfNetId(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return GFL_NetGetHandleNetId(NetHandle_GetOwn());
}

u8 XtransceiverCommComm_GetTalker(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return comm->talker;
}

u8 XtransceiverCommComm_GetGameCharacter(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 index) {
    return comm->gameCharacters[index];
}

BOOL XtransceiverCommComm_IsVoiceBusy(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return comm->voiceBusy;
}

XtransceiverCommCommBeacon *XtransceiverCommComm_GetBeacon(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return &comm->beacon;
}

XtransceiverCommVoicePacket *XtransceiverCommComm_GetVoicePacket(CommXtransceiverWork *sys,
                                                                 XtransceiverCommComm *comm) {
    return comm->voicePacket;
}

BOOL XtransceiverCommComm_IsMemberInfoReceived(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member) {
    return comm->members[member].infoReceived;
}

XtransceiverCommCommMemberInfo *XtransceiverCommComm_GetMemberInfo(CommXtransceiverWork *sys,
                                                                   XtransceiverCommComm *comm, u8 member) {
    return &comm->members[member].info;
}

XtransceiverCommCommMemberInfo *XtransceiverCommComm_GetSelfInfo(CommXtransceiverWork *sys,
                                                                 XtransceiverCommComm *comm) {
    return &comm->selfInfo;
}

BOOL XtransceiverCommComm_IsMemberActive(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member) {
    return comm->members[member].active;
}

BOOL XtransceiverCommComm_HasMemberCamera(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member) {
    return comm->members[member].info.cameraEnabled;
}

BOOL XtransceiverCommComm_CanMemberExchangePhotos(CommXtransceiverWork *sys, XtransceiverCommComm *comm, u8 member) {
    return comm->members[member].info.canExchangePhotos;
}

DrawCommand *XtransceiverCommComm_GetDrawSlot(CommXtransceiverWork *sys, XtransceiverCommComm *comm, BOOL *full) {
    u8 next = comm->drawWriteIndex + 1;

    if (next >= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE) {
        next -= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE;
    }
    if (next == comm->drawReadIndex) {
        *full = TRUE;
        return NULL;
    }
    *full = FALSE;
    return &comm->drawQueue[comm->drawWriteIndex];
}

void XtransceiverCommComm_CommitDrawSlot(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    comm->drawWriteIndex++;
    if (comm->drawWriteIndex >= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE) {
        comm->drawWriteIndex -= XTRANSCEIVER_COMM_COMM_DRAW_QUEUE_SIZE;
    }
}

void XtransceiverCommComm_StartInviteTimer(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    comm->inviteTimer = XTRANSCEIVER_COMM_COMM_INVITE_FRAMES;
}

BOOL XtransceiverCommComm_IsInviteTimerDone(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    if (comm->inviteTimer == 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL XtransceiverCommComm_CanSendVoice(CommXtransceiverWork *sys, XtransceiverCommComm *comm) {
    return comm->canSendVoice;
}
