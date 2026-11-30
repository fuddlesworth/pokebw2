#include "types.h"
#include "battle/battle_event.h"
#include "battle/battle_handler.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_result.h"
#include "battle/battle_tables.h"
#include "battle/handler/handler_ability_handlers.h"
#include "battle/handler/handler_common.h"
#include "battle/handler/handler_side_handlers.h"
#include "battle/record/record_battle_pokemon_set.h"
#include "battle/record/record_faint_record.h"
#include "battle/select/select_position_pokemon.h"
#include "battle/server/server.h"
#include "battle/server/server_command.h"
#include "battle/server/server_flow.h"
#include "battle/server/server_flow_sub.h"
#include "battle/server/server_handler_work.h"
#include "constants/abilities.h"
#include "constants/battle.h"
#include "constants/items.h"
#include "constants/moves.h"
#include "constants/pokemon.h"
#include "constants/types.h"
#include "gfl/gfl_gf_standard.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_party.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_rtc.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_high_link.h"

static u8 CollectTargetsSingle(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets);
static u8 GetCurseTargetPosition(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, u8 pos,
                                 u8 targetPosition);
static u8 CollectTargetsDouble(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets);
static u8 CollectTargetsTriple(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets);
static BOOL RetargetFromFaintedFoe(BattleServerFlow *flow, u32 style, BattleMon *mon, BattleFlowMoveParam *param,
                                   u8 target, BattleMonSet *targets);
static BattleMon *GetOpposingMonAt(BattleServerFlow *flow, u8 pos, u8 index);
static BattleMon *GetAllyMonAt(BattleServerFlow *flow, u8 pos);
static u8 RedirectMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u8 targetId);
static u8 ServerEvent_DecideMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param);
static u8 ServerEvent_BaitMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u8 targetId);
static u32 ScaleExpGainedByLevel(BattleMon *mon, u32 exp, u16 level, u16 defeatedLevel);
static void AddEVs(BattleMon *mon, BattleMon *defeated, BattleFlowExpEntry *entry);
static BOOL ThrowBall(BattleServerFlow *flow, BattleMon *mon, u16 item);
static BOOL CheckBallCapture(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 item, u8 *shakes,
                             u8 *critical);
static fx32 GetDarkGrassCaptureMod(BattleServerFlow *flow);
static fx32 GetBallCaptureMod(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 item);
static BOOL CheckCriticalCapture(BattleServerFlow *flow, fx32 value);
static BOOL BagItemCureSleep(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCurePoison(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureBurn(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureFreeze(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureParalysis(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureConfusion(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureInfatuation(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemGuardSpec(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRevive(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseAttack(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseDefense(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseSpecialAttack(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseSpecialDefense(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseSpeed(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseAccuracy(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemDireHit(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRestorePP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 slot);
static BOOL BagItemRestoreAllPP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRestoreHP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemCureCondition(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u32 condition);
static BOOL BagItemCureMentalConditions(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemRaiseStat(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u32 stat);
static BOOL BagItemItemUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemAbilityUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemItemDrop(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL BagItemResetUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
static BOOL HasFaintedMonOfSpecies(BattleParty *party, s16 species);
static BOOL HasFaintedMonOfOtherSpecies(BattleParty *party, s16 species);
static s32 CountFaintedMons(BattleParty *party);
static BOOL IsPartyAllFainted(BattleParty *party);
static s16 GetRulesTargetSpecies(BattleMainModule *mainModule, const BattleScriptedRules *rules);
static s32 GetLastRuleOutcome(const s32 *outcomes);
static s32 CheckRulesTurnLimit(BattleMainModule *mainModule, BOOL won);
static u32 JudgeByRemainingMons(BattleServerFlow *flow, const u8 *alive, const u8 *total, u8 side);
static void GetSideHP(BattleServerFlow *flow, s32 *hp, s32 *percent, u8 side);

// Fills targets with the mons a move hits, from its target type and the battle style
u8 CollectMoveTargets(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                      BattleMonSet *targets) {
    u32 style;
    u8 redirect;
    u8 count;
    BattleMon *first;

    style = BattleSetup_GetBattleStyle(flow->mainModule);
    redirect = BATTLE_MONID_NONE;
    if (!param->flags.reflected) {
        redirect = ServerEvent_DecideMoveTarget(flow, mon, param);
    }
    BattleMonSet_Clear(targets);
    flow->targetPosition = 6;
    switch (style) {
    case BTL_STYLE_SINGLE:
    default:
        count = CollectTargetsSingle(flow, mon, target, param, redirect, targets);
        break;
    case BTL_STYLE_DOUBLE:
        count = CollectTargetsDouble(flow, mon, target, param, redirect, targets);
        break;
    case BTL_STYLE_TRIPLE:
        count = CollectTargetsTriple(flow, mon, target, param, redirect, targets);
        break;
    case BTL_STYLE_ROTATION:
        count = CollectTargetsSingle(flow, mon, target, param, redirect, targets);
        break;
    }
    if (count == 1) {
        first = BattleMonSet_Get(targets, 0);
        if (first != NULL) {
            flow->targetPosition = BattlePositionPokemon_GetPositionOfMon(&flow->positionPokemon, GetMonID(first));
        }
        if (!RetargetFromFaintedFoe(flow, style, mon, param, target, targets)) {
            count = 0;
        }
    }
    return count;
}

// The targets in a single or rotation battle
static u8 CollectTargetsSingle(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets) {
    u8 pos;

    pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
    switch (param->targetType) {
    case MOVE_TARGET_SELECTED:
    case MOVE_TARGET_FOE:
    case MOVE_TARGET_ALL_ADJACENT:
    case MOVE_TARGET_ADJACENT_FOES:
    case MOVE_TARGET_RANDOM_FOE:
        BattleMonSet_Add(targets, redirect == BATTLE_MONID_NONE ? GetOpposingMonAt(flow, pos, 0)
                                                                : GetPokemonParam(flow->pokemonCon, redirect));
        return 1;
    case MOVE_TARGET_USER_OR_ALLY:
    case MOVE_TARGET_USER:
        if (redirect == BATTLE_MONID_NONE) {
            BattleMonSet_Add(targets, mon);
        } else {
            BattleMonSet_Add(targets, GetPokemonParam(flow->pokemonCon, redirect));
        }
        return 1;
    case MOVE_TARGET_ALL:
        BattleMonSet_Add(targets, mon);
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 0));
        return 2;
    case MOVE_TARGET_DEPENDS:
        if (redirect != BATTLE_MONID_NONE) {
            BattleMonSet_Add(targets, GetPokemonParam(flow->pokemonCon, redirect));
            return 1;
        }
        return 0;
    }
    return 0;
}

// Curse picks its own target: the user itself, or a foe for a Ghost type
static u8 GetCurseTargetPosition(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, u8 pos,
                                 u8 targetPosition) {
    u16 move = param->move;

    if (move == MOVE_CURSE) {
        if (param->targetType == 0) {
            if (pos == targetPosition || targetPosition == BATTLE_POSITION_NONE) {
                return DecideMoveTargetAuto(flow->mainModule, flow->pokemonCon, mon, MOVE_CURSE);
            }
        } else if (param->targetType == MOVE_TARGET_USER && pos != targetPosition) {
            return pos;
        }
    }
    return targetPosition;
}

// The targets in a double battle
static u8 CollectTargetsDouble(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets) {
    u8 pos;
    u8 targetPosition;
    BattleMon *single;
    u8 newTarget;

    pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
    targetPosition = GetCurseTargetPosition(flow, param, mon, pos, target);
    switch (param->targetType) {
    case MOVE_TARGET_SELECTED:
        single = PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition);
        break;
    case MOVE_TARGET_FOE:
        single = PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition);
        break;
    case MOVE_TARGET_RANDOM_FOE:
        single = GetOpposingMonAt(flow, pos, BattleRandom(2));
        break;
    case MOVE_TARGET_ADJACENT_FOES:
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 0));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 1));
        return 2;
    case MOVE_TARGET_ALL_ADJACENT:
        BattleMonSet_Add(targets, GetAllyMonAt(flow, pos));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 0));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 1));
        return 3;
    case MOVE_TARGET_ALL:
        BattleMonSet_Add(targets, mon);
        BattleMonSet_Add(targets, GetAllyMonAt(flow, pos));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 0));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 1));
        return 3;
    case MOVE_TARGET_USER:
        if (redirect == BATTLE_MONID_NONE) {
            BattleMonSet_Add(targets, mon);
        } else {
            BattleMonSet_Add(targets, GetPokemonParam(flow->pokemonCon, redirect));
        }
        return 1;
    case MOVE_TARGET_USER_OR_ALLY:
        BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition));
        return 1;
    case MOVE_TARGET_ALLY:
        BattleMonSet_Add(targets, GetAllyMonAt(flow, pos));
        return 1;
    case MOVE_TARGET_DEPENDS:
        if (redirect != BATTLE_MONID_NONE) {
            single = GetPokemonParam(flow->pokemonCon, redirect);
            break;
        }
        return 0;
    default:
        return 0;
    }
    if (single != NULL) {
        newTarget = RedirectMoveTarget(flow, mon, param, GetMonID(single));
        if (newTarget != BATTLE_MONID_NONE) {
            single = GetPokemonParam(flow->pokemonCon, newTarget);
        }
        BattleMonSet_Add(targets, single);
        return 1;
    }
    return 0;
}

// The targets in a triple battle, where only the mons next to each other reach each other
static u8 CollectTargetsTriple(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                               u8 redirect, BattleMonSet *targets) {
    u8 pos;
    const AdjacentOpponentData *adjacent;
    u8 targetPosition;
    BattleMon *single;
    u32 i;
    u32 j;
    u32 count;
    u8 newTarget;
    u8 index;

    pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
    adjacent = GetAdjacentOpponentData(pos);
    targetPosition = GetCurseTargetPosition(flow, param, mon, pos, target);
    switch (param->targetType) {
    case MOVE_TARGET_SELECTED:
        single = PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition);
        break;
    case MOVE_TARGET_FOE:
        single = PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition);
        break;
    case MOVE_TARGET_RANDOM_FOE:
        index = BattleRandom(adjacent->count1);
        single = PokemonCon_GetPositionMon(flow->pokemonCon, adjacent->list1[index]);
        break;
    case MOVE_TARGET_ADJACENT_FOES:
        for (i = 0; i < adjacent->count1; i++) {
            BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, adjacent->list1[i]));
        }
        return adjacent->count1;
    case MOVE_TARGET_ALL_ADJACENT:
        count = 0;
        for (i = 0; i < adjacent->count1; i++) {
            BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, adjacent->list1[i]));
            count++;
        }
        for (j = 0; j < adjacent->count2; j++) {
            if (pos != adjacent->list2[j]) {
                BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, adjacent->list2[j]));
                count++;
            }
        }
        return count;
    case MOVE_TARGET_ALL:
        BattleMonSet_Add(targets, mon);
        for (i = 0; i < 3; i++) {
            u8 allyPosition = GetPositionOnSameSide(pos, i);

            if (allyPosition != pos) {
                BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, allyPosition));
            }
        }
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 0));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 1));
        BattleMonSet_Add(targets, GetOpposingMonAt(flow, pos, 2));
        return 6;
    case MOVE_TARGET_USER:
        if (redirect == BATTLE_MONID_NONE) {
            BattleMonSet_Add(targets, mon);
        } else {
            BattleMonSet_Add(targets, GetPokemonParam(flow->pokemonCon, redirect));
        }
        return 1;
    case MOVE_TARGET_USER_OR_ALLY:
        BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition));
        return 1;
    case MOVE_TARGET_ALLY:
        BattleMonSet_Add(targets, PokemonCon_GetPositionMon(flow->pokemonCon, targetPosition));
        return 1;
    case MOVE_TARGET_DEPENDS:
        if (redirect != BATTLE_MONID_NONE) {
            single = GetPokemonParam(flow->pokemonCon, redirect);
            break;
        }
        return 0;
    default:
        return 0;
    }
    if (single != NULL) {
        newTarget = RedirectMoveTarget(flow, mon, param, GetMonID(single));
        if (newTarget != BATTLE_MONID_NONE) {
            single = GetPokemonParam(flow->pokemonCon, newTarget);
        }
        BattleMonSet_Add(targets, single);
        return 1;
    }
    return 0;
}

// When a single target has fainted before the move, the move goes to the nearest foe still standing instead, or the
// one with more HP, or a random one of two
static BOOL RetargetFromFaintedFoe(BattleServerFlow *flow, u32 style, BattleMon *mon, BattleFlowMoveParam *param,
                                   u8 target, BattleMonSet *targets) {
    BattleMon *fainted;
    u8 pos;
    u8 numberPositions;
    u8 positions[8];
    BattleMon *mons[3];
    u8 i;
    u8 count;
    s32 distance0;
    s32 distance1;
    u8 index;
    u16 code;

    if (BattleCalculation_GetFrontPositionCount(style) > 1 && BattleMonSet_GetCount(targets) == 1) {
        fainted = BattleMonSet_Get(targets, 0);
        if (IsFainted(fainted) && !IsAllyMonID(GetMonID(mon), GetMonID(fainted))) {
            pos = MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon));
            BattleMonSet_Remove(targets, fainted);
            if (getMoveFlag(param->move, 0xb)) {
                code = BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL_FOES, pos);
            } else {
                code = BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ADJACENT_FOES, pos);
            }
            numberPositions = ExpandPositionFlags(flow->mainModule, code, positions);
            for (i = 0; i < 3; i++) {
                mons[i] = NULL;
            }
            for (count = 0, i = 0; i < numberPositions; i++) {
                mons[count] = PokemonCon_GetPositionMon(flow->pokemonCon, positions[i]);
                if (!IsFainted(mons[count])) {
                    positions[count] = positions[i];
                    count++;
                }
            }
            if (count == 0) {
                return FALSE;
            }
            if (count != 2) {
                index = 0;
            } else {
                distance0 = positions[0] - target;
                if (distance0 < 0) {
                    distance0 *= -1;
                }
                distance1 = positions[1] - target;
                if (distance1 < 0) {
                    distance1 *= -1;
                }
                if (distance0 == distance1) {
                    distance0 = GetBattleMonStat(mons[0], BATTLEMON_HP);
                    distance1 = GetBattleMonStat(mons[1], BATTLEMON_HP);
                }
                if (distance0 < distance1) {
                    index = 0;
                } else if (distance1 < distance0) {
                    index = 1;
                } else {
                    index = BattleRandom(2);
                }
            }
            if (mons[index] != NULL) {
                BattleMonSet_Add(targets, mons[index]);
                return TRUE;
            }
        }
    }
    return FALSE;
}

// The mon on the other side at an index from a position
static BattleMon *GetOpposingMonAt(BattleServerFlow *flow, u8 pos, u8 index) {
    u8 clientId;
    u8 slot;

    GetPositionClientAndIndex(flow->mainModule, GetOpposingPosition(flow->mainModule, pos, index), &clientId, &slot);
    return BattleParty_GetMon(BattleServer_GetClient(flow->server, clientId)->party, slot);
}

// The mon beside a position
static BattleMon *GetAllyMonAt(BattleServerFlow *flow, u8 pos) {
    u8 clientId;
    u8 slot;

    GetPositionClientAndIndex(flow->mainModule, GetPartnerPosition(flow->mainModule, pos), &clientId, &slot);
    return BattleParty_GetMon(BattleServer_GetClient(flow->server, clientId)->party, slot);
}

static u8 RedirectMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u8 targetId) {
    u32 state;
    u8 result;

    state = PushState(&flow->actionState, 0x26b);
    result = ServerEvent_BaitMoveTarget(flow, mon, param, targetId);
    PopState(&flow->actionState, state, 0x26d);
    return result;
}

// The mon that draws a move to itself, as Follow Me and Lightning Rod do, or BATTLE_MONID_NONE
static u8 ServerEvent_DecideMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param) {
    u8 monId;

    BattleEventVar_Push(0x27f);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_DEFENDER, BATTLE_MONID_NONE);
    BattleEventVar_SetRewriteOnceValue(0x50, FALSE);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_DECIDE_MOVE_TARGET);
    monId = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    BattleEventVar_Pop(0x287);
    return monId;
}

// The mon that takes a move over from its target, as with Lightning Rod, or BATTLE_MONID_NONE
static u8 ServerEvent_BaitMoveTarget(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u8 targetId) {
    u8 newTarget;

    BattleEventVar_Push(0x298);
    BattleEventVar_SetConstValue(BATTLE_EVAR_ATTACKER, GetMonID(mon));
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE_TYPE, param->type);
    BattleEventVar_SetConstValue(BATTLE_EVAR_MOVE, param->move);
    BattleEventVar_SetRewriteOnceValue(BATTLE_EVAR_DEFENDER, targetId);
    BattleEvent_CallHandlers(flow, BATTLE_EVENT_BAIT_MOVE_TARGET);
    newTarget = BattleEventVar_GetValue(BATTLE_EVAR_DEFENDER);
    BattleEventVar_Pop(0x29f);
    if (newTarget == targetId) {
        newTarget = BATTLE_MONID_NONE;
    }
    return newTarget;
}

// Function name from swan.
void AddExpAndEVs(BattleServerFlow *flow, BattleParty *party, BattleMon *defeated, BattleFlowExpEntry *entries) {
    BattleSetup *setup;
    u32 baseExp;
    u16 numberMons;
    u16 numberExpShare;
    u16 i;
    BattleMon *mon;
    u32 shareExp;
    u8 numberFaced;
    u8 numberStanding;
    u32 exp;
    PlayerInfo *player;
    PartyPkm *pkm;
    u16 level;
    u16 defeatedLevel;
    BattleFlowExpEntry *entry;
    u16 j;
    u8 monId;
    u8 k;

    setup = GetBattleSetupParam(flow->mainModule);
    baseExp = CalculationBaseExpGain(defeated, setup->levelDiff);
    numberMons = GetNumberMonsInParty(party);
    numberExpShare = 0;
    if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_TRAINER) {
        baseExp = baseExp * 15 / 10;
    }
    for (i = 0; i < PARTY_SIZE; i++) {
        MI_CpuFill8(&entries[i], 0, sizeof(BattleFlowExpEntry));
    }
    // An Exp. Share takes half the experience, split among the mons that hold one
    for (i = 0; i < numberMons; i++) {
        mon = GetBattleMonFromParty(party, i);
        if (!IsFainted(mon) && GetBattleMonHeldItem(mon) == ITEM_EXP_SHARE) {
            numberExpShare++;
        }
    }
    if (numberExpShare != 0) {
        shareExp = baseExp / 2;
        baseExp -= shareExp;
        shareExp /= numberExpShare;
        if (shareExp == 0) {
            shareExp = 1;
        }
        for (i = 0; i < numberMons; i++) {
            mon = GetBattleMonFromParty(party, i);
            if (!IsFainted(mon) && GetBattleMonHeldItem(mon) == ITEM_EXP_SHARE) {
                entries[i].exp = shareExp;
            }
        }
    }
    // The rest is split among the mons that faced the defeated one and are still standing
    numberFaced = BattleMon_GetConfrontedMonCount(defeated);
    numberStanding = 0;
    for (i = 0; i < numberFaced; i++) {
        if (!IsFainted(GetPokemonParam(flow->pokemonCon, BattleMon_GetConfrontedMonID(defeated, i)))) {
            numberStanding++;
        }
    }
    exp = baseExp / numberStanding;
    if (exp == 0) {
        exp = 1;
    }
    for (j = 0; j < numberMons; j++) {
        mon = GetBattleMonFromParty(party, j);
        if (!IsFainted(mon)) {
            monId = GetMonID(mon);
            for (k = 0; k < numberFaced; k++) {
                if (monId == BattleMon_GetConfrontedMonID(defeated, k)) {
                    entries[j].exp += exp;
                }
            }
        }
    }
    for (i = 0; i < numberMons; i++) {
        entry = &entries[i];
        if (entries[i].exp != 0) {
            player = GetPlayerInfo(flow->mainModule);
            mon = GetBattleMonFromParty(party, i);
            pkm = GetSrcData(mon);
            level = GetBattleMonStat(mon, BATTLEMON_LEVEL);
            defeatedLevel = GetBattleMonStat(defeated, BATTLEMON_LEVEL);
            if (setup->levelDiff < 0) {
                defeatedLevel += (u16)MATH_ABS(setup->levelDiff);
            }
            entry->exp = ScaleExpGainedByLevel(mon, entry->exp, level, defeatedLevel);
            // A traded mon gets half again as much, or 1.7 times from a game in another language
            if (!IsTrainerOT(pkm, player)) {
                entry->exp = FixedRound(
                    entry->exp,
                    PokemonParty_GetParam(pkm, 0xc, NULL) != TrainerInfo_GetRegion(player) ? 0x1b33 : 0x1800);
                entry->boosted = TRUE;
            }
            if (GetBattleMonHeldItem(mon) == ITEM_LUCKY_EGG) {
                entry->exp = FixedRound(entry->exp, 0x1800);
                entry->boosted = TRUE;
            }
            entry->exp = PassPower_ApplyEXP(entry->exp);
            if (entry->exp > 100000) {
                entry->exp = 100000;
            }
        }
    }
    for (i = 0; i < numberMons; i++) {
        if (entries[i].exp != 0) {
            AddEVs(BattleParty_GetMon(party, i), defeated, &entries[i]);
        }
    }
}

// Function name from swan.
static u32 ScaleExpGainedByLevel(BattleMon *mon, u32 exp, u16 level, u16 defeatedLevel) {
    u32 num = defeatedLevel * 2 + 10;
    u32 den = defeatedLevel + level + 10;
    fx32 denSqrt;
    u32 result;
    u32 max;

    // Scaled by ((2 * defeated level + 10) / (defeated level + level + 10)) to the 2.5th power
    num = (FX_Sqrt(FX32_CONST(num)) * (num * num)) >> FX32_SHIFT;
    denSqrt = FX_Sqrt(FX32_CONST(den));
    den = den * den;
    result = (u64)exp * num / ((den * denSqrt) >> FX32_SHIFT) + 1;
    max = GetExpForLv100(mon);
    if (result > max) {
        result = max;
    }
    return result;
}

// For each stat: its effort value in the personal data, its field in the party data, and its Power item
typedef struct {
    u8 personalParam;
    u16 field;
    u16 powerItem;
} BattleFlowEVParam;

// clang-format off
static const BattleFlowEVParam sEVParams[6] = {
    { PERSONAL_EV_HP, PKM_PARAM_EV_HP, ITEM_POWER_WEIGHT },
    { PERSONAL_EV_ATTACK, PKM_PARAM_EV_ATTACK, ITEM_POWER_BRACER },
    { PERSONAL_EV_DEFENSE, PKM_PARAM_EV_DEFENSE, ITEM_POWER_BELT },
    { PERSONAL_EV_SPEED, PKM_PARAM_EV_SPEED, ITEM_POWER_ANKLET },
    { PERSONAL_EV_SPECIAL_ATTACK, PKM_PARAM_EV_SP_ATTACK, ITEM_POWER_LENS },
    { PERSONAL_EV_SPECIAL_DEFENSE, PKM_PARAM_EV_SP_DEFENSE, ITEM_POWER_BAND },
};

// clang-format on

// The effort values' order, which BattleFlowExpEntry and sEVParams share
enum {
    BATTLE_EV_HP = 0,
    BATTLE_EV_ATTACK = 1,
    BATTLE_EV_DEFENSE = 2,
    BATTLE_EV_SPEED = 3,
    BATTLE_EV_SPECIAL_ATTACK = 4,
    BATTLE_EV_SPECIAL_DEFENSE = 5,
};

// Function name from swan.
static void AddEVs(BattleMon *mon, BattleMon *defeated, BattleFlowExpEntry *entry) {
    u16 species;
    u16 form;
    u8 evs[6];
    u8 i;
    PartyPkm *pkm;
    BOOL wasEncrypted;
    u32 field;
    u32 total;

    species = GetBattleMonSpecies(defeated);
    form = GetBattleMonStat(defeated, BATTLEMON_FORM);
    for (i = 0; i < 6; i++) {
        evs[i] = PML_PersonalGetParamSingle(species, form, sEVParams[i].personalParam);
    }
    if (GetBattleMonHeldItem(mon) == ITEM_MACHO_BRACE) {
        for (i = 0; i < 6; i++) {
            evs[i] *= 2;
        }
    }
    for (i = 0; i < 6; i++) {
        u16 item = sEVParams[i].powerItem;

        if (item == GetBattleMonHeldItem(mon)) {
            evs[i] += (u8)ItemGetParam(item, 2);
        }
    }
    pkm = GetSrcData(mon);
    wasEncrypted = PokemonParty_DecryptPkm(pkm);
    if (PokemonParty_GetParam(pkm, 0x97, NULL)) {
        for (i = 0; i < 6; i++) {
            evs[i] *= 2;
        }
    }
    for (i = 0; i < 6; i++) {
        if (evs[i] != 0) {
            field = sEVParams[i].field;
            total = evs[i] + PokemonParty_GetParam(pkm, field, NULL);
            if (total > 255) {
                total = 255;
            }
            PokemonParty_SetParam(pkm, field, total);
            switch (i) {
            case BATTLE_EV_HP:
                entry->hp = evs[i];
                break;
            case BATTLE_EV_ATTACK:
                entry->attack = evs[i];
                break;
            case BATTLE_EV_DEFENSE:
                entry->defense = evs[i];
                break;
            case BATTLE_EV_SPEED:
                entry->speed = evs[i];
                break;
            case BATTLE_EV_SPECIAL_ATTACK:
                entry->specialAttack = evs[i];
                break;
            case BATTLE_EV_SPECIAL_DEFENSE:
                entry->specialDefense = evs[i];
                break;
            }
        }
    }
    PokemonParty_EncryptPkm(pkm, wasEncrypted);
}

// An effect of the items a trainer uses from the bag, which applies to the items whose data has the parameter, or to
// the item itself when exact is set
typedef struct {
    u16 param;
    // 0 for any mon, 1 for one in battle, 2 only where any item can be used
    u8 place;
    u8 exact;
    BOOL (*func)(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param);
} BattleFlowItemEffect;

static const BattleFlowItemEffect sBagItemEffects[23] = {
    { 0x12, 0, FALSE, BagItemCureSleep },
    { 0x13, 0, FALSE, BagItemCurePoison },
    { 0x14, 0, FALSE, BagItemCureBurn },
    { 0x15, 0, FALSE, BagItemCureFreeze },
    { 0x16, 0, FALSE, BagItemCureParalysis },
    { 0x17, 0, FALSE, BagItemCureConfusion },
    { 0x18, 0, FALSE, BagItemCureInfatuation },
    { 0x19, 1, FALSE, BagItemGuardSpec },
    { 0x1a, 0, FALSE, BagItemRevive },
    { 0x1e, 1, FALSE, BagItemRaiseAttack },
    { 0x1f, 1, FALSE, BagItemRaiseDefense },
    { 0x20, 1, FALSE, BagItemRaiseSpecialAttack },
    { 0x21, 1, FALSE, BagItemRaiseSpecialDefense },
    { 0x22, 1, FALSE, BagItemRaiseSpeed },
    { 0x23, 1, FALSE, BagItemRaiseAccuracy },
    { 0x24, 1, FALSE, BagItemDireHit },
    { 0x27, 0, FALSE, BagItemRestorePP },
    { 0x28, 0, FALSE, BagItemRestoreAllPP },
    { 0x29, 0, FALSE, BagItemRestoreHP },
    { ITEM_ITEM_URGE, 2, TRUE, BagItemItemUrge },
    { ITEM_ABILITY_URGE, 2, TRUE, BagItemAbilityUrge },
    { ITEM_ITEM_DROP, 2, TRUE, BagItemItemDrop },
    { ITEM_RESET_URGE, 2, TRUE, BagItemResetUrge },
};

// Where the mon a bag item is used on stands
enum {
    // In battle, at a position the clients can see
    BAG_ITEM_PLACEMENT_BATTLE = 0,
    // In a rotation battle's back slots, which an item can still reach
    BAG_ITEM_PLACEMENT_ROTATION_BACK = 1,
    // In the party, out of the battle's reach except for the items whose effect works on any mon
    BAG_ITEM_PLACEMENT_PARTY = 2,
};

// A trainer uses an item from the bag on a party mon
u8 UseBagItem(BattleServerFlow *flow, BattleMon *mon, u16 item, u8 param, u8 slot) {
    u8 numberOut;
    BattleParty *party;
    u8 clientId;
    u8 targetId;
    u8 placement;
    BattleMon *target;
    u32 state;
    u8 targetPosition;
    BOOL used;
    u32 reserve;
    BOOL usable;
    u32 placed;
    u32 i;
    const BattleFlowItemEffect *effect;
    BOOL result;
    s32 value;
    u16 effectId;

    clientId = GetClientIDFromMonID(GetMonID(mon));
    target = NULL;
    placed = 0;
    if (slot != BATTLE_SLOT_NONE) {
        party = GetPartyData(flow->pokemonCon, clientId);
        numberOut = GetClientBattlerCount(flow->mainModule, clientId);
        target = BattleParty_GetMon(party, slot);
        targetId = GetMonID(target);
        targetPosition = GetBattlePosition(&flow->positionPokemon, targetId);
        if (slot >= numberOut) {
            placed = BAG_ITEM_PLACEMENT_PARTY;
        }
        placement = placed;
        if (BattleSetup_GetBattleStyle(flow->mainModule) == BTL_STYLE_ROTATION &&
            placement == BAG_ITEM_PLACEMENT_PARTY && slot < 3) {
            placement = BAG_ITEM_PLACEMENT_ROTATION_BACK;
        }
    }
    if (flow->commCompetitor != 1) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x21, clientId, item, SC_MESSAGE_ARG_END);
        if (ItemGetParam(item, ITEM_PARAM_KIND) == ITEM_KIND_BALL) {
            if (ThrowBall(flow, mon, item)) {
                BattleClient_SubItem(flow->mainModule, clientId, item);
            }
            return FALSE;
        }
        if (ItemGetParam(item, ITEM_PARAM_BATTLE_FUNCTION) == ITEM_BATTLE_FUNCTION_ESCAPE) {
            BattleClient_SubItem(flow->mainModule, clientId, item);
            return TRUE;
        }
    } else {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x24, clientId, targetId, item,
                                            SC_MESSAGE_ARG_END);
        if (clientId == GetPlayerClientID(flow->mainModule)) {
            IncRecord(flow->mainModule, 0x6f);
        }
    }
    usable = placement == BAG_ITEM_PLACEMENT_BATTLE && targetPosition != BATTLE_POSITION_NONE ? TRUE : FALSE;
    if (!usable) {
        for (i = 0; i < 23; i++) {
            effect = &sBagItemEffects[i];
            if ((effect->exact && item == effect->param) || (!effect->exact && ItemGetParam(item, effect->param))) {
                if (effect->place == 0) {
                    usable = TRUE;
                    break;
                }
                if (effect->place == 1 && placement < BAG_ITEM_PLACEMENT_PARTY &&
                    targetPosition != BATTLE_POSITION_NONE) {
                    usable = TRUE;
                    break;
                }
            }
        }
    }
    if (!usable) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0xc4, SC_MESSAGE_ARG_END);
        return FALSE;
    }
    if (flow->commCompetitor == 1) {
        if (targetPosition != BATTLE_POSITION_NONE) {
            BattleServerCommandQueue_Put(flow->queue, SC_EFFECT_BY_POSITION, targetPosition, 0x282);
        }
        for (i = 0; i < 23; i++) {
            if (sBagItemEffects[i].exact && item == sBagItemEffects[i].param) {
                result = FALSE;
                if (!BattleServerFlow_IsSemiInvuln(flow, targetId)) {
                    u32 reservePosition = SCQUE_RESERVE_Position(flow->queue, SC_EFFECT_BY_POSITION);

                    result = sBagItemEffects[i].func(flow, target, item, 0, param);
                    if (result == TRUE) {
                        BattleServerCommandQueue_PutReserved(flow->queue, reservePosition, SC_EFFECT_BY_POSITION,
                                                             targetPosition, 0x25e);
                        BattleServerCommandQueue_Put(flow->queue, SC_EFFECT, 0x236);
                        return FALSE;
                    }
                }
                if (result == FALSE) {
                    BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x44, SC_MESSAGE_ARG_END);
                }
                BattleServerCommandQueue_Put(flow->queue, SC_EFFECT, 0x236);
                return FALSE;
            }
        }
    }
    used = FALSE;
    reserve = SCQUE_RESERVE_Position(flow->queue, SC_EFFECT_BY_POSITION);
    state = PushState(&flow->actionState, 0x4d7);
    for (i = 0; i < 23; i++) {
        effect = &sBagItemEffects[i];
        value = ItemGetParam(item, sBagItemEffects[i].param);
        if (value != 0 && effect->func(flow, target, item, value, param)) {
            used = TRUE;
        }
    }
    if (used) {
        effectId = targetPosition != BATTLE_POSITION_NONE ? 0x25e : 0x292;
        BattleServerCommandQueue_PutReserved(flow->queue, reserve, SC_EFFECT_BY_POSITION, targetPosition, effectId);
        if (flow->commCompetitor != 1) {
            BattleClient_SubItem(flow->mainModule, clientId, item);
            ChangeFriendshipByItem(flow->mainModule, target, item);
        }
    } else {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_STD, 0x44, SC_MESSAGE_ARG_END);
    }
    PopState(&flow->actionState, state, 0x4f4);
    BattleServerCommandQueue_Put(flow->queue, SC_EFFECT, 0x236);
    return FALSE;
}

// Throws a ball at the first foe standing; only a wild one can be caught
static BOOL ThrowBall(BattleServerFlow *flow, BattleMon *mon, u16 item) {
    u8 positions[6];
    u8 shakes;
    u8 critical;
    BattleMon *target;
    u8 targetPosition;
    u8 numberPositions;
    u8 i;
    u8 caught;
    u8 isNew;

    target = NULL;
    targetPosition = 6;
    numberPositions = ExpandPositionFlags(
        flow->mainModule,
        BATTLE_EXPOS_FLAGS(BATTLE_EXPOS_ALL_FOES,
                           MonIDToBattlePosition(flow->mainModule, flow->pokemonCon, GetMonID(mon))),
        positions);
    for (i = 0; i < numberPositions; i++) {
        target = PokemonCon_GetPositionMon(flow->pokemonCon, positions[i]);
        if (!IsFainted(target)) {
            targetPosition = positions[i];
            break;
        }
    }
    if (BattleSetup_GetBattleType(flow->mainModule) == BTL_TYPE_WILD) {
        if (targetPosition != BATTLE_POSITION_NONE) {
            caught = CheckBallCapture(flow, mon, target, item, &shakes, &critical);
            if (caught) {
                flow->result = BATTLE_FLOW_RESULT_CAPTURE;
                flow->capturePosition = targetPosition;
                isNew = !IsMonCaught(flow->mainModule, target) ? TRUE : FALSE;
                BattleMon_SetCaughtBall(target, item);
            } else {
                isNew = FALSE;
            }
            BattleServerCommandQueue_Put(flow->queue, SC_BALL_THROW, targetPosition, shakes, caught, isNew, critical,
                                         item);
        }
        return TRUE;
    }
    if (targetPosition != BATTLE_POSITION_NONE) {
        BattleServerCommandQueue_Put(flow->queue, SC_BALL_THROW_TRAINER, targetPosition, item);
    }
    return FALSE;
}

// Whether a ball catches its target, with how many times it shakes and whether it was a critical capture
static BOOL CheckBallCapture(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 item, u8 *shakes,
                             u8 *critical) {
    u32 maxHP;
    u32 base;
    fx32 rate;
    u16 species;
    u16 form;
    fx32 value;
    u32 numberShakes;
    u32 i;

    *critical = FALSE;
    if (item == ITEM_MASTER_BALL) {
        *shakes = 3;
        return TRUE;
    }
    maxHP = GetBattleMonStat(target, BATTLEMON_MAX_HP) * 3;
    base = maxHP - GetBattleMonStat(target, BATTLEMON_HP) * 2;
    rate = FX32_CONST(base);
    if (BattleSetup_IsBattleType(flow->mainModule, BATTLE_SETUP_FLAG_DARK_GRASS)) {
        rate = FX_MUL(rate, GetDarkGrassCaptureMod(flow));
    }
    species = GetBattleMonSpecies(target);
    form = GetBattleMonStat(target, BATTLEMON_FORM);
    rate *= (u16)PML_PersonalGetParamSingle(species, form, PERSONAL_CATCH_RATE);
    rate = (u32)FX_MUL(rate, GetBallCaptureMod(flow, mon, target, item)) / maxHP;
    switch (GetBattleMonStatus(target)) {
    case CONDITION_SLEEP:
    case CONDITION_FREEZE:
        rate = FX_MUL(rate, FX32_CONST(2.5));
        break;
    case CONDITION_PARALYSIS:
    case CONDITION_BURN:
    case CONDITION_POISON:
        rate = FX_MUL(rate, FX32_CONST(1.5));
        break;
    }
    value = PassPower_ApplyCapture(rate);
    *critical = CheckCriticalCapture(flow, value);
    if (value >= FX32_CONST(255)) {
        *shakes = *critical ? 1 : 3;
        return TRUE;
    }
    numberShakes = *critical ? 1 : 3;
    value = FX_Div(FX32_CONST(65536), FX_Sqrt(FX_Sqrt(FX_Div(FX32_CONST(255), value)))) >> FX32_SHIFT;
    *shakes = 0;
    for (i = 0; i < numberShakes; i++) {
        if (BattleRandom(65536) < value) {
            (*shakes)++;
        } else {
            return FALSE;
        }
    }
    return TRUE;
}

// In dark grass, catching gets harder the fewer species the player has caught
static fx32 GetDarkGrassCaptureMod(BattleServerFlow *flow) {
    u32 count = GetDexCaughtCount(flow->mainModule);

    if (count > 600) {
        return FX32_ONE;
    }
    if (count > 450) {
        return FX32_CONST(0.9);
    }
    if (count > 300) {
        return FX32_CONST(0.8);
    }
    if (count > 150) {
        return FX32_CONST(0.7);
    }
    if (count > 30) {
        return FX32_CONST(0.5);
    }
    return FX32_CONST(0.3);
}

// The catch rate multiplier of a ball
static fx32 GetBallCaptureMod(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 item) {
    switch (item) {
    case ITEM_GREAT_BALL:
        return FX32_CONST(1.5);
    case ITEM_ULTRA_BALL:
        return FX32_CONST(2);
    case ITEM_NET_BALL:
        if (DoesMonHaveType(target, TYPE_WATER) || DoesMonHaveType(target, TYPE_BUG)) {
            return FX32_CONST(3);
        }
        break;
    case ITEM_DIVE_BALL:
        if (BattleSetup_IsBattleType(flow->mainModule, BATTLE_SETUP_FLAG_FISHING)) {
            return FX32_CONST(3.5);
        }
        // Terrain 6 is the water of a fishing battle
        if (GetFieldEffectData(flow->mainModule)->env.terrain == 6) {
            return FX32_CONST(3.5);
        }
        break;
    case ITEM_NEST_BALL: {
        u16 level = GetBattleMonStat(target, BATTLEMON_LEVEL);

        if (level < 30) {
            u16 bonus = 41 - level;

            if (bonus > 40) {
                bonus = 40;
            }
            return FX32_CONST(bonus) / 10;
        }
        break;
    }
    case ITEM_REPEAT_BALL:
        if (IsMonCaught(flow->mainModule, target)) {
            return FX32_CONST(3);
        }
        break;
    case ITEM_TIMER_BALL: {
        fx32 ratio = flow->turnCount * FX32_CONST(0.3) + FX32_ONE;

        if (ratio > FX32_CONST(4)) {
            ratio = FX32_CONST(4);
        }
        return ratio;
    }
    case ITEM_DUSK_BALL: {
        const BattleFieldSituation *field = GetFieldEffectData(flow->mainModule);
        u8 period = GetDayPeriod(field->env.season, field->env.hour);

        // Backgrounds 4 and 5 are dark at any hour
        if (field->env.bgType == 4 || field->env.bgType == 5) {
            return FX32_CONST(3.5);
        }
        if (IsDuskBallBackground(field->env.bgType) && (period == DAY_PERIOD_NIGHT || period == DAY_PERIOD_MIDNIGHT)) {
            return FX32_CONST(3.5);
        }
        break;
    }
    case ITEM_QUICK_BALL:
        if (flow->turnCount == 0) {
            return FX32_CONST(5);
        }
        break;
    }
    return FX32_ONE;
}

// A critical capture, likelier the more species the player has caught
static BOOL CheckCriticalCapture(BattleServerFlow *flow, fx32 value) {
    u32 count = GetDexCaughtCount(flow->mainModule);
    fx32 ratio;

    if (count > 600) {
        ratio = FX32_CONST(2.5);
    } else if (count > 450) {
        ratio = FX32_CONST(2);
    } else if (count > 300) {
        ratio = FX32_CONST(1.5);
    } else if (count > 150) {
        ratio = FX32_CONST(1);
    } else if (count > 30) {
        ratio = FX32_CONST(0.5);
    } else {
        return FALSE;
    }
    if (value > FX32_CONST(255)) {
        value = FX32_CONST(255);
    }
    value = FX_MUL(value, ratio) / 6;
    if (BattleRandom(256) < (value >> FX32_SHIFT)) {
        return TRUE;
    }
    return FALSE;
}

static BOOL BagItemCureSleep(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_SLEEP);
}

static BOOL BagItemCurePoison(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_POISON);
}

static BOOL BagItemCureBurn(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_BURN);
}

static BOOL BagItemCureFreeze(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_FREEZE);
}

static BOOL BagItemCureParalysis(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_PARALYSIS);
}

static BOOL BagItemCureConfusion(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureCondition(flow, mon, item, value, CONDITION_CONFUSION);
}

static BOOL BagItemCureInfatuation(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemCureMentalConditions(flow, mon, item, value, 7);
}

// Guard Spec. sets up Mist on the user's side
static BOOL BagItemGuardSpec(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u8 side;
    BattleCondition cont;
    BattleHandlerMessageParam *message;

    side = GetSideFromMonID(GetMonID(mon));
    cont = SetConditionTurns(5);
    if (SideEffectEventAdd(side, 3, cont)) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, BATTLE_MONID_NONE);
        BattleHandler_StringSetup(&message->string, 1, 0x88);
        BattleHandler_AddArg(&message->string, side);
        BattleHandler_PopWork(flow, message);
        return TRUE;
    }
    return FALSE;
}

// Special amounts stored in an item's HP restore field
enum {
    HP_RESTORE_QUARTER = 253,
    HP_RESTORE_HALF = 254,
    HP_RESTORE_ALL = 255,
};

// Revives a fainted mon with the HP the item gives
static BOOL BagItemRevive(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u8 monId;
    BattleHandlerReviveParam *revive;

    if (IsFainted(mon)) {
        monId = GetMonID(mon);
        revive = BattleHandler_PushWork(flow, BATTLE_HANDLER_REVIVE, monId);
        revive->monIndex = monId;
        switch (ItemGetParam(item, ITEM_PARAM_HP_RESTORE_AMOUNT)) {
        case HP_RESTORE_ALL:
            revive->amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
            break;
        case HP_RESTORE_HALF:
            revive->amount = DivideMaxHPZeroCheck(mon, 2);
            break;
        case HP_RESTORE_QUARTER:
            revive->amount = DivideMaxHPZeroCheck(mon, 4);
            break;
        default:
            revive->amount = ItemGetParam(item, ITEM_PARAM_HP_RESTORE_AMOUNT);
            break;
        }
        BattleHandler_StringSetup(&revive->string, 2, 3);
        BattleHandler_AddArg(&revive->string, monId);
        BattleHandler_PopWork(flow, revive);
        BattleServerFlow_NotifyRevive(flow, monId);
        return TRUE;
    }
    return FALSE;
}

static BOOL BagItemRaiseAttack(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 1);
}

static BOOL BagItemRaiseDefense(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 2);
}

static BOOL BagItemRaiseSpecialAttack(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 3);
}

static BOOL BagItemRaiseSpecialDefense(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 4);
}

static BOOL BagItemRaiseSpeed(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 5);
}

static BOOL BagItemRaiseAccuracy(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    return BagItemRaiseStat(flow, mon, item, value, 6);
}

// Dire Hit raises the critical hit stage
static BOOL BagItemDireHit(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    BOOL used = FALSE;

    if (!GetAdditionalConditionFlag(mon, 9)) {
        BattleMon_SetConditionFlag(mon, 9);
        BattleServerCommandQueue_Put(flow->queue, SC_OP_SET_CONDITION_FLAG, GetMonID(mon), 9);
        used = TRUE;
    }
    if (value > 1 && BattleMon_AddCritStage(mon, value - 1)) {
        BattleServerCommandQueue_Put(flow->queue, SC_OP_ADD_CRIT_STAGE, GetMonID(mon), value - 1);
        used = TRUE;
    }
    if (used) {
        BattleServerCommandQueue_PutMessage(flow->queue, SC_MESSAGE_SET, 0x411, GetMonID(mon), SC_MESSAGE_ARG_END);
        return TRUE;
    }
    return FALSE;
}

// The amount of PokemonParty_AddPP that restores all of a move's PP (src/pml/pml_pokemon_recover.c)
#define PP_RESTORE_ALL 127

// An Ether restores the PP of one move
static BOOL BagItemRestorePP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 slot) {
    u8 monId;
    u8 amount;
    u8 maxAmount;
    BattleHandlerPPParam *pp;

    if (BattleMon_GetOrgMoveCount(mon) > slot) {
        monId = GetMonID(mon);
        amount = BattleMon_GetOrgMovePPUsed(mon, slot);
        maxAmount = ItemGetParam(item, ITEM_PARAM_PP_RESTORE_AMOUNT);
        if (maxAmount != PP_RESTORE_ALL && amount > maxAmount) {
            amount = maxAmount;
        }
        if (amount != 0) {
            pp = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_PP, monId);
            pp->amount = amount;
            pp->monIndex = monId;
            pp->moveIndex = slot;
            pp->allowFainted = 1;
            BattleHandler_StringSetup(&pp->string, 2, 0x186);
            BattleHandler_AddArg(&pp->string, monId);
            BattleHandler_AddArg(&pp->string, BattleMon_GetOrgMoveID(mon, slot));
            BattleHandler_PopWork(flow, pp);
            return TRUE;
        }
    }
    return FALSE;
}

// An Elixir restores the PP of every move
static BOOL BagItemRestoreAllPP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u8 monId;
    u32 numberMoves;
    BOOL used;
    u8 maxAmount;
    u8 amount;
    u32 i;
    BattleHandlerPPParam *pp;
    BattleHandlerMessageParam *message;

    monId = GetMonID(mon);
    maxAmount = ItemGetParam(item, ITEM_PARAM_PP_RESTORE_AMOUNT);
    used = FALSE;
    numberMoves = BattleMon_GetOrgMoveCount(mon);
    for (i = 0; i < numberMoves; i++) {
        amount = BattleMon_GetOrgMovePPUsed(mon, i);
        if (amount > maxAmount) {
            amount = maxAmount;
        }
        if (amount != 0) {
            pp = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_PP, monId);
            pp->moveIndex = i;
            pp->monIndex = monId;
            pp->amount = amount;
            pp->allowFainted = 1;
            BattleHandler_PopWork(flow, pp);
            used = TRUE;
        }
    }
    if (used) {
        message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
        BattleHandler_StringSetup(&message->string, 2, 0x189);
        BattleHandler_AddArg(&message->string, monId);
        BattleHandler_PopWork(flow, message);
    }
    return used;
}

// A Potion restores HP
static BOOL BagItemRestoreHP(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u8 monId;
    BattleHandlerRecoverHPParam *recover;
    u32 amount;

    if (!IsMonFullHP(mon) && !IsFainted(mon)) {
        monId = GetMonID(mon);
        recover = BattleHandler_PushWork(flow, BATTLE_HANDLER_RECOVER_HP, monId);
        recover->targetIndex = monId;
        recover->skipCheck = TRUE;
        amount = ItemGetParam(item, ITEM_PARAM_HP_RESTORE_AMOUNT);
        switch (amount) {
        case HP_RESTORE_ALL:
            recover->amount = GetBattleMonStat(mon, BATTLEMON_MAX_HP);
            break;
        case HP_RESTORE_HALF:
            recover->amount = DivideMaxHPZeroCheck(mon, 2);
            break;
        case HP_RESTORE_QUARTER:
            recover->amount = DivideMaxHPZeroCheck(mon, 4);
            break;
        default:
            recover->amount = amount;
            break;
        }
        BattleHandler_StringSetup(&recover->string, 2, 0x183);
        BattleHandler_AddArg(&recover->string, monId);
        BattleHandler_PopWork(flow, recover);
        return TRUE;
    }
    return FALSE;
}

// Cures a condition of a mon
static BOOL BagItemCureCondition(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u32 condition) {
    u8 monId;
    BattleHandlerCureConditionParam *param;

    if (!IsFainted(mon) && CheckCondition(mon, condition)) {
        monId = GetMonID(mon);
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
        param->count = 1;
        param->monIds[0] = monId;
        param->condition = condition;
        BattleHandler_PopWork(flow, param);
        return TRUE;
    }
    return FALSE;
}

// Cures every major condition of a mon that isn't in battle
static BOOL BagItemCureMentalConditions(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    BOOL cured;
    u32 i;
    u32 condition;
    u8 monId;
    BattleHandlerCureConditionParam *work;

    if (!IsFainted(mon) && !DoesBattleMonExist(&flow->positionPokemon, GetMonID(mon))) {
        cured = FALSE;
        i = 0;
        while (TRUE) {
            condition = GetMentalHerbCondition(i++);
            if (condition == CONDITION_NONE) {
                break;
            }
            if (CheckCondition(mon, condition)) {
                monId = GetMonID(mon);
                work = BattleHandler_PushWork(flow, BATTLE_HANDLER_CURE_CONDITION, monId);
                work->count = 1;
                work->monIds[0] = monId;
                work->condition = condition;
                BattleHandler_PopWork(flow, work);
                cured = TRUE;
            }
        }
        return cured;
    }
    return FALSE;
}

// Raises a stat of a mon in battle
static BOOL BagItemRaiseStat(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u32 stat) {
    u8 monId;
    BattleHandlerStatChangeParam *param;

    monId = GetMonID(mon);
    if (GetBattlePosition(&flow->positionPokemon, monId) != BATTLE_POSITION_NONE && !IsFainted(mon) &&
        IsStatChangeValid(mon, stat, value)) {
        param = BattleHandler_PushWork(flow, BATTLE_HANDLER_STAT_CHANGE, monId);
        param->count = 1;
        param->monIds[0] = monId;
        param->stat = stat;
        param->change = value;
        param->showFail = 1;
        BattleHandler_PopWork(flow, param);
        return TRUE;
    }
    return FALSE;
}

// Uses a mon's held item: 1 when it was used, 2 when it only set the flag, 0 when it can't be used
static BOOL BagItemItemUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u8 flag;
    u8 monId;
    u8 result;

    if (!IsReactiveHeldItem(GetBattleMonHeldItem(mon))) {
        monId = GetMonID(mon);
        result = BattleServerFlow_UseHeldItem(flow, mon, &flag);
        if (!result) {
            result = flag ? 2 : 0;
            return result;
        }
        return 1;
    }
    return 0;
}

static BOOL BagItemAbilityUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u32 state;
    u32 result;

    if (GetBattleMonStat(mon, BATTLEMON_ABILITY) != ABILITY_IMPOSTER) {
        state = PushState(&flow->actionState, 0x797);
        BattleServerFlow_TriggerAbility(flow, mon);
        result = BattleServerFlow_GetHandlerResult(flow);
        PopState(&flow->actionState, state, 0x79c);
        // 2 is BattleHandler_Result's success
        if (result == 2) {
            return TRUE;
        }
    }
    return FALSE;
}

// Takes away a mon's held item
static BOOL BagItemItemDrop(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u16 heldItem;
    u32 state;
    u8 monId;
    BattleHandlerSetItemParam *setItem;

    if (!IsItemUnremovable(flow, GetMonID(mon)) && (heldItem = GetBattleMonHeldItem(mon)) != 0) {
        state = PushState(&flow->actionState, 0x7ae);
        monId = GetMonID(mon);
        setItem = BattleHandler_PushWork(flow, BATTLE_HANDLER_SET_ITEM, monId);
        setItem->targetIndex = monId;
        setItem->item = 0;
        BattleHandler_StringSetup(&setItem->string, 2, 0xe1);
        BattleHandler_AddArg(&setItem->string, monId);
        BattleHandler_AddArg(&setItem->string, heldItem);
        BattleHandler_PopWork(flow, setItem);
        PopState(&flow->actionState, state, 0x7bb);
        return TRUE;
    }
    return FALSE;
}

// Resets a mon's stat stages
static BOOL BagItemResetUrge(BattleServerFlow *flow, BattleMon *mon, u16 item, s32 value, u8 param) {
    u32 state;
    u8 monId;
    BattleHandlerResetStatStageParam *reset;
    BattleHandlerMessageParam *message;

    state = PushState(&flow->actionState, 0x7c6);
    monId = GetMonID(mon);
    reset = BattleHandler_PushWork(flow, BATTLE_HANDLER_RESET_STAT_STAGE, monId);
    reset->count = 1;
    reset->monIndices[0] = monId;
    BattleHandler_PopWork(flow, reset);
    message = BattleHandler_PushWork(flow, BATTLE_HANDLER_MESSAGE, monId);
    BattleHandler_StringSetup(&message->string, 2, 0xe4);
    BattleHandler_AddArg(&message->string, monId);
    BattleHandler_PopWork(flow, message);
    PopState(&flow->actionState, state, 0x7d6);
    return TRUE;
}

// Whether a party has a fainted mon of a species
static BOOL HasFaintedMonOfSpecies(BattleParty *party, s16 species) {
    s32 i;
    BattleMon *mon;

    for (i = 0; i < GetNumberMonsInParty(party); i++) {
        mon = GetBattleMonFromParty(party, i);
        if (species == GetBattleMonSpecies(mon) && IsFainted(mon)) {
            return TRUE;
        }
    }
    return FALSE;
}

// Whether a party has a fainted mon of another species
static BOOL HasFaintedMonOfOtherSpecies(BattleParty *party, s16 species) {
    s32 i;
    BattleMon *mon;

    for (i = 0; i < GetNumberMonsInParty(party); i++) {
        mon = GetBattleMonFromParty(party, i);
        if (species != GetBattleMonSpecies(mon) && IsFainted(mon)) {
            return TRUE;
        }
    }
    return FALSE;
}

// How many of a party's mons have fainted
static s32 CountFaintedMons(BattleParty *party) {
    s32 count = 0;
    s32 i;

    for (i = 0; i < GetNumberMonsInParty(party); i++) {
        if (IsFainted(GetBattleMonFromParty(party, i))) {
            count++;
        }
    }
    return count;
}

// Whether all of a party's mons have fainted
static BOOL IsPartyAllFainted(BattleParty *party) {
    if (GetNumberMonsInParty(party) == CountFaintedMons(party)) {
        return TRUE;
    }
    return FALSE;
}

static s16 GetRulesTargetSpecies(BattleMainModule *mainModule, const BattleScriptedRules *rules) {
    if (GetStudioMode(mainModule) == 1) {
        return rules->species1;
    }
    return rules->species2;
}

// The last outcome that was set
static s32 GetLastRuleOutcome(const s32 *outcomes) {
    s32 i;
    s32 outcome = 0;

    for (i = 0; i < 5; i++) {
        if (outcomes[i] != 0) {
            outcome = outcomes[i];
        }
    }
    return outcome;
}

// -2 when the turn limit is up without a win
static s32 CheckRulesTurnLimit(BattleMainModule *mainModule, BOOL won) {
    BattleServerFlow *flow = GetServerFlow(mainModule);
    const BattleScriptedRules *rules = GetStudioRules(mainModule);

    if (flow->turnCount >= rules->turnLimit && !won) {
        return -2;
    }
    return 0;
}

// Checks a scripted battle's rules at the end of a turn: 1 for a win, the outcome of a broken rule, or 0 to go on
s32 CheckScriptedBattleRules(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon) {
    u8 movieId = GetStudioMovieId(mainModule);
    BOOL won = FALSE;
    s32 outcomes[5] = { 0 };
    const BattleScriptedRules *rules;
    BOOL playerDown;
    s32 outcome;

    rules = GetStudioRules(mainModule);
    playerDown = IsPartyAllFainted(GetPartyData(pokemonCon, 0));
    // The movie's rule, which picks its win and loss conditions. The rule ID comes from the movie's data, so the
    // cases keep its number
    switch (rules->rule) {
    case 2: {
        BattleParty *party = GetPartyData(pokemonCon, 1);
        s16 species = GetRulesTargetSpecies(mainModule, rules);
        BOOL otherDown = HasFaintedMonOfOtherSpecies(party, species);
        BOOL targetDown = HasFaintedMonOfSpecies(party, species);

        u32 value = GetPlayerFirstActionMove(mainModule);

        if (targetDown) {
            if (value == rules->requiredMove) {
                won = TRUE;
            } else {
                outcomes[0] = -9;
            }
        } else if (otherDown) {
            outcomes[1] = -6;
        } else if (playerDown) {
            outcomes[2] = -3;
        }
        outcomes[3] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 4: {
        s16 species = GetRulesTargetSpecies(mainModule, rules);
        BattleParty *party = GetPartyData(pokemonCon, 1);
        BOOL targetDown = HasFaintedMonOfSpecies(party, species);
        BOOL otherDown = HasFaintedMonOfOtherSpecies(party, species);

        if (targetDown) {
            won = TRUE;
        }
        if (otherDown) {
            outcomes[0] = -6;
        }
        if (playerDown) {
            outcomes[1] = -3;
        }
        outcomes[2] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 0: {
        BattleParty *party = GetPartyData(pokemonCon, 1);
        s32 turn = GetServerTurnCount(mainModule);
        s32 numberDown = CountFaintedMons(party);
        BOOL allDown = IsPartyAllFainted(party);

        if (turn > numberDown || playerDown) {
            outcomes[0] = -8;
        }
        if (allDown) {
            if (numberDown >= rules->turnLimit) {
                won = TRUE;
            } else {
                outcomes[1] = -8;
            }
        }
        if (playerDown) {
            outcomes[2] = -3;
        }
        outcomes[3] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 1: {
        BOOL allDown = IsPartyAllFainted(GetPartyData(pokemonCon, 1));

        if (playerDown) {
            outcomes[0] = -3;
        }
        if (allDown) {
            won = TRUE;
        }
        outcomes[1] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 3: {
        s16 species = GetRulesTargetSpecies(mainModule, rules);

        if (HasFaintedMonOfSpecies(GetPartyData(pokemonCon, 1), species)) {
            won = TRUE;
        }
        if (playerDown) {
            outcomes[0] = -3;
        }
        outcomes[1] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 5: {
        s16 species = GetRulesTargetSpecies(mainModule, rules);
        BattleParty *party = GetPartyData(pokemonCon, 1);
        BOOL targetDown = HasFaintedMonOfSpecies(party, species);
        s32 numberDown = CountFaintedMons(party);
        u8 numberMons = GetNumberMonsInParty(party);

        if (!targetDown && numberDown == numberMons - 1) {
            won = TRUE;
        }
        if (targetDown == TRUE) {
            outcomes[0] = -7;
        }
        if (playerDown) {
            outcomes[1] = -3;
        }
        outcomes[2] = CheckRulesTurnLimit(mainModule, won);
        break;
    }
    case 6: {
        BOOL allDown = IsPartyAllFainted(GetPartyData(pokemonCon, 1));

        if (playerDown) {
            outcomes[0] = -3;
        }
        if (allDown) {
            outcomes[1] = -5;
        }
        won = CheckRulesTurnLimit(mainModule, FALSE);
        break;
    }
    case 7: {
        s32 numberDown = CountFaintedMons(GetPartyData(pokemonCon, 1));

        if (playerDown) {
            outcomes[0] = -3;
        }
        if (numberDown) {
            outcomes[1] = -4;
        }
        won = CheckRulesTurnLimit(mainModule, FALSE);
        break;
    }
    case 8: {
        BOOL allDown = IsPartyAllFainted(GetPartyData(pokemonCon, 1));

        if (playerDown) {
            won = TRUE;
        }
        if (allDown) {
            outcomes[0] = -5;
        }
        if (CheckRulesTurnLimit(mainModule, won)) {
            outcomes[1] = -2;
        }
        break;
    }
    }
    outcome = GetLastRuleOutcome(outcomes);
    if (won && outcome == 0) {
        return 1;
    }
    if (outcome != 0) {
        return outcome;
    }
    return 0;
}

// The battle's result for the player: BATTLE_RESULT_DEFEAT, VICTORY or DRAW
u32 CalculationBattleResult(BattleServerFlow *flow) {
    u8 alive[2];
    u8 total[2];
    u32 i;
    BattleParty *party;
    u8 side;
    u8 otherSide;
    u8 monId;
    s32 outcome;
    u8 monSide;

    alive[0] = alive[1] = 0;
    total[0] = total[1] = 0;
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(flow->mainModule, i)) {
            party = GetPartyData(flow->pokemonCon, i);
            if (GetNumberMonsInParty(party)) {
                side = GetClientSide(flow->mainModule, i);
                alive[side] += GetAlivePartyCount(party);
                total[side] += GetNumberMonsInParty(party);
            }
        }
    }
    if (GetStudioMode(flow->mainModule) == 0) {
        side = GetClientSide(flow->mainModule, GetPlayerClientID(flow->mainModule));
        otherSide = side ^ 1;
        if (alive[side] == 0 && alive[otherSide] != 0) {
            return BATTLE_RESULT_DEFEAT;
        }
        if (alive[otherSide] == 0 && alive[side] != 0) {
            return BATTLE_RESULT_VICTORY;
        }
        if (!BattleMain_IsCommTrainerBattle(flow->mainModule)) {
            return BATTLE_RESULT_DRAW;
        }
        if (alive[0] == 0) {
            monId = BattleFaintRecord_GetLastFainted(&flow->faintRecord);
            if (monId != BATTLE_MONID_NONE) {
                monSide = GetSideFromMonID(monId);
                if (monSide == side) {
                    return BATTLE_RESULT_VICTORY;
                }
                return BATTLE_RESULT_DEFEAT;
            }
            return BATTLE_RESULT_DRAW;
        }
        return JudgeByRemainingMons(flow, alive, total, side);
    }
    outcome = CheckScriptedBattleRules(flow->mainModule, flow->pokemonCon);
    flow->scriptedRulesOutcome = -outcome;
    if (outcome > 0) {
        return BATTLE_RESULT_VICTORY;
    }
    return BATTLE_RESULT_DEFEAT;
}

// When both sides are still standing: the side with more mons left wins, then the one with more HP left
static u32 JudgeByRemainingMons(BattleServerFlow *flow, const u8 *alive, const u8 *total, u8 side) {
    s32 down0;
    s32 down1;
    s32 hp[2];
    s32 percent[2];
    u8 winner;

    down0 = total[0] - alive[0];
    down1 = total[1] - alive[1];
    if (down0 != down1) {
        winner = down0 >= down1 ? 1 : 0;
        if (winner == side) {
            return BATTLE_RESULT_VICTORY;
        }
        return BATTLE_RESULT_DEFEAT;
    }
    GetSideHP(flow, &hp[0], &percent[0], 0);
    GetSideHP(flow, &hp[1], &percent[1], 1);
    if (percent[0] != percent[1]) {
        winner = percent[0] > percent[1] ? 0 : 1;
        if (winner == side) {
            return BATTLE_RESULT_VICTORY;
        }
        return BATTLE_RESULT_DEFEAT;
    }
    if (hp[0] != hp[1]) {
        winner = hp[0] > hp[1] ? 0 : 1;
        if (winner == side) {
            return BATTLE_RESULT_VICTORY;
        }
        return BATTLE_RESULT_DEFEAT;
    }
    return BATTLE_RESULT_DRAW;
}

// The HP a side has left, in total and in percent of its max
static void GetSideHP(BattleServerFlow *flow, s32 *hp, s32 *percent, u8 side) {
    u32 maxHP;
    u32 i;
    BattleParty *party;
    u8 numberMons;
    u32 j;
    BattleMon *mon;

    maxHP = 0;
    *hp = 0;
    *percent = 0;
    for (i = 0; i < 4; i++) {
        if (DoesClientExist(flow->mainModule, i) && side == GetClientSide(flow->mainModule, i)) {
            party = GetPartyData(flow->pokemonCon, i);
            numberMons = GetNumberMonsInParty(party);
            for (j = 0; j < numberMons; j++) {
                mon = GetBattleMonFromParty(party, j);
                maxHP += GetBattleMonStat(mon, BATTLEMON_MAX_HP);
                *hp += GetBattleMonStat(mon, BATTLEMON_HP);
            }
        }
    }
    *percent = *hp * 100 / maxHP;
}

void EffectivenessTable_Init(u32 *table) {
    u32 i;

    for (i = 0; i < 24; i++) {
        table[i] = 6;
    }
}

void EffectivenessTable_Set(u32 *table, u8 monId, u32 value) {
    table[monId] = value;
}

u32 EffectivenessTable_Get(u32 *table, u8 monId) {
    return table[monId];
}

u32 EffectivenessTable_GetValue(u32 *table, u8 monId) {
    return table[monId];
}
