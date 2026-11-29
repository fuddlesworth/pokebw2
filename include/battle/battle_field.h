#ifndef POKEBW2_BATTLE_BATTLE_FIELD_H
#define POKEBW2_BATTLE_BATTLE_FIELD_H

// Overlay 167's btl_field.c (named by its string): the weather and the effects of the whole field, such as Trick Room
// and Gravity. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The battle in progress, whose field status btl_field.c keeps
void FieldStatusInit(u32 weather);
u8 GetFieldWeather(void);
u32 FieldStatusGetWeatherTurns(void);
void FieldStatusSetWeather(u8 weather, u8 duration);
u8 FieldStatusDecWeatherTurns(void);
BOOL FieldStatusAddEffect(u32 effect, BattleCondition value);
BOOL FieldStatusRemoveEffect(u32 effect);
BOOL FieldStatusAddDependPokemon(u32 effect, u8 monId);
void FieldStatusRemoveDependPokemon(u8 monId);
BOOL FieldStatusCheckImprison(BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move);
void FieldStatusTurnCheck(void (*callback)(u32 effect, BattleServerFlow *flow), BattleServerFlow *flow);
u32 IsFieldEffectActive(u32 fieldEffect);

// A field status of the main module's, which the clients keep up to date
BattleField *BattleField_Create(HeapID heapId);
void BattleField_Delete(BattleField *field);
u8 BattleField_GetWeather(BattleField *field);
void BattleField_SetWeather(BattleField *field, u8 weather, u16 turns);
void BattleField_ClearWeather(BattleField *field);
BOOL FieldStatusaddEffectCore(BattleField *field, unsigned int effect, BattleCondition value, BOOL addEvent);
BOOL BattleField_RemoveEffect(BattleField *field, u32 effect);
BOOL BattleField_AddDependPokemon(BattleField *field, u32 effect, u8 monId);
void BattleField_RemoveDependPokemon(BattleField *field, u8 monId);
BOOL CheckImprison(BattleField *field, BattlePokemonCon *pokemonCon, BattleMon *mon, u16 move);
void BattleField_TurnCheck(BattleField *field, void (*callback)(u32 effect, BattleServerFlow *flow),
                           BattleServerFlow *flow);
BOOL CheckFieldEffect(BattleField *field, u32 effect);

// btl_server_flow.c's
u8 GetWeather(BattleServerFlow *serverFlow);

#endif // POKEBW2_BATTLE_BATTLE_FIELD_H
