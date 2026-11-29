#ifndef POKEBW2_BATTLE_BATTLE_POKESTAR_CUTIN_H
#define POKEBW2_BATTLE_BATTLE_POKESTAR_CUTIN_H

// Overlay 167's pokewood_cutin.c (named by its string): the cut-ins of the Pokestar Studios movies

#include "types.h"
#include "battle/battle_main.h"
#include "struct_decls.h"

PokestarCutin *PokestarCutin_Create(HeapID heapId);
void PokestarCutin_Delete(PokestarCutin *cutin);
void PokestarCutin_Main(PokestarCutin *cutin);
BOOL PokestarCutin_IsDone(PokestarCutin *cutin);
void PokestarCutin_Start(PokestarCutin *cutin, const BattleScriptedRules *rules, s8 scene, u16 choice, u32 gender);
void PokestarCutin_SetViewCore(PokestarCutin *cutin, BattleViewCore *viewCore);
// unused is a debug flag the client passes, which the function ignores
BOOL PokestarCutin_HasCutin(const BattleScriptedRules *rules, s8 scene, u8 result, u32 unused);

#endif // POKEBW2_BATTLE_BATTLE_POKESTAR_CUTIN_H
