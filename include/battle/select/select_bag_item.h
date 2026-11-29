#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H

#include "types.h"
#include "struct_decls.h"

BOOL BattleBagItem_CheckLastItem(BattleBagWork *work);
void BattleBagItem_SetCursorToLastItem(BattleBagWork *work);
void BattleBagItem_MakePocketLists(BattleBagWork *work);
void BattleBagItem_MakeShooterList(BattleBagWork *work);
void BattleBagItem_MakeDemoList(BattleBagWork *work);
u16 BattleBagItem_GetSlotItem(BattleBagWork *work, int slot);
u16 BattleBagItem_GetShooterCost(u16 item);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_ITEM_H
