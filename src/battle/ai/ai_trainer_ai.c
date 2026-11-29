// The ROM names this file tr_ai.c.
#include "types.h"
#include "battle/ai/ai_trainer_ai.h"
#include "battle/battle_field.h"
#include "battle/battle_main.h"
#include "battle/battle_pokemon_param.h"
#include "battle/server/server_flow.h"
#include "constants/abilities.h"
#include "constants/arc.h"
#include "constants/moves.h"
#include "constants/tr_ai.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/os.h"
#include "pml/pml_item.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_personal.h"
#include "system/game/game_vm.h"

// The AI stops thinking for the frame once it has run for this many ticks
#define TRAI_TIME_LIMIT 500

#define TRAI_MOVE_MAX 4
#define TRAI_SCORE_INITIAL 100

// The scripts that are loaded at once, each for one AI flag
#define TRAI_SCRIPT_CACHE_SIZE 4
#define TRAI_SCRIPT_NONE 0xff
// The script of AI_FLAG_EXPERT, which is loaded from the tail of the heap
#define TRAI_SCRIPT_EXPERT 2

// What ends a list of values in a script
#define TRAI_LIST_END 0xffffffff

// TrainerAIContext.status
#define TRAI_STATUS_MOVE_DONE 0x1
#define TRAI_STATUS_FLEE 0x2
#define TRAI_STATUS_SKIP_MOVES 0x8
// The AI ran out of time, and continues where it stopped in the next call
#define TRAI_STATUS_SUSPENDED 0x10

// TrainerAIContext.seq
enum {
    TRAI_SEQUENCE_LOAD_SCRIPT,
    TRAI_SEQUENCE_RUN_SCRIPT,
    TRAI_SEQUENCE_DONE,
};

// How AIConditionalJump compares a value with the script's value
enum {
    AI_CMP_LT,
    AI_CMP_GT,
    AI_CMP_EQ,
    AI_CMP_NE,
    AI_CMP_AND,
    AI_CMP_NAND,
    AI_CMP_LE,
    AI_CMP_GE,
};

typedef struct {
    u8 seq;
    u8 moveIdx;
    u16 moveId;
    s32 scores[TRAI_MOVE_MAX];
    s32 initialScores[TRAI_MOVE_MAX];
    // The best score and move against each position, when choosing a target
    s16 bestScores[BATTLE_POSITION_MAX];
    s8 bestMoves[BATTLE_POSITION_MAX];
    // The value that commands load and compare
    s32 result;
    // The AI flags whose scripts are still to run, shifted so that the next one is bit 0
    u32 flagsRemaining;
    u32 aiFlags;
    u8 status;
    // The AI flag whose script is running, which is also its file in the AI script archive
    u8 scriptIndex;
    u8 chosenMove;
    u8 chosenTarget;
    u8 damageRandom[TRAI_MOVE_MAX];
    // The moves that each position was seen to use
    u16 knownMoves[BATTLE_POSITION_MAX][TRAI_MOVE_MAX];
    u8 knownAbilities[BATTLE_POSITION_MAX];
    u8 unk82[0x12];
    u8 attackerPosition;
    u8 defenderPosition;
    u32 battleStyle;
    u32 battleType;
    HeapID heapId;
    ArcTool *scriptArc;
    ArcTool *itemArc;
    void *script;
    BattleMainModule *mainModule;
    BattleServerFlow *serverFlow;
    BattlePokemonCon *pokemonCon;
    BattleMon *attacker;
    BattleMon *defender;
    // What every command returns, so VM_Run returns after each command
    BOOL commandReturn;
    u32 unkC8;
    // A random number for the turn
    u32 random;
    u64 startTick;
} TrainerAIContext;

typedef struct {
    u8 fileIds[TRAI_SCRIPT_CACHE_SIZE];
    u8 refCounts[TRAI_SCRIPT_CACHE_SIZE];
    void *scripts[TRAI_SCRIPT_CACHE_SIZE];
} TrainerAIScriptCache;

BOOL TrainerAI_ChooseMove(VM *vm, TrainerAIContext *work);
BOOL TrainerAI_ChooseMoveAndTarget(VM *vm, TrainerAIContext *work);
void TrainerAI_RunScripts(VM *vm, TrainerAIContext *work);
BOOL AIGreaterThanRandom(VM *vm, void *work);
BOOL AILessThanRandom(VM *vm, void *work);
BOOL AIEqualToRandom(VM *vm, void *work);
BOOL AINotEqualToRandom(VM *vm, void *work);
void CompareToRandom(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIncrementScore(VM *vm, void *work);
BOOL AIIsHPLessThan(VM *vm, void *work);
BOOL AIIsHPGreaterThan(VM *vm, void *work);
BOOL AIIsHPEqualTo(VM *vm, void *work);
BOOL AIIsHPNotEqualTo(VM *vm, void *work);
void CompareHP(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIHasStatus(VM *vm, void *work);
BOOL AIDoesNotHaveStatus(VM *vm, void *work);
void CheckStatusCondition(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIHasCondition(VM *vm, void *work);
BOOL AIDoesNotHaveCondition(VM *vm, void *work);
void CheckMonCondition(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIsBadlyPoisoned(VM *vm, void *work);
BOOL AIIsNotBadlyPoisoned(VM *vm, void *work);
void CheckBadlyPoisoned(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIHasConditionFlag(VM *vm, void *work);
BOOL AIDoesNotHaveConditionFlag(VM *vm, void *work);
void CheckConditionFlag(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfSideEffect(VM *vm, void *work);
BOOL AIIfNotSideEffect(VM *vm, void *work);
void CheckSideEffect(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfLessThan(VM *vm, void *work);
BOOL AIIfGreaterThan(VM *vm, void *work);
BOOL AIIfEqual(VM *vm, void *work);
BOOL AIIfNotEqual(VM *vm, void *work);
BOOL AIIfBit(VM *vm, void *work);
BOOL AIIfNotBit(VM *vm, void *work);
void CompareResult(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfMove(VM *vm, void *work);
BOOL AIIfNotMove(VM *vm, void *work);
void CheckMove(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfResultInList(VM *vm, void *work);
BOOL AIIfResultNotInList(VM *vm, void *work);
BOOL AIHasDamagingMove(VM *vm, void *work);
BOOL AIDoesNotHaveDamagingMove(VM *vm, void *work);
BOOL AIGetTurnCount(VM *vm, void *work);
BOOL AIGetType(VM *vm, void *work);
BOOL AIGetBasePower(VM *vm, void *work);
BOOL AIGetHighestDamagingMove(VM *vm, void *work);
BOOL AIGetPreviousMove(VM *vm, void *work);
BOOL AICompareSpeed(VM *vm, void *work);
BOOL AICheckTeamCount(VM *vm, void *work);
BOOL AICheckMoveID(VM *vm, void *work);
BOOL AICheckMoveEffect(VM *vm, void *work);
BOOL AICheckAbility(VM *vm, void *work);
BOOL AINop43(VM *vm, void *work);
BOOL AIIfTypeEffectiveness(VM *vm, void *work);
BOOL AIIfStatusInParty(VM *vm, void *work);
BOOL AIIfStatusNotInParty(VM *vm, void *work);
void CheckStatusInParty(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIGetWeather(VM *vm, void *work);
BOOL AIHasMoveID(VM *vm, void *work);
BOOL AIDoesNotHaveMoveID(VM *vm, void *work);
void CompareMoveID(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIStatStageLessThan(VM *vm, void *work);
BOOL AIStatStageGreaterThan(VM *vm, void *work);
BOOL AIStatStageEqual(VM *vm, void *work);
BOOL AIStatStageNotEqual(VM *vm, void *work);
void CompareStatStage(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfCanFaint(VM *vm, void *work);
BOOL AIIfCannotFaint(VM *vm, void *work);
void CheckCanFaint(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfHasMove(VM *vm, void *work);
BOOL AIIfDoesNotHaveMove(VM *vm, void *work);
void CheckHasMove(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfHasMoveWithEffect(VM *vm, void *work);
BOOL AIIfDoesNotHaveMoveWithEffect(VM *vm, void *work);
void CheckHasMoveWithEffect(VM *vm, TrainerAIContext *work, u32 op);
BOOL AINop60(VM *vm, void *work);
BOOL AIFlee(VM *vm, void *work);
BOOL AINop62(VM *vm, void *work);
BOOL AINop63(VM *vm, void *work);
BOOL AIGetHeldItem(VM *vm, void *work);
BOOL AIGetItemEffect(VM *vm, void *work);
BOOL AIGetGender(VM *vm, void *work);
BOOL AIIsFakeOutActive(VM *vm, void *work);
BOOL AIGetStockpileCount(VM *vm, void *work);
BOOL AIGetBattleStyle(VM *vm, void *work);
BOOL AIGetBattleType(VM *vm, void *work);
BOOL AIGetConsumedItem(VM *vm, void *work);
BOOL AINop72(VM *vm, void *work);
BOOL AIGetMovePower(VM *vm, void *work);
BOOL AIGetMoveID(VM *vm, void *work);
BOOL AIGetProtectCount(VM *vm, void *work);
BOOL AIJump(VM *vm, void *work);
BOOL AIEnd(VM *vm, void *work);
BOOL AICompareLevel(VM *vm, void *work);
BOOL AIIfTaunted(VM *vm, void *work);
BOOL AIIfNotTaunted(VM *vm, void *work);
void CheckTauntStatus(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIIfTargetIsAlly(VM *vm, void *work);
BOOL AIDoesMonHaveType(VM *vm, void *work);
BOOL AIGuessAbility(VM *vm, void *work);
BOOL AIIfFlashFireIsActive(VM *vm, void *work);
BOOL AIIfHasItem(VM *vm, void *work);
BOOL AIIfFieldEffect(VM *vm, void *work);
BOOL AIGetSideEffect(VM *vm, void *work);
BOOL AIIfPartyMemberDamaged(VM *vm, void *work);
BOOL AIIfPartyMemberUsedPP(VM *vm, void *work);
BOOL AIGetFlingPower(VM *vm, void *work);
BOOL AIGetMovePP(VM *vm, void *work);
BOOL AIIfCanUseLastJoinAvenue(VM *vm, void *work);
BOOL AIGetMoveCategory(VM *vm, void *work);
BOOL AIGetLastMoveCategory(VM *vm, void *work);
BOOL AIGetOrderInTurn(VM *vm, void *work);
BOOL AIGetTurnsOnField(VM *vm, void *work);
BOOL AIIfPartyMemberDealsMoreDamage(VM *vm, void *work);
BOOL AIIfHasSuperEffectiveMove(VM *vm, void *work);
BOOL AIIfLastMoveDealsMoreDamage(VM *vm, void *work);
BOOL AIGetPositiveStatStageTotal(VM *vm, void *work);
BOOL AIGetStatStageDifference(VM *vm, void *work);
BOOL AINop102(VM *vm, void *work);
BOOL AINop103(VM *vm, void *work);
BOOL AINop104(VM *vm, void *work);
BOOL AIGetHighestDamagingMoveWithPartners(VM *vm, void *work);
BOOL AIIsFainted(VM *vm, void *work);
BOOL AIIsNotFainted(VM *vm, void *work);
void CheckIfFainted(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIGetAbility(VM *vm, void *work);
BOOL AIIfSubstitute(VM *vm, void *work);
BOOL AIGetSpecies(VM *vm, void *work);
BOOL AIGreaterThanTurnRandom(VM *vm, void *work);
BOOL AILessThanTurnRandom(VM *vm, void *work);
BOOL AIEqualToTurnRandom(VM *vm, void *work);
BOOL AINotEqualToTurnRandom(VM *vm, void *work);
void CompareToTurnRandom(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIJumpByMoveEffect(VM *vm, void *work);
BOOL AIIfFutureSightPending(VM *vm, void *work);
BOOL AIIsAtkLessThanSpecialAtk(VM *vm, void *work);
BOOL AIIsAtkGreaterThanSpecialAtk(VM *vm, void *work);
BOOL AIIsAtkEqualToSpecialAtk(VM *vm, void *work);
void CompareOffensiveStats(VM *vm, TrainerAIContext *work, u32 op);
BOOL AIConditionalJump(VM *vm, u32 op, s32 value, s32 ref, s32 offset);
u8 TrainerAI_GetTargetPosition(TrainerAIContext *work, u32 side);
u32 GuessAbility(TrainerAIContext *work, u32 side, u8 pos);
BattleMon *TrainerAI_GetBattleMon(TrainerAIContext *work, u8 pos);
BattleMon *TrainerAI_GetPartyMon(BattleParty *party, u8 index);
void TrainerAI_ResetScores(TrainerAIContext *work);
void TrainerAI_RememberDefenderMove(TrainerAIContext *work);
s32 GetMoveData(TrainerAIContext *work, u16 move, u32 param);
BOOL GetMoveFlag(TrainerAIContext *work, u16 move, u32 flag);
u32 TrainerAI_GetMaxDamage(TrainerAIContext *work, BattleMon *attacker, BattleMon *defender, u32 damageRoll);
s32 GetItemData(TrainerAIContext *work, u16 item, u32 param);
void TrainerAI_CreateScriptCache(HeapID heapId);
void TrainerAI_FreeScriptCache(void);
void *TrainerAI_LoadScript(TrainerAIContext *work);
void TrainerAI_ReleaseScript(TrainerAIContext *work);

static const VMCommand sTrainerAICommands[] = {
    AIGreaterThanRandom,
    AILessThanRandom,
    AIEqualToRandom,
    AINotEqualToRandom,
    AIIncrementScore,
    AIIsHPLessThan,
    AIIsHPGreaterThan,
    AIIsHPEqualTo,
    AIIsHPNotEqualTo,
    AIHasStatus,
    AIDoesNotHaveStatus,
    AIHasCondition,
    AIDoesNotHaveCondition,
    AIIsBadlyPoisoned,
    AIIsNotBadlyPoisoned,
    AIHasConditionFlag,
    AIDoesNotHaveConditionFlag,
    AIIfSideEffect,
    AIIfNotSideEffect,
    AIIfLessThan,
    AIIfGreaterThan,
    AIIfEqual,
    AIIfNotEqual,
    AIIfBit,
    AIIfNotBit,
    AIIfMove,
    AIIfNotMove,
    AIIfResultInList,
    AIIfResultNotInList,
    AIHasDamagingMove,
    AIDoesNotHaveDamagingMove,
    AIGetTurnCount,
    AIGetType,
    AIGetBasePower,
    AIGetHighestDamagingMove,
    AIGetPreviousMove,
    AIIfEqual,
    AIIfNotEqual,
    AICompareSpeed,
    AICheckTeamCount,
    AICheckMoveID,
    AICheckMoveEffect,
    AICheckAbility,
    AINop43,
    AIIfTypeEffectiveness,
    AIIfStatusInParty,
    AIIfStatusNotInParty,
    AIGetWeather,
    AIHasMoveID,
    AIDoesNotHaveMoveID,
    AIStatStageLessThan,
    AIStatStageGreaterThan,
    AIStatStageEqual,
    AIStatStageNotEqual,
    AIIfCanFaint,
    AIIfCannotFaint,
    AIIfHasMove,
    AIIfDoesNotHaveMove,
    AIIfHasMoveWithEffect,
    AIIfDoesNotHaveMoveWithEffect,
    AINop60,
    AIFlee,
    AINop62,
    AINop63,
    AIGetHeldItem,
    AIGetItemEffect,
    AIGetGender,
    AIIsFakeOutActive,
    AIGetStockpileCount,
    AIGetBattleStyle,
    AIGetBattleType,
    AIGetConsumedItem,
    AINop72,
    AIGetMovePower,
    AIGetMoveID,
    AIGetProtectCount,
    AIJump,
    AIEnd,
    AICompareLevel,
    AIIfTaunted,
    AIIfNotTaunted,
    AIIfTargetIsAlly,
    AIDoesMonHaveType,
    AIGuessAbility,
    AIIfFlashFireIsActive,
    AIIfHasItem,
    AIIfFieldEffect,
    AIGetSideEffect,
    AIIfPartyMemberDamaged,
    AIIfPartyMemberUsedPP,
    AIGetFlingPower,
    AIGetMovePP,
    AIIfCanUseLastJoinAvenue,
    AIGetMoveCategory,
    AIGetLastMoveCategory,
    AIGetOrderInTurn,
    AIGetTurnsOnField,
    AIIfPartyMemberDealsMoreDamage,
    AIIfHasSuperEffectiveMove,
    AIIfLastMoveDealsMoreDamage,
    AIGetPositiveStatStageTotal,
    AIGetStatStageDifference,
    AINop102,
    AINop103,
    AINop104,
    AIGetHighestDamagingMoveWithPartners,
    AIIsFainted,
    AIIsNotFainted,
    AIGetAbility,
    AIIfSubstitute,
    AIGetSpecies,
    AIGreaterThanTurnRandom,
    AILessThanTurnRandom,
    AIEqualToTurnRandom,
    AINotEqualToTurnRandom,
    AIJumpByMoveEffect,
    AIIfFutureSightPending,
    AIIsAtkLessThanSpecialAtk,
    AIIsAtkGreaterThanSpecialAtk,
    AIIsAtkEqualToSpecialAtk,
};

static const VMInitParam sTrainerAIVMInitParam = {
    16, 8, sTrainerAICommands, NELEMS(sTrainerAICommands), NULL, 0, 0,
};

static TrainerAIScriptCache *sScriptCache;

VM *TrainerAI_CreateVM(BattleMainModule *mainModule, BattleServerFlow *serverFlow, BattlePokemonCon *pokemonCon,
                       u32 aiFlags, HeapID heapId) {
    TrainerAIContext *work = GFL_HeapAllocate(heapId, sizeof(TrainerAIContext), TRUE, "tr_ai.c", 473);
    VM *vm;

    work->heapId = heapId;
    work->commandReturn = TRUE;
    work->aiFlags = aiFlags;
    work->scriptArc = GFL_ArcSystemCreateFileHandle(ARCID_TRAI_SCRIPT, heapId);
    work->itemArc = PML_ItemArcHandleCreate(heapId);
    work->mainModule = mainModule;
    work->serverFlow = serverFlow;
    work->pokemonCon = pokemonCon;
    work->battleStyle = BattleSetup_GetBattleStyle(mainModule);
    work->battleType = BattleSetup_GetBattleType(mainModule);
    vm = VM_Create(heapId, &sTrainerAIVMInitParam);
    VM_ChangeEnv(vm, work);
    if (!PML_MoveIsDataCachePresent()) {
        PML_MoveInitDataCache(48, heapId);
    }
    TrainerAI_CreateScriptCache(work->heapId);
    return vm;
}

BOOL TrainerAI_Think(VM *vm) {
    TrainerAIContext *work = VM_GetEnv(vm);
    s32 targets[3];
    s32 count;
    BOOL suspended;

    if (work->battleStyle == BTL_STYLE_SINGLE) {
        work->defenderPosition = work->attackerPosition ^ 1;
        return TrainerAI_ChooseMove(vm, work);
    }
    if (work->battleStyle == BTL_STYLE_DOUBLE || work->battleStyle == BTL_STYLE_TRIPLE) {
        return TrainerAI_ChooseMoveAndTarget(vm, work);
    }

    // A rotation battle: think against a random opponent
    count = 0;
    for (work->defenderPosition = 0; work->defenderPosition < BATTLE_POSITION_MAX; work->defenderPosition++) {
        if (work->defenderPosition != work->attackerPosition &&
            (work->defenderPosition & 1) != (work->attackerPosition & 1) &&
            IsFainted(TrainerAI_GetBattleMon(work, work->defenderPosition)) != TRUE) {
            targets[count++] = work->defenderPosition;
        }
    }
    work->defenderPosition = targets[GFL_RandomMTRange(count)];
    suspended = TrainerAI_ChooseMove(vm, work);
    if (!suspended) {
        work->chosenTarget = 0;
    }
    return suspended;
}

void TrainerAI_DeleteVM(VM *vm) {
    TrainerAIContext *work = VM_GetEnv(vm);

    GFL_ArcToolFree(work->scriptArc);
    GFL_ArcToolFree(work->itemArc);
    GFL_HeapFree(work);
    VM_Free(vm);
    if (PML_MoveIsDataCachePresent() == TRUE) {
        PML_MoveFreeDataCache();
    }
    TrainerAI_FreeScriptCache();
}

void TrainerAI_Setup(VM *vm, const u8 *usableMoves, u8 attackerPosition) {
    TrainerAIContext *work = VM_GetEnv(vm);
    s32 i;

    work->seq = TRAI_SEQUENCE_LOAD_SCRIPT;
    work->moveId = 0;
    work->moveIdx = 0;
    work->result = 0;
    work->status = 0;
    work->scriptIndex = 0;
    work->attackerPosition = attackerPosition;
    work->flagsRemaining = work->aiFlags;
    work->unkC8 = 4;
    for (i = 0; i < TRAI_MOVE_MAX; i++) {
        if (usableMoves[i] == 0) {
            work->initialScores[i] = 0;
        } else {
            work->initialScores[i] = TRAI_SCORE_INITIAL;
        }
        work->damageRandom[i] = 100 - GFL_RandomMTRange(16);
    }
    work->random = GFL_RandomMTRange(256);
}

u8 TrainerAI_GetChosenMove(VM *vm) {
    TrainerAIContext *work = VM_GetEnv(vm);

    return work->chosenMove;
}

u8 TrainerAI_GetChosenTarget(VM *vm) {
    TrainerAIContext *work = VM_GetEnv(vm);

    return work->chosenTarget;
}

BOOL TrainerAI_ChooseMove(VM *vm, TrainerAIContext *work) {
    s32 bestScores[TRAI_MOVE_MAX];
    u8 bestMoves[TRAI_MOVE_MAX];
    s32 count;
    s32 i;
    u8 move;

    work->attacker = TrainerAI_GetBattleMon(work, work->attackerPosition);
    work->defender = TrainerAI_GetBattleMon(work, work->defenderPosition);
    if (!(work->status & TRAI_STATUS_SUSPENDED)) {
        TrainerAI_ResetScores(work);
        TrainerAI_RememberDefenderMove(work);
    }
    while (work->flagsRemaining != 0) {
        if (work->flagsRemaining & 1) {
            if (!(work->status & TRAI_STATUS_SUSPENDED)) {
                work->seq = TRAI_SEQUENCE_LOAD_SCRIPT;
            }
            work->status &= (u8)~TRAI_STATUS_SUSPENDED;
            work->startTick = OS_GetTick();
            TrainerAI_RunScripts(vm, work);
            if (work->status & TRAI_STATUS_SUSPENDED) {
                return TRUE;
            }
        }
        work->flagsRemaining >>= 1;
        work->scriptIndex++;
        work->moveIdx = 0;
    }

    if (work->status & TRAI_STATUS_FLEE) {
        move = TRAI_MOVE_FLEE;
    } else {
        bestScores[0] = work->scores[0];
        count = 1;
        bestMoves[0] = 0;
        for (i = 1; i < TRAI_MOVE_MAX; i++) {
            if (i < GetBattleMonMoveCount(work->attacker)) {
                if (bestScores[0] == work->scores[i]) {
                    bestScores[count] = work->scores[i];
                    bestMoves[count++] = i;
                }
                if (bestScores[0] < work->scores[i]) {
                    bestScores[0] = work->scores[i];
                    count = 1;
                    bestMoves[0] = i;
                }
            }
        }
        move = bestMoves[GFL_RandomMTRange(count)];
    }
    work->chosenMove = move;
    work->chosenTarget = work->defenderPosition;
    return FALSE;
}

BOOL TrainerAI_ChooseMoveAndTarget(VM *vm, TrainerAIContext *work) {
    s32 bestScores[TRAI_MOVE_MAX];
    u8 bestMoves[TRAI_MOVE_MAX];
    u8 targets[BATTLE_POSITION_MAX];
    s32 positionCount;
    s32 count;
    s32 i;
    u8 pos;
    s16 best;
    u16 move;

    if (work->battleStyle == BTL_STYLE_DOUBLE) {
        positionCount = 4;
    } else {
        positionCount = 6;
    }
    if (!(work->status & TRAI_STATUS_SUSPENDED)) {
        work->defenderPosition = 0;
    }
    for (; work->defenderPosition < positionCount; work->defenderPosition++) {
        work->attacker = TrainerAI_GetBattleMon(work, work->attackerPosition);
        work->defender = TrainerAI_GetBattleMon(work, work->defenderPosition);
        if (!(work->status & TRAI_STATUS_SUSPENDED)) {
            if (work->defender == NULL) {
                work->bestMoves[work->defenderPosition] = -1;
                work->bestScores[work->defenderPosition] = -1;
                continue;
            }
            if (work->defenderPosition == work->attackerPosition || IsFainted(work->defender) == TRUE) {
                work->bestMoves[work->defenderPosition] = -1;
                work->bestScores[work->defenderPosition] = -1;
                continue;
            }
            TrainerAI_ResetScores(work);
            TrainerAI_RememberDefenderMove(work);
            work->scriptIndex = 0;
            work->moveIdx = 0;
            work->flagsRemaining = work->aiFlags;
        }
        while (work->flagsRemaining != 0) {
            if (work->flagsRemaining & 1) {
                if (!(work->status & TRAI_STATUS_SUSPENDED)) {
                    work->seq = TRAI_SEQUENCE_LOAD_SCRIPT;
                }
                work->status &= (u8)~TRAI_STATUS_SUSPENDED;
                work->startTick = OS_GetTick();
                TrainerAI_RunScripts(vm, work);
                if (work->status & TRAI_STATUS_SUSPENDED) {
                    return TRUE;
                }
            }
            work->flagsRemaining >>= 1;
            work->scriptIndex++;
            work->moveIdx = 0;
        }

        if (work->status & TRAI_STATUS_FLEE) {
            work->chosenMove = TRAI_MOVE_FLEE;
            continue;
        }
        bestScores[0] = work->scores[0];
        count = 1;
        bestMoves[0] = 0;
        for (i = 1; i < TRAI_MOVE_MAX; i++) {
            if (i < GetBattleMonMoveCount(work->attacker)) {
                if (bestScores[0] == work->scores[i]) {
                    bestScores[count] = work->scores[i];
                    bestMoves[count++] = i;
                }
                if (bestScores[0] < work->scores[i]) {
                    bestScores[0] = work->scores[i];
                    count = 1;
                    bestMoves[0] = i;
                }
            }
        }
        work->bestMoves[work->defenderPosition] = bestMoves[GFL_RandomMTRange(count)];
        work->bestScores[work->defenderPosition] = bestScores[0];
        // Don't target a partner unless the move scored at least the initial score
        if (!AreClientsOnOppositeSides(work->mainModule,
                                       GetClientIDFromPosition(work->mainModule, work->attackerPosition),
                                       GetClientIDFromPosition(work->mainModule, work->defenderPosition)) &&
            work->bestScores[work->defenderPosition] < TRAI_SCORE_INITIAL) {
            work->bestScores[work->defenderPosition] = -1;
        }
    }

    best = work->bestScores[0];
    targets[0] = 0;
    count = 1;
    for (pos = 1; pos < positionCount; pos++) {
        if (best == work->bestScores[pos]) {
            targets[count++] = pos;
        }
        if (best < work->bestScores[pos]) {
            best = work->bestScores[pos];
            targets[0] = pos;
            count = 1;
        }
    }
    work->chosenTarget = targets[GFL_RandomMTRange(count)];
    work->chosenMove = work->bestMoves[work->chosenTarget];
    if (GetMoveData(work, MoveGetID(work->attacker, work->chosenMove), MOVE_PARAM_TARGET) == 1 &&
        !(work->chosenTarget & 1)) {
        work->chosenTarget = work->attackerPosition;
    }
    move = MoveGetID(work->attacker, work->chosenMove);
    if (work->battleStyle == BTL_STYLE_TRIPLE && !IsAdjacentOpponent(work->attackerPosition, work->chosenTarget) &&
        !GetMoveFlag(work, move, 11)) {
        work->chosenTarget = (work->chosenTarget & 1) + 2;
    }
    return FALSE;
}

void TrainerAI_RunScripts(VM *vm, TrainerAIContext *work) {
    while (work->seq != TRAI_SEQUENCE_DONE && !(work->status & TRAI_STATUS_SUSPENDED)) {
        switch (work->seq) {
        case TRAI_SEQUENCE_LOAD_SCRIPT:
            if (GetMovePP(work->attacker, work->moveIdx) == 0) {
                work->moveId = 0;
            } else {
                work->moveId = MoveGetID(work->attacker, work->moveIdx);
                work->script = TrainerAI_LoadScript(work);
                VM_LoadScript(vm, work->script);
            }
            work->seq++;
            // fallthrough
        case TRAI_SEQUENCE_RUN_SCRIPT:
            // In a triple battle, skip moves that can't reach the defender
            if (work->battleStyle == BTL_STYLE_TRIPLE && work->moveId != 0 &&
                !IsAdjacentOpponent(work->attackerPosition, work->defenderPosition) &&
                !GetMoveFlag(work, work->moveId, 11)) {
                work->moveId = 0;
                VM_Halt(vm);
                TrainerAI_ReleaseScript(work);
                work->script = NULL;
            }
            if (work->moveId != 0) {
                VM_Run(vm);
                if (work->status & TRAI_STATUS_MOVE_DONE) {
                    work->status &= (u8)~TRAI_STATUS_SUSPENDED;
                    TrainerAI_ReleaseScript(work);
                    work->script = NULL;
                } else if (OS_GetTick() - work->startTick > TRAI_TIME_LIMIT) {
                    work->status |= TRAI_STATUS_SUSPENDED;
                    break;
                }
            } else {
                work->scores[work->moveIdx] = 0;
                work->status |= TRAI_STATUS_MOVE_DONE;
            }
            if (work->status & TRAI_STATUS_MOVE_DONE) {
                work->moveIdx++;
                if (work->moveIdx < GetBattleMonMoveCount(work->attacker) && !(work->status & TRAI_STATUS_SKIP_MOVES)) {
                    work->seq = TRAI_SEQUENCE_LOAD_SCRIPT;
                } else {
                    work->seq++;
                }
                work->status &= (u8)~TRAI_STATUS_MOVE_DONE;
            }
            break;
        case TRAI_SEQUENCE_DONE:
        default:
            work->seq = TRAI_SEQUENCE_DONE;
            break;
        }
    }
}

BOOL AIGreaterThanRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToRandom(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AILessThanRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToRandom(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIEqualToRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToRandom(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AINotEqualToRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToRandom(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CompareToRandom(VM *vm, TrainerAIContext *work, u32 op) {
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, GFL_RandomMTRange(256), value, offset);
}

BOOL AIIncrementScore(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->scores[work->moveIdx] += (s32)VM_Read32(vm);
    if (work->scores[work->moveIdx] < 0) {
        work->scores[work->moveIdx] = 0;
    }
    return work->commandReturn;
}

BOOL AIIsHPLessThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareHP(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AIIsHPGreaterThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareHP(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIIsHPEqualTo(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareHP(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIsHPNotEqualTo(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareHP(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CompareHP(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op,
                      FX_Whole(GetHPRatio(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)))),
                      value, offset);
}

BOOL AIHasStatus(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckStatusCondition(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

BOOL AIDoesNotHaveStatus(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckStatusCondition(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

void CheckStatusCondition(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, GetBattleMonStatus(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side))),
                      0, offset);
}

BOOL AIHasCondition(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckMonCondition(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIDoesNotHaveCondition(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckMonCondition(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckMonCondition(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    u32 condition = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op,
                      CheckCondition(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)), condition),
                      TRUE, offset);
}

BOOL AIIsBadlyPoisoned(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckBadlyPoisoned(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIsNotBadlyPoisoned(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckBadlyPoisoned(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckBadlyPoisoned(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    BattleMon *mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side));
    BOOL poisoned = FALSE;
    BattleConditionCont cont;

    if (CheckCondition(mon, CONDITION_POISON)) {
        cont = GetConditionContinuationParam(mon, CONDITION_POISON);
        if (Condition_IsBadlyPoisoned(cont)) {
            poisoned = TRUE;
        }
    }
    AIConditionalJump(vm, op, poisoned, TRUE, offset);
}

BOOL AIHasConditionFlag(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckConditionFlag(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIDoesNotHaveConditionFlag(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckConditionFlag(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckConditionFlag(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    u32 flag = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(
        vm, op, GetAdditionalConditionFlag(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)), flag),
        TRUE, offset);
}

BOOL AIIfSideEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckSideEffect(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfNotSideEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckSideEffect(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckSideEffect(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    u32 sideEffect = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op,
                      BattleServerFlow_GetSideEffectLayers(work->serverFlow, TrainerAI_GetTargetPosition(work, side),
                                                           sideEffect) != 0,
                      TRUE, offset);
}

BOOL AIIfLessThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AIIfGreaterThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIIfEqual(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfNotEqual(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

BOOL AIIfBit(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_AND);
    return work->commandReturn;
}

BOOL AIIfNotBit(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareResult(vm, work, AI_CMP_NAND);
    return work->commandReturn;
}

void CompareResult(VM *vm, TrainerAIContext *work, u32 op) {
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, work->result, value, offset);
}

BOOL AIIfMove(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckMove(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfNotMove(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckMove(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckMove(VM *vm, TrainerAIContext *work, u32 op) {
    s32 move = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, work->moveId, move, offset);
}

// The list is 32-bit values, stored as 16-bit halves, and ends with 0xffffffff
BOOL AIIfResultInList(VM *vm, void *data) {
    TrainerAIContext *work = data;
    const u16 *list = (const u16 *)(vm->pc + (s32)VM_Read32(vm));
    s32 offset = VM_Read32(vm);
    s32 i = 0;
    u32 value;

    do {
        value = list[i] | (list[i + 1] << 16);
        if (work->result == value) {
            VM_Jump(vm, vm->pc + offset);
            break;
        }
        i += 2;
    } while (value != TRAI_LIST_END);
    return work->commandReturn;
}

BOOL AIIfResultNotInList(VM *vm, void *data) {
    TrainerAIContext *work = data;
    const u16 *list = (const u16 *)(vm->pc + (s32)VM_Read32(vm));
    s32 offset = VM_Read32(vm);
    s32 i = 0;
    u32 value;

    do {
        value = list[i] | (list[i + 1] << 16);
        if (work->result == value) {
            return work->commandReturn;
        }
        i += 2;
    } while (value != TRAI_LIST_END);
    VM_Jump(vm, vm->pc + offset);
    return work->commandReturn;
}

BOOL AIHasDamagingMove(VM *vm, void *data) {
    TrainerAIContext *work = data;
    s32 offset = VM_Read32(vm);
    s32 i;

    for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
        if (GetMoveData(work, MoveGetID(work->attacker, i), MOVE_PARAM_POWER) != 0) {
            break;
        }
    }
    if (i < GetBattleMonMoveCount(work->attacker)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIDoesNotHaveDamagingMove(VM *vm, void *data) {
    TrainerAIContext *work = data;
    s32 offset = VM_Read32(vm);
    s32 i;

    for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
        if (GetMoveData(work, MoveGetID(work->attacker, i), MOVE_PARAM_POWER) != 0) {
            break;
        }
    }
    if (i == GetBattleMonMoveCount(work->attacker)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIGetTurnCount(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetTurnCounter(work->serverFlow);
    return work->commandReturn;
}

BOOL AIGetType(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 which = VM_Read32(vm);
    PokemonTypePair attackerTypes = GetPokemonType(work->attacker);
    PokemonTypePair defenderTypes = GetPokemonType(work->defender);

    switch (which) {
    case LOAD_ATTACKER_TYPE_1:
        work->result = PokemonTypePair_GetType1(attackerTypes);
        break;
    case LOAD_DEFENDER_TYPE_1:
        work->result = PokemonTypePair_GetType1(defenderTypes);
        break;
    case LOAD_ATTACKER_TYPE_2:
        work->result = PokemonTypePair_GetType2(attackerTypes);
        break;
    case LOAD_DEFENDER_TYPE_2:
        work->result = PokemonTypePair_GetType2(defenderTypes);
        break;
    case LOAD_MOVE_TYPE:
        work->result = GetMoveData(work, work->moveId, MOVE_PARAM_TYPE);
        break;
    case LOAD_ATTACKER_PARTNER_TYPE_1:
        work->result = PokemonTypePair_GetType1(GetPokemonType(
            TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, AI_BATTLER_ATTACKER_PARTNER))));
        break;
    case LOAD_DEFENDER_PARTNER_TYPE_1:
        work->result = PokemonTypePair_GetType1(GetPokemonType(
            TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, AI_BATTLER_DEFENDER_PARTNER))));
        break;
    case LOAD_ATTACKER_PARTNER_TYPE_2:
        work->result = PokemonTypePair_GetType2(GetPokemonType(
            TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, AI_BATTLER_ATTACKER_PARTNER))));
        break;
    case LOAD_DEFENDER_PARTNER_TYPE_2:
        work->result = PokemonTypePair_GetType2(GetPokemonType(
            TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, AI_BATTLER_DEFENDER_PARTNER))));
        break;
    }
    return work->commandReturn;
}

BOOL AIGetBasePower(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = PML_MoveGetBasePower(work->moveId);
    return work->commandReturn;
}

// Sets the result to 0 if the move does no damage, 1 if another move does more damage, or 2 otherwise
BOOL AIGetHighestDamagingMove(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 damageRoll = VM_Read32(vm);
    u8 attackerId = GetMonID(work->attacker);
    u8 defenderId = GetMonID(work->defender);
    u32 damage = AICalculationDamage(work->serverFlow, attackerId, defenderId, work->moveId, TRUE, damageRoll);
    s32 i;
    u16 move;

    if (damage == 0) {
        work->result = 0;
    } else {
        work->result = 2;
        for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
            move = MoveGetID(work->attacker, i);
            if (i != work->moveIdx &&
                AICalculationDamage(work->serverFlow, attackerId, defenderId, move, TRUE, damageRoll) > damage) {
                work->result = 1;
                break;
            }
        }
    }
    return work->commandReturn;
}

BOOL AIGetPreviousMove(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetPreviousMoveID(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))));
    return work->commandReturn;
}

BOOL AICompareSpeed(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 op = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u16 attackerSpeed = BattleServerFlow_CalculationSpeed(work->serverFlow, work->attacker, TRUE);
    u16 defenderSpeed = BattleServerFlow_CalculationSpeed(work->serverFlow, work->defender, TRUE);

    switch (op) {
    case COMPARE_SPEED_FASTER:
        op = AI_CMP_GT;
        break;
    case COMPARE_SPEED_SLOWER:
        op = AI_CMP_LT;
        break;
    case COMPARE_SPEED_TIE:
        op = AI_CMP_EQ;
        break;
    }
    AIConditionalJump(vm, op, attackerSpeed, defenderSpeed, offset);
    return work->commandReturn;
}

BOOL AICheckTeamCount(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u8 clientId = GetClientIDFromPosition(work->mainModule, TrainerAI_GetTargetPosition(work, VM_Read32(vm)));
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i = GetClientBattlerCount(work->mainModule, clientId);

    work->result = 0;
    for (; i < GetNumberMonsInParty(party); i++) {
        if (CanPokemonBattle(TrainerAI_GetPartyMon(party, i))) {
            work->result++;
        }
    }
    return work->commandReturn;
}

BOOL AICheckMoveID(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = work->moveId;
    return work->commandReturn;
}

BOOL AICheckMoveEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetMoveData(work, work->moveId, MOVE_PARAM_EFFECT);
    return work->commandReturn;
}

BOOL AICheckAbility(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);

    work->result = GuessAbility(work, side, TrainerAI_GetTargetPosition(work, side));
    return work->commandReturn;
}

BOOL AINop43(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AIIfTypeEffectiveness(VM *vm, void *data) {
    TrainerAIContext *work = data;
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 attackerId = GetMonID(work->attacker);

    AIConditionalJump(
        vm, AI_CMP_EQ,
        CalculationMoveEffectiveness(work->serverFlow, attackerId, GetMonID(work->defender), work->moveId), value,
        offset);
    return work->commandReturn;
}

BOOL AIIfStatusInParty(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckStatusInParty(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfStatusNotInParty(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckStatusInParty(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckStatusInParty(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 clientId = GetClientIDFromPosition(work->mainModule, TrainerAI_GetTargetPosition(work, side));
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i = GetClientBattlerCount(work->mainModule, clientId);
    BattleMon *mon;

    for (; i < GetNumberMonsInParty(party); i++) {
        mon = TrainerAI_GetPartyMon(party, i);
        if (!IsFainted(mon) && AIConditionalJump(vm, op, GetBattleMonStatus(mon), 0, offset)) {
            break;
        }
    }
}

BOOL AIGetWeather(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetFieldWeather();
    return work->commandReturn;
}

BOOL AIHasMoveID(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareMoveID(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIDoesNotHaveMoveID(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareMoveID(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

// Compares the move's effect, despite swan's name
void CompareMoveID(VM *vm, TrainerAIContext *work, u32 op) {
    s32 effect = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, GetMoveData(work, work->moveId, MOVE_PARAM_EFFECT), effect, offset);
}

BOOL AIStatStageLessThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareStatStage(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AIStatStageGreaterThan(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareStatStage(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIStatStageEqual(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareStatStage(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIStatStageNotEqual(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareStatStage(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CompareStatStage(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    u32 stat = VM_Read32(vm);
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op,
                      GetBattleMonStat(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)), stat),
                      value, offset);
}

BOOL AIIfCanFaint(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckCanFaint(vm, work, AI_CMP_LE);
    return work->commandReturn;
}

BOOL AIIfCannotFaint(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckCanFaint(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

void CheckCanFaint(VM *vm, TrainerAIContext *work, u32 op) {
    s32 offset;
    u32 hp;
    u8 attackerId;

    VM_Read32(vm);
    offset = VM_Read32(vm);
    hp = GetBattleMonStat(work->defender, BATTLEMON_HP);
    attackerId = GetMonID(work->attacker);
    AIConditionalJump(
        vm, op, hp,
        AICalculationDamage(work->serverFlow, attackerId, GetMonID(work->defender), work->moveId, TRUE, USE_MIN_DAMAGE),
        offset);
}

BOOL AIIfHasMove(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckHasMove(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfDoesNotHaveMove(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckHasMove(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckHasMove(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    u16 move = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 pos = TrainerAI_GetTargetPosition(work, side);
    BOOL found = FALSE;
    BattleMon *mon;
    s32 i;
    u16 other;

    switch (side) {
    case AI_BATTLER_ATTACKER:
        for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
            other = MoveGetID(work->attacker, i);
            if (other == move) {
                found = TRUE;
                break;
            }
        }
        break;
    case AI_BATTLER_ATTACKER_PARTNER:
        mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, AI_BATTLER_ATTACKER_PARTNER));
        if (IsFainted(mon)) {
            break;
        }
        for (i = 0; i < GetBattleMonMoveCount(mon); i++) {
            other = MoveGetID(mon, i);
            if (other == move) {
                found = TRUE;
                break;
            }
        }
        break;
    case AI_BATTLER_DEFENDER:
        // Only the moves the defender was seen to use
        for (i = 0; i < TRAI_MOVE_MAX; i++) {
            if (move == work->knownMoves[pos][i]) {
                found = TRUE;
                break;
            }
        }
        break;
    }
    AIConditionalJump(vm, op, found, TRUE, offset);
}

BOOL AIIfHasMoveWithEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckHasMoveWithEffect(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfDoesNotHaveMoveWithEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckHasMoveWithEffect(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckHasMoveWithEffect(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 effect = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 pos = TrainerAI_GetTargetPosition(work, side);
    BOOL found = FALSE;
    s32 i;
    s32 moveEffect;

    switch (side) {
    case AI_BATTLER_ATTACKER:
        for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
            moveEffect = GetMoveData(work, MoveGetID(work->attacker, i), MOVE_PARAM_EFFECT);
            if (moveEffect == effect) {
                found = TRUE;
                break;
            }
        }
        break;
    case AI_BATTLER_DEFENDER:
        for (i = 0; i < TRAI_MOVE_MAX; i++) {
            if (work->knownMoves[pos][i] != 0) {
                moveEffect = GetMoveData(work, work->knownMoves[pos][i], MOVE_PARAM_EFFECT);
                if (moveEffect == effect) {
                    found = TRUE;
                    break;
                }
            }
        }
        break;
    }
    AIConditionalJump(vm, op, found, TRUE, offset);
}

BOOL AINop60(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AIFlee(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->status |= TRAI_STATUS_FLEE;
    return work->commandReturn;
}

BOOL AINop62(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AINop63(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AIGetHeldItem(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetBattleMonHeldItem(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))));
    return work->commandReturn;
}

BOOL AIGetItemEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetItemData(
        work, GetBattleMonHeldItem(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm)))), 1);
    return work->commandReturn;
}

BOOL AIGetGender(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetBattleMonStat(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))),
                                    BATTLEMON_GENDER);
    return work->commandReturn;
}

BOOL AIIsFakeOutActive(VM *vm, void *data) {
    TrainerAIContext *work = data;
    BattleMon *mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm)));
    BOOL active = FALSE;

    if (GetAdditionalConditionFlag(mon, 0) == 0) {
        active = TRUE;
    }
    work->result = active;
    return work->commandReturn;
}

BOOL AIGetStockpileCount(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetConditionCount(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))), 0);
    return work->commandReturn;
}

BOOL AIGetBattleStyle(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = work->battleStyle;
    return work->commandReturn;
}

BOOL AIGetBattleType(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = work->battleType;
    return work->commandReturn;
}

BOOL AIGetConsumedItem(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetConsumedItem(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))));
    return work->commandReturn;
}

BOOL AINop72(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

// Replaces the result, a move, with its power
BOOL AIGetMovePower(VM *vm, void *data) {
    TrainerAIContext *work = data;

    if (work->result != 0) {
        work->result = GetMoveData(work, work->result, MOVE_PARAM_POWER);
    } else {
        work->result = 0;
    }
    return work->commandReturn;
}

// Replaces the result, a move, with its effect
BOOL AIGetMoveID(VM *vm, void *data) {
    TrainerAIContext *work = data;

    if (work->result != 0) {
        work->result = GetMoveData(work, work->result, MOVE_PARAM_EFFECT);
    } else {
        work->result = -1;
    }
    return work->commandReturn;
}

BOOL AIGetProtectCount(VM *vm, void *data) {
    TrainerAIContext *work = data;
    BattleMon *mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm)));

    if (GetPreviousMoveID(mon) != MOVE_PROTECT && GetPreviousMoveID(mon) != MOVE_DETECT &&
        GetPreviousMoveID(mon) != MOVE_ENDURE) {
        work->result = 0;
    } else {
        work->result = GetConsecutiveMoveCount(mon);
    }
    return work->commandReturn;
}

BOOL AIJump(VM *vm, void *data) {
    TrainerAIContext *work = data;
    s32 offset = VM_Read32(vm);

    VM_Jump(vm, vm->pc + offset);
    return work->commandReturn;
}

BOOL AIEnd(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->status |= TRAI_STATUS_MOVE_DONE;
    VM_Halt(vm);
    return TRUE;
}

BOOL AICompareLevel(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 mode = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u32 ops[3] = { AI_CMP_GT, AI_CMP_LT, AI_CMP_EQ };
    u32 attackerLevel = GetBattleMonStat(work->attacker, BATTLEMON_LEVEL);

    AIConditionalJump(vm, ops[mode], attackerLevel, GetBattleMonStat(work->defender, BATTLEMON_LEVEL), offset);
    return work->commandReturn;
}

BOOL AIIfTaunted(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckTauntStatus(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIfNotTaunted(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckTauntStatus(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckTauntStatus(VM *vm, TrainerAIContext *work, u32 op) {
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, CheckCondition(work->defender, CONDITION_TAUNT), TRUE, offset);
}

BOOL AIIfTargetIsAlly(VM *vm, void *data) {
    TrainerAIContext *work = data;

    AIConditionalJump(vm, AI_CMP_EQ, work->attackerPosition & 1, work->defenderPosition & 1, VM_Read32(vm));
    return work->commandReturn;
}

BOOL AIDoesMonHaveType(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u8 type = VM_Read32(vm);
    PokemonTypePair types = GetPokemonType(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)));

    if (type == PokemonTypePair_GetType1(types) || type == PokemonTypePair_GetType2(types)) {
        work->result = TRUE;
    } else {
        work->result = FALSE;
    }
    return work->commandReturn;
}

BOOL AIGuessAbility(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u32 ability = VM_Read32(vm);
    u32 guess = GuessAbility(work, side, TrainerAI_GetTargetPosition(work, side));

    if (guess == ability) {
        work->result = TRUE;
    } else {
        work->result = FALSE;
    }
    return work->commandReturn;
}

BOOL AIIfFlashFireIsActive(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    if (GetAdditionalConditionFlag(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)), 13)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIIfHasItem(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u32 item = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    if (item == GetBattleMonHeldItem(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)))) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIIfFieldEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 fieldEffect = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, AI_CMP_EQ, IsFieldEffectActive(fieldEffect), TRUE, offset);
    return work->commandReturn;
}

BOOL AIGetSideEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u32 sideEffect = VM_Read32(vm);

    work->result =
        BattleServerFlow_GetSideEffectLayers(work->serverFlow, TrainerAI_GetTargetPosition(work, side), sideEffect);
    return work->commandReturn;
}

// Checks the party's Pokemon that aren't in battle. For each one that hasn't fainted, the original checks the HP of
// the Pokemon at the position instead of the party member's
BOOL AIIfPartyMemberDamaged(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 pos = TrainerAI_GetTargetPosition(work, side);
    u8 clientId = GetClientIDFromPosition(work->mainModule, pos);
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i = GetClientBattlerCount(work->mainModule, clientId);

    for (; i < GetNumberMonsInParty(party); i++) {
        if (!IsFainted(TrainerAI_GetPartyMon(party, i)) &&
            AIConditionalJump(vm, AI_CMP_LT, GetHPRatio(TrainerAI_GetBattleMon(work, pos)), 100, offset)) {
            break;
        }
    }
    return work->commandReturn;
}

// Checks the party's Pokemon that aren't in battle. For each one that hasn't fainted, the original checks the PP of
// the Pokemon at the position instead of the party member's
BOOL AIIfPartyMemberUsedPP(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 pos = TrainerAI_GetTargetPosition(work, side);
    u8 clientId = GetClientIDFromPosition(work->mainModule, pos);
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i = GetClientBattlerCount(work->mainModule, clientId);
    s32 j;

    for (; i < GetNumberMonsInParty(party); i++) {
        if (IsFainted(TrainerAI_GetPartyMon(party, i))) {
            continue;
        }
        for (j = 0; j < GetBattleMonMoveCount(TrainerAI_GetBattleMon(work, pos)); j++) {
            if (AIConditionalJump(vm, AI_CMP_NE, GetMovePPUsed(TrainerAI_GetBattleMon(work, pos), j), 0, offset)) {
                break;
            }
        }
        if (j != GetBattleMonMoveCount(TrainerAI_GetBattleMon(work, pos))) {
            break;
        }
    }
    return work->commandReturn;
}

BOOL AIGetFlingPower(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u8 pos = TrainerAI_GetTargetPosition(work, VM_Read32(vm));

    work->result = 0;
    if (!CheckCondition(TrainerAI_GetBattleMon(work, pos), CONDITION_EMBARGO)) {
        work->result =
            GetItemData(work, GetBattleMonHeldItem(TrainerAI_GetBattleMon(work, pos)), ITEM_PARAM_FLING_POWER);
    }
    return work->commandReturn;
}

BOOL AIGetMovePP(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetMovePP(work->attacker, work->moveIdx);
    return work->commandReturn;
}

BOOL AIIfCanUseLastJoinAvenue(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    BattleMon *mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side));
    u8 count = CountUsedMoves(mon);

    if (count >= GetBattleMonMoveCount(mon) && GetBattleMonMoveCount(mon) > 1) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIGetMoveCategory(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetMoveData(work, work->moveId, MOVE_PARAM_CATEGORY);
    return work->commandReturn;
}

BOOL AIGetLastMoveCategory(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u16 move = GetPreviousMoveID(work->defender);

    if (move != 0) {
        work->result = GetMoveData(work, move, MOVE_PARAM_CATEGORY);
    } else {
        work->result = 0;
    }
    return work->commandReturn;
}

BOOL AIGetOrderInTurn(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = BattleServerFlow_CountFasterMons(
        work->serverFlow, TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))), TRUE);
    return work->commandReturn;
}

// Loads the 16-bit value at 0x146 in the Pokemon at the position. Gen 4's AI has its command that loads the turns
// since the Pokemon switched in at this place in the command table
BOOL AIGetTurnsOnField(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result =
        BattleMon_GetTurnsOnField(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))));
    return work->commandReturn;
}

// Jumps if one of the party's Pokemon that aren't in battle can deal more damage to the defender than the attacker
BOOL AIIfPartyMemberDealsMoreDamage(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 damageRoll = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 clientId = GetClientIDFromPosition(work->mainModule, work->attackerPosition);
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i = GetClientBattlerCount(work->mainModule, clientId);
    u32 damage = TrainerAI_GetMaxDamage(work, work->attacker, work->defender, damageRoll);
    BattleMon *mon;

    for (; i < GetNumberMonsInParty(party); i++) {
        mon = TrainerAI_GetPartyMon(party, i);
        GetMonID(mon);
        if (!IsFainted(mon) && TrainerAI_GetMaxDamage(work, mon, work->defender, damageRoll) > damage) {
            VM_Jump(vm, vm->pc + offset);
            break;
        }
    }
    return work->commandReturn;
}

BOOL AIIfHasSuperEffectiveMove(VM *vm, void *data) {
    TrainerAIContext *work = data;
    s32 offset = VM_Read32(vm);
    s32 i;
    u16 move;
    u8 attackerId;
    u32 effectiveness;

    for (i = 0; i < GetBattleMonMoveCount(work->attacker); i++) {
        move = MoveGetID(work->attacker, i);
        attackerId = GetMonID(work->attacker);
        effectiveness = CalculationMoveEffectiveness(work->serverFlow, attackerId, GetMonID(work->defender), move);
        if (effectiveness == TYPE_EFFECTIVENESS_DOUBLE || effectiveness == TYPE_EFFECTIVENESS_QUADRUPLE) {
            VM_Jump(vm, vm->pc + offset);
            break;
        }
    }
    return work->commandReturn;
}

// Jumps if the last move of the Pokemon at the position deals more damage to the defender than the attacker's moves
BOOL AIIfLastMoveDealsMoreDamage(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u32 damageRoll = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    BattleMon *mon = TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side));
    u32 damage = TrainerAI_GetMaxDamage(work, work->attacker, work->defender, damageRoll);
    u16 move = GetPreviousMoveID(mon);
    u8 monId = GetMonID(mon);

    if (damage < AICalculationDamage(work->serverFlow, monId, GetMonID(work->defender), move, TRUE, damageRoll)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIGetPositiveStatStageTotal(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u8 pos = TrainerAI_GetTargetPosition(work, VM_Read32(vm));
    u32 stats[7] = { BATTLEMON_ATTACK_STAGE,     BATTLEMON_DEFENSE_STAGE, BATTLEMON_SP_ATTACK_STAGE,
                     BATTLEMON_SP_DEFENSE_STAGE, BATTLEMON_SPEED_STAGE,   BATTLEMON_ACCURACY_STAGE,
                     BATTLEMON_EVASION_STAGE };
    u32 i;
    s32 stage;

    work->result = 0;
    for (i = 0; i < 7; i++) {
        stage = GetBattleMonStat(TrainerAI_GetBattleMon(work, pos), stats[i]);
        if (stage > BATTLEMON_STAT_STAGE_NEUTRAL) {
            work->result += stage - BATTLEMON_STAT_STAGE_NEUTRAL;
        }
    }
    return work->commandReturn;
}

BOOL AIGetStatStageDifference(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    u32 stat = VM_Read32(vm);

    work->result = GetBattleMonStat(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)), stat) -
                   GetBattleMonStat(work->attacker, stat);
    return work->commandReturn;
}

BOOL AINop102(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AINop103(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

BOOL AINop104(VM *vm, void *data) {
    TrainerAIContext *work = data;

    return work->commandReturn;
}

// Like AIGetHighestDamagingMove, with the moves of the attacker's side that are in battle
BOOL AIGetHighestDamagingMoveWithPartners(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 damageRoll = VM_Read32(vm);
    u8 clientId = GetClientIDFromPosition(work->mainModule, work->attackerPosition);
    BattleParty *party = GetClientParty(work->pokemonCon, clientId);
    s32 i;
    s32 attackerIndex;
    u8 attackerId;
    u8 defenderId;
    u32 damage;
    s32 count;
    s32 j;
    BattleMon *mon;
    u8 monId;
    u16 move;

    count = GetClientBattlerCount(work->mainModule, clientId);
    attackerIndex = FindPartyMon(party, work->attacker);
    attackerId = GetMonID(work->attacker);
    defenderId = GetMonID(work->defender);
    damage = AICalculationDamage(work->serverFlow, attackerId, defenderId, work->moveId, TRUE, damageRoll);

    if (attackerIndex < 0 || damage == 0) {
        work->result = 0;
        return work->commandReturn;
    }
    for (i = 0; i < count; i++) {
        mon = TrainerAI_GetPartyMon(party, i);
        monId = GetMonID(mon);
        if (CanPokemonBattle(mon) && i != attackerIndex) {
            work->result = 2;
            for (j = 0; j < GetBattleMonMoveCount(mon); j++) {
                move = MoveGetID(mon, j);
                if (j != work->moveIdx &&
                    AICalculationDamage(work->serverFlow, monId, defenderId, move, TRUE, damageRoll) > damage) {
                    work->result = 1;
                    break;
                }
            }
        }
    }
    return work->commandReturn;
}

BOOL AIIsFainted(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckIfFainted(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AIIsNotFainted(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CheckIfFainted(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CheckIfFainted(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, IsFainted(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side))), TRUE,
                      offset);
}

BOOL AIGetAbility(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetBattleMonStat(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))), 17);
    return work->commandReturn;
}

BOOL AIIfSubstitute(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    if (IsSubstituteActive(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, side)))) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIGetSpecies(VM *vm, void *data) {
    TrainerAIContext *work = data;

    work->result = GetBattleMonSpecies(TrainerAI_GetBattleMon(work, TrainerAI_GetTargetPosition(work, VM_Read32(vm))));
    return work->commandReturn;
}

BOOL AIGreaterThanTurnRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToTurnRandom(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AILessThanTurnRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToTurnRandom(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIEqualToTurnRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToTurnRandom(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

BOOL AINotEqualToTurnRandom(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareToTurnRandom(vm, work, AI_CMP_NE);
    return work->commandReturn;
}

void CompareToTurnRandom(VM *vm, TrainerAIContext *work, u32 op) {
    s32 value = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    AIConditionalJump(vm, op, work->random, value, offset);
}

// Jumps to the entry for the move's effect in a table of offsets, or ends the script if the table has no entry.
// Modes other than 0 end the script
BOOL AIJumpByMoveEffect(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 mode = VM_Read32(vm);
    s32 max = VM_Read32(vm);
    const u16 *table = (const u16 *)(vm->pc + (s32)VM_Read32(vm));
    int index;
    BOOL end = FALSE;

    if (mode == 0) {
        index = GetMoveData(work, work->moveId, MOVE_PARAM_EFFECT) * 2;
        if (index / 2 > max) {
            end = TRUE;
        }
    } else {
        end = TRUE;
    }
    if (end == TRUE) {
        return AIEnd(vm, work);
    }
    VM_Jump(vm, (const u8 *)table + (table[index] | (table[index + 1] << 16)));
    return work->commandReturn;
}

// Jumps if overlay 169's check for position effect 3 at the position returns TRUE
BOOL AIIfFutureSightPending(VM *vm, void *data) {
    TrainerAIContext *work = data;
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);

    if (BattleServerFlow_IsPositionEffectFree(work->serverFlow, TrainerAI_GetTargetPosition(work, side), 3)) {
        VM_Jump(vm, vm->pc + offset);
    }
    return work->commandReturn;
}

BOOL AIIsAtkLessThanSpecialAtk(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareOffensiveStats(vm, work, AI_CMP_LT);
    return work->commandReturn;
}

BOOL AIIsAtkGreaterThanSpecialAtk(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareOffensiveStats(vm, work, AI_CMP_GT);
    return work->commandReturn;
}

BOOL AIIsAtkEqualToSpecialAtk(VM *vm, void *data) {
    TrainerAIContext *work = data;

    CompareOffensiveStats(vm, work, AI_CMP_EQ);
    return work->commandReturn;
}

// The original compares the position with the special attack, and discards the attack
void CompareOffensiveStats(VM *vm, TrainerAIContext *work, u32 op) {
    u32 side = VM_Read32(vm);
    s32 offset = VM_Read32(vm);
    u8 pos = TrainerAI_GetTargetPosition(work, side);

    GetBattleMonStat(TrainerAI_GetBattleMon(work, pos), BATTLEMON_ATTACK);
    AIConditionalJump(vm, op, pos, GetBattleMonStat(TrainerAI_GetBattleMon(work, pos), BATTLEMON_SP_ATTACK), offset);
}

BOOL AIConditionalJump(VM *vm, u32 op, s32 value, s32 ref, s32 offset) {
    BOOL jump = FALSE;

    switch (op) {
    case AI_CMP_LT:
        if (value < ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_GT:
        if (value > ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_EQ:
        if (value == ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_NE:
        if (value != ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_AND:
        if (value & ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_NAND:
        if (!(value & ref)) {
            jump = TRUE;
        }
        break;
    case AI_CMP_LE:
        if (value <= ref) {
            jump = TRUE;
        }
        break;
    case AI_CMP_GE:
        if (value >= ref) {
            jump = TRUE;
        }
        break;
    }
    if (jump == TRUE) {
        VM_Jump(vm, vm->pc + offset);
    }
    return jump;
}

u8 TrainerAI_GetTargetPosition(TrainerAIContext *work, u32 side) {
    u8 pos;
    u32 slot;

    switch (side) {
    case AI_BATTLER_ATTACKER:
        pos = work->attackerPosition;
        break;
    case AI_BATTLER_DEFENDER:
    default:
        pos = work->defenderPosition;
        break;
    case AI_BATTLER_ATTACKER_PARTNER:
        switch (work->battleStyle) {
        case BTL_STYLE_SINGLE:
        case BTL_STYLE_ROTATION:
            pos = work->attackerPosition;
            break;
        case BTL_STYLE_DOUBLE:
            pos = work->attackerPosition ^ 2;
            break;
        case BTL_STYLE_TRIPLE:
            slot = work->attackerPosition / 2;
            if (slot != 2) {
                slot++;
            } else {
                slot = 1;
            }
            pos = GetPositionOnSameSide(work->attackerPosition, slot);
            break;
        }
        break;
    case AI_BATTLER_DEFENDER_PARTNER:
        switch (work->battleStyle) {
        case BTL_STYLE_SINGLE:
        case BTL_STYLE_ROTATION:
            pos = work->defenderPosition;
            break;
        case BTL_STYLE_DOUBLE:
            pos = work->defenderPosition ^ 2;
            break;
        case BTL_STYLE_TRIPLE:
            slot = work->defenderPosition / 2;
            if (slot != 2) {
                slot++;
            } else {
                slot = 1;
            }
            pos = GetPositionOnSameSide(work->defenderPosition, slot);
            break;
        }
        break;
    }
    return pos;
}

// The AI knows the abilities of its own side. For the other side, it knows the abilities that were shown, and the
// trapping abilities, and otherwise guesses one of the species' abilities
u32 GuessAbility(TrainerAIContext *work, u32 side, u8 pos) {
    BattleMon *mon = TrainerAI_GetBattleMon(work, pos);
    u32 abilities[3];
    s32 count;
    u32 ability;
    u32 species;
    u32 form;
    u32 ability1;
    u32 ability2;
    u32 abilityHidden;

    if (CheckCondition(mon, CONDITION_GASTRO_ACID)) {
        return 0;
    }
    if (side == AI_BATTLER_DEFENDER || side == AI_BATTLER_DEFENDER_PARTNER) {
        work->knownAbilities[pos] = BattleViewEffect_GetAbility(pos);
        if (work->knownAbilities[pos] != 0) {
            return work->knownAbilities[pos];
        }
        ability = GetBattleMonStat(mon, BATTLEMON_ABILITY);
        if (ability == ABILITY_SHADOW_TAG || ability == ABILITY_MAGNET_PULL || ability == ABILITY_ARENA_TRAP) {
            return ability;
        }
        species = GetBattleMonSpecies(mon);
        form = GetBattleMonStat(mon, BATTLEMON_FORM);
        count = 0;
        ability1 = PML_PersonalGetParamSingle(species, form, PERSONAL_ABILITY_1);
        ability2 = PML_PersonalGetParamSingle(species, form, PERSONAL_ABILITY_2);
        abilityHidden = PML_PersonalGetParamSingle(species, form, PERSONAL_ABILITY_HIDDEN);
        if (ability1 != 0) {
            abilities[count++] = ability1;
        }
        if (ability2 != 0) {
            abilities[count++] = ability2;
        }
        if (abilityHidden != 0) {
            abilities[count++] = abilityHidden;
        }
        return abilities[GFL_RandomMTRange(count)];
    }
    return GetBattleMonStat(mon, BATTLEMON_ABILITY);
}

BattleMon *TrainerAI_GetBattleMon(TrainerAIContext *work, u8 pos) {
    return PokemonCon_GetPositionMonInner(work->pokemonCon, pos);
}

BattleMon *TrainerAI_GetPartyMon(BattleParty *party, u8 index) {
    return GetBattleMonFromParty(party, index);
}

void TrainerAI_ResetScores(TrainerAIContext *work) {
    s32 i;

    for (i = 0; i < TRAI_MOVE_MAX; i++) {
        work->scores[i] = work->initialScores[i];
    }
}

void TrainerAI_RememberDefenderMove(TrainerAIContext *work) {
    BattleMon *defender = TrainerAI_GetBattleMon(work, work->defenderPosition);
    s32 i;
    u16 move;

    for (i = 0; i < TRAI_MOVE_MAX; i++) {
        move = work->knownMoves[work->defenderPosition][i];
        if (move == GetPreviousMoveID(defender)) {
            break;
        }
        if (move == 0) {
            work->knownMoves[work->defenderPosition][i] = GetPreviousMoveID(defender);
            break;
        }
    }
}

s32 GetMoveData(TrainerAIContext *work, u16 move, u32 param) {
    return PML_MoveGetParam(move, param);
}

BOOL GetMoveFlag(TrainerAIContext *work, u16 move, u32 flag) {
    return getMoveFlag(move, flag);
}

u32 TrainerAI_GetMaxDamage(TrainerAIContext *work, BattleMon *attacker, BattleMon *defender, u32 damageRoll) {
    u32 max = 0;
    u8 attackerId = GetMonID(attacker);
    u8 defenderId = GetMonID(defender);
    s32 i;
    u32 damage;

    for (i = 0; i < GetBattleMonMoveCount(attacker); i++) {
        damage =
            AICalculationDamage(work->serverFlow, attackerId, defenderId, MoveGetID(attacker, i), TRUE, damageRoll);
        if (damage > max) {
            max = damage;
        }
    }
    return max;
}

s32 GetItemData(TrainerAIContext *work, u16 item, u32 param) {
    void *data = PML_ItemArcHandleReadFile(work->itemArc, item, work->heapId);
    s32 value = PML_ItemGetParam(data, param);

    GFL_HeapFree(data);
    return value;
}

void TrainerAI_CreateScriptCache(HeapID heapId) {
    s32 i;

    if (sScriptCache == NULL) {
        sScriptCache = GFL_HeapAllocate(heapId, sizeof(TrainerAIScriptCache), TRUE, "tr_ai.c", 3999);
        for (i = 0; i < TRAI_SCRIPT_CACHE_SIZE; i++) {
            sScriptCache->fileIds[i] = TRAI_SCRIPT_NONE;
        }
    }
}

void TrainerAI_FreeScriptCache(void) {
    s32 i;

    if (sScriptCache != NULL) {
        for (i = 0; i < TRAI_SCRIPT_CACHE_SIZE; i++) {
            if (sScriptCache->scripts[i] != NULL) {
                GFL_HeapFree(sScriptCache->scripts[i]);
                sScriptCache->scripts[i] = NULL;
            }
        }
        GFL_HeapFree(sScriptCache);
        sScriptCache = NULL;
    }
}

void *TrainerAI_LoadScript(TrainerAIContext *work) {
    s32 i;
    u32 heapId;

    for (i = 0; i < TRAI_SCRIPT_CACHE_SIZE; i++) {
        if (work->scriptIndex == sScriptCache->fileIds[i]) {
            sScriptCache->refCounts[i]++;
            return sScriptCache->scripts[i];
        }
    }
    for (i = 0; i < TRAI_SCRIPT_CACHE_SIZE; i++) {
        if (sScriptCache->fileIds[i] == TRAI_SCRIPT_NONE) {
            break;
        }
    }
    if (work->scriptIndex == TRAI_SCRIPT_EXPERT) {
        heapId = HEAPID_TAIL(work->heapId);
    } else {
        heapId = work->heapId;
    }
    sScriptCache->fileIds[i] = work->scriptIndex;
    sScriptCache->refCounts[i]++;
    sScriptCache->scripts[i] = GFL_ArcToolReadHeapNew(work->scriptArc, work->scriptIndex, heapId);
    return sScriptCache->scripts[i];
}

void TrainerAI_ReleaseScript(TrainerAIContext *work) {
    s32 i;

    for (i = 0; i < TRAI_SCRIPT_CACHE_SIZE; i++) {
        if (work->scriptIndex == sScriptCache->fileIds[i]) {
            sScriptCache->refCounts[i]--;
            if (sScriptCache->refCounts[i] == 0) {
                sScriptCache->fileIds[i] = TRAI_SCRIPT_NONE;
                GFL_HeapFree(sScriptCache->scripts[i]);
                sScriptCache->scripts[i] = NULL;
            }
            break;
        }
    }
}
