#include "battle/handler/handler_side_handlers.h"
#include "types.h"
#include "battle/battle_event.h"
#include "battle/battle_handler.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/server/server_calculation.h"
#include "battle/server/server_flow.h"
#include "constants/battle.h"
#include "constants/battle_view_effects.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "pml/pml_move_tool.h"

#define NUMBER_SIDES 2
#define NUMBER_SIDE_EFFECTS 14

// One entry of the side effect table: an effect, the function that returns its handlers, and how many layers it takes
typedef struct SideEffectEventAddEntry {
    u32 effect;
    const BattleEventHandlerEntry *(*eventAdd)(u32 *numberHandlers);
    u32 maxLayers;
} SideEffectEventAddEntry;

// A side effect that is set on a side
typedef struct SideEffectSlot {
    BattleEventItem *item;
    BattleCondition cont;
    u32 turnsElapsed;
    u32 layers;
} SideEffectSlot;

static SideEffectSlot sSideEffects[NUMBER_SIDES][NUMBER_SIDE_EFFECTS];

static u8 GetSideEffectLayersOfItem(BattleEventItem *item, u32 side);
static const BattleEventHandlerEntry *EventAddSideReflect(u32 *numberHandlers);
static void HandlerSideReflect(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideLightScreen(u32 *numberHandlers);
static void HandlerSideLightScreen(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static void CommonScreenEffect(BattleServerFlow *flow, u8 side, u32 screen);
static const BattleEventHandlerEntry *EventAddSideSafeguard(u32 *numberHandlers);
static void HandlerSideSafeguardCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static void HandlerSideSafeguardFixFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideMist(u32 *numberHandlers);
static void HandlerSideMistCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static void HandlerSideMistFixFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideTailwind(u32 *numberHandlers);
static void HandlerSideTailwind(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideLuckyChant(u32 *numberHandlers);
static void HandlerSideLuckyChant(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideStealthRock(u32 *numberHandlers);
static void HandlerSideStealthRock(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideWideGuard(u32 *numberHandlers);
static void HandlerSideWideGuard(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideQuickGuard(u32 *numberHandlers);
static void HandlerSideQuickGuard(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideSpikes(u32 *numberHandlers);
static void HandlerSideSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideToxicSpikes(u32 *numberHandlers);
static void HandlerSideToxicSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideRainbow(u32 *numberHandlers);
static void HandlerSideRainbow(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static void HandlerSideRainbowShrink(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideSeaOfFire(u32 *numberHandlers);
static void HandlerSideSeaOfFire(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);
static const BattleEventHandlerEntry *EventAddSideSwamp(u32 *numberHandlers);
static void HandlerSideSwamp(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work);

// Each side effect and the function that returns its handlers
static const SideEffectEventAddEntry sSideEffectEventAddTable[NUMBER_SIDE_EFFECTS] = {
    { SIDE_CONDITION_REFLECT, EventAddSideReflect, 1 },
    { SIDE_CONDITION_LIGHT_SCREEN, EventAddSideLightScreen, 1 },
    { SIDE_CONDITION_SAFEGUARD, EventAddSideSafeguard, 1 },
    { SIDE_CONDITION_MIST, EventAddSideMist, 1 },
    { SIDE_CONDITION_TAILWIND, EventAddSideTailwind, 1 },
    { SIDE_CONDITION_LUCKY_CHANT, EventAddSideLuckyChant, 1 },
    { SIDE_CONDITION_SPIKES, EventAddSideSpikes, 3 },
    { SIDE_CONDITION_TOXIC_SPIKES, EventAddSideToxicSpikes, 2 },
    { SIDE_CONDITION_STEALTH_ROCK, EventAddSideStealthRock, 1 },
    { SIDE_CONDITION_WIDE_GUARD, EventAddSideWideGuard, 1 },
    { SIDE_CONDITION_QUICK_GUARD, EventAddSideQuickGuard, 1 },
    { SIDE_CONDITION_RAINBOW, EventAddSideRainbow, 1 },
    { SIDE_CONDITION_SEA_OF_FIRE, EventAddSideSeaOfFire, 1 },
    { SIDE_CONDITION_SWAMP, EventAddSideSwamp, 1 },
};

void SideEffectsInit(void) {
    MI_CpuFill8(sSideEffects, 0, sizeof(sSideEffects));
}

BattleEventItem *SideEffectEventAdd(u8 side, u32 effect, BattleCondition cont) {
    u32 i;
    u32 numberHandlers;
    const BattleEventHandlerEntry *handlers;
    BattleEventItem *item;
    SideEffectSlot *slot = &sSideEffects[side][effect];

    for (i = 0; i < NUMBER_SIDE_EFFECTS; i++) {
        if (effect == sSideEffectEventAddTable[i].effect) {
            if (slot->layers == 0) {
                handlers = sSideEffectEventAddTable[i].eventAdd(&numberHandlers);
                item = BattleEvent_AddItem(BATTLE_EVENT_FACTOR_SIDE, effect, 2, 0, side, handlers, numberHandlers);
                BattleEventItem_SetWorkValue(item, 6, cont.raw);
                slot->layers = 1;
                slot->turnsElapsed = 0;
                slot->cont = cont;
                slot->item = item;
                return item;
            }
            if (slot->layers < sSideEffectEventAddTable[i].maxLayers) {
                slot->layers++;
                return slot->item;
            }
        }
    }
    return NULL;
}

u32 GetSideEffectLayers(u8 side, u32 effect) {
    return sSideEffects[side][effect].layers;
}

BOOL IsSideEffectSet(u8 side, u32 effect) {
    if (sSideEffects[side][effect].item != NULL) {
        return TRUE;
    }
    return FALSE;
}

BOOL ServerDisplay_RemoveSideEffect(u8 side, u32 effect) {
    SideEffectSlot *slot = &sSideEffects[side][effect];

    if (slot->item != NULL) {
        BattleEventItem_Remove(slot->item);
        slot->item = NULL;
        slot->layers = 0;
        slot->cont.common.type = BATTLE_CONDITION_TYPE_NONE;
        return TRUE;
    }
    return FALSE;
}

void SideEffectsEndTurn(void (*callback)(u8 side, u32 effect, BattleServerFlow *flow), BattleServerFlow *flow) {
    u32 side;
    u32 effect;
    SideEffectSlot *slot;

    for (side = 0; side < NUMBER_SIDES; side++) {
        for (effect = 0; effect < NUMBER_SIDE_EFFECTS; effect++) {
            slot = &sSideEffects[side][effect];
            if (slot->layers != 0 && slot->cont.common.type == BATTLE_CONDITION_TYPE_TURNS) {
                slot->turnsElapsed++;
                if (slot->turnsElapsed >= slot->cont.common.turns) {
                    slot->layers = 0;
                    slot->cont.common.type = BATTLE_CONDITION_TYPE_NONE;
                    BattleEventItem_Remove(slot->item);
                    slot->item = NULL;
                    callback(side, effect, flow);
                }
            }
        }
    }
}

// How many layers the side effect of the item has on the side
static u8 GetSideEffectLayersOfItem(BattleEventItem *item, u32 side) {
    s32 effect = BattleEventItem_GetSubID(item);

    if (effect < NUMBER_SIDE_EFFECTS && side < NUMBER_SIDES) {
        return sSideEffects[side][effect].layers;
    }
    return 0;
}

static const BattleEventHandlerEntry sHandlersSideReflect[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerSideReflect },
};

static const BattleEventHandlerEntry *EventAddSideReflect(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideReflect);
    return sHandlersSideReflect;
}

static void HandlerSideReflect(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    CommonScreenEffect(flow, side, 1);
}

static const BattleEventHandlerEntry sHandlersSideLightScreen[] = {
    { BATTLE_EVENT_CALCULATION_DAMAGE, HandlerSideLightScreen },
};

static const BattleEventHandlerEntry *EventAddSideLightScreen(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideLightScreen);
    return sHandlersSideLightScreen;
}

static void HandlerSideLightScreen(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    CommonScreenEffect(flow, side, 2);
}

// Reflect and Light Screen cut the damage of the screen's category of moves, by a third in a double battle
static void CommonScreenEffect(BattleServerFlow *flow, u8 side, u32 screen) {
    u32 battleStyle;
    u32 multiplier;

    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER)) &&
        screen == BattleEventVar_GetValue(BATTLE_EVAR_MOVE_CATEGORY) && BattleEventVar_GetValue(0x45) == 0) {
        battleStyle = BattleServerFlow_GetBattleStyle(flow);
        if (battleStyle == BTL_STYLE_SINGLE || battleStyle == BTL_STYLE_ROTATION) {
            multiplier = 0x800;
        } else {
            multiplier = 0xa8f;
        }
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, multiplier);
    }
}

static const BattleEventHandlerEntry sHandlersSideSafeguard[] = {
    { BATTLE_EVENT_MOVE_CONDITION_CHECK_FAIL, HandlerSideSafeguardCheckFail },
    { BATTLE_EVENT_ADD_CONDITION_FAILED, HandlerSideSafeguardFixFail },
};

static const BattleEventHandlerEntry *EventAddSideSafeguard(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideSafeguard);
    return sHandlersSideSafeguard;
}

static void HandlerSideSafeguardCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 attackerId;
    u32 condition;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    if (side == GetSideFromMonID(attackerId) && attackerId != BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER)) {
        condition = BattleEventVar_GetValue(BATTLE_EVAR_CONDITION);
        if (IsBasicStatus(condition) || condition == CONDITION_CONFUSION || condition == CONDITION_YAWN) {
            work[0] = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
        }
    }
}

static void HandlerSideSafeguardFixFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    BattleHandlerMessageParam *message;
    u8 attackerId;

    if (work[0] != 0) {
        attackerId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, attackerId);
        BattleHandler_StringSetup(&message->string, 2, 0x347);
        BattleHandler_AddArg(&message->string, attackerId);
        BattleHandler_PopWork(flow, message);
        work[0] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersSideMist[] = {
    { BATTLE_EVENT_CHECK_STAT_CHANGE, HandlerSideMistCheckFail },
    { BATTLE_EVENT_STAT_CHANGE_FAILED, HandlerSideMistFixFail },
};

static const BattleEventHandlerEntry *EventAddSideMist(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideMist);
    return sHandlersSideMist;
}

static void HandlerSideMistCheckFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 targetId;

    targetId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (side == GetSideFromMonID(targetId) && (s32)BattleEventVar_GetValue(BATTLE_EVAR_AMOUNT) < 0 &&
        targetId != BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER)) {
        work[0] = BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static void HandlerSideMistFixFail(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    BattleHandlerMessageParam *message;
    u32 serial;
    u8 targetId;

    if (work[0] != 0) {
        serial = BattleEventVar_GetValue(BATTLE_EVAR_STAT_CHANGE_SERIAL);
        if (serial == 0 || work[1] != serial) {
            targetId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
            message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, targetId);
            BattleHandler_StringSetup(&message->string, 2, 0x34a);
            BattleHandler_AddArg(&message->string, targetId);
            BattleHandler_PopWork(flow, message);
            work[1] = serial;
        }
        work[0] = 0;
    }
}

static const BattleEventHandlerEntry sHandlersSideTailwind[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerSideTailwind },
};

static const BattleEventHandlerEntry *EventAddSideTailwind(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideTailwind);
    return sHandlersSideTailwind;
}

static void HandlerSideTailwind(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON))) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x2000);
    }
}

static const BattleEventHandlerEntry sHandlersSideLuckyChant[] = {
    { BATTLE_EVENT_CHECK_CRITICAL, HandlerSideLuckyChant },
};

static const BattleEventHandlerEntry *EventAddSideLuckyChant(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideLuckyChant);
    return sHandlersSideLuckyChant;
}

static void HandlerSideLuckyChant(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER))) {
        BattleEventVar_RewriteValue(BATTLE_EVAR_FAIL_FLAG, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSideStealthRock[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSideStealthRock },
};

static const BattleEventHandlerEntry *EventAddSideStealthRock(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideStealthRock);
    return sHandlersSideStealthRock;
}

static void HandlerSideStealthRock(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 monId;
    BattleMon *mon;
    u32 divisor;
    BattleHandlerDamageParam *damage;

    divisor = 2;
    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (side == GetSideFromMonID(monId)) {
        mon = GetBattleMon(flow, monId);
        switch (BattleCalculation_GetTypePairEffectiveness(TYPE_ROCK, GetPokemonType(mon))) {
        case TYPE_EFFECTIVENESS_IMMUNE:
        case TYPE_EFFECTIVENESS_QUARTER:
        default:
            divisor = 32;
            break;
        case TYPE_EFFECTIVENESS_HALF:
            divisor = 16;
            break;
        case TYPE_EFFECTIVENESS_NORMAL:
            divisor = 8;
            break;
        case TYPE_EFFECTIVENESS_DOUBLE:
            divisor = 4;
            break;
        case TYPE_EFFECTIVENESS_QUADRUPLE:
            break;
        }
        damage = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, BATTLE_MONID_NONE);
        damage->targetIndex = monId;
        damage->amount = DivideMaxHPZeroCheck(mon, divisor);
        BattleHandler_StringSetup(&damage->string, 2, 0x356);
        BattleHandler_AddArg(&damage->string, monId);
        BattleHandler_PopWork(flow, damage);
    }
}

static const BattleEventHandlerEntry sHandlersSideWideGuard[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerSideWideGuard },
};

static const BattleEventHandlerEntry *EventAddSideWideGuard(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideWideGuard);
    return sHandlersSideWideGuard;
}

static void HandlerSideWideGuard(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 targetId;
    u16 move;
    u32 target;
    BattleHandlerString *string;

    targetId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    if (side == GetSideFromMonID(targetId)) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        target = PML_MoveGetParam(move, MOVE_PARAM_TARGET);
        if (PML_MoveIsDamaging(move) && (target == MOVE_TARGET_ALL_ADJACENT || target == MOVE_TARGET_ADJACENT_FOES) &&
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
            string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
            BattleHandler_StringSetup(string, 2, 0x31d);
            BattleHandler_AddArg(string, targetId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSideQuickGuard[] = {
    { BATTLE_EVENT_CHECK_NO_EFFECT_2, HandlerSideQuickGuard },
};

static const BattleEventHandlerEntry *EventAddSideQuickGuard(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideQuickGuard);
    return sHandlersSideQuickGuard;
}

static void HandlerSideQuickGuard(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 attackerId;
    u16 move;
    BattleHandlerString *string;

    attackerId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    if (side == GetSideFromMonID(attackerId) && attackerId != BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER)) {
        move = BattleEventVar_GetValue(BATTLE_EVAR_MOVE);
        if (PML_MoveGetParam(move, MOVE_PARAM_PRIORITY) >= 1 &&
            BattleEventVar_RewriteValue(BATTLE_EVAR_NO_EFFECT_FLAG, 1)) {
            string = (BattleHandlerString *)BattleEventVar_GetValue(BATTLE_EVAR_STRING);
            BattleHandler_StringSetup(string, 2, 0x320);
            BattleHandler_AddArg(string, attackerId);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSideSpikes[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSideSpikes },
};

static const BattleEventHandlerEntry *EventAddSideSpikes(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideSpikes);
    return sHandlersSideSpikes;
}

static void HandlerSideSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 monId;
    BattleMon *mon;
    u32 divisor;
    BattleHandlerDamageParam *damage;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (side == GetSideFromMonID(monId) && !BattleServerFlow_IsFloating(flow, monId)) {
        switch (GetSideEffectLayersOfItem(item, side)) {
        case 1:
        default:
            divisor = 8;
            break;
        case 2:
            divisor = 6;
            break;
        case 3:
            divisor = 4;
            break;
        }
        damage = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, BATTLE_MONID_NONE);
        mon = GetBattleMon(flow, monId);
        damage->targetIndex = monId;
        damage->amount = DivideMaxHPZeroCheck(mon, divisor);
        BattleHandler_StringSetup(&damage->string, 2, 0x353);
        BattleHandler_AddArg(&damage->string, monId);
        BattleHandler_PopWork(flow, damage);
    }
}

static const BattleEventHandlerEntry sHandlersSideToxicSpikes[] = {
    { BATTLE_EVENT_MEMBER_IN, HandlerSideToxicSpikes },
};

static const BattleEventHandlerEntry *EventAddSideToxicSpikes(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideToxicSpikes);
    return sHandlersSideToxicSpikes;
}

// A grounded Pokémon of the side poisons itself on the spikes, and a Poison type absorbs them
static void HandlerSideToxicSpikes(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 monId;
    BattleHandlerRemoveSideEffectParam *remove;
    BattleHandlerAddConditionParam *condition;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (side == GetSideFromMonID(monId) && !BattleServerFlow_IsFloating(flow, monId)) {
        if (DoesMonHaveType(GetBattleMon(flow, monId), TYPE_POISON)) {
            remove = BattleHandler_PushWork(flow, BATTLE_HANDLER_REMOVE_SIDE_EFFECT, monId);
            remove->side = side;
            BattleHandler_InitFlags(remove->effects, sizeof(remove->effects));
            BattleHandler_SetFlag(remove->effects, SIDE_CONDITION_TOXIC_SPIKES);
            BattleHandler_PopWork(flow, remove);
        } else {
            condition = BattleHandler_PushWork(flow, BATTLE_HANDLER_ADD_CONDITION, BATTLE_MONID_NONE);
            condition->condition = CONDITION_POISON;
            if (GetSideEffectLayersOfItem(item, side) > 1) {
                condition->value = MakeConditionBadlyPoisoned();
            } else {
                condition->value = MakeConditionPermanent();
            }
            condition->targetIndex = monId;
            BattleHandler_PopWork(flow, condition);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSideRainbow[] = {
    { BATTLE_EVENT_CHECK_MOVE_ADD_CONDITION, HandlerSideRainbow },
    { BATTLE_EVENT_STAT_CHANGE_CHANCE, HandlerSideRainbow },
    { BATTLE_EVENT_GET_FLINCH_CHANCE, HandlerSideRainbowShrink },
};

static const BattleEventHandlerEntry *EventAddSideRainbow(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideRainbow);
    return sHandlersSideRainbow;
}

// Doubles the chance of a move's added effect
static void HandlerSideRainbow(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u16 chance;

    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER))) {
        chance = BattleEventVar_GetValue(BATTLE_EVAR_CHANCE) * 2;
        BattleEventVar_RewriteValue(BATTLE_EVAR_CHANCE, chance);
    }
}

static void HandlerSideRainbowShrink(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_ATTACKER))) {
        BattleEventVar_RewriteValue(0x45, 1);
    }
}

static const BattleEventHandlerEntry sHandlersSideSeaOfFire[] = {
    { BATTLE_EVENT_TURN_CHECK_BEGIN, HandlerSideSeaOfFire },
};

static const BattleEventHandlerEntry *EventAddSideSeaOfFire(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideSeaOfFire);
    return sHandlersSideSeaOfFire;
}

static void HandlerSideSeaOfFire(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    u8 monId;
    BattleMon *mon;
    BattleHandlerEffectAtPositionParam *effect;
    BattleHandlerDamageParam *damage;

    monId = BattleEventVar_GetValue(BATTLE_EVAR_MON);
    if (monId != BATTLE_MONID_NONE && BattleServerFlow_IsMonInBattle(flow, monId) &&
        !BattleServerFlow_CheckMatchup(flow) && side == GetSideFromMonID(monId)) {
        mon = GetBattleMon(flow, monId);
        if (!DoesMonHaveType(mon, TYPE_FIRE)) {
            effect = BattleHandler_PushWork(flow, BATTLE_HANDLER_EFFECT_AT_POSITION, monId);
            effect->position1 = BattleServerFlow_MonIDToPosition(flow, monId);
            effect->pos2 = 6;
            effect->effect = BATTLE_VIEW_EFFECT_SEA_OF_FIRE;
            BattleHandler_PopWork(flow, effect);

            damage = BattleHandler_PushWork(flow, BATTLE_HANDLER_DAMAGE, BATTLE_MONID_NONE);
            damage->targetIndex = monId;
            damage->amount = DivideMaxHPZeroCheck(mon, 8);
            BattleHandler_StringSetup(&damage->string, 2, 0x484);
            BattleHandler_AddArg(&damage->string, monId);
            BattleHandler_PopWork(flow, damage);
        }
    }
}

static const BattleEventHandlerEntry sHandlersSideSwamp[] = {
    { BATTLE_EVENT_CALCULATION_SPEED, HandlerSideSwamp },
};

static const BattleEventHandlerEntry *EventAddSideSwamp(u32 *numberHandlers) {
    *numberHandlers = NELEMS(sHandlersSideSwamp);
    return sHandlersSideSwamp;
}

static void HandlerSideSwamp(BattleEventItem *item, BattleServerFlow *flow, u8 side, s32 *work) {
    if (side == GetSideFromMonID(BattleEventVar_GetValue(BATTLE_EVAR_MON))) {
        BattleEventVar_MulValue(BATTLE_EVAR_RATIO, 0x400);
    }
}
