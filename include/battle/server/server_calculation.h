#ifndef POKEBW2_BATTLE_SERVER_SERVER_CALCULATION_H
#define POKEBW2_BATTLE_SERVER_SERVER_CALCULATION_H

// Overlay 167's btl_calc.c: the battle's random numbers, type matchups, stat stage ratios, condition makers and target
// selection. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/math.h"
#include "pml/pml_move_tool.h"
#include "struct_decls.h"

// Up to four client IDs without repeats, the unused ones 4
typedef struct {
    u32 count;
    u8 clientIds[4];
} BattleClientIDList;

void BattleCalculation_Init(const MATHRandContext32 *rand, HeapID heapId);
void BattleCalculation_ResetRand(const MATHRandContext32 *rand);
void BattleCalculation_Exit(void);
u32 BattleRandom(u32 max);
u16 GetBoostFromStatStage(u16 value, u8 stage);
u8 BattleCalculation_ApplyAccuracyStage(u32 value, u32 stage);
BOOL BattleCalculation_RollCritical(u8 critStage);
u32 GetTypeEffectiveness(u8 attackType, u8 defenseType);
s32 BattleCalculation_GetTypePairEffectiveness(u8 attackType, PokemonTypePair defenseTypes);
u32 GetTypeEffectivenessMultiplier(u32 effectiveness1, u32 effectiveness2);
u32 CalculationBaseDamage(u32 power, u32 attack, u32 level, u32 defense);
u32 TypeEffectivenessPowerMod(u32 damage, u32 effectiveness);
u8 GetTypeWeaknesses(u8 attackType, u8 *defenseTypes);
u32 BattleCalculation_GetEffectivenessCategory(s32 value);
BOOL RollEffectChance(u32 chance);
s32 BattleCalculation_AtLeast(s32 value, s32 minimum);
u32 fixed_round(u32 value, u32 ratio);
u32 GetRatioOverZero(u32 value, u32 ratio);
u32 MultiplyValueByRatio(u32 value, u32 ratio);
u32 DivideMaxHp(BattleMon *mon, u32 divisor);
u32 DivideMaxHPZeroCheck(BattleMon *mon, u32 divisor);
u32 BattleCalculation_RandomRange(u32 min, u32 max);
u8 BattleCalculation_RollHitCount(u8 hits);
u32 BattleCalculation_GetWeatherDamage(BattleMon *mon, u32 weather);
fx32 WeatherPowerMod(u32 weather, u32 moveType);
void BattleCalculation_MakeMoveCondition(MoveConditionParam param, BattleMon *mon, BattleCondition *out);
BattleCondition BattleCalculation_MakeStatusCondition(u32 status);
u32 BattleCalculation_FindMentalHerbCondition(BattleMon *mon);
BOOL IsBasicStatus(s32 condition);
BattleCondition BattleCalculation_MakeTurnCondition(u32 turns);
BattleCondition BattleCalculation_MakePokemonCondition(u32 monId);
void BattleCalculation_MakeDefaultCondition(s32 condition, BattleMon *mon, BattleCondition *out);
u16 BattleCalculation_PickRandomMove(const u16 *excluded, u16 count);
BOOL BattleCalculation_IsMoveInList(const u16 *moves, u32 count, u16 move);
u32 CalculationBaseExpGain(BattleMon *mon, s32 levelDiff);
BOOL BattleCalculation_IsDoubleOrTripleStyle(u32 value);
u32 BattleCalculation_GetFrontPositionCount(u32 value);
u8 GetNumberMonsOnField(u32 battleStyle, u8 count);
BOOL BattleCalculation_IsGymLeaderClass(u32 trainerClass);
BOOL BattleCalculation_IsEliteFourClass(u32 trainerClass);
BOOL BattleCalculation_IsBossTrainerClass(u16 trainerClass);
u32 BattleCalculation_GetPrizeMoney(BattleSetup *setup);
u32 BattleCalculation_GetTrainerPrizeMoney(BattleSetupTrainer *trainer, PokemonParty *party);
u32 BattleCalculation_GetLostMoney(u32 index, BattleParty *party);
void BattleCalculation_SetHeapID(HeapID heapId);
void BattleCalculation_ExitItemData(void);
u32 ItemGetParam(u16 item, u32 param);
u32 BattleCalculation_PackMonIDs(const u8 *values);
void BattleCalculation_UnpackMonIDs(u32 packed, u8 *values);
u32 BattleCalculation_GetCurseTarget(BattleMon *mon);
u8 DecideMoveTargetAuto(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move);
u8 DecideMoveTargetAutoForClient(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move,
                                 MATHRandContext32 *saved);
void BattleClientIDList_Init(BattleClientIDList *list);
void BattleClientIDList_Add(BattleClientIDList *list, u8 clientId);
u32 BattleClientIDList_GetCount(BattleClientIDList *list);
u32 BattleClientIDList_GetEscapeResult(BattleClientIDList *list, u8 clientId, u32 value);

#endif // POKEBW2_BATTLE_SERVER_SERVER_CALCULATION_H
