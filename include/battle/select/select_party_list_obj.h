#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H

#include "types.h"
#include "struct_decls.h"

// The battle party list's OBJ resources and cell actors (b_plist_obj.c, our name)

void BattlePartyListObj_Init(BPlistWork *work);
void BattlePartyListObj_Exit(BPlistWork *work);
void BattlePartyListObj_SetPage(BPlistWork *work, u8 page);
void BattlePartyListObj_ShowMoveTypes(BPlistWork *work);
void BattlePartyListObj_UpdatePokemonIconAnims(BPlistWork *work);
void BattlePartyListObj_MovePlate(BPlistWork *work, int pos, s16 dx);
void BattlePartyListObj_SwapPlates(BPlistWork *work, int positionA, int positionB);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_OBJ_H
