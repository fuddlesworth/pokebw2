#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H

#include "types.h"
#include "struct_decls.h"

BOOL BattleBagItem_CheckLastItem(BBagWork *work);
void BattleBagItem_SetCursorToLastItem(BBagWork *work);
void BattleBagItem_MakePocketLists(BBagWork *work);
void BattleBagItem_MakeShooterList(BBagWork *work);
void BattleBagItem_MakeDemoList(BBagWork *work);
u16 BattleBagItem_GetSlotItem(BBagWork *work, int slot);
u16 BattleBagItem_GetShooterCost(u16 item);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H
