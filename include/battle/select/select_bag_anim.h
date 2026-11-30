#ifndef POKEBW2_BATTLE_SELECT_SELECT_BAG_ANIM_H
#define POKEBW2_BATTLE_SELECT_SELECT_BAG_ANIM_H

#include "types.h"
#include "struct_decls.h"

// The frames: four pockets, six item slots, and the page controls
// 5 to 9 are BATTLE_BAG_BUTTON_ITEM + 1 to 5
enum {
    BATTLE_BAG_BUTTON_POCKET_HP_PP = 0,
    BATTLE_BAG_BUTTON_POCKET_STATUS = 1,
    BATTLE_BAG_BUTTON_POCKET_BALLS = 2,
    BATTLE_BAG_BUTTON_POCKET_BATTLE_ITEMS = 3,
    BATTLE_BAG_BUTTON_ITEM = 4,
    BATTLE_BAG_BUTTON_BACK = 10,
    BATTLE_BAG_BUTTON_PREVIOUS_PAGE = 11,
    BATTLE_BAG_BUTTON_NEXT_PAGE = 12,
    BATTLE_BAG_BUTTON_ACTION = 13,
    BATTLE_BAG_BUTTON_MAX = 14,
};

// The palette rows for page controls and for pocket/item grid buttons
enum {
    BATTLE_BAG_CONTROL_PALETTE_NORMAL = 1,
    BATTLE_BAG_CONTROL_PALETTE_PRESSED = 2,
    BATTLE_BAG_CONTROL_PALETTE_DISABLED = 3,
    BATTLE_BAG_GRID_PALETTE_NORMAL = 4,
    BATTLE_BAG_GRID_PALETTE_PRESSED = 5,
    BATTLE_BAG_GRID_PALETTE_DISABLED = 6,
};

// A button press and its two timed waits
enum {
    BATTLE_BAG_BUTTON_ANIM_PRESS = 0,
    BATTLE_BAG_BUTTON_ANIM_WAIT_PRESS = 1,
    BATTLE_BAG_BUTTON_ANIM_WAIT_RELEASE = 2,
};

void BattleBagAnim_CreateButtons(BattleBagWork *work);
void BattleBagAnim_DeleteButtons(BattleBagWork *work);
void BattleBagAnim_PutPageButtons(BattleBagWork *work, u8 page);
void BattleBagAnim_StartButtonAnim(BattleBagWork *work, u8 button);
void BattleBagAnim_MainButtonAnim(BattleBagWork *work);

#endif // POKEBW2_BATTLE_SELECT_SELECT_BAG_ANIM_H
