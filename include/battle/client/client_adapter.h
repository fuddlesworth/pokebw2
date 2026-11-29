#ifndef POKEBW2_BATTLE_CLIENT_CLIENT_ADAPTER_H
#define POKEBW2_BATTLE_CLIENT_CLIENT_ADAPTER_H

// Overlay 167's btl_adapter.c, which passes the server's commands to a client and the client's replies back

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The commands that the server sends its clients through their adapters (BattleAdapter_SetCommand), named after what
// the client does: set up the view, the players' choices, play the server's commands (SC_*), quit with the client IDs,
// store the record, end the battle by its kind, and show that the time is up
enum {
    BATTLE_ACTION_COMMAND_NONE,
    BATTLE_ACTION_COMMAND_SETUP_VIEW,
    BATTLE_ACTION_COMMAND_SELECT_ROTATION,
    BATTLE_ACTION_COMMAND_SELECT_ACTION,
    BATTLE_ACTION_COMMAND_CONFIRM_SHIFT_SWITCH,
    BATTLE_ACTION_COMMAND_SELECT_CHANGE_FAINTED,
    BATTLE_ACTION_COMMAND_SELECT_CHANGE_MID_TURN,
    BATTLE_ACTION_COMMAND_CONFIRM_NEXT_POKEMON,
    BATTLE_ACTION_COMMAND_SERVER_COMMAND,
    BATTLE_ACTION_COMMAND_QUIT,
    BATTLE_ACTION_COMMAND_STORE_RECORD,
    BATTLE_ACTION_COMMAND_EXIT_TRAINER,
    BATTLE_ACTION_COMMAND_EXIT_FACILITY,
    BATTLE_ACTION_COMMAND_EXIT_COMM,
    BATTLE_ACTION_COMMAND_EXIT_WILD_WINDOW,
    BATTLE_ACTION_COMMAND_EXIT_WILD_LOSE,
    BATTLE_ACTION_COMMAND_TIME_UP,
};

// Sets up the adapters, sharing one per client unless commMode is set
void BattleAdapter_InitSystem(u8 commMode);
void BattleAdapter_QuitSystem(void);
BtlAdapter *BattleAdapter_Create(NetHandle *netHandle, u8 clientId, BOOL isNet, HeapID heapId);
void BattleAdapter_ResetState(BtlAdapter *adapter);
void BattleAdapter_Delete(BtlAdapter *adapter);
void BattleAdapter_ClearNetReplies(void);
void BattleAdapter_Idle(void);
void BattleAdapter_SetCommand(BtlAdapter *adapter, u32 cmd, const void *data, u32 size);
BOOL BattleAdapter_WaitCommand(BtlAdapter *adapter);
// The client's reply to the last command, and its size if size isn't NULL
void *BattleAdapter_GetReturnData(BtlAdapter *adapter, u32 *size);
void BattleAdapter_SetIdle(BtlAdapter *adapter);

void BattleAdapter_ClearSendCommand(BtlAdapter *adapter);
u8 BattleAdapter_GetRecvCommand(BtlAdapter *adapter);
// The data the adapter received, and its size
u16 BattleAdapter_GetRecvData(BtlAdapter *adapter, const void **data);
BOOL BattleAdapter_SetReturnData(BtlAdapter *adapter, const void *data, u32 size);

#endif // POKEBW2_BATTLE_CLIENT_CLIENT_ADAPTER_H
