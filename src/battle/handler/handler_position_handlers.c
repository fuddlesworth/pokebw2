#include "battle/handler/handler_position_handlers.h"
#include "types.h"
#include "battle/battle_event.h"
#include "battle/battle_handler.h"
#include "battle/battle_pokemon_param.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"

// One entry of the position effect table: an effect and the function that returns its handlers
typedef struct PositionEventAddEntry {
    u32 effect;
    const BattleEventHandlerEntry *(*eventAdd)(u32 *numberHandlers);
} PositionEventAddEntry;

static BOOL IsPositionEffectFreeCore(u32 effect, u8 pos);
static const BattleEventHandlerEntry *EventAddPositionWish(u32 *numberHandlers);
static void HandlerPositionWish(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work);
static const BattleEventHandlerEntry *EventAddPositionLunarDance(u32 *numberHandlers);
static void HandlerPositionLunarDance(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work);
static const BattleEventHandlerEntry *EventAddPositionHealingWish(u32 *numberHandlers);
static void HandlerPositionHealingWish(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work);
static const BattleEventHandlerEntry *EventAddPositionFutureSight(u32 *numberHandlers);
static void HandlerPositionFutureSight(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work);
static const BattleEventHandlerEntry *EventAddPositionBatonPass(u32 *numberHandlers);
static void HandlerPositionBatonPass(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work);

// Each position effect and the function that returns its handlers
static const PositionEventAddEntry sPositionEventAddTable[] = {
    { 0, EventAddPositionWish },        { 1, EventAddPositionLunarDance }, { 2, EventAddPositionHealingWish },
    { 3, EventAddPositionFutureSight }, { 4, EventAddPositionBatonPass },
};

BOOL PositionEventAdd(u32 effect, u8 pos, u8 monId, const u32 *args, u8 argCount) {
    u32 i;
    u32 j;
    u32 numberHandlers;
    const BattleEventHandlerEntry *handlers;
    BattleEventItem *item;

    for (i = 0; i < NELEMS(sPositionEventAddTable); i++) {
        if (effect == sPositionEventAddTable[i].effect) {
            if (!IsPositionEffectFreeCore(effect, pos)) {
                break;
            }
            handlers = sPositionEventAddTable[i].eventAdd(&numberHandlers);
            item = BattleEvent_AddItem(BATTLE_EVENT_FACTOR_POSITION, effect, 1, 0, pos, handlers, numberHandlers);
            if (item != NULL) {
                for (j = 0; j < argCount; j++) {
                    BattleEventItem_SetWorkValue(item, j, args[j]);
                }
                BattleEventItem_SetWorkValue(item, 6, monId);
            }
            return (BOOL)item;
        }
    }
    return FALSE;
}

BOOL IsPositionEffectFree(u32 effect, u8 pos) {
    return IsPositionEffectFreeCore(effect, pos) ? FALSE : TRUE;
}

// Whether an event of the effect is already set
static BOOL IsPositionEffectFreeCore(u32 effect, u8 pos) {
    BattleEventItem *item;

    for (item = BattleEvent_SeekItem(BATTLE_EVENT_FACTOR_POSITION, pos); item != NULL;
         item = BattleEvent_GetNextItem(item)) {
        if (effect == BattleEventItem_GetSubID(item)) {
            return FALSE;
        }
    }
    return TRUE;
}

static const BattleEventHandlerEntry sHandlersPositionWish[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerPositionWish },
};

static const BattleEventHandlerEntry *EventAddPositionWish(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPositionWish);
    return sHandlersPositionWish;
}

static void HandlerPositionWish(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work) {
    BattleMon *wisher;
    BattleHandlerRecoverHPParam *recover;
    u8 wisherId;
    u8 targetId;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == BATTLE_MONID_NONE && !BattleServerFlow_CheckMatchup(flow)) {
        if (work[0] == 0) {
            work[1] = GetTurnCounter(flow);
            work[0] = 1;
            return;
        }
        if (GetTurnCounter(flow) > (u32)work[1]) {
            targetId = BattleServerFlow_PositionToMonID(flow, pos);
            if (targetId != BATTLE_MONID_NONE && !IsMonFullHP(GetBattleMon(flow, targetId))) {
                wisherId = work[6];
                wisher = GetBattleMon(flow, wisherId);
                recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, wisherId);
                recover->targetIndex = targetId;
                recover->amount = DivideMaxHPZeroCheck(wisher, 2);
                BattleHandler_StringSetup(&recover->string, 2, 0x2bc);
                BattleHandler_AddArg(&recover->string, wisherId);
                BattleHandler_PopWork(flow, recover);
            }
            BattleEventItem_Remove(item);
        }
    }
}

static const BattleEventHandlerEntry sHandlersPositionLunarDance[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPositionLunarDance },
    { BATTLE_EVENT_AFTER_MOVE, HandlerPositionLunarDance },
};

static const BattleEventHandlerEntry *EventAddPositionLunarDance(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPositionLunarDance);
    return sHandlersPositionLunarDance;
}

static void HandlerPositionLunarDance(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work) {
    u8 monId;
    BattleMon *mon;
    BOOL needsHeal;
    u32 i;
    u32 j;
    u32 moveCount;
    u32 ppUsed;
    BattleHandlerEffectAtPositionParam *effect;
    BattleHandlerRecoverHPParam *recover;
    BattleHandlerCureConditionParam *cure;
    BattleHandlerPPParam *pp;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (pos != BattleServerFlow_MonIDToPosition(flow, monId)) {
        return;
    }
    mon = GetBattleMon(flow, monId);
    needsHeal = FALSE;
    if (!IsMonFullHP(mon)) {
        needsHeal = TRUE;
    }
    if (GetBattleMonStatus(mon)) {
        needsHeal = TRUE;
    }
    moveCount = GetBattleMonMoveCount(mon);
    for (i = 0; i < moveCount; i++) {
        if (GetMovePPUsed(mon, i)) {
            needsHeal = TRUE;
        }
    }
    if (needsHeal) {
        effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
        effect->effect = BATTLE_VIEW_EFFECT_LUNAR_DANCE;
        effect->position1 = pos;
        effect->pos2 = 6;
        effect->hideMessageWindow = 1;
        BattleHandler_StringSetup(&effect->string, 2, 0x2b6);
        BattleHandler_AddArg(&effect->string, monId);
        BattleHandler_PopWork(flow, effect);

        if (!IsMonFullHP(mon)) {
            recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            recover->targetIndex = monId;
            recover->amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
            BattleHandler_PopWork(flow, recover);
        }
        if (GetBattleMonStatus(mon)) {
            cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            cure->count = 1;
            cure->monIds[0] = monId;
            cure->condition = 0x24;
            BattleHandler_PopWork(flow, cure);
        }
        moveCount = GetBattleMonMoveCount(mon);
        for (j = 0; j < moveCount; j++) {
            ppUsed = GetMovePPUsed(mon, j);
            if (ppUsed) {
                pp = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_PP, monId);
                pp->monIndex = monId;
                pp->amount = ppUsed;
                pp->moveIndex = j;
                BattleHandler_PopWork(flow, pp);
            }
        }
    }
    BattleEventItem_Remove(item);
}

static const BattleEventHandlerEntry sHandlersPositionHealingWish[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPositionHealingWish },
    { BATTLE_EVENT_AFTER_MOVE, HandlerPositionHealingWish },
};

static const BattleEventHandlerEntry *EventAddPositionHealingWish(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPositionHealingWish);
    return sHandlersPositionHealingWish;
}

static void HandlerPositionHealingWish(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work) {
    u8 monId;
    BattleMon *mon;
    BOOL needsHeal;
    BattleHandlerEffectAtPositionParam *effect;
    BattleHandlerRecoverHPParam *recover;
    BattleHandlerCureConditionParam *cure;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (pos != BattleServerFlow_MonIDToPosition(flow, monId)) {
        return;
    }
    mon = GetBattleMon(flow, monId);
    needsHeal = FALSE;
    if (!IsMonFullHP(mon)) {
        needsHeal = TRUE;
    }
    if (GetBattleMonStatus(mon)) {
        needsHeal = TRUE;
    }
    if (needsHeal) {
        effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
        effect->effect = BATTLE_VIEW_EFFECT_HEALING_WISH;
        effect->position1 = pos;
        effect->pos2 = 6;
        BattleHandler_StringSetup(&effect->string, 2, 0x2b9);
        BattleHandler_AddArg(&effect->string, monId);
        BattleHandler_PopWork(flow, effect);

        if (!IsMonFullHP(mon)) {
            recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
            recover->targetIndex = monId;
            recover->amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP) - GetBattleMonStat(mon, BATTLEMON_HP);
            BattleHandler_PopWork(flow, recover);
        }
        if (GetBattleMonStatus(mon)) {
            cure = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
            cure->count = 1;
            cure->monIds[0] = monId;
            cure->condition = 0x24;
            BattleHandler_PopWork(flow, cure);
        }
    }
    BattleEventItem_Remove(item);
}

static const BattleEventHandlerEntry sHandlersPositionFutureSight[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerPositionFutureSight },
};

static const BattleEventHandlerEntry *EventAddPositionFutureSight(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPositionFutureSight);
    return sHandlersPositionFutureSight;
}

static void HandlerPositionFutureSight(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work) {
    u8 turn;
    u8 targetId;
    u8 attackerId;
    BattleHandlerMessageParam *msg;
    BattleHandlerDelayMoveDamageParam *damage;

    if (BattleEventVar_GetValue(BATTLE_EVAR_MON) == BATTLE_MONID_NONE && !BattleServerFlow_CheckMatchup(flow)) {
        turn = GetTurnCounter(flow);
        if (turn >= work[0]) {
            targetId = BattleServerFlow_PositionToMonID(flow, pos);
            attackerId = work[6];
            if (targetId != BATTLE_MONID_NONE && targetId != attackerId && !IsFainted(GetBattleMon(flow, targetId))) {
                msg = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, attackerId);
                BattleHandler_StringSetup(&msg->string, 2, 0x438);
                BattleHandler_AddArg(&msg->string, targetId);
                BattleHandler_AddArg(&msg->string, work[1]);
                BattleHandler_PopWork(flow, msg);

                damage = BattleHandler_PushWork(flow, BATTLE_HANDLER_DELAY_MOVE_DAMAGE, attackerId);
                damage->attackerIndex = attackerId;
                damage->targetIndex = targetId;
                damage->move = work[1];
                BattleHandler_PopWork(flow, damage);
            }
            BattleEventItem_Remove(item);
        }
    }
}

static const BattleEventHandlerEntry sHandlersPositionBatonPass[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerPositionBatonPass },
};

static const BattleEventHandlerEntry *EventAddPositionBatonPass(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersPositionBatonPass);
    return sHandlersPositionBatonPass;
}

static void HandlerPositionBatonPass(BattleEventItem *item, BattleServerFlow *flow, u8 pos, s32 *work) {
    u8 monId;
    BattleHandlerBatonPassParam *param;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (monId == BattleServerFlow_PositionToMonID(flow, pos)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_BATON_PASS, BATTLE_MONID_NONE);
        param->sourceMonIndex = work[0];
        param->targetMonIndex = monId;
        BattleHandler_PopWork(flow, param);
        BattleEventItem_Remove(item);
    }
}
