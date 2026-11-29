// The ROM names this file btl_net.c.
#include "types.h"
#include "battle/battle_main.h"
#include "battle/client/client_net.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_chatot_voice.h"
#include "pml/pml_pokemon_party.h"
#include "system/battle/battle_setup.h"
#include "system/player/player_my_status.h"
#include "system/ui/ui_string_tool.h"

// The link battle's commands, in the order of BATTLE_NET_COMMANDS
enum {
    BATTLE_NET_COMMAND_VERSION = 0x100,
    BATTLE_NET_COMMAND_SYNC_DATA,
    BATTLE_NET_COMMAND_PARTY,
    BATTLE_NET_COMMAND_CHATTER,
    BATTLE_NET_COMMAND_PARTY_PACKET,
    BATTLE_NET_COMMAND_PLAYER_INFO,
    BATTLE_NET_COMMAND_TRAINER,
    BATTLE_NET_COMMAND_SERVER_COMMAND,
    BATTLE_NET_COMMAND_REPLY,
};

// The net id of no machine: the server's until it is decided, and a client's that no machine plays
#define BATTLE_NET_ID_NONE 40

// What a command that arrives whole is received into
typedef struct {
    u8 data[0xbb8];
    u16 size;
    // 1 until data arrives
    u16 empty;
} BattleNetRecvBuffer;

// Command 0x100: each machine's version, the highest of which becomes the server
typedef struct {
    u16 version;
    u16 clientId;
} BattleNetVersionPacket;

typedef struct {
    u8 version;
    u8 received;
} BattleNetClientVersion;

// The versions received, by net id
typedef struct {
    BattleNetClientVersion clients[4];
    u8 count;
    u8 max;
} BattleNetVersions;

// Command 0x104: a party sent for one client, the header then the data
struct BattleNetPartyPacket {
    // 4 for none
    u32 clientId : 8;
    u32 size : 24;
    u8 data[];
};

typedef struct {
    NetHandle *netHandle;
    HeapID heapId;
    u8 myNetId;
    // BATTLE_NET_ID_NONE until decided
    u8 serverNetId;
    u16 clientMask;
    u8 syncDataReceived;
    u8 numberClients;
    u8 padding0C;
    u8 serverCommandReceived;
    u8 unkE;
    u8 timingNumber;
    u8 timingPending;
    // By net id, 4 for none
    u8 clientIds[4];
    BattleMainSyncData syncData;
    BattleNetRecvBuffer serverCommand;
    // By net id
    BattleNetRecvBuffer clientReplies[4];
    // By net id, what the machine sent by the exchange: a PokemonParty, ChatotVoice or PlayerInfo
    void *recvBuffers[4];
    u32 recvSizes[4];
    // By client id
    PokemonParty *parties[4];
    // The party packet exchange's BattleNetPartyPacket as it arrives, or the trainer exchange's BattleCommTrainerData,
    // which BattleNet_GetPlayerInfo also reads as a PlayerInfo
    void *tempBuffer;
    u32 tempSize;
    union {
        BattleNetVersionPacket version;
        u32 noChatter;
    } sendBuf;
    BattleNetVersions versions;
} BattleNetWork;

static BattleNetWork *sWork;

static void RecvVersion(int netId, int size, const void *data, void *work, NetHandle *handle);
static BOOL HasMachineVersion(int netId);
static u8 GetClientNetId(u8 clientId);
static void RecvSyncData(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GetPartyRecvBuffer(int netId, void *work, int size);
static void RecvParty(int netId, int size, const void *data, void *work, NetHandle *handle);
static void ClearReplies(void);
static void FreeRecvBuffers(void);
static void *GetChatterRecvBuffer(int netId, void *work, int size);
static void RecvChatter(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GetPartyPacketRecvBuffer(int netId, void *work, int size);
static void RecvPartyPacket(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GetPlayerInfoRecvBuffer(int netId, void *work, int size);
static void RecvPlayerInfo(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GetTrainerRecvBuffer(int netId, void *work, int size);
static void RecvTrainer(int netId, int size, const void *data, void *work, NetHandle *handle);
static BattleCommTrainerData *CreateCommTrainerData(const BattleSetupTrainer *trainer, HeapID heapId);
static void FreeCommTrainerData(BattleCommTrainerData *data);
static void *GetReplyRecvBuffer(int netId, void *work, int size);
static void RecvReply(int netId, int size, const void *data, void *work, NetHandle *handle);
static void RecvServerCommand(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *GetServerCommandRecvBuffer(int netId, void *work, int size);

// Empties the receive buffers that FreeRecvBuffers frees, and forgets their clients
static inline void ClearRecvBuffers(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        sWork->recvBuffers[i] = NULL;
        sWork->recvSizes[i] = 0;
        sWork->clientIds[i] = BATTLE_CLIENT_NONE;
    }
    for (i = 0; i < 4; i++) {
        sWork->parties[i] = NULL;
    }
    sWork->tempBuffer = NULL;
    sWork->tempSize = 0;
}

void BattleNet_Init(NetHandle *netHandle, u16 clientMask, HeapID heapId) {
    u32 count;
    u32 max;
    u32 i;

    if (netHandle != NULL) {
        sWork = GFL_HeapAllocate(heapId, sizeof(BattleNetWork), TRUE, "btl_net.c", 212);
        sWork->netHandle = netHandle;
        sWork->clientMask = clientMask;
        sWork->heapId = heapId;
        sWork->myNetId = GFL_NetGetHandleNetId(netHandle);
        sWork->serverNetId = BATTLE_NET_ID_NONE;
        sWork->serverCommandReceived = FALSE;
        sWork->unkE = 0;
        for (i = 0, count = 0; i < 4; i++) {
            if ((1 << i) & clientMask) {
                count++;
            }
        }
        max = GFL_NetGetNegotiatedCount();
        if (count > max) {
            count = max;
        }
        sWork->numberClients = count;
        sWork->timingNumber = 0;
        sWork->timingPending = FALSE;
        sWork->syncDataReceived = FALSE;
        ClearRecvBuffers();
        BattleNet_StartTiming(1);
    } else {
        sWork = NULL;
    }
}

BOOL BattleNet_IsInitSynced(void) {
    if (sWork != NULL) {
        return BattleNet_CheckTiming(1) ? TRUE : FALSE;
    }
    return TRUE;
}

void BattleNet_Exit(void) {
    if (sWork != NULL) {
        FreeRecvBuffers();
        GFL_HeapFree(sWork);
    }
}

BOOL BattleNet_CheckError(void) {
    if (sWork != NULL) {
        if (GFL_NetErrorCheck()) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

// Sends this machine's version and client
BOOL BattleNet_SendVersion(u8 clientId) {
    BattleNetVersionPacket *packet = &sWork->sendBuf.version;

    packet->version = 100;
    packet->clientId = clientId;
    return GFL_NetSendCommand(sWork->netHandle, BATTLE_NET_COMMAND_VERSION, sizeof(BattleNetVersionPacket), packet);
}

// Command 0x100: records a machine's version, and once every machine's is in, makes the highest the server
static void RecvVersion(int netId, int size, const void *data, void *work, NetHandle *handle) {
    const BattleNetVersionPacket *packet = data;
    BattleNetVersions *versions = &sWork->versions;
    int i;

    if (!versions->clients[netId].received) {
        u16 version = packet->version;

        sWork->clientIds[netId] = packet->clientId;
        versions->clients[netId].version = version;
        versions->clients[netId].received = TRUE;
        if (versions->max < version) {
            versions->max = version;
        }
        versions->count++;
        if (versions->count >= sWork->numberClients) {
            sWork->serverNetId = BATTLE_NET_ID_NONE;
            for (i = 0; i < 4; i++) {
                if (versions->clients[i].received && versions->max == versions->clients[i].version) {
                    sWork->serverNetId = i;
                    return;
                }
            }
        }
    }
}

static BOOL HasMachineVersion(int netId) {
    return sWork->versions.clients[netId].received;
}

// Whether the server is decided
BOOL BattleNet_IsServerDecided(void) {
    if (sWork->serverNetId != BATTLE_NET_ID_NONE) {
        return TRUE;
    }
    return FALSE;
}

// Whether this machine is the server
BOOL BattleNet_IsServer(void) {
    if (sWork->serverNetId == sWork->myNetId) {
        return TRUE;
    }
    return FALSE;
}

// The highest version, which every machine plays by
u8 BattleNet_GetCommonVersion(void) {
    if (sWork != NULL) {
        return sWork->versions.max;
    }
    return 100;
}

// The net id of a client, or BATTLE_NET_ID_NONE
static u8 GetClientNetId(u8 clientId) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sWork->clientIds[i] == clientId) {
            return i;
        }
    }
    return BATTLE_NET_ID_NONE;
}

// Sends the server's sync data to everyone
BOOL BattleNet_SendSyncData(BattleMainSyncData *data) {
    return GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_SYNC_DATA, sizeof(BattleMainSyncData),
                                       data, 0, 0, 0);
}

// Command 0x101: keeps the first sync data that arrives
static void RecvSyncData(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (!sWork->syncDataReceived) {
        sWork->syncData = *(const BattleMainSyncData *)data;
        sWork->syncDataReceived = TRUE;
    }
}

// Copies the sync data once it has arrived
BOOL BattleNet_GetSyncData(BattleMainSyncData *data) {
    if (sWork->syncDataReceived) {
        *data = sWork->syncData;
        return TRUE;
    }
    return FALSE;
}

// Sends this machine's party to everyone
u8 BattleNet_SendParty(PokemonParty *party) {
    return GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_PARTY, PokemonParty_GetSaveDataSize(),
                                       party, 0, 1, 1);
}

// Command 0x102's buffer
static void *GetPartyRecvBuffer(int netId, void *work, int size) {
    sWork->recvBuffers[netId] = GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), size, TRUE, "btl_net.c", 462);
    return sWork->recvBuffers[netId];
}

// Command 0x102: a party has arrived
static void RecvParty(int netId, int size, const void *data, void *work, NetHandle *handle) {
    sWork->recvSizes[netId] = size;
}

// Whether every machine's data has arrived
BOOL BattleNet_ArePartiesReceived(void) {
    int i;

    for (i = 0; i < 4; i++) {
        if (HasMachineVersion(i) && sWork->recvSizes[i] == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

void BattleNet_BeginChatterExchange(void) {
    ClearReplies();
    FreeRecvBuffers();
}

// Sends this machine's Chatot cry to everyone, or a word of zero without one
BOOL BattleNet_SendChatter(void *chatter) {
    u32 size;

    if (doesChatotExist(chatter)) {
        size = ChatotVoice_GetSize();
    } else {
        size = sizeof(u32);
        chatter = &sWork->sendBuf.noChatter;
        sWork->sendBuf.noChatter = 0;
    }
    return GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_CHATTER, size, chatter, 0, 1, 1);
}

// Command 0x103's buffer: a word for no cry, which goes in the machine's reply buffer
static void *GetChatterRecvBuffer(int netId, void *work, int size) {
    if (size == sizeof(u32)) {
        return &sWork->clientReplies[netId];
    }
    sWork->recvBuffers[netId] = GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), size, TRUE, "btl_net.c", 543);
    return sWork->recvBuffers[netId];
}

// Command 0x103: a Chatot cry has arrived
static void RecvChatter(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (size == sizeof(u32)) {
        BattleNetRecvBuffer *buffer = &sWork->clientReplies[netId];

        buffer->size = size;
        buffer->empty = FALSE;
    } else {
        sWork->recvSizes[netId] = size;
    }
}

// Whether every machine's Chatot cry has arrived
BOOL BattleNet_AreChattersReceived(void) {
    int i;

    for (i = 0; i < 4; i++) {
        if (HasMachineVersion(i) && sWork->clientReplies[i].empty && sWork->recvSizes[i] == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

// A client's Chatot cry, or NULL
ChatotVoice *BattleNet_GetChatter(u8 clientId) {
    u8 netId = GetClientNetId(clientId);

    if (netId != BATTLE_NET_ID_NONE && sWork->recvSizes[netId] != 0) {
        return sWork->recvBuffers[netId];
    }
    return NULL;
}

void BattleNet_EndChatterExchange(void) {
    ClearReplies();
    FreeRecvBuffers();
}

// Sends a party for one client to everyone
BOOL BattleNet_SendPartyPacket(BattleNetPartyPacket *packet) {
    return GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_PARTY_PACKET,
                                       packet->size + sizeof(BattleNetPartyPacket), packet, 0, 1, 1);
}

// Command 0x104's buffer
static void *GetPartyPacketRecvBuffer(int netId, void *work, int size) {
    if (sWork->tempBuffer == NULL) {
        sWork->tempBuffer = GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), size, TRUE, "btl_net.c", 633);
    }
    return sWork->tempBuffer;
}

// Command 0x104: keeps the party for its client
static void RecvPartyPacket(int netId, int size, const void *data, void *work, NetHandle *handle) {
    const BattleNetPartyPacket *packet = data;

    if (sWork->parties[packet->clientId] == NULL) {
        sWork->parties[packet->clientId] =
            GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), packet->size, TRUE, "btl_net.c", 642);
    }
    MI_CpuCopy8(packet->data, sWork->parties[packet->clientId], packet->size);
    GFL_HeapFree(sWork->tempBuffer);
    sWork->tempBuffer = NULL;
}

// Whether a client's party has arrived
BOOL BattleNet_IsClientPartyReceived(u8 clientId) {
    if (sWork->parties[clientId] != NULL) {
        return TRUE;
    }
    return FALSE;
}

// A client's party, from its machine or sent for it
PokemonParty *BattleNet_GetParty(u8 clientId) {
    u8 netId = GetClientNetId(clientId);
    PokemonParty *party;
    u32 count;
    u32 i;

    if (netId != BATTLE_NET_ID_NONE) {
        return sWork->recvBuffers[netId];
    }
    party = sWork->parties[clientId];
    if (party != NULL) {
        count = PokemonParty_GetPkmCount(party);
        for (i = 0; i < count; i++) {
            PokemonParty_GetPkm(party, i);
        }
        return party;
    }
    return NULL;
}

void BattleNet_EndPartyExchange(void) {
    FreeRecvBuffers();
}

// Sends this machine's player info to everyone
BOOL BattleNet_SendPlayerInfo(PlayerInfo *info) {
    return GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_PLAYER_INFO, PlayerInfo_GetSize(),
                                       info, 0, 1, 1);
}

// Command 0x105's buffer
static void *GetPlayerInfoRecvBuffer(int netId, void *work, int size) {
    sWork->recvBuffers[netId] = GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), size, TRUE, "btl_net.c", 724);
    return sWork->recvBuffers[netId];
}

// Command 0x105: a machine's player info has arrived
static void RecvPlayerInfo(int netId, int size, const void *data, void *work, NetHandle *handle) {
    sWork->recvSizes[netId] = size;
}

// Whether every machine's player info has arrived
BOOL BattleNet_ArePlayerInfosReceived(void) {
    int i;

    for (i = 0; i < 4; i++) {
        if (HasMachineVersion(i) && sWork->recvSizes[i] == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

// A client's player info, from its machine or sent for it
PlayerInfo *BattleNet_GetPlayerInfo(u8 clientId) {
    u8 netId = GetClientNetId(clientId);

    if (netId != BATTLE_NET_ID_NONE) {
        return sWork->recvBuffers[netId];
    }
    if (sWork->tempBuffer != NULL && sWork->tempSize != 0) {
        return sWork->tempBuffer;
    }
    return NULL;
}

// Sends this machine's trainer to everyone
BOOL BattleNet_SendTrainer(BattleSetupTrainer *trainer) {
    BattleCommTrainerData *data = CreateCommTrainerData(trainer, HEAPID_TAIL(sWork->heapId));
    BOOL result = GFL_NetSendCommandToMachine(sWork->netHandle, 0xff, BATTLE_NET_COMMAND_TRAINER,
                                              sizeof(BattleCommTrainerData), data, 0, 1, 0);

    FreeCommTrainerData(data);
    return result;
}

// Command 0x106's buffer
static void *GetTrainerRecvBuffer(int netId, void *work, int size) {
    sWork->tempBuffer = GFL_HeapAllocate(HEAPID_TAIL(sWork->heapId), size, TRUE, "btl_net.c", 798);
    return sWork->tempBuffer;
}

// Command 0x106: a trainer has arrived
static void RecvTrainer(int netId, int size, const void *data, void *work, NetHandle *handle) {
    sWork->tempSize = size;
}

// Whether the trainer has arrived
BOOL BattleNet_IsTrainerReceived(void) {
    if (sWork->tempSize != 0) {
        return TRUE;
    }
    return FALSE;
}

BattleCommTrainerData *BattleNet_GetTrainer(void) {
    return sWork->tempBuffer;
}

void BattleNet_FreeTrainer(void) {
    GFL_HeapFree(sWork->tempBuffer);
    sWork->tempBuffer = NULL;
    sWork->tempSize = 0;
}

void BattleNet_EndTrainerExchange(void) {
    FreeRecvBuffers();
}

// A trainer as a link battle sends it, with its name copied out of the string buffer
static BattleCommTrainerData *CreateCommTrainerData(const BattleSetupTrainer *trainer, HeapID heapId) {
    BattleCommTrainerData *data = GFL_HeapAllocate(heapId, sizeof(BattleCommTrainerData), TRUE, "btl_net.c", 841);

    MI_CpuCopy8(trainer, data, sizeof(BattleSetupTrainer));
    MIi_CpuClear16(GFL_StringBufGetTerminator(), data->name, sizeof(data->name));
    if (trainer->name != NULL) {
        data->nameLength = GFL_StringBufGetCharCount(trainer->name);
        wcharsncpy(GFL_StringBufGetStringPtr(trainer->name), data->name, NELEMS(data->name));
    }
    return data;
}

static void FreeCommTrainerData(BattleCommTrainerData *data) {
    GFL_HeapFree(data);
}

static void FreeRecvBuffers(void) {
    int i;

    for (i = 0; i < 4; i++) {
        if (sWork->recvBuffers[i] != NULL) {
            GFL_HeapFree(sWork->recvBuffers[i]);
            sWork->recvBuffers[i] = NULL;
            sWork->recvSizes[i] = 0;
        }
    }
    for (i = 0; i < 4; i++) {
        if (sWork->parties[i] != NULL) {
            GFL_HeapFree(sWork->parties[i]);
            sWork->parties[i] = NULL;
        }
    }
    if (sWork->tempBuffer != NULL) {
        GFL_HeapFree(sWork->tempBuffer);
        sWork->tempBuffer = NULL;
        sWork->tempSize = 0;
    }
}

// Starts synchronizing every machine on a timing number
void BattleNet_StartTiming(u8 id) {
    if (sWork != NULL) {
        sWork->timingNumber = id;
        sWork->timingPending = TRUE;
        NetHandle_SendTimingPairToMachines(sWork->netHandle, id, 1, sWork->clientMask);
    }
}

// Whether every machine has reached the timing number, starting the wait if it isn't waiting
// Whether every machine has reached the timing number, starting the wait if it isn't waiting
BOOL BattleNet_CheckTiming(u8 id) {
    if (sWork != NULL) {
        if (sWork->timingPending) {
            BOOL done = NetHandle_IsTimingPairRecv(sWork->netHandle, sWork->timingNumber, 1);

            if (done) {
                sWork->timingNumber = 0;
                sWork->timingPending = FALSE;
                return done;
            }
        } else {
            NetHandle_SendTimingPairToMachines(sWork->netHandle, id, 1, sWork->clientMask);
        }
        return FALSE;
    }
    return TRUE;
}

// Sends a server command to a client's machine
BOOL BattleNet_SendServerCommand(u8 clientId, void *data, u32 size) {
    u8 netId = GetClientNetId(clientId);

    if (netId != BATTLE_NET_ID_NONE) {
        return GFL_NetSendCommandToMachine(sWork->netHandle, netId, BATTLE_NET_COMMAND_SERVER_COMMAND, size, data, 0, 0,
                                           1);
    }
    return TRUE;
}

// Whether every machine's reply has arrived
BOOL BattleNet_AreRepliesReceived(void) {
    int i;

    for (i = 0; i < 4; i++) {
        if (HasMachineVersion(i) && sWork->clientReplies[i].empty) {
            return FALSE;
        }
    }
    return TRUE;
}

// A client's reply and its size
u16 BattleNet_GetReply(u8 clientId, void **data) {
    u8 netId = GetClientNetId(clientId);
    BattleNetRecvBuffer *buffer = &sWork->clientReplies[netId];

    *data = buffer;
    return buffer->size;
}

// Command 0x108's buffer
static void *GetReplyRecvBuffer(int netId, void *work, int size) {
    return &sWork->clientReplies[netId];
}

// Command 0x108: a client's reply has arrived
static void RecvReply(int netId, int size, const void *data, void *work, NetHandle *handle) {
    BattleNetRecvBuffer *buffer = &sWork->clientReplies[netId];

    buffer->size = size;
    buffer->empty = FALSE;
    sWork->clientReplies[netId].size = size;
    sWork->clientReplies[netId].empty = FALSE;
}

void BattleNet_ResetReplies(void) {
    ClearReplies();
}

// Whether the server's command has arrived
BOOL BattleNet_IsServerCommandReceived(void) {
    return sWork->serverCommandReceived;
}

// The server's command and its size
u16 BattleNet_GetServerCommand(void **data) {
    BattleNetRecvBuffer *buffer = &sWork->serverCommand;

    *data = buffer;
    return buffer->size;
}

// Sends this machine's reply to the server
BOOL BattleNet_SendReply(void *data, u32 size) {
    BOOL result = GFL_NetSendCommandToMachine(sWork->netHandle, sWork->serverNetId, BATTLE_NET_COMMAND_REPLY, size,
                                              data, 0, 1, 1);

    if (result) {
        sWork->serverCommandReceived = FALSE;
    }
    return result;
}

// Command 0x107: the server's command has arrived
static void RecvServerCommand(int netId, int size, const void *data, void *work, NetHandle *handle) {
    if (!sWork->serverCommandReceived) {
        BattleNetRecvBuffer *buffer = &sWork->serverCommand;

        buffer->size = size;
        buffer->empty = FALSE;
        sWork->serverCommandReceived = TRUE;
    }
}

// Command 0x107's buffer
static void *GetServerCommandRecvBuffer(int netId, void *work, int size) {
    return &sWork->serverCommand;
}

static void ClearReplies(void) {
    int i;

    for (i = 0; i < 4; i++) {
        BattleNetRecvBuffer *buffer = &sWork->clientReplies[i];

        buffer->size = 0;
        buffer->empty = TRUE;
    }
}

// A party packet of a size, for no client yet
BattleNetPartyPacket *BattleNet_CreatePartyPacket(u32 size, HeapID heapId) {
    BattleNetPartyPacket *packet =
        GFL_HeapAllocate(heapId, size + sizeof(BattleNetPartyPacket), TRUE, "btl_net.c", 1143);

    packet->size = size;
    packet->clientId = BATTLE_CLIENT_NONE;
    return packet;
}

void BattleNet_FreePartyPacket(BattleNetPartyPacket *packet) {
    GFL_HeapFree(packet);
}

// Puts a client's party in a party packet
void BattleNet_SetPartyPacket(BattleNetPartyPacket *packet, PokemonParty *party, u8 clientId) {
    packet->clientId = clientId;
    MI_CpuCopy8(party, packet->data, packet->size);
}

// The link battle's commands, from 0x100
const NetCommand BATTLE_NET_COMMANDS[9] = {
    { RecvVersion, NULL },
    { RecvSyncData, NULL },
    { RecvParty, GetPartyRecvBuffer },
    { RecvChatter, GetChatterRecvBuffer },
    { RecvPartyPacket, GetPartyPacketRecvBuffer },
    { RecvPlayerInfo, GetPlayerInfoRecvBuffer },
    { RecvTrainer, GetTrainerRecvBuffer },
    { RecvServerCommand, GetServerCommandRecvBuffer },
    { RecvReply, GetReplyRecvBuffer },
};
