#ifndef POKEBW2_BATTLE_BATTLE_ACTION_ORDER_H
#define POKEBW2_BATTLE_BATTLE_ACTION_ORDER_H

#include "types.h"
#include "battle/battle_action.h"
#include "struct_decls.h"

struct ActionOrderEntry {
    BattleMon *mon;
    BattleAction action;
    // The speed in bits 0-12, then three fields of 3, 6 and 3 bits
    u32 key;
    u8 clientId;
    u8 done;
    // Set while a Pursuit waits to strike a mon that is switching out
    u8 interrupting;
    u8 padding0F;
};

ActionOrderEntry *ActionOrder_SearchByMonID(BattleServerFlow *flow, u8 monId);
ActionOrderEntry *ActionOrder_SearchByMoveID(BattleServerFlow *flow, u16 moveId, u8 start);
s32 ActionOrderTool_Interrupt(BattleServerFlow *flow, ActionOrderEntry *entry, s32 start);
void ActionOrderTool_SendToLast(BattleServerFlow *flow, ActionOrderEntry *entry);

BOOL ActionOrder_InterruptReserve(BattleServerFlow *flow, u8 monId);
BOOL ActionOrder_InterruptReserveByMove(BattleServerFlow *flow, u16 moveId);
BOOL ActionOrder_SendToLast(BattleServerFlow *flow, u8 monId);
void ActionOrder_ForceDone(BattleServerFlow *flow, u8 monId);

#endif // POKEBW2_BATTLE_BATTLE_ACTION_ORDER_H
