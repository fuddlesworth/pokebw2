// The ROM names this file compatible_irc_sys.c.
#include "types.h"
#include "app/ui/ui_error_window_screen.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "constants/pokemon.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "nitro/math.h"
#include "nitro/mi.h"
#include "nitro/os.h"
#include "nitro/rtc.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"

// compatible_irc_sys.c, a ROM name: the infrared link under the compatibility checker's screens. It sets up the
// network, negotiates with the other player, and exchanges the numbers and the profiles that the checker compares. The
// names are descriptive guesses

// The commands of the link: the other player's id, a reply to it, and the count. They go after the base 0xd00
enum {
    COMMAND_ID = 0xd00,
    COMMAND_ID_REPLY,
    COMMAND_COUNT,
};
// And those of the profile exchange, after the base 0x1000
// 0x1002 is received, and sets a flag nothing reads, but never sent
enum {
    COMMAND_SELECTION = 0x1000,
    COMMAND_PING,
    COMMAND_PROFILE = 0x1003,
};

// What is exchanged besides the profiles: a selection of two numbers, and a ping
typedef struct {
    CompatibleIrcSystem *sys;
    int state;
    u8 recvSelection[8];
    u32 sentSelection[2];
    BOOL selectionReceived;
    BOOL pingReceived;
    BOOL unk20;
    BOOL profileReceived;
    CompatibleIrcProfile *ownProfile;
    CompatibleIrcProfile *recvProfileOwn;
    CompatibleIrcProfile *recvProfilePeer;
} CompatibleIrcSync;

struct CompatibleIrcSystem {
    GameData *gameData;
    CompatibleIrcSync sync;
    int sentCount;
    int receivedCount;
    int irTimeoutFrames;
    int state;
    u8 unk48[4];
    u32 negotiatedBits;
    BOOL connected;
    BOOL netEnded;
    u8 unk58[0x10];
    u32 ids[2];
    BOOL idsReplied;
    BOOL syncStarted;
    BOOL disabled;
    u8 unk7C[6];
    u16 timer;
    BOOL negotiating;
    u16 heapId;
    u8 unk8A[2];
};

static BOOL CompatibleIrcSystem_Send(CompatibleIrcSystem *sys, int command, u16 size, const void *data);
static void CompatibleIrcSystem_OnNegotiated(void *work, int netId);
static void *CompatibleIrcSystem_GetInfo(void *work);
static int CompatibleIrcSystem_GetInfoSize(void *work);
static BOOL CompatibleIrcSystem_IsSameGame(u32 base, u32 beaconBase);
static void CompatibleIrcSystem_OnDisconnect(void *work);
static void CompatibleIrcSystem_NetInitDone(void *work);
static void CompatibleIrcSystem_NetExitDone(void *work);
static void CompatibleIrcSystem_RecvId(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSystem_RecvIdReply(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSystem_RecvCount(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSync_Init(CompatibleIrcSync *sync, CompatibleIrcSystem *sys, HeapID heapId);
static void CompatibleIrcSync_Exit(CompatibleIrcSync *sync);
static BOOL CompatibleIrcSync_SendSelection(CompatibleIrcSync *sync, u32 a, u32 b);
static BOOL CompatibleIrcSync_PollSelection(CompatibleIrcSync *sync);
static BOOL CompatibleIrcSync_SendPing(CompatibleIrcSync *sync);
static BOOL CompatibleIrcSync_PollPing(CompatibleIrcSync *sync);
static BOOL CompatibleIrcSync_ExchangeProfiles(CompatibleIrcSync *sync, GameSystem *gsys);
static void CompatibleIrcSync_GetPeerProfile(CompatibleIrcSync *sync, CompatibleIrcProfile *dest);
static void CompatibleIrcSync_RecvSelection(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSync_RecvPing(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSync_RecvUnk20(int netId, int size, const void *data, void *work, NetHandle *handle);
static void CompatibleIrcSync_RecvProfile(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *CompatibleIrcSync_GetProfileBuffer(int netId, void *work, int size);

// The commands of the link, and then of the exchanges
static const NetCommand sCompatibleIrcSystemCommands[] = {
    { CompatibleIrcSystem_RecvId, NULL },
    { CompatibleIrcSystem_RecvIdReply, NULL },
    { CompatibleIrcSystem_RecvCount, NULL },
};

static const NetCommand sCompatibleIrcSyncCommands[] = {
    { CompatibleIrcSync_RecvSelection, NULL },
    { CompatibleIrcSync_RecvPing, NULL },
    { CompatibleIrcSync_RecvUnk20, NULL },
    { CompatibleIrcSync_RecvProfile, CompatibleIrcSync_GetProfileBuffer },
};

static const GFLNetInitData sCompatibleIrcSystemNetInit = {
    sCompatibleIrcSystemCommands,
    NELEMS(sCompatibleIrcSystemCommands),
    NULL,
    CompatibleIrcSystem_OnNegotiated,
    NULL,
    NULL,
    CompatibleIrcSystem_GetInfo,
    CompatibleIrcSystem_GetInfoSize,
    CompatibleIrcSystem_IsSameGame,
    NULL,
    (void (*)(NetHandle *, int, void *))ErrorWindowScreen_Show,
    CompatibleIrcSystem_OnDisconnect,
    NULL,
    { 0 },
    NULL,
    NULL,
    0,
    { 1, 0, 0, 0, 0x32, 0x05, 0, 0 },
    HEAPID_USER,
    0xd,
    0xf,
    0x10,
    0xf0,
    0,
    2,
    0x20,
    0x10,
    1,
    0,
    GFL_NET_TYPE_IRC,
    1,
    0xd,
    { 0x2c, 1, 0, 0 },
    0,
    0,
};

// What the other player's beacon says of this game
static u32 sCompatibleIrcSystemInfo = 13;

// The steps of the functions that run over several frames, each with the state it keeps in the work
enum {
    START_INIT,
    START_WAIT,
    START_SYNC_INIT,
    START_DONE,
};

enum {
    END_EXIT_SYNC,
    END_EXIT_NET,
    END_WAIT_NET,
    END_DONE,
};

enum {
    NEGOTIATE_START,
    NEGOTIATE_WAIT,
    NEGOTIATE_DONE,
};

enum {
    TIMING_SEND,
    TIMING_WAIT,
    TIMING_DONE,
};

enum {
    IDS_SEND,
    IDS_CHECK,
    IDS_REPLY,
    IDS_WAIT_REPLY,
    IDS_DONE,
};

enum {
    PROFILE_SEND,
    PROFILE_WAIT,
};

CompatibleIrcSystem *CompatibleIrcSystem_Create(int irTimeoutFrames, GameData *gameData, HeapID heapId, BOOL disabled) {
    CompatibleIrcSystem *sys =
        GFL_HeapAllocate(heapId, sizeof(CompatibleIrcSystem), FALSE, "compatible_irc_sys.c", 275);

    MI_CpuFill8(sys, 0, sizeof(CompatibleIrcSystem));
    sys->irTimeoutFrames = irTimeoutFrames;
    sys->heapId = heapId;
    sys->syncStarted = FALSE;
    sys->disabled = disabled;
    sys->gameData = gameData;
    return sys;
}

void CompatibleIrcSystem_Free(CompatibleIrcSystem *sys) {
    GFL_HeapFree(sys);
}

BOOL CompatibleIrcSystem_StartNet(CompatibleIrcSystem *sys) {
    GFLNetInitData init;

    if (sys->disabled) {
        return TRUE;
    }
    switch (sys->state) {
    case START_INIT:
        // The first branch's state is overwritten by the state 1 below, as in the original
        if (GFL_NetIsInitialized()) {
            sys->state = START_SYNC_INIT;
        } else {
            init = sCompatibleIrcSystemNetInit;
            init.irTimeout.frames = sys->irTimeoutFrames;
            GFL_NetInit(&init, CompatibleIrcSystem_NetInitDone, sys);
        }
        sys->state = START_WAIT;
        break;
    case START_WAIT:
        if (GFL_NetIsInitialized()) {
            sys->state = START_SYNC_INIT;
        }
        break;
    case START_SYNC_INIT:
        CompatibleIrcSync_Init(&sys->sync, sys, sys->heapId);
        sys->syncStarted = TRUE;
        sys->state = START_DONE;
        break;
    case START_DONE:
        sys->state = START_INIT;
        return TRUE;
    }
    return FALSE;
}

BOOL CompatibleIrcSystem_EndNet(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    switch (sys->state) {
    case END_EXIT_SYNC:
        if (sys->syncStarted) {
            CompatibleIrcSync_Exit(&sys->sync);
            sys->syncStarted = FALSE;
        }
        sys->netEnded = FALSE;
        sys->state = END_EXIT_NET;
        break;
    case END_EXIT_NET:
        if (GFL_NetExit(CompatibleIrcSystem_NetExitDone)) {
            sys->state = END_WAIT_NET;
        } else {
            sys->state = END_DONE;
        }
        break;
    case END_WAIT_NET:
        if (sys->netEnded) {
            sys->state = END_DONE;
        }
        break;
    case END_DONE:
        sys->state = END_EXIT_SYNC;
        return TRUE;
    }
    return FALSE;
}

BOOL CompatibleIrcSystem_StartNegotiation(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    switch (sys->state) {
    case NEGOTIATE_START:
        GFL_NetChangeoverConnect(NULL);
        sys->state = NEGOTIATE_WAIT;
        sys->negotiating = TRUE;
        sys->connected = FALSE;
        sys->negotiatedBits = 0;
        break;
    case NEGOTIATE_WAIT:
        if (sys->connected) {
            sys->negotiating = FALSE;
            sys->state = NEGOTIATE_DONE;
        }
        break;
    case NEGOTIATE_DONE:
        sys->state = NEGOTIATE_START;
        return TRUE;
    }
    return FALSE;
}

BOOL CompatibleIrcSystem_Sync(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    switch (sys->state) {
    case TIMING_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 0xe, 0xd);
        sys->state = TIMING_WAIT;
        break;
    case TIMING_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 0xe, 0xd)) {
            sys->state = TIMING_DONE;
        }
        break;
    case TIMING_DONE:
        sys->state = TIMING_SEND;
        return TRUE;
    }
    return FALSE;
}

BOOL CompatibleIrcSystem_IsConnected(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    return sys->connected;
}

BOOL CompatibleIrcSystem_ExchangeIds(CompatibleIrcSystem *sys, u32 value) {
    int i;

    if (sys->disabled) {
        return TRUE;
    }
    switch (sys->state) {
    case IDS_SEND:
        sys->idsReplied = FALSE;
        if (CompatibleIrcSystem_Send(sys, COMMAND_ID, 4, &value)) {
            sys->state = IDS_CHECK;
        }
        break;
    case IDS_CHECK:
        if (GFL_NetIsParent()) {
            for (i = 0; i < 2; i++) {
                if (value != sys->ids[i]) {
                    break;
                }
            }
            if (i == 2) {
                sys->state = IDS_REPLY;
            }
        } else {
            sys->state = IDS_WAIT_REPLY;
        }
        break;
    case IDS_REPLY:
        if (CompatibleIrcSystem_Send(sys, COMMAND_ID_REPLY, 4, &value)) {
            sys->state = IDS_DONE;
        }
        break;
    case IDS_WAIT_REPLY:
        if (sys->idsReplied) {
            sys->state = IDS_DONE;
        }
        break;
    case IDS_DONE:
        sys->state = IDS_SEND;
        return TRUE;
    }
    return FALSE;
}

void CompatibleIrcSystem_ResetState(CompatibleIrcSystem *sys) {
    sys->state = 0;
}

void CompatibleIrcSystem_ResetCounts(CompatibleIrcSystem *sys) {
    sys->receivedCount = 0;
    sys->sentCount = 0;
}

void CompatibleIrcSystem_SetCount(CompatibleIrcSystem *sys, int count) {
    sys->sentCount = count;
}

BOOL CompatibleIrcSystem_Update(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    if (sys->timer++ > 180) {
        sys->timer = 0;
        if (!NetSystem_HasQueuedCommand(COMMAND_COUNT, GFL_NetGetHandleNetId(NetHandle_GetOwn()))) {
            return CompatibleIrcSystem_SendCount(sys);
        }
    }
    return FALSE;
}

BOOL CompatibleIrcSystem_SendCount(CompatibleIrcSystem *sys) {
    int dest;
    u8 sendId;

    if (sys->disabled) {
        return TRUE;
    }
    dest = GFL_NetGetHandleNetId(NetHandle_GetOwn());
    if (dest == 0) {
        sendId = TRUE;
    } else {
        sendId = FALSE;
    }
    if (!NetSystem_HasQueuedCommand(COMMAND_COUNT, dest)) {
        return CompatibleIrcSystem_SendEx(sys, COMMAND_COUNT, 4, &sys->sentCount, sendId, 0, 0, TRUE);
    }
    return FALSE;
}

int CompatibleIrcSystem_GetPendingCount(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return 0;
    }
    return sys->sentCount - sys->receivedCount;
}

static BOOL CompatibleIrcSystem_Send(CompatibleIrcSystem *sys, int command, u16 size, const void *data) {
    if (sys->disabled) {
        return TRUE;
    }
    return GFL_NetSendCommand(NetHandle_GetOwn(), command, size, data);
}

BOOL CompatibleIrcSystem_SendEx(CompatibleIrcSystem *sys, u16 command, u32 size, const void *data, u8 sendId,
                                u32 unused, BOOL noDuplicate, BOOL noCopy) {
    if (sys->disabled) {
        return TRUE;
    }
    return GFL_NetSendCommandToMachine(NetHandle_GetOwn(), sendId, command, size, data, unused, noDuplicate, noCopy);
}

void CompatibleIrcSystem_AddCommands(CompatibleIrcSystem *sys, int base, const NetCommand *list, int count,
                                     void *work) {
    if (!sys->disabled) {
        NetCommand_AddTable(base, list, count, work);
    }
}

void CompatibleIrcSystem_RemoveCommands(CompatibleIrcSystem *sys, int base) {
    if (!sys->disabled) {
        NetCommand_RemoveTable(base);
    }
}

BOOL CompatibleIrcSystem_SendSelection(CompatibleIrcSystem *sys, u32 a, u32 b) {
    if (sys->disabled) {
        return TRUE;
    }
    return CompatibleIrcSync_SendSelection(&sys->sync, a, b);
}

BOOL CompatibleIrcSystem_PollSelection(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    return CompatibleIrcSync_PollSelection(&sys->sync);
}

BOOL CompatibleIrcSystem_SendPing(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    return CompatibleIrcSync_SendPing(&sys->sync);
}

BOOL CompatibleIrcSystem_PollPing(CompatibleIrcSystem *sys) {
    if (sys->disabled) {
        return TRUE;
    }
    return CompatibleIrcSync_PollPing(&sys->sync);
}

BOOL CompatibleIrcSystem_ExchangeProfiles(CompatibleIrcSystem *sys, GameSystem *gsys) {
    if (sys->disabled) {
        return TRUE;
    }
    return CompatibleIrcSync_ExchangeProfiles(&sys->sync, gsys);
}

void CompatibleIrcSystem_GetPeerProfile(CompatibleIrcSystem *sys, CompatibleIrcProfile *dest) {
    if (!sys->disabled) {
        CompatibleIrcSync_GetPeerProfile(&sys->sync, dest);
    }
}

void CompatibleIrcSystem_BuildProfile(GameSystem *gsys, CompatibleIrcProfile *profile) {
    OSOwnerInfo owner;
    GameData *gameData;
    PlayerInfo *trainer;
    PokemonParty *party;
    PartyPkm *pkm;
    RTCDate date;
    BOOL isFourteenth;

    OS_GetOwnerInfo(&owner);
    gameData = GSYS_GetGameData(gsys);
    trainer = GetGameDataPlayerInfo(gameData);
    profile->birthMonth = owner.birthday.month;
    profile->birthDay = owner.birthday.day;
    PlayerInfo_Copy(trainer, &profile->trainer);
    party = GameData_GetParty(gameData);
    isFourteenth = FALSE;
    pkm = PokemonParty_GetPkm(party, 0);
    profile->species = PokemonParty_GetParam(pkm, PKM_PARAM_SPECIES, NULL);
    profile->form = PokemonParty_GetParam(pkm, PKM_PARAM_FORM, NULL);
    profile->sex = PokemonParty_GetParam(pkm, PKM_PARAM_SEX, NULL);
    profile->isEgg = PokemonParty_GetParam(pkm, PKM_PARAM_IS_EGG, NULL);
    RTC_GetCachedDate(&date);
    if (date.day == 14) {
        isFourteenth = TRUE;
    }
    profile->isFourteenth = isFourteenth;
    profile->date = (date.year << 24) | ((date.month & 0xff) << 16) | ((date.day & 0xff) << 8) | date.week;
}

static void CompatibleIrcSystem_OnNegotiated(void *work, int netId) {
    CompatibleIrcSystem *sys = work;

    sys->negotiatedBits |= 1 << netId;
    if (MATH_CountPopulation(sys->negotiatedBits) >= 2) {
        sys->connected = TRUE;
    }
}

static void *CompatibleIrcSystem_GetInfo(void *work) {
    return &sCompatibleIrcSystemInfo;
}

static int CompatibleIrcSystem_GetInfoSize(void *work) {
    return 4;
}

static BOOL CompatibleIrcSystem_IsSameGame(u32 base, u32 beaconBase) {
    if (base == beaconBase) {
        return TRUE;
    }
    return FALSE;
}

static void CompatibleIrcSystem_OnDisconnect(void *work) {
    CompatibleIrcSystem *sys = work;

    sys->connected = FALSE;
}

static void CompatibleIrcSystem_NetInitDone(void *work) {
}

static void CompatibleIrcSystem_NetExitDone(void *work) {
    CompatibleIrcSystem *sys = work;

    sys->netEnded = TRUE;
}

static void CompatibleIrcSystem_RecvId(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSystem *sys = work;
    u32 id;

    if (GFL_NetIsParent()) {
        MI_CpuCopy8(data, &id, 4);
        sys->ids[netId] = id;
    }
}

static void CompatibleIrcSystem_RecvIdReply(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSystem *sys = work;

    if (handle == NetHandle_GetOwn()) {
        sys->idsReplied = TRUE;
    }
}

static void CompatibleIrcSystem_RecvCount(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSystem *sys = work;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            MI_CpuCopy8(data, &sys->receivedCount, 4);
        }
    }
}

static void CompatibleIrcSync_Init(CompatibleIrcSync *sync, CompatibleIrcSystem *sys, HeapID heapId) {
    MI_CpuFill8(sync, 0, sizeof(CompatibleIrcSync));
    sync->sys = sys;
    sync->ownProfile = GFL_HeapAllocate(heapId, sizeof(CompatibleIrcProfile), FALSE, "compatible_irc_sys.c", 1403);
    MI_CpuFill8(sync->ownProfile, 0, sizeof(CompatibleIrcProfile));
    sync->recvProfileOwn = GFL_HeapAllocate(heapId, sizeof(CompatibleIrcProfile), FALSE, "compatible_irc_sys.c", 1405);
    MI_CpuFill8(sync->recvProfileOwn, 0, sizeof(CompatibleIrcProfile));
    sync->recvProfilePeer = GFL_HeapAllocate(heapId, sizeof(CompatibleIrcProfile), FALSE, "compatible_irc_sys.c", 1407);
    MI_CpuFill8(sync->recvProfilePeer, 0, sizeof(CompatibleIrcProfile));
    CompatibleIrcSystem_AddCommands(sys, 0x1000, sCompatibleIrcSyncCommands, NELEMS(sCompatibleIrcSyncCommands), sync);
}

static void CompatibleIrcSync_Exit(CompatibleIrcSync *sync) {
    CompatibleIrcSystem_RemoveCommands(sync->sys, 0x1000);
    GFL_HeapFree(sync->ownProfile);
    GFL_HeapFree(sync->recvProfileOwn);
    GFL_HeapFree(sync->recvProfilePeer);
    MI_CpuFill8(sync, 0, sizeof(CompatibleIrcSync));
}

static BOOL CompatibleIrcSync_SendSelection(CompatibleIrcSync *sync, u32 a, u32 b) {
    sync->sentSelection[1] = a;
    sync->sentSelection[0] = b;
    if (CompatibleIrcSystem_Send(sync->sys, COMMAND_SELECTION, 8, sync->sentSelection)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CompatibleIrcSync_PollSelection(CompatibleIrcSync *sync) {
    if (sync->selectionReceived == TRUE) {
        sync->selectionReceived = FALSE;
        return TRUE;
    }
    return FALSE;
}

static BOOL CompatibleIrcSync_SendPing(CompatibleIrcSync *sync) {
    // The ping carries no data, only its arrival counts
    u32 ping;

    if (CompatibleIrcSystem_Send(sync->sys, COMMAND_PING, 4, &ping)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL CompatibleIrcSync_PollPing(CompatibleIrcSync *sync) {
    if (sync->pingReceived == TRUE) {
        sync->pingReceived = FALSE;
        return TRUE;
    }
    return FALSE;
}

static BOOL CompatibleIrcSync_ExchangeProfiles(CompatibleIrcSync *sync, GameSystem *gsys) {
    switch (sync->state) {
    case PROFILE_SEND:
        if (gsys != NULL) {
            CompatibleIrcSystem_BuildProfile(gsys, sync->ownProfile);
        } else {
            return TRUE;
        }
        if (CompatibleIrcSystem_SendEx(sync->sys, COMMAND_PROFILE, sizeof(CompatibleIrcProfile), sync->ownProfile, 0xff,
                                       0, 0, TRUE)) {
            sync->state = PROFILE_WAIT;
        }
        break;
    case PROFILE_WAIT:
        if (sync->profileReceived) {
            sync->profileReceived = FALSE;
            sync->state = PROFILE_SEND;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void CompatibleIrcSync_GetPeerProfile(CompatibleIrcSync *sync, CompatibleIrcProfile *dest) {
    *dest = *sync->recvProfilePeer;
}

static void CompatibleIrcSync_RecvSelection(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSync *sync = work;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            MI_CpuCopy8(data, sync->recvSelection, 8);
            sync->selectionReceived = TRUE;
        }
    }
}

static void CompatibleIrcSync_RecvPing(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSync *sync = work;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            sync->pingReceived = TRUE;
        }
    }
}

static void CompatibleIrcSync_RecvUnk20(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSync *sync = work;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            sync->unk20 = TRUE;
        }
    }
}

static void CompatibleIrcSync_RecvProfile(int netId, int size, const void *data, void *work, NetHandle *handle) {
    CompatibleIrcSync *sync = work;
    const CompatibleIrcProfile *profile = data;

    if (sync->sys->gameData != NULL) {
        PlayerInfo *info = GameData_GetPlayerInfoByNetID(sync->sys->gameData, netId);

        MI_CpuCopy8(&profile->trainer, info, PlayerInfo_GetSize());
    }
    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            sync->profileReceived = TRUE;
        }
    }
}

static void *CompatibleIrcSync_GetProfileBuffer(int netId, void *work, int size) {
    CompatibleIrcSync *sync = work;

    if (netId == NetSystem_GetNetId()) {
        return sync->recvProfileOwn;
    }
    return sync->recvProfilePeer;
}
