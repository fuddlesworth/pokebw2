#ifndef POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_CURSOR_H
#define POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_CURSOR_H

#include "types.h"
#include "struct_decls.h"

// The battle party list's key cursor (b_plist_cursor.c, our name)

void BattlePartyListCursor_Create(BPlistWork *work, u8 page, int pos);
void BattlePartyListCursor_Delete(BPlistWork *work);
void BattlePartyListCursor_ChangePage(BPlistWork *work, u8 page, int pos);

#endif // POKEBW2_BATTLE_SELECT_SELECT_PARTY_LIST_CURSOR_H
