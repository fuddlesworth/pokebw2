// dwc_rap.c, in overlay 11: the GFL net's Wi-Fi connection, over Nintendo's DWC library. The name is the ROM's own,
// from the file name of its allocations. The functions have no names in swan's symbols; the names in the asserts
// (_dWork, randommatch_query) are the original's

#include "types.h"
#include "dwc/dwc.h"
#include "dwc/gdb.h"
#include "dwc/nd.h"
#include "dwc/vct_audio.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_state.h"
#include "nitro/os.h"
#include "stdio.h"
#include "text/system/wifi_error.h"
#include "wifi/device/device_dwc_wrapper.h"
#include "wifi/device/device_dwc_wrapper_common.h"
#include "wifi/device/device_dwc_wrapper_voice_chat.h"

#define _MATCHSTRINGNUM 0x80
#define MYDWC_STATUS_DATA_SIZE_MAX 0x20
#define DWC_WRAPPER_FRIEND_MAX 32
#define DWC_WRAPPER_NETID_MAX 2

// The states of the connection, in the work's state
typedef enum {
    DWC_WRAPPER_STATE_INIT,
    DWC_WRAPPER_STATE_INET,
    DWC_WRAPPER_STATE_LOGIN_WAIT,
    DWC_WRAPPER_STATE_LOGIN,
    DWC_WRAPPER_STATE_SERVERS,
    DWC_WRAPPER_STATE_FRIENDS,
    DWC_WRAPPER_STATE_READY,
    DWC_WRAPPER_STATE_MATCHING,
    DWC_WRAPPER_STATE_MATCH_CANCEL,
    DWC_WRAPPER_STATE_CONNECTED,
    DWC_WRAPPER_STATE_CONNECTED_IDLE,
    DWC_WRAPPER_STATE_MATCH_ENDED,
    DWC_WRAPPER_STATE_MATCH_FAILED,
    DWC_WRAPPER_STATE_MATCH_FAILED_END,
    DWC_WRAPPER_STATE_ERROR,
    // Never set or tested
    DWC_WRAPPER_STATE_15,
    DWC_WRAPPER_STATE_SERVER_ERROR,
    DWC_WRAPPER_STATE_KICKED,
    DWC_WRAPPER_STATE_CLOSED,
    DWC_WRAPPER_STATE_ENDING,
    DWC_WRAPPER_STATE_ENDED,
} DWCWrapperState;

// How the match was started, in the work's matchType: with anybody (a query or a key), as the server of a friends'
// match, or as a friend joining one
typedef enum {
    DWC_WRAPPER_MATCH_ANYBODY,
    DWC_WRAPPER_MATCH_SERVER,
    DWC_WRAPPER_MATCH_FRIEND,
} DWCWrapperMatchType;

// The work of the connection, 0x7ac bytes
typedef struct {
    // The packet that is being sent: its header, and what follows
    union {
        u32 word;
        u8 bytes[4];
    } header;
    u8 data[0xfc];
    DWCFriendData *friendList;
    void *padding104;
    DWCUserData *userData;
    DWCInetControl inetControl;
    void *recvBuf[2];
    // Errors that came up in the library, until they are given to the game
    int pendingCode[DWC_WRAPPER_FRIEND_MAX];
    int pendingParam[DWC_WRAPPER_FRIEND_MAX];
    GFLNetRecvFunction parentRecvFunction;
    GFLNetRecvFunction childRecvFunction;
    DWCWrapperDisconnectFunc disconnectFunction;
    void *disconnectWork;
    DWCWrapperErrorFunc errorFunction;
    void *errorWork;
    DWCWrapperEventFunc eventFunction;
    void *eventWork;
    DWCWrapperConnectFunc connectFunction;
    void *connectWork;
    DWCWrapperRequestFunc requestFunction;
    void (*kickFunction)(int code);
    char randommatchQuery[_MATCHSTRINGNUM];
    // What the library says of each friend, and the data they share about where they are
    u8 friendStatus[DWC_WRAPPER_FRIEND_MAX];
    char friendStatusData[DWC_WRAPPER_FRIEND_MAX][MYDWC_STATUS_DATA_SIZE_MAX];
    u32 friendCheckIndex;
    int connectResult;
    DWCWrapperState state;
    int errorCode;
    DWCWrapperMatchType matchType;
    int sending;
    int maxPlayers;
    u32 lastConnectBits;
    int vctActive;
    int friendIndex;
    int lastNetId;
    int matchingBusy;
    int vctMode;
    s16 lastIndex;
    s16 vctEnabled;
    int idleFrames[DWC_WRAPPER_NETID_MAX];
    int retryCount;
    // Whether the peer's voice chat is on, from the bit 8 of its packets' headers, and this side's, sent there
    int peerVctReady;
    u16 vctReady;
    // The third voice chat condition, set when the session starts
    u16 vctGateOpen;
    u32 connectBits;
    u8 sendSequence;
    u8 recvSequence;
    // Report the error as the fatal result when set
    u8 forceFatalError;
    u8 microphoneOn;
    // Close the connection of every peer that joins
    u8 kickNewPeers;
    // A connect was armed, so a lone host closes the session
    u8 connectArmed;
    u8 userDataDirty;
    u8 reportError;
    // Reject a peer that is not in the friend list
    u8 rejectStrangers;
    // What the match's connection attempts are answered (FALSE refuses them)
    u8 acceptConnect;
    u8 sendReady;
    u8 ackPending;
    u8 connected;
    u8 friendsMatchActive;
    u8 padding7AA[2];
} DWCWrapperWork;

static DWCWrapperWork *_dWork;

static const char sQueryFormat[] = "%s = '%s'";

static void DWCWrapper_SetState(DWCWrapperState state);
static void DWCWrapper_Delete(void);
static u32 DWCWrapper_UpdateLogin(void);
static void DWCWrapper_NewClientCallback(int index, void *param);
static BOOL DWCWrapper_AttemptCallback(void *param);
static void DWCWrapper_MatchFailed(void);
static BOOL DWCWrapper_SendAck(const void *data, int size);
static void DWCWrapper_FlushAck(void);
static void DWCWrapper_LoginCallback(DWCError error, int profileId, void *param);
static void DWCWrapper_TimeoutCallback(u8 aid, void *param);
static void DWCWrapper_UpdateServersCallback(DWCError error, BOOL isChanged, void *param);
static void DWCWrapper_FriendStatusCallback(int index, u8 status, const char *location, void *param);
static void DWCWrapper_DeleteFriendCallback(int deleteIndex, int srcIndex, void *param);
static void DWCWrapper_BuddyCallback(int index, void *param);
static void DWCWrapper_ResetIdleFrames(void);
static void DWCWrapper_SetRecvTimeouts(void);
static void DWCWrapper_OnMatched(int index);
static void DWCWrapper_MatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index, void *param);
static int DWCWrapper_EvalCallback(int index, void *param);
static void DWCWrapper_SendCallback(int size, u8 aid, void *param);
static void DWCWrapper_SetPeerVctReady(u32 header);
static void DWCWrapper_RecvCallback(u8 aid, u8 *data, int size, void *param);
static void DWCWrapper_ClosedCallback(DWCError error, BOOL isLocal, BOOL isServer, u8 aid, int index, void *param);
static u32 DWCWrapper_HandleError(void);
static BOOL DWCWrapper_CanPing(void);
static BOOL DWCWrapper_SendIdlePing(int index);
static u32 DWCWrapper_Update(void);
static void DWCWrapper_VctEndCallback(void);
static void DWCWrapper_StartVct(HeapID heapId);
static void DWCWrapper_UpdateFriendStatus(void);
static void DWCWrapper_AnybodyMatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index,
                                              void *param);
static void DWCWrapper_FriendMatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index,
                                             void *param);
static void DWCWrapper_ConnectedCallback(int index, void *param);
static void DWCWrapper_FreeRecvBuffer(int aid);
static void DWCWrapper_AllocRecvBuffer(int aid);
static void DWCWrapper_FreeRecvBuffers(void);
static void DWCWrapper_FlushPendingErrors(void);

static void DWCWrapper_SetState(DWCWrapperState state) {
    _dWork->state = state;
}

BOOL DWCWrapper_IsInitialized(void) {
    if (_dWork) {
        return TRUE;
    }
    return FALSE;
}

int DWCWrapper_Init(DWCUserData *userData, DWCFriendData *friendList) {
    GFLNetInitData *netInit = GFL_NetGetInitData();
    int i;

    GFL_ASSERT(_dWork == NULL);
    _dWork = allocConfigDSSoftwareFeature(netInit->heapId, sizeof(DWCWrapperWork), "dwc_rap.c", 302);
    for (i = 0; i < DWC_WRAPPER_FRIEND_MAX; i++) {
        _dWork->pendingCode[i] = -1;
    }
    DWCWrapper_SetState(DWC_WRAPPER_STATE_INIT);
    _dWork->vctMode = 0;
    _dWork->friendIndex = -1;
    _dWork->maxPlayers = netInit->maxConnectNumber;
    _dWork->lastNetId = -1;
    _dWork->vctEnabled = 0;
    _dWork->forceFatalError = 0;
    _dWork->vctReady = 1;
    _dWork->peerVctReady = 1;
    _dWork->vctGateOpen = 1;
    _dWork->userData = userData;
    _dWork->friendList = friendList;
    _dWork->connectArmed = 1;
    for (i = 0; i < DWC_WRAPPER_FRIEND_MAX; i++) {
        _dWork->friendStatus[i] = 0;
    }
    if (!DWC_CheckHasProfile(_dWork->userData)) {
        return DWC_WRAPPER_INIT_NO_PROFILE;
    }
    if (!DWC_CheckValidConsole(_dWork->userData)) {
        return DWC_WRAPPER_INIT_INVALID_CONSOLE;
    }
    return DWC_WRAPPER_INIT_OK;
}

static void DWCWrapper_Delete(void) {
    if (_dWork != NULL) {
        GFL_NetGetInitData();
        DWCWrapper_FreeRecvBuffers();
        GFL_NetFreeAligned32(_dWork);
        _dWork = NULL;
    }
    DWC_ClearError();
}

// Connects to the internet, logs in, and updates the friend list
static u32 DWCWrapper_UpdateLogin(void) {
    OSOwnerInfo owner;
    DWCFriendData *friendList;
    int friendListLen;
    u32 result;

    switch (_dWork->state) {
    case DWC_WRAPPER_STATE_INIT:
        GFL_NetGetInitData();
        DWC_InitInetEx(&_dWork->inetControl, 2, 1, 20);
        DWC_ConnectInetAsync();
        DWCWrapper_SetState(DWC_WRAPPER_STATE_INET);
        _dWork->vctActive = 0;
        // fall through
    case DWC_WRAPPER_STATE_INET:
        if (DWC_CheckInet()) {
            if (DWC_GetInetStatus() == DWC_CONNECTINET_STATE_CONNECTED) {
                DWCWrapper_SetState(DWC_WRAPPER_STATE_LOGIN_WAIT);
            } else {
                DWCWrapper_SetState(DWC_WRAPPER_STATE_ERROR);
            }
        } else {
            DWC_ProcessInet();
            break;
        }
        // fall through
    case DWC_WRAPPER_STATE_LOGIN_WAIT:
        result = DWCWrapper_HandleError();
        if (result != 0) {
            return result;
        }
        friendList = _dWork->friendList;
        friendListLen = 0;
        if (friendList != NULL) {
            friendListLen = 32;
        }
        DWC_InitFriendsMatch(_dWork->userData, 0x2fc6, "tXH2sN", 0, 0, friendList, friendListLen);
        _dWork->friendsMatchActive = 1;
        {
            u16 name[2] = { 0, 0 };

            OS_GetOwnerInfo(&owner);
            DWC_LoginAsync(name, NULL, DWCWrapper_LoginCallback, NULL);
        }
        DWCWrapper_SetState(DWC_WRAPPER_STATE_LOGIN);
        // fall through
    case DWC_WRAPPER_STATE_LOGIN:
        DWC_ProcessFriendsMatch();
        break;
    case DWC_WRAPPER_STATE_SERVERS:
        if (_dWork->friendList != NULL) {
            if (!DWC_UpdateServersAsync(NULL, DWCWrapper_UpdateServersCallback, _dWork->userData,
                                        DWCWrapper_FriendStatusCallback, &_dWork, DWCWrapper_DeleteFriendCallback,
                                        &_dWork)) {
                NetState_RecordError(0, 0, 0, GFL_NET_DEVICE_STATUS_FATAL);
            } else {
                DWC_SetBuddyFriendCallback(DWCWrapper_BuddyCallback, NULL);
                DWC_ProcessFriendsMatch();
            }
        }
        DWCWrapper_SetState(DWC_WRAPPER_STATE_FRIENDS);
        break;
    case DWC_WRAPPER_STATE_FRIENDS:
        DWC_ProcessFriendsMatch();
        if (_dWork->friendList == NULL) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        }
        break;
    case DWC_WRAPPER_STATE_READY:
        DWC_ProcessFriendsMatch();
        _dWork->errorCode = GFL_NET_DEVICE_STATUS_READY;
        return GFL_NET_DEVICE_STATUS_READY;
    }
    return DWCWrapper_HandleError();
}

void DWCWrapper_SetRecvFuncs(GFLNetRecvFunction parentFunction, GFLNetRecvFunction childFunction) {
    _dWork->parentRecvFunction = parentFunction;
    _dWork->childRecvFunction = childFunction;
}

void DWCWrapper_SetRequestFunc(DWCWrapperRequestFunc func) {
    _dWork->requestFunction = func;
}

static void DWCWrapper_NewClientCallback(int index, void *param) {
}

static BOOL DWCWrapper_AttemptCallback(void *param) {
    return _dWork->acceptConnect;
}

// clang-format off
BOOL DWCWrapper_StartMatch(const char *key, int numEntry, BOOL useQuery, int unused) {
    int i;
    int ret;

    GFL_ASSERT(_dWork != NULL);
    if (_dWork->state != DWC_WRAPPER_STATE_READY) {
        return FALSE;
    }
    DWCWrapper_FreeRecvBuffers();
    ret = DWC_AddMatchKeyString(0, "a", key);
    GFL_ASSERT(ret!=0);
    MI_CpuFill8(_dWork->randommatchQuery, 0, _MATCHSTRINGNUM);
    sprintf(_dWork->randommatchQuery, sQueryFormat, "a", key);
    // GFL_ASSERT written out: the game prints the names this code had before, for GFL_STD_StringLen (GFL_STD_StrLen)
    if (!(GFL_STD_StringLen((const char*)_dWork->randommatchQuery) < _MATCHSTRINGNUM)) {
        GFL_DebugAssertFail("", 0, "GFL_STD_StrLen((const char*)_dWork->randommatch_query) < _MATCHSTRINGNUM");
    }
    if (useQuery) {
        DWC_AddMatchKeyString(1, _dWork->randommatchQuery, _dWork->randommatchQuery);
    }
    for (i = 0; i < numEntry; i++) {
        DWCWrapper_AllocRecvBuffer(i);
    }
    DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCHING);
    _dWork->maxPlayers = numEntry;
    if (!DWC_ConnectToAnybodyAsync(2, numEntry, _dWork->randommatchQuery, DWCWrapper_MatchedCallback, GFL_NetGetWork(),
                             DWCWrapper_NewClientCallback, GFL_NetGetWork(), DWCWrapper_EvalCallback, GFL_NetGetWork(),
                             DWCWrapper_AttemptCallback, &_dWork->connectResult, GFL_NetGetWork())) {
        return FALSE;
    }
    _dWork->matchType = DWC_WRAPPER_MATCH_ANYBODY;
    DWC_SetUserSendCallback(DWCWrapper_SendCallback, 0);
    DWC_SetUserRecvCallback(DWCWrapper_RecvCallback, 0);
    DWC_SetConnectionClosedCallback(DWCWrapper_ClosedCallback, 0);
    DWC_SetUserRecvTimeoutCallback(DWCWrapper_TimeoutCallback, 0);
    _dWork->sending = 0;
    _dWork->connectArmed = 1;
    return TRUE;
}

BOOL DWCWrapper_StartMatchQuery(const char *query, int numEntry, DWCEvalPlayerCallback evalFunction, void *evalWork) {
    int i;

    GFL_ASSERT(_dWork != NULL);
    if (_dWork->state != DWC_WRAPPER_STATE_READY) {
        return FALSE;
    }
    DWCWrapper_FreeRecvBuffers();
    for (i = 0; i < numEntry; i++) {
        DWCWrapper_AllocRecvBuffer(i);
    }
    DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCHING);
    _dWork->maxPlayers = numEntry;
    if (!DWC_ConnectToAnybodyAsync(1, numEntry, query, DWCWrapper_MatchedCallback, NULL, DWCWrapper_NewClientCallback, NULL,
                             evalFunction, evalWork, NULL, NULL, NULL)) {
        return FALSE;
    }
    _dWork->matchType = DWC_WRAPPER_MATCH_ANYBODY;
    DWC_SetUserSendCallback(DWCWrapper_SendCallback, 0);
    DWC_SetUserRecvCallback(DWCWrapper_RecvCallback, 0);
    DWC_SetConnectionClosedCallback(DWCWrapper_ClosedCallback, 0);
    DWC_SetUserRecvTimeoutCallback(DWCWrapper_TimeoutCallback, 0);
    _dWork->sending = 0;
    _dWork->connectArmed = 1;
    _dWork->errorCode = GFL_NET_DEVICE_STATUS_READY;
    return TRUE;
}
// clang-format on

static void DWCWrapper_MatchFailed(void) {
    if (_dWork->state == DWC_WRAPPER_STATE_MATCH_FAILED) {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCH_FAILED_END);
    } else {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCH_ENDED);
    }
}

int DWCWrapper_Process(int cancelMatch) {
    u32 result;

    DWCWrapper_FlushAck();
    switch (_dWork->state) {
    case DWC_WRAPPER_STATE_INIT:
    case DWC_WRAPPER_STATE_INET:
    case DWC_WRAPPER_STATE_LOGIN_WAIT:
    case DWC_WRAPPER_STATE_LOGIN:
    case DWC_WRAPPER_STATE_SERVERS:
    case DWC_WRAPPER_STATE_FRIENDS:
        return DWCWrapper_UpdateLogin();
    case DWC_WRAPPER_STATE_MATCHING:
        if (cancelMatch != 0) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCH_CANCEL);
        }
        if (_dWork->matchType == DWC_WRAPPER_MATCH_FRIEND && _dWork->friendIndex >= 0 &&
            _dWork->friendStatus[_dWork->friendIndex] != DWC_WRAPPER_FRIEND_STATUS_JOINABLE) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCH_FAILED);
        }
        break;
    case DWC_WRAPPER_STATE_MATCH_CANCEL:
    case DWC_WRAPPER_STATE_MATCH_FAILED:
        DWC_CloseAllConnectionsHard();
        DWCWrapper_MatchFailed();
        break;
    case DWC_WRAPPER_STATE_CONNECTED: {
        GFLNetInitData *netInit = GFL_NetGetInitData();

        if (_dWork->vctEnabled != 0) {
            DWCWrapper_StartVct(netInit->heapId);
        }
        _dWork->vctReady = 0;
        DWCWrapper_SetState(DWC_WRAPPER_STATE_CONNECTED_IDLE);
        _dWork->errorCode = GFL_NET_DEVICE_STATUS_CONNECTED;
        return GFL_NET_DEVICE_STATUS_CONNECTED;
    }
    case DWC_WRAPPER_STATE_MATCH_ENDED:
        DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        _dWork->sending = 0;
        _dWork->lastNetId = -1;
        _dWork->errorCode = GFL_NET_DEVICE_STATUS_MATCH_ENDED;
        return GFL_NET_DEVICE_STATUS_MATCH_ENDED;
    case DWC_WRAPPER_STATE_MATCH_FAILED_END:
        DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        _dWork->sending = 0;
        _dWork->lastNetId = -1;
        _dWork->errorCode = GFL_NET_DEVICE_STATUS_MATCH_FAILED;
        return GFL_NET_DEVICE_STATUS_MATCH_FAILED;
    case DWC_WRAPPER_STATE_ERROR:
        return DWCWrapper_HandleError();
    case DWC_WRAPPER_STATE_CLOSED:
        if (_dWork->vctActive == 0) {
            DWC_CloseAllConnectionsHard();
            DWCWrapper_SetState(DWC_WRAPPER_STATE_ENDING);
            break;
        }
        // fall through
    case DWC_WRAPPER_STATE_READY:
        result = DWCWrapper_Update();
        if (result == 0) {
            _dWork->errorCode = GFL_NET_DEVICE_STATUS_READY;
            return GFL_NET_DEVICE_STATUS_READY;
        }
        return result;
    }
    return DWCWrapper_Update();
}

BOOL DWCWrapper_SendPacket(const void *data, int size, int type) {
    u16 netIds;

    if (size >= 0x100) {
        return FALSE;
    }
    if (_dWork->sending != 0) {
        return FALSE;
    }
    _dWork->header.word = type | (_dWork->vctReady << 8);
    _dWork->sendSequence++;
    _dWork->header.bytes[2] = _dWork->sendSequence;
    MI_CpuCopy8(data, _dWork->data, size);
    _dWork->sending = 1;
    netIds = DWC_GetAIDBitmap();
    if (netIds != DWC_SendReliableBitmap(netIds, &_dWork->header, size + 4)) {
        _dWork->sending = 0;
        return FALSE;
    }
    return TRUE;
}

static BOOL DWCWrapper_SendAck(const void *data, int size) {
    if (DWCWrapper_SendPacket(data, size, DWC_WRAPPER_PACKET_ACK)) {
        return TRUE;
    }
    return FALSE;
}

BOOL DWCWrapper_Send(const void *data, int size) {
    if (_dWork->sendReady == 0) {
        return FALSE;
    }
    if (!DWCWrapper_SendPacket(data, size, DWC_WRAPPER_PACKET_DATA)) {
        return FALSE;
    }
    _dWork->sendReady = 0;
    if (_dWork->childRecvFunction != NULL) {
        _dWork->childRecvFunction(DWC_GetMyAID(), (u8 *)data, size);
    }
    return TRUE;
}

static void DWCWrapper_FlushAck(void) {
    if (_dWork->ackPending != 0) {
        u32 data = 0;

        if (DWCWrapper_SendAck(&data, 4)) {
            _dWork->ackPending = 0;
        }
    }
}

static void DWCWrapper_LoginCallback(DWCError error, int profileId, void *param) {
    if (DWC_CheckDirtyFlag(_dWork->userData)) {
        DWC_ClearDirtyFlag(_dWork->userData);
        _dWork->userDataDirty = 1;
    }
    if (error == 0) {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_SERVERS);
    } else {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_ERROR);
    }
}

static void DWCWrapper_TimeoutCallback(u8 aid, void *param) {
    if (aid < DWC_WRAPPER_NETID_MAX) {
        if (_dWork->connected != 0) {
            DWC_CloseAllConnectionsHard();
            _dWork->lastNetId = -1;
            DWCWrapper_SetState(DWC_WRAPPER_STATE_ENDED);
        }
    }
}

static void DWCWrapper_UpdateServersCallback(DWCError error, BOOL isChanged, void *param) {
    if (error == 0) {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
    } else {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_ERROR);
    }
}

static void DWCWrapper_FriendStatusCallback(int index, u8 status, const char *location, void *param) {
}

static void DWCWrapper_DeleteFriendCallback(int deleteIndex, int srcIndex, void *param) {
    int i;

    GFL_NetGetInitData();
    for (i = 0; i < DWC_WRAPPER_FRIEND_MAX; i++) {
        if (_dWork->pendingCode[i] == -1) {
            _dWork->pendingCode[i] = deleteIndex;
            _dWork->pendingParam[i] = srcIndex;
        }
    }
}

static void DWCWrapper_BuddyCallback(int index, void *param) {
}

static void DWCWrapper_ResetIdleFrames(void) {
    MI_CpuFill8(_dWork->idleFrames, 0, sizeof(_dWork->idleFrames));
}

// clang-format off
static void DWCWrapper_SetRecvTimeouts(void) {
    int i;

    for (i = 0; i < DWC_WRAPPER_NETID_MAX; i++) {
        DWC_SetRecvTimeoutTime(i, 0);
    }
    if (DWC_GetMyAID() == 0) {
        for (i = 0; i < _dWork->maxPlayers; i++) {
            if (i != DWC_GetMyAID() && (DWC_GetAIDBitmap() & (1 << i))) {
                GFL_ASSERT_MESSAGE(DWC_SetRecvTimeoutTime(i, 10000), "DWC_SetRecvTimeoutTime\n");
            }
        }
    } else {
        GFL_ASSERT_MESSAGE(DWC_SetRecvTimeoutTime(0, 10000), "DWC_SetRecvTimeoutTime\n");
    }
    _dWork->connected = 1;
    DWCWrapper_ResetIdleFrames();
}
// clang-format on

static void DWCWrapper_OnMatched(int index) {
    DWCWrapper_SetState(DWC_WRAPPER_STATE_CONNECTED);
    DWCWrapper_SetRecvTimeouts();
}

static void DWCWrapper_MatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index, void *param) {
    if (error == 0) {
        if (cancel == 0) {
            DWCWrapper_OnMatched(index);
        } else {
            DWCWrapper_MatchFailed();
        }
    } else {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_ERROR);
    }
    if (_dWork->connectFunction != NULL) {
        _dWork->connectFunction(DWC_GetMyAID(), _dWork->connectWork);
    }
}

static int DWCWrapper_EvalCallback(int index, void *param) {
    return 1;
}

static void DWCWrapper_SendCallback(int size, u8 aid, void *param) {
    if (aid < DWC_WRAPPER_NETID_MAX) {
        _dWork->sending = 0;
        _dWork->idleFrames[aid] = 0;
    }
}

static void DWCWrapper_SetPeerVctReady(u32 header) {
    if (header & 0x100) {
        _dWork->peerVctReady = 1;
    } else {
        _dWork->peerVctReady = 0;
    }
}

// clang-format off
static void DWCWrapper_RecvCallback(u8 aid, u8 *data, int size, void *param) {
    u32 header = (data[3] << 24) | (data[2] << 16) | (data[1] << 8) | data[0];

    GFL_ASSERT(aid < 2);
    if (aid < DWC_WRAPPER_NETID_MAX) {
        _dWork->connected = 1;
        if ((u8)header == DWC_WRAPPER_PACKET_DATA) {
            DWCWrapper_SetPeerVctReady(header);
            _dWork->recvSequence = data[2];
            _dWork->ackPending = 1;
        } else if ((u8)header == DWC_WRAPPER_PACKET_ACK) {
            _dWork->sendReady = 1;
            return;
        } else {
            if (DWCWrapperVoiceChat_ReceivePacket(aid, data, size)) {
                return;
            }
            return;
        }
        if (DWC_GetMyAID() == 0) {
            if (_dWork->parentRecvFunction != NULL) {
                _dWork->parentRecvFunction(aid, data + 4, size - 4);
            }
        } else {
            if (_dWork->childRecvFunction != NULL) {
                _dWork->childRecvFunction(aid, data + 4, size - 4);
            }
        }
    }
}
// clang-format on

static void DWCWrapper_ClosedCallback(DWCError error, BOOL isLocal, BOOL isServer, u8 aid, int index, void *param) {
    if (aid < DWC_WRAPPER_NETID_MAX) {
        _dWork->sending = 0;
        _dWork->retryCount = 0;
        _dWork->matchingBusy = 0;
        if (error == 0) {
            if (_dWork->connectArmed == 1 && DWC_GetNumConnectionHost() == 1) {
                if (_dWork->state != DWC_WRAPPER_STATE_MATCH_CANCEL) {
                    DWCWrapper_SetState(DWC_WRAPPER_STATE_CLOSED);
                }
                if (_dWork->vctActive != 0) {
                    DWCWrapper_ResetVoiceChat();
                }
            }
            if (isLocal == 0) {
                DWCWrapper_SetState(DWC_WRAPPER_STATE_CLOSED);
            }
        }
        if (_dWork->reportError != 0) {
            GFLNetErrorInfo *info = NetState_GetErrorInfo();

            if (info->type == 0) {
                NetState_RecordError(info->code, info->errorType, info->error, 0x3f1);
            }
        }
        NetHandle_Forget(aid);
        if (_dWork->disconnectFunction != NULL) {
            _dWork->disconnectFunction(aid, _dWork->disconnectWork);
        }
    }
}

// Asks the library about its error and the game's functions what to do about it, and returns the error's kind
static u32 DWCWrapper_HandleError(void) {
    int code;
    DWCErrorType type;
    DWCError error;
    u32 result;
    u32 errorResult = 0;

    error = DWC_GetLastErrorEx(&code, &type);
    // With no error, the result is set in the GameSpy shutdown's block of the switch, as BW1's version (another
    // decomp) jumps to it
    if (error == 0) {
        goto noError;
    }
    if (_dWork->eventFunction != NULL && _dWork->eventFunction(_dWork->eventWork, code, type, error) == 1) {
        return errorResult;
    }
    if (_dWork->errorFunction != NULL) {
        _dWork->errorFunction(_dWork->errorWork, code, type, error);
    }
    errorResult = code;
    if (code == 0 || type == DWC_ETYPE_LIGHT) {
        errorResult = error;
    }
    result = errorResult;
    switch (type) {
    case DWC_ETYPE_LIGHT:
        DWC_ClearError();
        if (_dWork != NULL && _dWork->state == DWC_WRAPPER_STATE_ERROR) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        }
        break;
    case DWC_ETYPE_SHOW_ERROR:
        if (code <= -40000 && code >= -41999) {
            Gdb_Shutdown();
        }
        if (_dWork != NULL && _dWork->state == DWC_WRAPPER_STATE_ERROR) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        }
        break;
    case DWC_ETYPE_SHUTDOWN_GHTTP:
        if (code <= -40000 && code >= -41999) {
            Gdb_Shutdown();
        noError:
            result = errorResult;
        }
        break;
    case DWC_ETYPE_SHUTDOWN_ND:
        DWC_NdCleanupAsync();
        break;
    case DWC_ETYPE_SHUTDOWN_FM:
    case DWC_ETYPE_DISCONNECT:
        if (_dWork != NULL) {
            switch (_dWork->state) {
            case DWC_WRAPPER_STATE_LOGIN:
            case DWC_WRAPPER_STATE_READY:
            case DWC_WRAPPER_STATE_MATCHING:
            case DWC_WRAPPER_STATE_MATCH_CANCEL:
            case DWC_WRAPPER_STATE_CONNECTED:
            case DWC_WRAPPER_STATE_CONNECTED_IDLE:
            case DWC_WRAPPER_STATE_MATCH_ENDED:
            case DWC_WRAPPER_STATE_ERROR:
            case DWC_WRAPPER_STATE_CLOSED:
            case DWC_WRAPPER_STATE_ENDING:
            case DWC_WRAPPER_STATE_ENDED:
                if (_dWork->friendsMatchActive == 1) {
                    DWC_ShutdownFriendsMatch();
                    _dWork->friendsMatchActive = 0;
                }
                // fall through
            case DWC_WRAPPER_STATE_INIT:
            case DWC_WRAPPER_STATE_INET:
            case DWC_WRAPPER_STATE_LOGIN_WAIT:
                DWC_CleanupInet();
                break;
            default:
                break;
            }
        }
        if (_dWork != NULL) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_SERVER_ERROR);
        }
        break;
    case DWC_ETYPE_FATAL:
        if (_dWork != NULL) {
            DWCWrapper_SetState(DWC_WRAPPER_STATE_KICKED);
            if (_dWork->kickFunction != NULL) {
                _dWork->kickFunction(-code);
            }
        }
        break;
    }
    if (_dWork->forceFatalError != 0) {
        result = GFL_NET_DEVICE_STATUS_FATAL;
        NetState_RecordError(code, type, error, result);
    } else if (_dWork->state == DWC_WRAPPER_STATE_ENDED) {
        result = 0x3f0;
        NetState_RecordError(code, type, error, result);
    } else if (error != 0) {
        NetState_RecordError(code, type, error, 0);
    }
    return result;
}

static BOOL DWCWrapper_CanPing(void) {
    int i;
    BOOL found = FALSE;

    for (i = 0; i < _dWork->maxPlayers; i++) {
        if (i != DWC_GetMyAID() && DWC_IsValidAID(i)) {
            found = TRUE;
            if (!DWC_IsSendableReliable(i)) {
                return FALSE;
            }
        }
    }
    return found;
}

static BOOL DWCWrapper_SendIdlePing(int index) {
    if (_dWork->sending == 0 && DWCWrapper_CanPing() && (DWC_GetAIDBitmap() & 0xfffe)) {
        _dWork->sending = 1;
        _dWork->header.word = DWC_WRAPPER_PACKET_PING | (_dWork->vctReady << 8);
        DWC_SendReliableBitmap(DWC_GetAIDBitmap(), &_dWork->header, 4);
        _dWork->idleFrames[index] = 0;
        return TRUE;
    }
    return FALSE;
}

static u32 DWCWrapper_Update(void) {
    int i;

    DWCWrapper_FlushPendingErrors();
    DWC_ProcessFriendsMatch();
    DWCWrapper_UpdateFriendStatus();
    if (_dWork->vctActive != 0) {
        if (_dWork->vctReady == 1 && _dWork->peerVctReady == 1 && _dWork->vctGateOpen == 1) {
            DWCWrapperVoiceChat_Update(FALSE);
        } else {
            DWCWrapperVoiceChat_Update(TRUE);
        }
        if (_dWork->lastConnectBits != DWC_GetAIDBitmap() && _dWork->microphoneOn == 0 && _dWork->vctEnabled != 0) {
            if (DWCWrapperVoiceChat_AddHeard(DWC_GetAIDBitmap(), DWC_GetMyAID())) {
                _dWork->lastConnectBits = DWC_GetAIDBitmap();
            }
        }
    }
    if (_dWork->state == DWC_WRAPPER_STATE_ENDED) {
        u32 result = DWCWrapper_HandleError();

        if (result != 0) {
            return result;
        }
        return GFL_NET_DEVICE_STATUS_ENDED;
    } else if (_dWork->state == DWC_WRAPPER_STATE_ENDING) {
        return GFL_NET_DEVICE_STATUS_ENDING;
    } else if (_dWork->state == DWC_WRAPPER_STATE_CONNECTED || _dWork->state == DWC_WRAPPER_STATE_CONNECTED_IDLE) {
        for (i = 0; i < _dWork->maxPlayers; i++) {
            if (_dWork->idleFrames[i]++ >= 240 && _dWork->sending == 0 && DWCWrapper_SendIdlePing(i)) {
                DWCWrapper_ResetIdleFrames();
                break;
            }
        }
    }
    return DWCWrapper_HandleError();
}

int DWCWrapper_GetNetId(void) {
    if (_dWork != NULL) {
        if (_dWork->state == DWC_WRAPPER_STATE_CONNECTED || _dWork->state == DWC_WRAPPER_STATE_CONNECTED_IDLE ||
            _dWork->state == DWC_WRAPPER_STATE_CLOSED) {
            return DWC_GetMyAID();
        }
    }
    return -1;
}

static void DWCWrapper_VctEndCallback(void) {
    _dWork->vctActive = 0;
}

void DWCWrapper_SetVoiceChatReady(void) {
    _dWork->vctReady = 1;
}

// The voice chat modes, named after the codec that each one uses
enum {
    DWC_WRAPPER_VCT_MODE_G711_ULAW = 2,
    DWC_WRAPPER_VCT_MODE_2BIT_ADPCM,
    DWC_WRAPPER_VCT_MODE_3BIT_ADPCM,
    DWC_WRAPPER_VCT_MODE_4BIT_ADPCM,
};

static void DWCWrapper_StartVct(HeapID heapId) {
    int codec;

    _dWork->vctReady = 1;
    _dWork->peerVctReady = 1;
    _dWork->vctGateOpen = 1;
    if (_dWork->vctActive == 0) {
        switch (_dWork->vctMode) {
        case DWC_WRAPPER_VCT_MODE_G711_ULAW:
            codec = VCT_CODEC_G711_ULAW;
            break;
        case DWC_WRAPPER_VCT_MODE_2BIT_ADPCM:
            codec = VCT_CODEC_2BIT_ADPCM;
            break;
        case DWC_WRAPPER_VCT_MODE_3BIT_ADPCM:
            codec = VCT_CODEC_3BIT_ADPCM;
            break;
        case DWC_WRAPPER_VCT_MODE_4BIT_ADPCM:
            codec = VCT_CODEC_4BIT_ADPCM;
            break;
        default:
            codec = VCT_CODEC_4BIT_ADPCM;
            break;
        }
        DWCWrapperVoiceChat_Start(heapId, codec, 1);
        DWCWrapperVoiceChat_SetEndCallback(DWCWrapper_VctEndCallback);
        _dWork->vctActive = 1;
    }
}

void DWCWrapper_StartVoiceChat(void) {
    DWCWrapper_StartVct(GFL_NetGetInitData()->heapId);
}

void DWCWrapper_StopVoiceChat(void) {
    if (_dWork->vctActive != 0) {
        DWCWrapperVoiceChat_RequestEnd();
    }
}

int DWCWrapper_IsVoiceChatActive(void) {
    return _dWork->vctActive;
}

void DWCWrapper_ResetVoiceChat(void) {
    DWCWrapperVoiceChat_End();
    if (_dWork != NULL) {
        _dWork->vctActive = 0;
        _dWork->lastConnectBits = 0;
        _dWork->vctReady = 0;
    }
}

void DWCWrapper_SetMic(BOOL on) {
    if (on) {
        DWCWrapperVoiceChat_RemoveHeard(DWC_GetMyAID());
        _dWork->microphoneOn = TRUE;
    } else {
        _dWork->microphoneOn = FALSE;
    }
    DWCWrapperVoiceChat_SetMuted(_dWork->microphoneOn);
}

// clang-format off
int DWCWrapper_GetErrorKind(int code, int type) {
    int hundreds = code / 100;
    int thousands = code / 1000;

    if (code == 20101) {
        return WifiError_Text_EitherNintendoWiFi;
    }
    if (thousands == 23) {
        return WifiError_Text_EitherNintendoWiFi;
    }
    if (code == 20108) {
        return WifiError_Text_NintendoWiFiConnection;
    }
    if (code == 20110) {
        return WifiError_Text_NintendoWiFiConnection_2;
    }
    if (hundreds == 512) {
        return WifiError_Text_AccessPointBusyUnable;
    }
    if (hundreds == 500) {
        return WifiError_Text_NoAccessPointRange;
    }
    if (code == 51103) {
        return WifiError_Text_NoCompatibleAccessPoint;
    }
    if (hundreds == 510) {
        return WifiError_Text_NoCompatibleAccessPoint;
    }
    if (hundreds == 511) {
        return WifiError_Text_NoCompatibleAccessPoint;
    }
    if (hundreds == 513) {
        return WifiError_Text_NoCompatibleAccessPoint;
    }
    if (code >= 52000 && code <= 52003) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52010 && code <= 52012) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52100 && code <= 52103) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52110 && code <= 52112) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52200 && code <= 52203) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52210 && code <= 52212) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52400 && code <= 52403) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52410 && code <= 52412) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52500 && code <= 52503) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52510 && code <= 52512) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52700 && code <= 52703) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code >= 52710 && code <= 52712) {
        return WifiError_Text_UnableConnectNintendoWi_3;
    }
    if (code == 80430) {
        return WifiError_Text_ThereNoResponseEither;
    }
    if (thousands == 20) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 520) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 521) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 522) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 523) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 530) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 531) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (hundreds == 532) {
        return WifiError_Text_UnableConnectNintendoWi;
    }
    if (code < 10000) {
        return WifiError_Text_CommunicationError;
    }
    if (thousands == 31) {
        return WifiError_Text_DownloadFailedHelpVisit;
    }
    switch (type) {
    case DWC_ETYPE_NO_ERROR:
    case DWC_ETYPE_LIGHT:
        return WifiError_Text_CommunicationError;
    case DWC_ETYPE_SHOW_ERROR:
    case DWC_ETYPE_SHUTDOWN_FM:
    case DWC_ETYPE_SHUTDOWN_GHTTP:
    case DWC_ETYPE_SHUTDOWN_ND:
    case DWC_ETYPE_DISCONNECT:
        return WifiError_Text_CommunicationErrorHelpVisit;
    default:
        GFL_ASSERT(0);
        break;
    case DWC_ETYPE_FATAL:
        return WifiError_Text_NintendoWiFiConnection_3;
    }
    return -1;
}
// clang-format on

BOOL DWCWrapper_RequestClose(BOOL checkOnly) {
    int code;
    DWCErrorType type;

    if (DWC_GetLastErrorEx(&code, &type)) {
        DWC_ClearError();
    }
    if (checkOnly == 0) {
        switch (_dWork->state) {
        case DWC_WRAPPER_STATE_MATCHING:
        case DWC_WRAPPER_STATE_CONNECTED:
        case DWC_WRAPPER_STATE_CONNECTED_IDLE:
            if (_dWork->vctActive != 0) {
                DWCWrapperVoiceChat_RequestEnd();
            }
            DWCWrapper_SetState(DWC_WRAPPER_STATE_CLOSED);
            break;
        case DWC_WRAPPER_STATE_READY:
        case DWC_WRAPPER_STATE_SERVER_ERROR:
        case DWC_WRAPPER_STATE_ENDING:
        case DWC_WRAPPER_STATE_ENDED:
            return TRUE;
        }
    } else {
        switch (_dWork->state) {
        case DWC_WRAPPER_STATE_READY:
        case DWC_WRAPPER_STATE_ENDING:
        case DWC_WRAPPER_STATE_ENDED:
            return TRUE;
        }
    }
    return FALSE;
}

BOOL DWCWrapper_ResetToReady(void) {
    if (_dWork->state == DWC_WRAPPER_STATE_ENDING || _dWork->state == DWC_WRAPPER_STATE_ENDED ||
        _dWork->state == DWC_WRAPPER_STATE_SERVER_ERROR || _dWork->state == DWC_WRAPPER_STATE_READY) {
        DWCWrapper_SetState(DWC_WRAPPER_STATE_READY);
        _dWork->errorCode = GFL_NET_DEVICE_STATUS_READY;
        _dWork->lastNetId = -1;
        return TRUE;
    }
    return FALSE;
}

void DWCWrapper_Shutdown(void) {
    if (_dWork != NULL) {
        DWC_ClearError();
        if (_dWork->friendsMatchActive != 0) {
            DWC_ShutdownFriendsMatch();
        }
        _dWork->friendsMatchActive = 0;
        DWC_CleanupInet();
        DWCWrapper_ResetVoiceChat();
        DWCWrapper_Delete();
    }
}

static void DWCWrapper_UpdateFriendStatus(void) {
    if (_dWork->friendList != NULL) {
        u32 index = _dWork->friendCheckIndex & 0x1f;

        if (DWC_IsBuddyFriendData(&_dWork->friendList[index])) {
            int size;
            u8 status = DWC_GetFriendStatusData(&_dWork->friendList[index], _dWork->friendStatusData[index], &size);

            if (size < 1) {
                _dWork->friendStatus[index] = 0;
                MI_CpuFill8(_dWork->friendStatusData[index], 0, MYDWC_STATUS_DATA_SIZE_MAX);
            } else {
                _dWork->friendStatus[index] = status;
            }
        }
        _dWork->friendCheckIndex++;
    }
}

// clang-format off
void DWCWrapper_SetOwnStatusData(const char *data, int size) {
    GFL_ASSERT(size <= MYDWC_STATUS_DATA_SIZE_MAX);
    DWC_SetOwnStatusData(data, size);
}
// clang-format on

char *DWCWrapper_GetFriendStatusData(int index) {
    return _dWork->friendStatusData[index];
}

u8 DWCWrapper_GetFriendStatus(int index) {
    return _dWork->friendStatus[index];
}

int DWCWrapper_Connect(int friendIndex, int numEntry, BOOL twoEntries) {
    int i;
    int entries = numEntry;
    BOOL ok;

    if (DWCWrapper_IsUserDataDirty()) {
        return -4;
    }
    if (_dWork->state != DWC_WRAPPER_STATE_READY) {
        _dWork->retryCount++;
        if (_dWork->retryCount > 120) {
            return -3;
        }
        return -1;
    }
    DWCWrapper_FreeRecvBuffers();
    _dWork->connectBits = 0;
    _dWork->connectArmed = 1;
    _dWork->friendIndex = friendIndex;
    _dWork->maxPlayers = numEntry;
    _dWork->lastIndex = -1;
    if (twoEntries) {
        entries = 2;
    }
    _dWork->matchingBusy = 1;
    if (friendIndex < 0) {
        ok = DWC_SetupGameServer(2, entries, DWCWrapper_AnybodyMatchedCallback, GFL_NetGetWork(),
                                 DWCWrapper_ConnectedCallback, GFL_NetGetWork(), DWCWrapper_AttemptCallback,
                                 &_dWork->connectResult, GFL_NetGetWork());
        _dWork->matchType = DWC_WRAPPER_MATCH_SERVER;
    } else {
        ok = DWC_ConnectToGameServerAsync(2, friendIndex, DWCWrapper_FriendMatchedCallback, NULL,
                                          DWCWrapper_ConnectedCallback, GFL_NetGetWork(), DWCWrapper_AttemptCallback,
                                          &_dWork->connectResult, GFL_NetGetWork());
        _dWork->matchType = DWC_WRAPPER_MATCH_FRIEND;
    }
    if (!ok) {
        _dWork->retryCount++;
        if (_dWork->retryCount > 120) {
            NetState_RecordError(0, 0, 0, 0x3f1);
        }
        return -2;
    }
    _dWork->retryCount = 0;
    for (i = 0; i < numEntry; i++) {
        DWCWrapper_AllocRecvBuffer(i);
    }
    DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCHING);
    DWC_SetUserSendCallback(DWCWrapper_SendCallback, 0);
    DWC_SetUserRecvCallback(DWCWrapper_RecvCallback, 0);
    DWC_SetConnectionClosedCallback(DWCWrapper_ClosedCallback, 0);
    DWC_SetUserRecvTimeoutCallback(DWCWrapper_TimeoutCallback, 0);
    _dWork->sending = 0;
    return 0;
}

int DWCWrapper_GetFriendIndex(void) {
    if (_dWork != NULL) {
        return _dWork->friendIndex;
    }
    return -1;
}

static void DWCWrapper_AnybodyMatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index,
                                              void *param) {
    BOOL failed = FALSE;

    _dWork->matchingBusy = 0;
    if (error == 0) {
        if (cancel == 0) {
            if (_dWork->rejectStrangers != 0 && index == -1) {
                failed = TRUE;
            }
            if (_dWork->requestFunction != NULL) {
                if (!_dWork->requestFunction(index, GFL_NetGetWork())) {
                    failed = TRUE;
                }
            }
            if (_dWork->kickNewPeers != 0 || failed) {
                if (index != -1) {
                    DWC_CloseConnectionHard(index);
                }
            }
            _dWork->friendIndex = index;
            _dWork->connectBits = DWC_GetAIDBitmap();
            if (_dWork->connectBits == 1) {
                DWCWrapper_SetState(DWC_WRAPPER_STATE_MATCH_CANCEL);
            } else {
                DWCWrapper_OnMatched(index);
            }
        } else if (self == 0) {
            _dWork->lastIndex = index;
            _dWork->lastNetId = -1;
        }
    }
}

static void DWCWrapper_FriendMatchedCallback(DWCError error, BOOL cancel, BOOL self, BOOL isServer, int index,
                                             void *param) {
    _dWork->matchingBusy = 0;
    if (error == 0 && cancel == 0) {
        DWCWrapper_OnMatched(index);
    }
}

static void DWCWrapper_ConnectedCallback(int index, void *param) {
    _dWork->lastNetId = index;
    if (_dWork->connectFunction != NULL) {
        _dWork->connectFunction(index, _dWork->connectWork);
    }
}

BOOL DWCWrapper_GetVoiceChatSpeaking(void) {
    return DWCWrapperVoiceChat_GetSpeaking();
}

s16 DWCWrapper_IsVoiceChatEnabled(void) {
    if (_dWork != NULL) {
        return _dWork->vctEnabled;
    }
    return 0;
}

int DWCWrapper_GetLastNetId(void) {
    if (_dWork != NULL) {
        return _dWork->lastNetId;
    }
    return 0;
}

s16 DWCWrapper_GetLastIndex(void) {
    if (_dWork != NULL) {
        return _dWork->lastIndex;
    }
    return -1;
}

void DWCWrapper_SetVoiceChatEnabled(s16 enabled) {
    _dWork->vctEnabled = enabled;
}

static void DWCWrapper_FreeRecvBuffer(int aid) {
    if (_dWork->recvBuf[aid] != NULL) {
        GFL_NetFreeAligned32(_dWork->recvBuf[aid]);
        _dWork->recvBuf[aid] = NULL;
    }
}

static void DWCWrapper_AllocRecvBuffer(int aid) {
    GFLNetInitData *netInit = GFL_NetGetInitData();

    DWCWrapper_FreeRecvBuffer(aid);
    if (_dWork->recvBuf[aid] == NULL) {
        _dWork->recvBuf[aid] = allocConfigDSSoftwareFeature(netInit->heapId, 0x1000, "dwc_rap.c", 2929);
        DWC_SetRecvBuffer(aid, _dWork->recvBuf[aid], 0x1000);
    }
}

static void DWCWrapper_FreeRecvBuffers(void) {
    int i;

    for (i = 0; i < DWC_WRAPPER_NETID_MAX; i++) {
        DWCWrapper_FreeRecvBuffer(i);
    }
    _dWork->sendReady = 1;
}

BOOL DWCWrapper_IsUserDataDirty(void) {
    return _dWork->userDataDirty;
}

void DWCWrapper_ClearUserDataDirty(void) {
    _dWork->userDataDirty = 0;
}

BOOL DWCWrapper_IsReady(void) {
    if (_dWork != NULL) {
        if (_dWork->state == DWC_WRAPPER_STATE_READY) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

BOOL DWCWrapper_IsConnected(void) {
    if (_dWork != NULL &&
        (_dWork->state == DWC_WRAPPER_STATE_CONNECTED || _dWork->state == DWC_WRAPPER_STATE_CONNECTED_IDLE)) {
        return TRUE;
    }
    return FALSE;
}

static void DWCWrapper_FlushPendingErrors(void) {
    int i;

    for (i = 0; i < DWC_WRAPPER_FRIEND_MAX; i++) {
        if (_dWork->pendingCode[i] != -1) {
            GFLNetInitData *netInit = GFL_NetGetInitData();

            if (netInit->wifiHooks.wifiError.callback != NULL) {
                netInit->wifiHooks.wifiError.callback(_dWork->pendingCode[i], _dWork->pendingParam[i],
                                                      GFL_NetGetWork());
            }
            _dWork->pendingCode[i] = -1;
        }
    }
}

int DWCWrapper_GetStatus(void) {
    return _dWork->errorCode;
}

void DWCWrapper_SetAcceptConnect(int accept) {
    _dWork->acceptConnect = accept;
}

BOOL DWCWrapper_IsEnding(void) {
    if (_dWork == NULL) {
        return TRUE;
    }
    if (_dWork->state == DWC_WRAPPER_STATE_ENDING || _dWork->state == DWC_WRAPPER_STATE_SERVER_ERROR ||
        _dWork->state == DWC_WRAPPER_STATE_ENDED) {
        return TRUE;
    }
    return FALSE;
}

void DWCWrapper_SetReportError(int report) {
    _dWork->reportError = report;
}

void DWCWrapper_SetErrorFunc(DWCWrapperErrorFunc func, void *work) {
    _dWork->errorFunction = func;
    _dWork->errorWork = work;
}

void DWCWrapper_SetEventFunc(DWCWrapperEventFunc func, void *work) {
    _dWork->eventFunction = func;
    _dWork->eventWork = work;
}
