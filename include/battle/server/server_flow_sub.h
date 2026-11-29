#ifndef POKEBW2_BATTLE_SERVER_SERVER_FLOW_SUB_H
#define POKEBW2_BATTLE_SERVER_SERVER_FLOW_SUB_H

// Overlay 167's btl_server_flow_sub.c, a guessed name: the helpers btl_server_flow.c calls for a move's targets,
// experience and effort values, the items trainers use from the bag, the battle's result and the sides' HP. Its line
// numbers restart after btl_server_flow.c's. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0) where it has them

#include "types.h"
#include "battle/battle_handler.h"
#include "struct_decls.h"

u8 CollectMoveTargets(BattleServerFlow *flow, BattleMon *mon, u8 target, BattleFlowMoveParam *param,
                      BattleMonSet *targets);
void AddExpAndEVs(BattleServerFlow *flow, BattleParty *party, BattleMon *defeated, BattleFlowExpEntry *entries);
u8 UseBagItem(BattleServerFlow *flow, BattleMon *mon, u16 item, u8 param, u8 slot);
s32 CheckScriptedBattleRules(BattleMainModule *mainModule, BattlePokemonCon *pokemonCon);
u32 CalculationBattleResult(BattleServerFlow *flow);
void EffectivenessTable_Init(u32 *table);
void EffectivenessTable_Set(u32 *table, u8 monId, u32 value);
u32 EffectivenessTable_Get(u32 *table, u8 monId);
u32 EffectivenessTable_GetValue(u32 *table, u8 monId);

#endif // POKEBW2_BATTLE_SERVER_SERVER_FLOW_SUB_H
