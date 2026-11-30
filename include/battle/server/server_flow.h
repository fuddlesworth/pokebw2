#ifndef POKEBW2_BATTLE_SERVER_SERVER_FLOW_H
#define POKEBW2_BATTLE_SERVER_SERVER_FLOW_H

#include "types.h"
#include "battle/battle_handler.h"
#include "battle/server/server.h"
#include "constants/battle.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The stat that a move's stat change affects, as PML_MoveGetStatChangeStage returns it: one stat from 1, a
// BATTLEMON_*_STAGE, or MOVE_STAT_CHANGE_ALL for the five from attack to speed at once. An enum, which MWCC loads again
// where it is passed on after tests of it that share one load, as ServerControl_ApplyMoveStatChanges does
// 1 to 7 are the stats' BATTLEMON_*_STAGE, which the move data gives; 9 is unused
typedef enum {
    MOVE_STAT_CHANGE_NONE = 0,
    // Every stat, as the move data of Ancient Power, Ominous Wind and Silver Wind gives it and Clear Body guards
    // against: dropped after the move's handlers unless one of them turns it into MOVE_STAT_CHANGE_ALL
    MOVE_STAT_CHANGE_MULTI = 8,
    MOVE_STAT_CHANGE_ALL = 10,
} MoveStatChangeStat;

// What a disobedient Pokémon does instead of its move, from ServerControl_CheckObedience: one whose level is above
// what the player's badges allow
// 1 is never returned
enum {
    OBEDIENCE_OBEYS = 0,
    // Falls asleep, unless something prevents sleep
    OBEDIENCE_NAPS = 2,
    // Hurts itself, as when confused
    OBEDIENCE_HURTS_ITSELF = 3,
    // Ignores the order, which is all a sleeping Pokémon does
    OBEDIENCE_IGNORES = 4,
};

// What a turn, or the switches after one, ends with (BattleServerFlow_RunTurn), which tells the server what comes next
enum {
    // The clients choose their next actions
    BATTLE_FLOW_RESULT_NONE,
    // A Pokémon switches out mid-turn, as BattleHandler_Switch does
    BATTLE_FLOW_RESULT_MID_TURN_SWITCH,
    // Pokémon fainted, and the clients replace them at the turn's end
    BATTLE_FLOW_RESULT_FAINT_SWITCH,
    // The turn goes on once the clients have shown the commands so far
    BATTLE_FLOW_RESULT_CONTINUE,
    // A side won, or the recorded battle's time ran out
    BATTLE_FLOW_RESULT_BATTLE_END,
    // A Pokémon escaped, or was blown away from a wild battle
    BATTLE_FLOW_RESULT_ESCAPE,
    BATTLE_FLOW_RESULT_CAPTURE,
};

// The move that a move calls instead of itself, such as Metronome's, and its target
typedef struct {
    u16 move;
    u8 target;
} BattleFlowCalledMove;

// What a move's use reports back
typedef struct {
    u8 result;
    BattleFlowCalledMove called;
} BattleFlowFightWork;

// Walks the mons in battle of every client
typedef struct {
    u8 clientId;
    u8 index;
    u8 done;
    // Set in rotation battles, to walk all three slots
    u8 rotation;
} BattleFlowMonIter;

typedef struct {
    u32 multipleTargets : 1;
    // The damage of a delayed move (BattleHandler_DelayMoveDamage)
    u32 delayed : 1;
    u32 padding : 30;
} BattleFlowDamageFlags;

BattleServerFlow *BattleServerFlow_Create(BattleServer *server, BattleMainModule *mainModule,
                                          BattlePokemonCon *pokemonCon, BattleServerCommandQueue *queue,
                                          u32 commCompetitor, HeapID heapId);
void BattleServerFlow_ResetSystem(BattleServerFlow *serverFlow);
void BattleServerFlow_Delete(BattleServerFlow *serverFlow);
BOOL BattleServerFlow_StartBattle(BattleServerFlow *serverFlow);
void BattleServerFlow_PrepareTurn(BattleServerFlow *serverFlow);
u32 BattleServerFlow_RunTurn(BattleServerFlow *serverFlow, BattleClientActions *clientActions);
void BattleServerFlow_PrepareMidTurnSwitch(BattleServerFlow *serverFlow);
u32 BattleServerFlow_RunMidTurnSwitch(BattleServerFlow *serverFlow, BattleClientActions *clientActions);
void BattleServerFlow_PrepareFaintSwitch(BattleServerFlow *serverFlow);
u32 BattleServerFlow_RunFaintSwitch(BattleServerFlow *serverFlow, BattleClientActions *clientActions);
u32 BattleServerFlow_TryEscape(BattleServerFlow *serverFlow);
BOOL ServerControl_RunBagModeSetup(BattleServerFlow *serverFlow);
BattleClientIDList *BattleServerFlow_GetClientIDList(BattleServerFlow *serverFlow);
u8 ServerControl_GetChosenSlot(BattleServerFlow *serverFlow);
u32 BattleServerFlow_GetBattleResult(BattleServerFlow *serverFlow);

// The damage of a move, with the type effectiveness if withEffectiveness is set. damageRoll is USE_MIN_DAMAGE for the
// lowest random roll, or ROLL_FOR_DAMAGE for a random one
u32 AICalculationDamage(BattleServerFlow *serverFlow, u8 attackerId, u8 defenderId, u16 move, BOOL withEffectiveness,
                        u32 damageRoll);
u16 GetTurnCounter(BattleServerFlow *serverFlow);
BattleMon *GetBattleMon(BattleServerFlow *serverFlow, u8 monId);
u8 BattleServerFlow_MonIDToPosition(BattleServerFlow *serverFlow, u8 monId);
BOOL BattleServerFlow_GetPendingAction(BattleServerFlow *flow, u8 monId, BattleAction *action);
BOOL BattleServerFlow_IsLastToActor(BattleServerFlow *flow, u8 monId);
u16 BattleServerFlow_GetLastUsedMove(BattleServerFlow *flow);
BattleMoveRecord *BattleServerFlow_GetMoveRecord(BattleServerFlow *flow);
BattleFaintRecord *BattleServerFlow_GetFaintRecord(BattleServerFlow *flow);
BOOL BattleServerFlow_IsMonInBattle(BattleServerFlow *flow, u8 monId);
u32 BattleServerFlow_GetBattleType(BattleServerFlow *flow);
u32 GetBattleTerrain(BattleServerFlow *flow);
u32 BattleServerFlow_GetFrontPositionCount(BattleServerFlow *flow);
BOOL CheckEvolution(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_CheckMatchup(BattleServerFlow *flow);
u8 BattleServerFlow_GetPositionOfMon(BattleServerFlow *flow, u8 monId);
u8 BattleServerFlow_GetMonIDAtPosition(BattleServerFlow *flow, u8 pos);
u8 BattleServerFlow_GetOpposingMonIDs(BattleServerFlow *flow, u8 monId, u8 *monIds);
u32 BattleServerFlow_GetBattleStyle(BattleServerFlow *flow);
BOOL BattleServerFlow_IsFloating(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_CanUseHeldItem(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_IsSideEffectSet(BattleServerFlow *flow, u8 side, u32 sideEffect);
u8 BattleServerFlow_GetAllyClientID(BattleServerFlow *flow, u8 clientId);
BOOL IsMonSwitchingOut(BattleServerFlow *flow);
void AddSwitchOutInterrupt(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_IsSemiInvuln(BattleServerFlow *flow, u8 monId);
u8 BattleServerFlow_PositionToMonID(BattleServerFlow *flow, u8 pos);
u32 CalculationMoveEffectiveness(BattleServerFlow *serverFlow, u8 attackerId, u8 defenderId, u16 move);
BOOL BattleServerFlow_IsSimulating(BattleServerFlow *flow);
u8 BattleServerFlow_GetChatterEffect(BattleServerFlow *flow, u8 monId);
u8 BattleServerFlow_GetClientCoverPositionCount(BattleServerFlow *flow, u8 monId);
u8 BattleServerFlow_GetClientFrontSlotCount(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_HasReserveMon(BattleServerFlow *flow, u8 monId);
BOOL ServerControl_TrySetOnceFlag(BattleServerFlow *flow);
BattleParty *BattleServerFlow_GetMonParty(BattleServerFlow *flow, u8 monId);
BattleParty *BattleServerFlow_GetAllyParty(BattleServerFlow *flow, u8 monId);
u8 BattleServerFlow_GetMoveTargetPosition(BattleServerFlow *flow, u8 monId, u16 move);
u16 BattleServerFlow_CalculationSpeed(BattleServerFlow *serverFlow, BattleMon *mon, BOOL flag);
u32 BattleServerFlow_CountFasterMons(BattleServerFlow *serverFlow, BattleMon *mon, BOOL flag);
u32 BattleServerFlow_GetSideEffectLayers(BattleServerFlow *serverFlow, u8 pos, u32 sideEffect);
BOOL BattleServerFlow_IsPositionEffectFree(BattleServerFlow *serverFlow, u8 pos, u32 effect);
BOOL ServerControl_HideTurnCancel(BattleServerFlow *handler, BattleMon *mon, u32 flag);
BOOL ServerControl_FlinchCore(BattleServerFlow *handler, BattleMon *mon, u32 chance);
void ServerControl_SwitchInFillSlot(BattleServerFlow *handler, u8 target, u8 slot, u8 slotAgain, BOOL flag);
BOOL ServerControl_AfterSwitchIn(BattleServerFlow *handler);
void ServerControl_SetMonCounter(BattleServerFlow *handler, BattleMon *mon, u32 counter, u8 value);
void ServerControl_CheckItemReaction(BattleServerFlow *handler, BattleMon *mon, u32 reaction);
void ServerControl_ChangeHeldItem(BattleServerFlow *handler, BattleMon *mon, u16 item, BOOL consume);
BOOL ServerControl_UseHeldItem(BattleServerFlow *handler, BattleMon *mon);
BOOL ServerControl_EscapeSub(BattleServerFlow *handler, BattleMon *mon, u32 flag);
BOOL ServerControl_CheckMatchup(BattleServerFlow *handler);
BOOL BattleServerFlow_IsSkyDropAttacker(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_IsInSkyDrop(BattleServerFlow *handler, u8 monIndex);
s32 BattleServerFlow_GetMonWeight(BattleServerFlow *flow, u8 monId);
u32 BattleServerFlow_GetNextSerial(BattleServerFlow *flow);
void SetMoveEffectIndex(BattleServerFlow *flow, u8 index);
BOOL BattleServerFlow_AddPayDayMoney(BattleServerFlow *flow, u32 money, u8 monId);
void BattleServerFlow_DoublePrizeMoney(BattleServerFlow *flow, u8 monId);
void BattleServerFlow_AddMagicCoatReflect(BattleServerFlow *flow, u8 monId, u8 targetId);
BOOL BattleServerFlow_StartSkyDrop(BattleServerFlow *flow, u8 attackerId, u8 targetId, BOOL *failed);
void BattleServerFlow_SkyDropRelease(BattleServerFlow *flow, u8 monId);
BOOL BattleServerFlow_UseHeldItem(BattleServerFlow *flow, BattleMon *mon, u8 *flag);
void BattleServerFlow_TriggerAbility(BattleServerFlow *flow, BattleMon *mon);
void BattleServerFlow_NotifyRevive(BattleServerFlow *flow, u8 monId);
void BattleServerFlow_AddRevivedMon(BattleServerFlow *flow, u8 monId);
void BattleServerFlow_SetFrame(BattleServerFlow *flow, u32 depth, BOOL clear);
BOOL ServerControl_SwitchOut(BattleServerFlow *handler, BattleMon *mon, u8 flag);
BOOL ServerControl_FieldEffectCore(BattleServerFlow *handler, u32 effect, BattleCondition value, u8 dependPokemon);
void ServerControl_FieldEffectEnd(BattleServerFlow *handler, u32 effect);
BOOL ServerControl_DecrementPP(BattleServerFlow *handler, BattleMon *mon, u8 moveIndex, u8 amount);
BOOL ServerEvent_DecrementPP(BattleServerFlow *handler, BattleMon *mon, u8 moveIndex);
void ServerEvent_EquipTempItem(BattleServerFlow *handler, BattleMon *mon, u8 monIndex);
void ServerEvent_GastroAcidConfirmed(BattleServerFlow *handler, BattleMon *mon);
void ServerControl_MoveCore(BattleServerFlow *handler, u8 clientId, u8 firstSlot, u8 secondSlot, u32 flag);
void ServerControl_AfterMove(BattleServerFlow *handler, u8 clientId, u8 firstSlot, u8 secondSlot);
BOOL ServerControl_ChangeWeatherCheck(BattleServerFlow *handler, u8 weather, u8 duration);
void ServerControl_ChangeWeatherCore(BattleServerFlow *handler, u8 weather, u8 duration);
void ServerEvent_NotifyAirLock(BattleServerFlow *handler);
BOOL ServerEvent_CheckFloating(BattleServerFlow *handler, BattleMon *mon, BOOL flag);
void ServerControl_CureCondition(BattleServerFlow *handler, BattleMon *mon, s32 condition, BattleCondition *prev);
u32 ServerEvent_CheckItemSet(BattleServerFlow *handler, BattleMon *mon, u16 item);
void ServerEvent_ItemSetFailed(BattleServerFlow *handler, BattleMon *mon);
void ServerEvent_ChangeAbilityAfter(BattleServerFlow *handler, u8 monIndex);
void ServerEvent_ChangeAbilityBefore(BattleServerFlow *handler, u8 monIndex, u16 oldAbility, u16 newAbility);
void ServerControl_UnnerveAction(BattleServerFlow *handler, BattleMon *mon);
BOOL ServerControl_DrainCore(BattleServerFlow *handler, BattleMon *mon, BattleMon *source, u16 amount);
BOOL ServerControl_CheckSimpleDamageEnabled(BattleServerFlow *handler, BattleMon *mon, u32 damage);
void ServerControl_ViewEffect(BattleServerFlow *handler, u16 effect, u8 position1, u8 pos2, BOOL reserved, u32 reserve);
BOOL ServerControl_SimpleDamageCore(BattleServerFlow *handler, BattleMon *mon, u32 damage, BattleHandlerString *string);
void ServerControl_FaintPokemon(BattleServerFlow *handler, BattleMon *mon);

u16 BattleServerFlow_GetPlayerImmuneHitCount(BattleServerFlow *flow);
u16 BattleServerFlow_GetPlayerSuperEffectiveHitCount(BattleServerFlow *flow);
u16 BattleServerFlow_GetPlayerNotVeryEffectiveHitCount(BattleServerFlow *flow);
u16 BattleServerFlow_GetFoeImmuneHitCount(BattleServerFlow *flow);
u16 BattleServerFlow_GetFoeNotVeryEffectiveHitCount(BattleServerFlow *flow);
u8 BattleServerFlow_GetSwitchCount(BattleServerFlow *flow, u32 index);
u32 BattleServerFlow_GetScriptedRulesOutcome(BattleServerFlow *flow);

// Not decompiled yet
void BattleServerFlow_InitWork(BattleServerFlow *flow);
void ServerControl_ClearRechargeFlags(BattleServerFlow *flow);
u32 ActionOrder_Run(BattleServerFlow *flow, u32 i);
BOOL ServerControl_MidTurnSwitchIn(BattleServerFlow *flow, BattleClientActions *clientActions);
u8 ActionOrder_Build(BattleServerFlow *flow, BattleClientActions *clientActions, ActionOrderEntry *order, u8 max);
void BattleFlowMonIter_Init(BattleFlowMonIter *iter, BattleServerFlow *flow);
BOOL BattleFlowMonIter_Next(BattleFlowMonIter *iter, BattleServerFlow *flow, BattleMon **mon);
void ServerControl_ClearPendingCounter(BattleFlowEventParamBuf *work);
void BattleServerFlow_ClearEffectivenessCounts(u16 *counts);
void BattleServerFlow_ClearRevivedMons(BattleServerFlow *flow);
void BattleServerFlow_ResetFrames(BattleServerFlow *flow);
BOOL ServerControl_ChangeWeather(BattleServerFlow *flow, u8 weather, u8 turns);
void ServerControl_SwitchInCore(BattleServerFlow *flow, u8 clientId, u8 pos, u8 slot);
void ActionOrder_RecalcAndSort(BattleServerFlow *flow, ActionOrderEntry *order, u32 count);
void ServerControl_PushBagModePositions(BattleServerFlow *flow);
void ServerControl_Rotation(BattleServerFlow *flow, u8 clientId, u8 slot);
BOOL ServerControl_RequestChangeForEmptyPosition(BattleServerFlow *flow, BattleFlowClientList *list);
void ServerControl_BeforeFirstFight(BattleServerFlow *flow);
void ActionOrder_Sort(ActionOrderEntry *order, u32 count);
u8 ServerEvent_GetMovePriority(BattleServerFlow *flow, u16 move, BattleMon *mon);
u16 ServerEvent_CalculateSpeed(BattleServerFlow *flow, BattleMon *mon, BOOL flag);
ActionOrderEntry *ActionOrder_SearchNextByMonID(BattleServerFlow *flow, ActionOrderEntry *after, u8 monId);
ActionOrderEntry *ActionOrder_SearchAllyByMove(BattleServerFlow *flow, u16 move, u8 monId, u8 target);
u8 ActionOrder_GetIndex(BattleServerFlow *flow, ActionOrderEntry *entry);
u32 ActionOrder_Proc(BattleServerFlow *flow, ActionOrderEntry *entry);
BOOL ServerControl_Escape(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_RotationIn(BattleServerFlow *flow);
void ServerControl_ChangePokemon(BattleServerFlow *flow, BattleMon *mon, u8 slot);
void ServerControl_ClearMonDependentEffects(BattleServerFlow *flow, BattleMon *mon, BOOL flag);
BOOL ServerControl_TurnCheck(BattleServerFlow *flow);
void StoreBattleMonsSpeedOrder(BattleServerFlow *flow, BattleMonSet *monSet);
void ServerControl_CommPlayerSupportHeal(BattleServerFlow *flow);
BOOL ServerControl_TurnCheckEvent(BattleServerFlow *flow, BattleMonSet *monSet, u32 event);
BOOL ServerControl_TurnCheckConditions(BattleServerFlow *flow, BattleMonSet *monSet);
void ServerControl_TurnCheckSideEffects(BattleServerFlow *flow);
void ServerControl_TurnCheckFieldEffects(BattleServerFlow *flow);
BOOL ServerControl_TurnCheckWeather(BattleServerFlow *flow, BattleMonSet *monSet);
void ServerEvent_TurnCheck(BattleServerFlow *flow, u8 monId, u32 event);
void ServerControl_ConditionDamage(BattleServerFlow *flow, BattleMon *mon, u32 condition, u32 damage);
u32 ServerEvent_ConditionDamage(BattleServerFlow *flow, BattleMon *mon, u32 condition, u32 damage);
void ServerControl_SideEffectEndMessage(u8 side, u32 effect, BattleServerFlow *flow);
void ServerDisplay_SideEffectEnd(BattleServerFlow *flow, u32 effect, u32 side);
void ServerControl_FieldEffectEndCallback(u32 effect, BattleServerFlow *flow);
s32 ServerEvent_CheckWeatherDamage(BattleServerFlow *flow, BattleMon *mon, u32 weather, s32 damage);
void ServerControl_WeatherDamage(BattleServerFlow *flow, BattleMon *mon, u32 weather, s32 damage);
u32 GetEnemyMaxLevel(BattleServerFlow *flow);
void ServerEvent_BeforeFaint(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_GainExpFromFainted(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_GiveExp(BattleServerFlow *flow, BattleParty *party, const BattleFlowExpEntry *entries);
void ServerDisplay_ConfusionDamage(BattleServerFlow *flow, BattleMon *mon, u32 damage);
void ServerDisplay_DoesntAffect(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_PlayerSideHasMons(BattleServerFlow *flow);
void ServerControl_TripleBattleShiftToCenter(BattleServerFlow *flow);
BOOL ServerControl_CheckExpGain(BattleServerFlow *flow);
void ServerControl_UpdateIllusion(BattleServerFlow *flow, BattleFlowClientList *list);
u8 ServerEvent_CheckSpecialPriority(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_BeforeFight(BattleServerFlow *flow, BattleMon *mon, u16 move);
BOOL BattleServerFlow_CheckRevivedSwitchIn(BattleServerFlow *flow);
void ServerControl_ActionStart(BattleServerFlow *flow, BattleMon *mon, u32 action);
void ServerEvent_ActionStart(BattleServerFlow *flow, BattleMon *mon, u32 action);
void ServerEvent_ActionEnd(BattleServerFlow *flow, BattleMon *mon, u32 action);
u32 ServerControl_CheckObedience(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerEvent_CheckSleepPrevented(BattleServerFlow *flow, BattleMon *mon);
BOOL ActionOrder_InterruptProc(BattleServerFlow *flow, u8 monId, u8 targetId);
void BattleMoveEffectState_Init(BattleMoveEffectState *targets);
void BattleMoveEffectState_SetTargets(BattleMoveEffectState *targets, BattleServerFlow *flow, BattleMon *mon,
                                      BattleMonSet *monSet);
void BattleFlowMonIter_SetRotation(BattleFlowMonIter *iter, BattleServerFlow *flow);
void ServerControl_TripleShift(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_AfterMoveCore(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_AfterMove(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerEvent_CheckSureEscape(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_ReflectMove(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
BOOL ServerEvent_CheckEscapeBlocked(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerEvent_EscapeMessage(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_MemberIn(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_AbilityMemberIn(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_MemberInPrevious(BattleServerFlow *flow);
void ServerEvent_RotationIn(BattleServerFlow *flow);
void ServerDisplay_RecallMessage(BattleServerFlow *flow, BattleMon *mon);
u32 ServerEvent_InterruptSwitch(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_SwitchOutCore(BattleServerFlow *flow, BattleMon *mon, u32 effect);
void ServerControl_SwitchOutConfirm(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_CheckDelegateMoveFail(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param);
void ServerControl_ReflectMoves(BattleServerFlow *flow, u16 move);
void BattleFlowReactionList_Init(BattleFlowReactionList *list);
BOOL ServerEvent_CheckDelayMove(BattleServerFlow *flow, BattleMon *mon, u8 target);
void ServerControl_DelayMoveDecide(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_DelayMoveDecide(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_MoveSequenceStart(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerEvent_MoveSequenceEnd(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 result);
void ServerDisplay_MoveFailed(BattleServerFlow *flow, BattleMon *mon, u16 move);
void BattleFlowReactionList_Add(BattleFlowReactionList *list, u8 monId, u8 targetId, u8 target);
void ServerEvent_CallMoveEvent(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 event);
void ServerEvent_StealMove(BattleServerFlow *flow, BattleMon *mon, BattleMon *attacker, u16 move);
void ServerEvent_ReflectMove(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
void ServerDisplay_MoveFailMessage(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 cause);
void ServerControl_StealMove(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets);
void ServerEvent_RewriteMoveType(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param);
void ServerControl_CallMoveEvent(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 event);
BOOL ServerControl_CheckPledgeCombo(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target);
BOOL ServerControl_CheckDelayMove(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target,
                                  BattleFlowFightWork *work);
void ServerControl_MoveSequenceStart(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerControl_MoveSequenceEnd(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 result);
BOOL ServerControl_CheckMoveSteal(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets,
                                  BattleFlowReactionList *list);
void ServerDisplay_MoveAnimation(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target);
BOOL ServerControl_ExecuteMove(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets);
BOOL ServerEvent_CheckMoveSteal(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets, u8 *monId,
                                u8 *target);
BOOL IsPlayerMon(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_RecordMoveUse(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerControl_RemoveOutOfRangeTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets);
void ServerControl_RemoveSelfTarget(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets,
                                    BattleFlowMoveParam *param, BOOL isDamage);
BOOL ServerEvent_CheckTypeImmunityEnabled(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon);
void ServerControl_RemoveSubstituteTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets, BOOL flag);
void ServerControl_MoveExecuteEffective(BattleServerFlow *flow, u8 monId, u16 move);
void ServerControl_MoveExecuteNoEffect(BattleServerFlow *flow, u8 monId, u16 move);
void ServerControl_MoveExecuteEnd(BattleServerFlow *flow, u8 monId, u16 move);
void ServerEvent_MoveExecuteEvent(BattleServerFlow *flow, u8 monId, u16 move, u32 event);
BOOL IsGuaranteedHit(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender);
BOOL IsTargetOutOfRange(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
BOOL ServerControl_CheckNoEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMon *target,
                                 u32 *data, u32 event);
BOOL ServerEvent_CheckNoEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, u32 event, BattleMon *mon,
                               BattleMon *target, u32 *data, BattleHandlerString *string, BOOL *silent);
BOOL ServerEvent_SkipAccuracyCheck(BattleServerFlow *flow, BattleMon *mon, BattleMon *target,
                                   BattleFlowMoveParam *param);
BOOL ServerEvent_CheckHit(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, BattleFlowMoveParam *param);
BOOL ServerEvent_CheckProtectBreak(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
BOOL ServerEvent_CheckSemiInvulnAvoid(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
void ServerDisplay_MoveAvoided(BattleServerFlow *flow, BattleMon *mon, u16 move);
u32 ServerControl_CheckMoveEffectiveness(BattleServerFlow *flow, BattleMon *mon, BattleMon *target,
                                         BattleFlowMoveParam *param, BOOL flag);
BOOL ServerControl_CheckFloating(BattleServerFlow *flow, BattleMon *mon, BOOL flag);
void ServerControl_FloatingImmune(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_FloatingImmune(BattleServerFlow *flow, BattleMon *mon);
u32 ServerEvent_CheckTypeEffectiveness(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u8 moveType,
                                       u8 defenseType);
void BattleServerFlow_CountEffectiveness(u16 *counts, BattleServerFlow *flow, BattleMon *mon, BattleMon *target,
                                         s32 effectiveness);
void ServerControl_RemoveTypeImmuneTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                           BattleMonSet *targets, u32 *data);
void ServerControl_RemoveNoEffectTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                         BattleMonSet *targets, u32 *data);
void ServerControl_RemoveHiddenTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                       BattleMonSet *targets);
void ServerControl_RemoveMissedTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                       BattleMonSet *targets);
void ServerControl_PutMoveAnimation(BattleServerFlow *flow, u16 move, BattleMoveEffectState *effect, u32 reserved);
u32 ServerControl_CheckChargeTurn(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move);
void ServerControl_DamageMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMonSet *targets,
                              u32 *data, u32 delayed);
void ServerControl_SimpleEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                BattleMonSet *targets);
void ServerControl_SimpleCondition(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets);
void ServerControl_StatChangeAndCondition(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *mon,
                                          BattleMonSet *targets);
void ServerControl_SimpleRecover(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets);
void ServerControl_OHKO(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon, BattleMonSet *targets);
void ServerControl_ForceSwitch(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleMonSet *targets);
void ServerControl_FieldEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon);
void ServerControl_UncategorizedMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                     BattleMonSet *targets);
BOOL ServerControl_CheckFainted(BattleServerFlow *flow, BattleMon *mon);
u32 ServerEvent_MoveExecuteStart(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleMonSet *targets);
void ServerControl_ClearChargeState(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_SkyDropCatch(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, BOOL *failed);
BOOL ServerEvent_CanUseMoveAsleep(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 status);
u32 ServerEvent_CheckMoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 event);
BOOL ServerControl_CheckConfusion(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_CheckAttract(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_CheckWakeUp(BattleServerFlow *flow, BattleMon *mon, u16 move);
u16 ServerControl_ConfusionDamage(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_MoveExecuteFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 cause);
BOOL ServerControl_CheckThaw(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerControl_AddCondition(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                BattleCondition value, BOOL showMessage, BOOL skipItemReaction,
                                const BattleHandlerString *string);
void ServerDisplay_Confused(BattleServerFlow *flow, BattleMon *mon);
void ServerDisplay_InLove(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_CureStatus(BattleServerFlow *flow, BattleMon *mon, u32 status, BOOL flag);
void ServerDisplay_AddEffectAtPosition(BattleServerFlow *flow, BattleMon *mon, u32 effect);
BOOL ServerControl_StartChargeTurn(BattleServerFlow *flow, BattleMon *mon, u8 pos, BattleMonSet *targets, u16 move);
void ServerDisplay_AddCondition(BattleServerFlow *flow, BattleMon *mon, s32 condition, BattleCondition value);
BOOL ServerEvent_CheckChargeFail(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets);
BOOL ServerEvent_CheckChargeSkip(BattleServerFlow *flow, BattleMon *mon, u16 move);
BOOL ServerEvent_ChargeStart(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move, u8 *monId,
                             BOOL *failed);
void ServerEvent_ChargeStartFixed(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_ChargeSkipFixed(BattleServerFlow *flow, BattleMon *mon, u16 move);
u32 ServerEvent_ChargeRelease(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets, u16 move);
BOOL ServerEvent_CheckAlwaysHit(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, u16 move);
u32 ServerEvent_GetMoveAccuracy(BattleServerFlow *flow, BattleMon *mon, BattleMon *target, BattleFlowMoveParam *param);
BOOL ServerControl_CheckMoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 flag);
BOOL ServerControl_CheckMoveFailLate(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerControl_MoveFail(BattleServerFlow *flow, BattleMon *mon, u16 move, s32 cause);
void ServerControl_ConsumePP(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 moveSlot, BattleMonSet *targets);
u32 ServerEvent_CalculationPPDecrement(BattleServerFlow *flow, BattleMon *mon, u8 moveSlot, u16 move,
                                       BattleMonSet *targets);
void ServerControl_CalculationDamageList(BattleServerFlow *flow, BattleMon *attacker, BattleMonSet *targets,
                                         const BattleFlowMoveParam *param, u32 *effectiveness, u32 ratio,
                                         BattleFlowDamageList *list);
u32 BattleFlowDamageList_GetCount(const BattleFlowDamageList *list);
u32 BattleFlowDamageList_GetMons(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons);
u32 BattleFlowDamageList_GetDirectHits(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons,
                                       u16 *damages, u32 *effectiveness, u8 *critical, u8 *endureCauses);
u32 BattleFlowDamageList_GetTotalDamage(const BattleFlowDamageList *list);
u32 ServerControl_DamageList(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                             BattleMonSet *monSet, BattleFlowDamageList *list, BattleFlowHitWork *hitWork, u32 ratio,
                             BattleFlowDamageFlags flags);
u32 BattleFlowDamageList_GetSubstituteHits(BattleServerFlow *flow, const BattleFlowDamageList *list, BattleMon **mons,
                                           u16 *damages, u32 *effectiveness, u8 *critical);
u32 ClampDamageToHP(BattleMon *mon, u32 damage);
u32 ServerEvent_CheckEndure(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 byMove, u16 *damage);
BOOL ServerEvent_CheckCritical(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move);
BOOL ServerEvent_CalculationDamage(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                                   const BattleFlowMoveParam *param, u32 effectiveness, u32 ratio, BOOL critical,
                                   BOOL fixedRoll, u16 *damage);
void ServerControl_DecrementPPCore(BattleServerFlow *flow, BattleMon *mon, u8 moveIndex, u8 amount);
u32 ServerControl_DamageAllTargets(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                   BattleMonSet *targets, u32 *data, u32 *reserved, u32 delayed);
u32 ServerControl_DamageMultiHit(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                 BattleMonSet *targets, u32 *data);
BOOL BattleFlowHitWork_IsFirstHit(BattleFlowHitWork *hitWork);
u8 BattleFlowHitWork_IsMultiHit(BattleFlowHitWork *hitWork);
void BattleFlowHitWork_SetEffectiveness(BattleFlowHitWork *hitWork, u32 value);
u32 ServerControl_DamageListCore(BattleServerFlow *flow, BattleMon *attacker, BattleMonSet *monSet,
                                 BattleFlowDamageList *list, BattleFlowMoveParam *param, BattleFlowHitWork *hitWork,
                                 u32 ratio, BattleFlowDamageFlags flags);
void ServerDisplay_EffectivenessMessage(BattleServerFlow *flow, s32 effectiveness);
void ServerControl_DamageDetermine(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                   BattleFlowMoveParam *param);
void ServerEvent_DamageDetermine(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                 BattleFlowMoveParam *param);
void ServerEvent_EndureUsed(BattleServerFlow *flow, BattleMon *mon, u32 cause);
void ServerEvent_BeforeDamageDisplay(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker, u8 count,
                                     BattleMon **mons);
void ServerEvent_AfterDamage(BattleServerFlow *flow, BattleMon *attacker, BattleFlowMoveParam *param, u32 damage);
void ServerEvent_CheckItemReaction(BattleServerFlow *flow, BattleMon *mon, u32 reaction);
void ServerEvent_DamageProcessStart(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param);
void ServerEvent_DamageProcessEndSub(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *monSet,
                                     BattleFlowMoveParam *param, u32 delayed, BOOL flag, u32 event);
void ServerEvent_DamageProcessEnd(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *monSet,
                                  BattleFlowMoveParam *param, u32 delayed);
void ServerControl_CheckFireThaw(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                 BattleMonSet *monSet);
u32 ServerEvent_GetFlinchChance(BattleServerFlow *flow, u16 move, BattleMon *attacker);
BOOL ServerEvent_CheckFlinch(BattleServerFlow *flow, BattleMon *mon, u32 chance);
void ServerEvent_FlinchFail(BattleServerFlow *flow, BattleMon *mon);
u16 ServerEvent_CalculationDrainAmount(BattleServerFlow *flow, BattleMon *mon, BattleMon *source, u16 amount);
BOOL ServerControl_RecoverHPCheckFail(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_RecoverHP(BattleServerFlow *flow, BattleMon *mon, u16 amount, BOOL flag);
u16 ServerEvent_GetMovePower(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                             const BattleFlowMoveParam *param);
u16 ServerEvent_GetAttackPower(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                               const BattleFlowMoveParam *param, BOOL critical);
u16 ServerEvent_GetTargetDefenses(BattleServerFlow *flow, BattleMon *attacker, BattleMon *defender,
                                  const BattleFlowMoveParam *param, BOOL critical);
u8 ServerEvent_GetWeather(BattleServerFlow *flow);
BOOL BattleServerFlow_UsesDamageRoll(BattleServerFlow *flow);
fx32 ServerEvent_SameTypeAttackBonus(BattleServerFlow *flow, BattleMon *attacker, u8 type);
s32 ServerEvent_CalculationRecoil(BattleServerFlow *flow, BattleMon *mon, u16 move, s32 damage, BOOL *forced);
BOOL ServerEvent_CheckSimpleDamageEnabled(BattleServerFlow *flow, BattleMon *mon, u32 damage);
BOOL ServerEvent_CheckHeldItemFail(BattleServerFlow *flow, BattleMon *mon, u16 item);
void ServerEvent_EquipItem(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_ItemSetDecide(BattleServerFlow *flow, BattleMon *mon, u16 item);
void ServerEvent_ItemSetFixed(BattleServerFlow *flow, BattleMon *mon);
void ServerEvent_CheckSideEffectParam(BattleServerFlow *flow, u8 monId, u32 effect, u8 side, BattleCondition *cont);
void ServerDisplay_FaintPokemon(BattleServerFlow *flow, BattleMon *mon, u32 flag);
u32 ServerEvent_DecideSpecialMoveCondition(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                           BattleHandlerString *string);
void ServerEvent_AddMoveConditionString(BattleServerFlow *flow, u32 condition, BattleMon *attacker, BattleMon *target,
                                        BattleHandlerString *string);
void ServerEvent_MoveConditionContinue(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 condition,
                                       BattleCondition *value);
BOOL ServerControl_AddConditionCheckFail(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                         BattleCondition value, u8 overwrite, BOOL showFail);
u32 AddConditionCheckFailOverwrite(BattleServerFlow *flow, BattleMon *mon, s32 condition, BattleCondition value,
                                   u8 overwrite);
void AddConditionCheckFailStandard(BattleServerFlow *flow, BattleMon *mon, u32 cause, u32 condition);
BOOL ServerEvent_MoveConditionCheckFail(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u32 condition);
void ServerEvent_AddConditionFailed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition);
void ServerEvent_ConditionConfirmed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                                    BattleCondition value);
void ServerEvent_MoveStatusConfirmed(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition);
fx32 ServerEvent_GetWeightRatio(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerEvent_RollStatDropEffectChance(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                          BattleMon *target);
BOOL ServerControl_ApplyMoveStatChanges(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *attacker,
                                        BattleMon *target, BOOL showFail);
u32 ServerControl_NextSerial(BattleServerFlow *flow);
void ServerEvent_GetMoveStatChangeValue(BattleServerFlow *flow, u16 move, u32 index, BattleMon *attacker,
                                        BattleMon *target, MoveStatChangeStat *stat, s32 *change);
void ServerEvent_MoveStatChangeApplied(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 stat, s32 change);
BOOL ServerControl_StatChangeCore(BattleServerFlow *flow, u8 monId, BattleMon *mon, MoveStatChangeStat stat, s32 change,
                                  u8 attackerId, u16 context, u32 serial, BOOL showFail, BOOL flag);
s32 ServerEvent_CheckSubstituteInteraction(BattleServerFlow *flow, BattleMon *mon, u32 stat, u8 attackerId, u16 context,
                                           s32 change);
void ServerDisplay_StatChangeLimit(BattleServerFlow *flow, BattleMon *mon, u32 stat, s32 change);
BOOL ServerEvent_CheckStatChange(BattleServerFlow *flow, BattleMon *mon, u32 stat, u8 monId, s32 change, u32 serial);
void ServerDisplay_StatChange(BattleServerFlow *flow, BattleMon *mon, u32 stat, s32 change, u16 context, BOOL flag);
void ServerEvent_StatChangeApplied(BattleServerFlow *flow, u8 monId, BattleMon *mon, u32 stat, s32 change);
void ServerEvent_StatChangeFailed(BattleServerFlow *flow, BattleMon *mon, u32 serial);
u32 ServerEvent_CalculationMoveHealAmount(BattleServerFlow *flow, u16 move, BattleMon *mon);
BOOL ServerControl_RecoverHPCheckFailSpecial(BattleServerFlow *flow, BattleMon *mon, BOOL showMessage);
void ServerControl_RecoverHPCore(BattleServerFlow *flow, BattleMon *mon, u16 amount);
BOOL ServerEvent_CheckOHKOHit(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move);
void ServerDisplay_Unaffected(BattleServerFlow *flow, BattleMon *mon);
void ServerControl_OHKOSuccess(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical);
void ServerControl_OHKOSurvived(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical,
                                u32 cause, u16 damage);
u16 ServerControl_OHKOSubstitute(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param, u32 critical);
void ServerDisplay_DecreaseHP(BattleServerFlow *flow, BattleMon *mon, u32 damage);
void ServerControl_BreakSubstitute(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerControl_ForceSwitchCore(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, BOOL forced,
                                   BOOL *failed, u16 effect, BOOL ignoreLevel, const BattleHandlerString *string);
u32 ServerControl_GetForceSwitchMode(BattleServerFlow *flow);
s32 ServerControl_GetRandomSwitchSlot(BattleServerFlow *flow, BattleServerClient *client);
BOOL ServerEvent_CheckForceSwitchBlocked(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target);
void ServerControl_ChangeWeatherAfter(BattleServerFlow *flow, u8 weather);
void ServerEvent_AfterWeatherChange(BattleServerFlow *flow, u8 weather);
u8 ServerEvent_IncreaseMoveWeatherTurns(BattleServerFlow *flow, u8 weather, BattleMon *mon);
void ServerEvent_FieldEffectMove(BattleServerFlow *flow, BattleMon *mon, u16 move);
void ServerControl_SkillSwap(BattleServerFlow *flow, BattleMon *mon, BattleMonSet *targets);
BOOL ServerControl_Substitute(BattleServerFlow *flow, BattleMon *mon);
BOOL ServerEvent_UncategorizedMove(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                   BattleMonSet *targets, BOOL *showFail);
void ServerEvent_DamageReaction(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                BattleFlowMoveParam *param, u32 effectiveness, u32 damage, u32 critical,
                                BOOL substitute);
BOOL ServerEvent_AddCondition(BattleServerFlow *flow, BattleMon *target, BattleMon *attacker, u32 condition,
                              BattleCondition value, BOOL flag, BOOL defaultMessage);
u32 ServerEvent_CheckMoveAddCondition(BattleServerFlow *flow, u16 move, BattleMon *attacker, BattleMon *target,
                                      BattleCondition *value);
BOOL ServerControl_MoveConditionCore(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 move,
                                     u32 condition, BattleCondition value, BOOL flag);
void ServerEvent_DamageAddEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                 BattleMon *target);
void ServerControl_DamageAddCondition(BattleServerFlow *flow, const BattleFlowMoveParam *param, BattleMon *attacker,
                                      BattleMon *target);
void ServerControl_Endure(BattleServerFlow *flow, BattleMon *mon, u32 cause);
void ServerControl_BeforeDamageDisplay(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                       u8 count, BattleMon **mons);
void ServerControl_RecordDamage(BattleServerFlow *flow, u8 attackerPosition, BattleMon *attacker, BattleMon *target,
                                BattleFlowMoveParam *param, u16 damage);
void ServerControl_DamageAdditionalEffect(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                          BattleMon *target, u16 damage, BOOL flag);
void ServerControl_DamageFlinch(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                                BattleMon *target);
void ServerControl_DamageDrain(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *attacker,
                               BattleMon *target, u32 damage);
u16 ServerControl_DamageSubstitute(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target, u16 damage,
                                   u32 effectiveness, u8 critical, BattleFlowMoveParam *param);
void ServerControl_DamageReaction(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                  BattleFlowMoveParam *param, u32 effectiveness, u32 damage, u32 critical,
                                  BOOL substitute);
void ServerDisplay_Damage(BattleServerFlow *flow, BattleFlowMoveParam *param, u32 count, u32 *effectiveness,
                          BattleMon **mons, u16 *damages, u8 *critical, BOOL multipleTargets);
void ServerDisplay_EffectivenessMessageMulti(BattleServerFlow *flow, u32 count, u32 *effectiveness, BattleMon **mons,
                                             BOOL multipleTargets);
void ServerDisplay_CriticalHitMessage(BattleServerFlow *flow, u32 count, BattleMon **mons, u8 *critical,
                                      BOOL multipleTargets);
BOOL ServerEvent_CheckDamageToRecover(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target,
                                      BattleFlowMoveParam *param);
void ServerEvent_ApplyDamageToRecover(BattleServerFlow *flow, BattleMon *attacker, BattleMon *target);
void ServerControl_AfterDamage(BattleServerFlow *flow, BattleMon *attacker, BattleFlowMoveParam *param, u32 damage);
void ServerControl_CheckDamageToRecover(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param,
                                        BattleMonSet *targets);
void ServerControl_DamageProcessStart(BattleServerFlow *flow, BattleMon *mon, BattleFlowMoveParam *param);
void ServerControl_DamageProcessEnd(BattleServerFlow *flow, BattleFlowMoveParam *param, BattleMon *mon,
                                    BattleMonSet *monSet, u32 damage, u32 delayed);
void ServerControl_CalculationRecoil(BattleServerFlow *flow, BattleMon *mon, u16 move, u32 damage);
BOOL ServerEvent_CheckMultihitHits(BattleServerFlow *flow, BattleMon *mon, u16 move, BattleFlowHitWork *hitWork);
void ServerDisplay_MoveMessage(BattleServerFlow *flow, BattleMon *mon, u16 move);
BOOL ServerEvent_GetCalledMove(BattleServerFlow *flow, BattleMon *mon, u16 move, u8 target,
                               BattleFlowCalledMove *called);
BOOL ServerEvent_SetMoveMessage(BattleServerFlow *flow, BattleMon *mon, u16 move, u16 actualMove,
                                BattleHandlerString *string);
void ServerEvent_GetMoveParam(BattleServerFlow *flow, u16 move, BattleMon *mon, BattleFlowMoveParam *param);
void ServerControl_SkyDropCheckRelease(BattleServerFlow *flow, BattleMon *mon, BOOL flag);
void ServerEvent_MemberInComplete(BattleServerFlow *flow);
BOOL ServerControl_EscapeCore(BattleServerFlow *flow, BattleMon *mon, BOOL sureEscape, BOOL noMessage);
u16 GetEncoreReplacementMove(BattleMon *mon, BattleAction *action);
void ServerControl_Fight(BattleServerFlow *flow, BattleMon *mon, BattleAction *action, u32 key);
void ServerDisplay_MustRecharge(BattleServerFlow *flow, BattleMon *mon);
void ServerDisplay_SkyDropTargetAppear(BattleServerFlow *flow, BattleMon *mon, u16 effect);
void BattleServerFlow_PushFrame(BattleServerFlow *flow);
void BattleServerFlow_PopFrame(BattleServerFlow *flow);

// A mon that is there and hasn't fainted
static inline BOOL BattleFlow_IsMonAlive(BattleMon *mon) {
    if (mon != NULL) {
        if (!IsFainted(mon)) {
            return TRUE;
        }
        return FALSE;
    }
    return FALSE;
}

// The ID of the mon that a mon carries off with Sky Drop, 0x1f for none
static inline u8 BattleFlow_GetSkyDropTarget(BattleMon *mon) {
    u8 targetId;
    u8 counter = GetConditionCount(mon, 4);

    if (counter == 0 || (targetId = counter - 1) >= 0x18) {
        targetId = 0x1f;
    }
    return targetId;
}

#endif // POKEBW2_BATTLE_SERVER_SERVER_FLOW_H
