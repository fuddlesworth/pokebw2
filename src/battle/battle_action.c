#include "types.h"
#include "battle/battle_action.h"
#include "battle/select/select_position_pokemon.h"

// Function names from swan.
void BattleAction_SetFightParam(BattleAction *action, u16 move, u8 target) {
    action->raw = 0;
    action->bits.action = BATTLE_ACTION_FIGHT;
    action->bits.target = target;
    action->bits.move = move;
}

void BattleAction_ChangeFightTargetPosition(BattleAction *action, u8 target) {
    if (action->bits.action == BATTLE_ACTION_FIGHT && target != BATTLE_POSITION_NONE) {
        action->bits.target = target;
    }
}

void BattleAction_SetMoveInfoFlag(BattleAction *action) {
    if (action->bits.action == BATTLE_ACTION_FIGHT) {
        action->bits.moveInfoFlag = 1;
    }
}

BOOL BattleAction_GetMoveInfoFlag(const BattleAction *action) {
    if (action->bits.action == BATTLE_ACTION_FIGHT) {
        return action->bits.moveInfoFlag;
    }
    return FALSE;
}

u16 BattleAction_GetFightMove(const BattleAction *action) {
    if (action->bits.action == BATTLE_ACTION_FIGHT) {
        return action->bits.move;
    }
    return 0;
}

void BattleAction_SetItemParam(BattleAction *action, u16 item, u8 target, u8 param) {
    action->raw = 0;
    action->item.action = BATTLE_ACTION_ITEM;
    action->item.item = item;
    action->item.target = target;
    action->item.param = param;
}

void BattleAction_SetChangeParam(BattleAction *action, u8 pos, u8 slot) {
    action->raw = 0;
    action->change.action = BATTLE_ACTION_CHANGE;
    action->change.pos = pos;
    action->change.slot = slot;
    action->change.deplete = 0;
}

void BattleAction_SetChangeDepleteParam(BattleAction *action) {
    action->raw = 0;
    action->change.action = BATTLE_ACTION_CHANGE;
    action->change.slot = 0;
    action->change.deplete = 1;
}

BOOL BattleAction_IsChangeDeplete(const BattleAction *action) {
    if (action->change.action == BATTLE_ACTION_CHANGE && action->change.deplete == 1) {
        return TRUE;
    }
    return FALSE;
}

void BattleAction_SetRotationParam(BattleAction *action, u8 target) {
    action->raw = 0;
    action->bits.action = BATTLE_ACTION_ROTATION;
    action->bits.target = target;
}

void BattleAction_SetEscape(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_ESCAPE;
}

void BattleAction_SetShift(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_SHIFT;
}

// Function name from swan.
void BattleAction_SetNull(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_NULL;
    action->raw &= 0xf;
}

void BattleAction_SetSkip(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_SKIP;
}

u32 BattleAction_GetAction(const BattleAction *action) {
    return action->bits.action;
}

void BattleAction_SetRecordTimeout(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_RECORD_TIMEOUT;
    action->raw &= 0xf;
}

void BattleAction_SetRecordError(BattleAction *action) {
    action->bits.action = BATTLE_ACTION_RECORD_ERROR;
    action->raw &= 0xf;
}
