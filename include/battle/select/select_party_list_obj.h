#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H

#include "types.h"
#include "struct_decls.h"

// The battle party list's OBJ resources and cell actors (b_plist_obj.c, our name)

void BattlePartyListObj_Init(BPlistWork *wk);
void BattlePartyListObj_Exit(BPlistWork *wk);
void BattlePartyListObj_SetPage(BPlistWork *wk, u8 page);
void BattlePartyListObj_ShowMoveTypes(BPlistWork *wk);
void BattlePartyListObj_UpdatePokemonIconAnims(BPlistWork *wk);
void BattlePartyListObj_MovePlate(BPlistWork *wk, int pos, s16 dx);
void BattlePartyListObj_SwapPlates(BPlistWork *wk, int positionA, int positionB);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H
