#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_UI_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_UI_H

#include "types.h"
#include "struct_decls.h"

// The battle bag's key cursor (b_bag_ui.c, our name)

// Cursor positions after the four pockets or six item slots
enum {
    BATTLE_BAG_UI_POCKET_LAST_ITEM = 4,
    BATTLE_BAG_UI_POCKET_CANCEL = 5,
};

enum {
    BATTLE_BAG_UI_ITEM_CANCEL = 6,
    BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE = 7,
    BATTLE_BAG_UI_ITEM_NEXT_PAGE = 8,
};

// The chosen item page
enum {
    BATTLE_BAG_UI_USE_ITEM = 0,
    BATTLE_BAG_UI_USE_CANCEL = 1,
};

void BattleBagUi_CreateCursor(BattleBagWork *work, u8 page, int pos);
void BattleBagUi_DeleteCursor(BattleBagWork *work);
void BattleBagUi_ChangeCursorPage(BattleBagWork *work, u8 page, int pos);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_UI_H
