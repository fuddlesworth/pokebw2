// The ROM names this file btl_adapter.c.
#include "types.h"
#include "battle/client/client_adapter.h"
#include "battle/client/client_net.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"

// A command and its data, as the server sends it to a client
typedef struct {
    u16 cmd;
    u16 size;
    u8 data[0xbbc];
} BattleAdapterCommand;

// Where an adapter's last command is in its exchange: idle, to be sent, sent and waiting for the reply, replied
// 2 is unused
enum {
    BATTLE_ADAPTER_STATE_IDLE,
    BATTLE_ADAPTER_STATE_SEND,
    BATTLE_ADAPTER_STATE_WAIT_REPLY = 3,
    BATTLE_ADAPTER_STATE_REPLIED,
};

struct BattleAdapter {
    NetHandle *netHandle;
    // The client's reply to the last command, and its size
    void *returnData;
    u32 returnSize;
    // 1 once the reply has arrived
    u8 returned : 4;
    // The commands go over the link
    u8 isNet : 4;
    u8 clientId;
    // A BTL_ADAPTER_STATE_*
    u8 state;
    u8 cmd;
    BattleAdapterCommand sendCommand;
};

static BOOL SendCommand(BattleAdapter *adapter);
static BOOL IsReplyReceived(BattleAdapter *adapter);

// The battle's communication mode (BattleFieldSituation.unk18): while it is 0, the server and the client share one
// adapter per client ID; otherwise each caller gets its own
static u32 sCommMode;
static BattleAdapter *sAdapters[4];

void BattleAdapter_InitSystem(u8 commMode) {
    int i;

    for (i = 0; i < 4; i++) {
        sAdapters[i] = NULL;
    }
    sCommMode = commMode;
}

void BattleAdapter_QuitSystem(void) {
}

BattleAdapter *BattleAdapter_Create(NetHandle *netHandle, u8 clientId, BOOL isNet, HeapID heapId) {
    BattleAdapter *adapter = NULL;

    if (sAdapters[clientId] == NULL) {
        adapter = GFL_HeapAllocate(heapId, sizeof(BattleAdapter), TRUE, "btl_adapter.c", 0x7e);
        adapter->netHandle = netHandle;
        adapter->clientId = clientId;
        adapter->isNet = isNet;
        adapter->state = BATTLE_ADAPTER_STATE_IDLE;
        adapter->cmd = 0;
        adapter->returned = 0;
    }
    if (sCommMode == 0) {
        if (sAdapters[clientId] == NULL) {
            sAdapters[clientId] = adapter;
        }
        return sAdapters[clientId];
    }
    sAdapters[clientId] = adapter;
    return adapter;
}

void BattleAdapter_ResetState(BattleAdapter *adapter) {
    adapter->state = BATTLE_ADAPTER_STATE_IDLE;
    adapter->cmd = 0;
    adapter->returned = 0;
}

void BattleAdapter_Delete(BattleAdapter *adapter) {
    GFL_HeapFree(adapter);
}

void BattleAdapter_ClearNetReplies(void) {
    if (sCommMode != 0) {
        BattleNet_ResetReplies();
    }
}

void BattleAdapter_Idle(void) {
}

void BattleAdapter_SetCommand(BattleAdapter *adapter, u32 cmd, const void *data, u32 size) {
    adapter->state = BATTLE_ADAPTER_STATE_SEND;
    adapter->cmd = cmd;
    adapter->sendCommand.cmd = cmd;
    adapter->sendCommand.size = size;
    MI_CpuCopy8(data, adapter->sendCommand.data, size);
    adapter->returnData = NULL;
    adapter->returnSize = 0;
    adapter->returned = 0;
}

BOOL BattleAdapter_WaitCommand(BattleAdapter *adapter) {
    switch (adapter->state) {
    case BATTLE_ADAPTER_STATE_SEND:
        if (!SendCommand(adapter)) {
            break;
        }
        adapter->state = BATTLE_ADAPTER_STATE_WAIT_REPLY;
        // fallthrough
    case BATTLE_ADAPTER_STATE_WAIT_REPLY:
        if (!IsReplyReceived(adapter)) {
            break;
        }
        adapter->state = BATTLE_ADAPTER_STATE_REPLIED;
        // fallthrough
    case BATTLE_ADAPTER_STATE_REPLIED:
        return TRUE;
    }
    return FALSE;
}

void *BattleAdapter_GetReturnData(BattleAdapter *adapter, u32 *size) {
    if (size != NULL) {
        *size = adapter->returnSize;
    }
    return adapter->returnData;
}

void BattleAdapter_SetIdle(BattleAdapter *adapter) {
    adapter->state = BATTLE_ADAPTER_STATE_IDLE;
    if (adapter->isNet) {
        BattleNet_ResetReplies();
    }
}

static BOOL SendCommand(BattleAdapter *adapter) {
    if (adapter->isNet) {
        BattleAdapterCommand *cmd = &adapter->sendCommand;
        return BattleNet_SendServerCommand(adapter->clientId, cmd, cmd->size + 4);
    }
    return TRUE;
}

static BOOL IsReplyReceived(BattleAdapter *adapter) {
    if (adapter->isNet) {
        if (BattleNet_AreRepliesReceived()) {
            adapter->returnSize = BattleNet_GetReply(adapter->clientId, &adapter->returnData);
            adapter->returned = 1;
            return TRUE;
        }
        return FALSE;
    }
    return adapter->returned;
}

void BattleAdapter_ClearSendCommand(BattleAdapter *adapter) {
    adapter->sendCommand.cmd = 0;
    adapter->sendCommand.size = 4;
}

u8 BattleAdapter_GetRecvCommand(BattleAdapter *adapter) {
    if (adapter->isNet) {
        if (BattleNet_IsServerCommandReceived()) {
            void *buf;
            BattleAdapterCommand *recv;
            BattleNet_GetServerCommand(&buf);
            recv = buf;
            return recv->cmd;
        }
        return 0;
    }
    if (adapter->returned == 0) {
        return adapter->sendCommand.cmd;
    }
    return 0;
}

u16 BattleAdapter_GetRecvData(BattleAdapter *adapter, const void **data) {
    if (adapter->isNet) {
        void *buf;
        BattleAdapterCommand *recv;
        BattleNet_GetServerCommand(&buf);
        recv = buf;
        *data = recv->data;
        return recv->size;
    }
    *data = adapter->sendCommand.data;
    return adapter->sendCommand.size;
}

BOOL BattleAdapter_SetReturnData(BattleAdapter *adapter, const void *data, u32 size) {
    if (adapter->isNet) {
        return BattleNet_SendReply(data, size);
    }
    if (!adapter->returned) {
        adapter->returnData = data;
        adapter->returnSize = size;
        adapter->returned = 1;
    }
    return TRUE;
}
