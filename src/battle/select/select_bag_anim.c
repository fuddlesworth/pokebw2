#include "battle/select/select_bag_anim.h"
#include "battle/select/select_bag_item.h"
#include "battle/select/select_bag_main.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "system/ui/ui_bg_window_frame.h"

// The battle bag's buttons (b_bag_anm.c, our guess after the ROM's b_bag_main.c and Diamond and Pearl's
// b_bag_anm.c): the 14 window frames on BG 6, from members of archive 98, which pages show which, their palette rows
// for normal, pressed and disabled, and the press animation that draws a button pressed and then released

// A button's member of archive 98 and its size in tiles
typedef struct {
    u16 member;
    u8 width;
    u8 height;
} BattleBagButton;

// The buttons: 0-3 the pockets, 4-9 the item slots, 10 back, 11 and 12 the previous and next page, 13 the wide bar
static const BattleBagButton sBattleBagButtonLayouts[BATTLE_BAG_BUTTON_MAX] = {
    { 5, 16, 8 }, { 6, 16, 8 }, { 7, 16, 8 }, { 8, 16, 8 }, { 9, 16, 6 }, { 9, 16, 6 }, { 9, 16, 6 },
    { 9, 16, 6 }, { 9, 16, 6 }, { 9, 16, 6 }, { 12, 5, 5 }, { 10, 5, 5 }, { 11, 5, 5 }, { 13, 25, 5 },
};

void BattleBagAnim_CreateButtons(BattleBagWork *work) {
    ArcTool *arc;
    u32 i;

    work->buttons = BGWindowFrame_Create(2, BATTLE_BAG_BUTTON_MAX, work->param->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_B_BAG, HEAPID_TAIL(work->param->heapId));
    for (i = 0; i < BATTLE_BAG_BUTTON_MAX; i++) {
        BGWindowFrame_InitFrame(work->buttons, i, 6, sBattleBagButtonLayouts[i].width,
                                sBattleBagButtonLayouts[i].height);
        BGWindowFrame_SetArea(work->buttons, i, 0, 64, 0, 64);
        BGWindowFrame_LoadScreenArc(work->buttons, i, arc, sBattleBagButtonLayouts[i].member, TRUE);
    }
    GFL_ArcToolFree(arc);

    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_POCKET_HP_PP, 0, 1);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_POCKET_STATUS, 0, 10);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_POCKET_BALLS, 16, 1);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_POCKET_BATTLE_ITEMS, 16, 10);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM, 32, 1);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM + 1, 48, 1);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM + 2, 32, 7);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM + 3, 48, 7);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM + 4, 32, 13);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ITEM + 5, 48, 13);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_PREVIOUS_PAGE, 32, 19);
    BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_NEXT_PAGE, 37, 19);
}

void BattleBagAnim_DeleteButtons(BattleBagWork *work) {
    BGWindowFrame_Delete(work->buttons);
}

// Shows the buttons of a page, each in its palette row: 1 or 4 normal, 3 or 6 disabled
void BattleBagAnim_PutPageButtons(BattleBagWork *work, u8 page) {
    u32 i;

    for (i = 0; i < BATTLE_BAG_BUTTON_MAX; i++) {
        BGWindowFrame_Hide(work->buttons, i);
    }

    switch (page) {
    case BATTLE_BAG_PAGE_POCKETS:
        BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_BACK, 27, 19);
        BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ACTION, 1, 19);
        if (work->lastItem == ITEM_NONE) {
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_ACTION, 0, 0, 25, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_DISABLED);
        } else {
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_ACTION, 0, 0, 25, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_NORMAL);
        }
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_POCKET_HP_PP);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_POCKET_STATUS);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_POCKET_BALLS);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_POCKET_BATTLE_ITEMS);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_BACK);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ACTION);
        break;
    case BATTLE_BAG_PAGE_ITEMS:
        BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_BACK, 59, 19);
        for (i = 0; i < 6; i++) {
            if (BattleBagItem_GetSlotItem(work, i) == ITEM_NONE) {
                BGWindowFrame_SetPalette(work->buttons, i + BATTLE_BAG_BUTTON_ITEM, 0, 0,
                                         sBattleBagButtonLayouts[i + BATTLE_BAG_BUTTON_ITEM].width,
                                         sBattleBagButtonLayouts[i + BATTLE_BAG_BUTTON_ITEM].height,
                                         BATTLE_BAG_GRID_PALETTE_DISABLED);
            } else {
                BGWindowFrame_SetPalette(work->buttons, i + BATTLE_BAG_BUTTON_ITEM, 0, 0,
                                         sBattleBagButtonLayouts[i + BATTLE_BAG_BUTTON_ITEM].width,
                                         sBattleBagButtonLayouts[i + BATTLE_BAG_BUTTON_ITEM].height,
                                         BATTLE_BAG_GRID_PALETTE_NORMAL);
            }
        }
        if (work->lastPage[work->pocket] == 0) {
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_PREVIOUS_PAGE, 0, 0, 5, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_DISABLED);
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_NEXT_PAGE, 0, 0, 5, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_DISABLED);
        } else {
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_PREVIOUS_PAGE, 0, 0, 5, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_NORMAL);
            BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_NEXT_PAGE, 0, 0, 5, 5,
                                     BATTLE_BAG_CONTROL_PALETTE_NORMAL);
        }
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM + 1);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM + 2);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM + 3);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM + 4);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ITEM + 5);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_PREVIOUS_PAGE);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_NEXT_PAGE);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_BACK);
        break;
    case BATTLE_BAG_PAGE_USE:
        BGWindowFrame_SetPalette(work->buttons, BATTLE_BAG_BUTTON_ACTION, 0, 0, 25, 5,
                                 BATTLE_BAG_CONTROL_PALETTE_NORMAL);
        BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_BACK, 27, 51);
        BGWindowFrame_Put(work->buttons, BATTLE_BAG_BUTTON_ACTION, 1, 51);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_BACK);
        BGWindowFrame_Show(work->buttons, BATTLE_BAG_BUTTON_ACTION);
        break;
    }
}

void BattleBagAnim_StartButtonAnim(BattleBagWork *work, u8 button) {
    work->animSequence = BATTLE_BAG_BUTTON_ANIM_PRESS;
    work->animCount = 0;
    work->animButton = button;
    work->animActive = TRUE;
}

// Draws the pressed button in the pressed palette row (2, or 5 for the pockets and items) for 5 frames, then in the
// normal one for 2
void BattleBagAnim_MainButtonAnim(BattleBagWork *work) {
    u8 palette;

    if (work->animActive == FALSE) {
        return;
    }

    switch (work->animSequence) {
    case BATTLE_BAG_BUTTON_ANIM_PRESS:
        if (work->animButton >= BATTLE_BAG_BUTTON_BACK) {
            palette = BATTLE_BAG_CONTROL_PALETTE_PRESSED;
        } else {
            palette = BATTLE_BAG_GRID_PALETTE_PRESSED;
        }
        BGWindowFrame_SetPalette(work->buttons, work->animButton, 0, 0, sBattleBagButtonLayouts[work->animButton].width,
                                 sBattleBagButtonLayouts[work->animButton].height, palette);
        BGWindowFrame_Show(work->buttons, work->animButton);
        work->animSequence++;
        break;
    case BATTLE_BAG_BUTTON_ANIM_WAIT_PRESS:
        if (work->animCount == 4) {
            if (work->animButton >= BATTLE_BAG_BUTTON_BACK) {
                palette = BATTLE_BAG_CONTROL_PALETTE_NORMAL;
            } else {
                palette = BATTLE_BAG_GRID_PALETTE_NORMAL;
            }
            BGWindowFrame_SetPalette(work->buttons, work->animButton, 0, 0,
                                     sBattleBagButtonLayouts[work->animButton].width,
                                     sBattleBagButtonLayouts[work->animButton].height, palette);
            BGWindowFrame_Show(work->buttons, work->animButton);
            work->animCount = 0;
            work->animSequence++;
        } else {
            work->animCount++;
        }
        break;
    case BATTLE_BAG_BUTTON_ANIM_WAIT_RELEASE:
        if (work->animCount == 1) {
            work->animCount = 0;
            work->animSequence = BATTLE_BAG_BUTTON_ANIM_PRESS;
            work->animActive = FALSE;
        } else {
            work->animCount++;
        }
        break;
    }
}
