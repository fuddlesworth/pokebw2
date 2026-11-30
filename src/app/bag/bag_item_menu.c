// The ROM names this file itemmenu.c.
#include "types.h"
#include "app/bag/bag.h"
#include "app/bag/bag_item.h"
#include "app/bag/bag_item_menu.h"
#include "app/bag/bag_item_menu_display.h"
#include "constants/arc.h"
#include "constants/items.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/math.h"
#include "pml/pml_item.h"
#include "system/game/game_data.h"
#include "system/net/net_game_beacon.h"
#include "system/player/player_action_perms.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_encounter.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_blink_palette_anim.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_scroll_bar.h"
#include "system/ui/ui_shortcut_util.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/bag_menu.h"

// The bag (itemmenu.c): its proc, the item list and its menus

// The item menu's actions
enum {
    ITEM_MENU_ACTION_USE = 0,
    ITEM_MENU_ACTION_DISMOUNT = 1,
    ITEM_MENU_ACTION_READ_MAIL = 2,
    ITEM_MENU_ACTION_TOSS = 3,
    ITEM_MENU_ACTION_REGISTER = 4,
    ITEM_MENU_ACTION_UNREGISTER = 5,
    ITEM_MENU_ACTION_GIVE = 6,
    ITEM_MENU_ACTION_CONFIRM = 7,
    ITEM_MENU_ACTION_MOVE_FREE_SPACE = 8,
    ITEM_MENU_ACTION_RETURN_POCKET = 9,
    ITEM_MENU_ACTION_CANCEL = 10,
    ITEM_MENU_ACTION_BACK = 11,
};

// An action that is not offered by a menu
#define ITEM_MENU_ACTION_NONE 0xff

// The sort menu's choices
enum {
    ITEM_MENU_SORT_TYPE = 0,
    ITEM_MENU_SORT_NUMBER = 1,
    ITEM_MENU_SORT_NAME = 2,
    ITEM_MENU_SORT_MOST_HELD = 3,
    ITEM_MENU_SORT_FEWEST_HELD = 4,
    ITEM_MENU_SORT_CANCEL = 5,
};

// The local field effects that do not leave the bag
enum {
    ITEM_MENU_FIELD_EFFECT_NONE = 0,
    ITEM_MENU_FIELD_EFFECT_REPEL = 1,
    ITEM_MENU_FIELD_EFFECT_STONE = 2,
};

// The list cursor's two flashes
enum {
    ITEM_MENU_FLASH_OFF_FIRST = 0,
    ITEM_MENU_FLASH_WAIT_FIRST = 1,
    ITEM_MENU_FLASH_PRESS_FIRST = 2,
    ITEM_MENU_FLASH_OFF_SECOND = 3,
    ITEM_MENU_FLASH_WAIT_SECOND = 4,
    ITEM_MENU_FLASH_PRESS_SECOND = 5,
    ITEM_MENU_FLASH_WAIT_RESTORE = 6,
    ITEM_MENU_FLASH_RESTORE = 7,
};

// The quantity picker's confirmation buttons
enum {
    ITEM_MENU_QUANTITY_CONFIRM = 0,
    ITEM_MENU_QUANTITY_CANCEL = 1,
};

// The quantity picker's touch arrows
enum {
    ITEM_MENU_QUANTITY_ARROW_UP = 0,
    ITEM_MENU_QUANTITY_ARROW_DOWN = 1,
};

// The yes and no menu's rows
enum {
    ITEM_MENU_CONFIRM_YES = 0,
    ITEM_MENU_CONFIRM_COUNT = 1,
};

// The touch manager's buttons after the pocket tabs
// 13 to 17 are ITEM_MENU_TOUCH_ROW + 1 to 5
enum {
    ITEM_MENU_TOUCH_POCKET_LEFT = 6,
    ITEM_MENU_TOUCH_POCKET_RIGHT = 7,
    ITEM_MENU_TOUCH_SORT = 8,
    ITEM_MENU_TOUCH_REGISTER = 9,
    ITEM_MENU_TOUCH_CLOSE = 10,
    ITEM_MENU_TOUCH_BACK = 11,
    ITEM_MENU_TOUCH_ROW = 12,
    ITEM_MENU_TOUCH_REGISTER_ROW = 18,
};

// How closing the bag saves the Free Space filter
enum {
    ITEM_MENU_FILTER_SAVE_UNCHANGED = 0,
    ITEM_MENU_FILTER_SAVE_RESET = 1,
    ITEM_MENU_FILTER_SAVE_CURRENT = 2,
};

// The key items that are used from the bag, and what using them does
typedef struct {
    u16 item;
    u16 count;
    BOOL (*use)(ItemMenuWork *work);
} ItemMenuFieldUse;

// An item of a pocket and what it is sorted by
typedef struct {
    BagItem item;
    u64 key;
} ItemMenuSortEntry;

static void ItemMenu_SetState(ItemMenuWork *work, ItemMenuState state);
static void ItemMenu_RedrawList(ItemMenuWork *work);
static void ItemMenu_UpdateList(ItemMenuWork *work);
static void ItemMenu_SetItemText(ItemMenuWork *work, u32 index, u32 item, BOOL plural, BOOL withArticle);
static void ItemMenu_SwapItems(ItemMenuWork *work, s32 a, s32 b);
static void ItemMenu_MoveItem(ItemMenuWork *work, s32 from, s32 to);
static void ItemMenu_ChangePocket(ItemMenuWork *work, u32 oldPocket, u32 newPocket);
static BOOL ItemMenu_CursorDown(ItemMenuWork *work, s32 count, BOOL wrap);
static BOOL ItemMenu_CursorUp(ItemMenuWork *work, s32 count, BOOL wrap);
static BOOL ItemMenu_TouchScrollBar(ItemMenuWork *work);
static BOOL ItemMenu_MoveItemByKeys(ItemMenuWork *work);
static BOOL ItemMenu_MoveCursorByKeys(ItemMenuWork *work);
static BOOL ItemMenu_MoveItemByTouch(ItemMenuWork *work);
static BOOL ItemMenu_IsMoveDoneTouched(void);
static void ItemMenu_EndMoveItem(ItemMenuWork *work);
static void ItemMenu_StateMoveItem(ItemMenuWork *work);
static BOOL ItemMenu_IsRepel(u16 item);
static u32 ItemMenu_GetFieldEffect(u16 item);
static void ItemMenu_StateUseRepel(ItemMenuWork *work);
static void ItemMenu_StateWaitMessage(ItemMenuWork *work);
static void ItemMenu_StateUseLightStone(ItemMenuWork *work);
static void ItemMenu_StateShowMessage(ItemMenuWork *work);
static void ItemMenu_ShowItemMessage(ItemMenuWork *work, u32 messageId);
static BOOL ItemMenu_UseInField(ItemMenuWork *work, u32 action, u32 result, BOOL consume);
static BOOL ItemMenu_UseBicycle(ItemMenuWork *work);
static BOOL ItemMenu_UseTownMap(ItemMenuWork *work);
static BOOL ItemMenu_UsePalettePad(ItemMenuWork *work);
static BOOL ItemMenu_UseVsRecorder(ItemMenuWork *work);
static BOOL ItemMenu_UseHoney(ItemMenuWork *work);
static BOOL ItemMenu_UseSuperRod(ItemMenuWork *work);
static BOOL ItemMenu_UseDowsingMchn(ItemMenuWork *work);
static BOOL ItemMenu_UseEscapeRope(ItemMenuWork *work);
static BOOL ItemMenu_UseXtransceiver(ItemMenuWork *work);
static BOOL ItemMenu_UseMedalBox(ItemMenuWork *work);
static s32 ItemMenu_FindFieldUse(u16 item);
static void ItemMenu_StateItemMenu(ItemMenuWork *work);
static void ItemMenu_StateSelectItem(ItemMenuWork *work);
static void ItemMenu_StateList(ItemMenuWork *work);
static void ItemMenu_StateTMBootUp(ItemMenuWork *work);
static void ItemMenu_StateTMAskBootUp(ItemMenuWork *work);
static void ItemMenu_StateTMShowMove(ItemMenuWork *work);
static void ItemMenu_StateTMBootUpSound(ItemMenuWork *work);
static void ItemMenu_StateUseTM(ItemMenuWork *work);
static void ItemMenu_StateReturnToList(ItemMenuWork *work);
static void ItemMenu_StateWaitTossMessage(ItemMenuWork *work);
static void ItemMenu_StateTossConfirm(ItemMenuWork *work);
static void ItemMenu_StateTossAsk(ItemMenuWork *work);
static void ItemMenu_StateToss(ItemMenuWork *work);
static void ItemMenu_StateTossQuantity(ItemMenuWork *work);
static void ItemMenu_StateSell(ItemMenuWork *work);
static void ItemMenu_StateSellQuantity(ItemMenuWork *work);
static void ItemMenu_StateSellAsk(ItemMenuWork *work);
static void ItemMenu_StateSellConfirm(ItemMenuWork *work);
static void ItemMenu_StateSellWaitMessage(ItemMenuWork *work);
static void ItemMenu_StateSellEnd(ItemMenuWork *work);
static void ItemMenu_SubItem(ItemMenuWork *work, u32 count);
static void ItemMenu_FixCursorAfterRemove(ItemMenuWork *work);
static void ItemMenu_ShowQuantity(ItemMenuWork *work, u32 mode);
static void ItemMenu_HideQuantity(ItemMenuWork *work);
static BOOL ItemMenu_UpdateQuantity(ItemMenuWork *work);
static void ItemMenu_StateMoveFreeSpace(ItemMenuWork *work);
static void ItemMenu_StateFreeSpaceWaitMessage(ItemMenuWork *work);
static s32 ItemMenu_CompareSortKey(void *a, void *b);
static void ItemMenu_SortByType(ItemMenuWork *work);
static void ItemMenu_SortByName(ItemMenuWork *work);
static void ItemMenu_SortByNumber(ItemMenuWork *work);
static void ItemMenu_SortByCount(ItemMenuWork *work, BOOL mostHeldFirst);
static void ItemMenu_PressSortButton(ItemMenuWork *work);
static void ItemMenu_Sort(ItemMenuWork *work, u32 sortType);
static void ItemMenu_ChangeFreeSpaceFilter(ItemMenuWork *work, u32 filter);
static void ItemMenu_SetFreeSpaceFilter(ItemMenuWork *work, u32 filter);
static void ItemMenu_ResetFreeSpaceFilter(ItemMenuWork *work);
static BOOL ItemMenu_ToggleItemRegistration(ItemMenuWork *work, s32 row);
static u32 ItemMenu_GetPocketShortcut(s32 pocket);
static void ItemMenu_TogglePocketRegistration(ItemMenuWork *work);
static void ItemMenu_UpdatePocketRegistration(ItemMenuWork *work);
static void ItemMenu_SetUseAction(ItemMenuWork *work, ItemData *data, BagItem *slot, u8 *actions);
static void ItemMenu_GetItemActions(ItemMenuWork *work, u8 *actions);
static void ItemMenu_OpenItemMenu(ItemMenuWork *work);
static BOOL ItemMenu_IsDowsingOn(ItemMenuWork *work);
static void ItemMenu_ButtonCallback(u32 button, u32 event, void *data);
static void ItemMenu_VBlank(TCB *tcb, void *data);
static void ItemMenu_StateFadeIn(ItemMenuWork *work);
static void ItemMenu_StateWaitFadeIn(ItemMenuWork *work);
static BOOL ItemMenuProc_Init(GameProc *proc, u32 *state, void *param, void *data);
static BOOL ItemMenuProc_Main(GameProc *proc, u32 *state, void *param, void *data);
static BOOL ItemMenuProc_Exit(GameProc *proc, u32 *state, void *param, void *data);
static void ItemMenu_SetKeyMode(ItemMenuWork *work, BOOL keys);
static void ItemMenu_ReturnToList(ItemMenuWork *work);
static void ItemMenu_StartMoveItem(ItemMenuWork *work);
static void ItemMenu_CreatePaletteAnim(ItemMenuWork *work);
static void ItemMenu_FreePaletteAnim(ItemMenuWork *work);
static void ItemMenu_StateFlashCursor(ItemMenuWork *work);
static void ItemMenu_PressButton(ItemMenuWork *work, u32 button, ItemMenuState next);
static void ItemMenu_StateWaitButton(ItemMenuWork *work);
static s32 ItemMenu_GetQuantityButton(void);
static void ItemMenu_StateTossCancel(ItemMenuWork *work);
static void ItemMenu_StateSellCancel(ItemMenuWork *work);
static void ItemMenu_PressPocketArrow(ItemMenuWork *work, s32 oldPocket, BOOL right, ItemMenuState next);
static void ItemMenu_StateWaitPocketArrow(ItemMenuWork *work);
static void ItemMenu_StateOpenSortMenu(ItemMenuWork *work);
static void ItemMenu_OpenSortMenu(ItemMenuWork *work);
static void ItemMenu_GetSortActions(ItemMenuWork *work, u8 *actions);
static void ItemMenu_StateSortMenu(ItemMenuWork *work);
static void ItemMenu_StateSortDone(ItemMenuWork *work);
static void ItemMenu_StateFilterDone(ItemMenuWork *work);
static void ItemMenu_CreatePaletteFade(ItemMenuWork *work);
static void ItemMenu_FreePaletteFade(ItemMenuWork *work);
static void ItemMenu_StateOpenFilterMenu(ItemMenuWork *work);
static void ItemMenu_OpenFilterMenu(ItemMenuWork *work);
static void ItemMenu_GetFilterActions(ItemMenuWork *work, u8 *actions);
static void ItemMenu_StateFilterMenu(ItemMenuWork *work);
static void ItemMenu_StateSortWaitMessage(ItemMenuWork *work);
static BOOL ItemMenu_CanUseInMode(ItemMenuWork *work, u8 fieldPocket);
static void ItemMenu_StatePocketArrowDone(ItemMenuWork *work);
static void ItemMenu_SaveFreeSpaceFilter(BagCursor *cursor, u32 mode, u32 result, u32 freeSpaceFilter);

const GameProcFunctions BAG_PROC_FUNCTIONS = { ItemMenuProc_Init, ItemMenuProc_Main, ItemMenuProc_Exit };

static const ItemMenuFieldUse sItemMenuFieldUses[] = {
    { ITEM_BICYCLE, 1, ItemMenu_UseBicycle },
    { ITEM_TOWN_MAP, 1, ItemMenu_UseTownMap },
    { ITEM_PAL_PAD, 1, ItemMenu_UsePalettePad },
    { ITEM_HONEY, 1, ItemMenu_UseHoney },
    { ITEM_SUPER_ROD, 1, ItemMenu_UseSuperRod },
    { ITEM_VS_RECORDER, 1, ItemMenu_UseVsRecorder },
    { ITEM_DOWSING_MCHN, 1, ItemMenu_UseDowsingMchn },
    { ITEM_ESCAPE_ROPE, 1, ItemMenu_UseEscapeRope },
    { ITEM_XTRANSCEIVER_MALE, 1, ItemMenu_UseXtransceiver },
    { ITEM_XTRANSCEIVER_FEMALE, 1, ItemMenu_UseXtransceiver },
    { ITEM_MEDAL_BOX, 1, ItemMenu_UseMedalBox },
};

static void ItemMenu_SetState(ItemMenuWork *work, ItemMenuState state) {
    work->state = state;
    setKeypressFramecounts(work->savedRepeatWait, work->savedRepeatStart);
}

static void ItemMenu_RedrawList(ItemMenuWork *work) {
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    ItemMenu_UpdateList(work);
}

static void ItemMenu_UpdateList(ItemMenuWork *work) {
    if (GCTX_HIDIsUsingTouch() == FALSE) {
        ItemMenuDisplay_DrawItemInfo(work);
    } else {
        ItemMenuDisplay_HideItemInfo(work);
    }
    ItemMenuDisplay_DrawList(work);
    ItemMenu_UpdatePocketRegistration(work);
    work->listDirty = TRUE;
}

BagItem *ItemMenu_GetSlot(ItemMenuWork *work, u32 index) {
    if (work->movingItem) {
        return &work->items[index];
    }
    return BagItemList_GetItem(&work->itemList, work->pocket, index);
}

s32 ItemMenu_GetSellPrice(u32 item, s32 count, HeapID heapId) {
    s32 price = GetItemParam(item, ITEM_PARAM_PRICE, heapId);

    return price / 2 * count;
}

s32 ItemMenu_GetCursorIndex(ItemMenuWork *work) {
    return work->cursorRow + work->scroll + 1;
}

s32 ItemMenu_GetItemCount(ItemMenuWork *work) {
    if (work->movingItem) {
        return BagSave_GetUniqueItemCount(work->items, NELEMS(work->items));
    }
    return BagItemList_CountShown(&work->itemList, work->pocket);
}

void ItemMenu_SetItemName(ItemMenuWork *work, u32 index, u32 item) {
    loadItemNameToStringBuffer(work->wordSet, index, item);
}

void ItemMenu_SetPocketName(ItemMenuWork *work, u32 index, u32 pocket) {
    loadBagPocketNameToStringBuffer(work->wordSet, index, pocket);
}

static void ItemMenu_SetItemText(ItemMenuWork *work, u32 index, u32 item, BOOL plural, BOOL withArticle) {
    loadItemText(work->wordSet, index, item, plural, withArticle);
}

static void ItemMenu_SwapItems(ItemMenuWork *work, s32 a, s32 b) {
    BagItem temp;

    MI_CpuCopy8(&work->items[a], &temp, sizeof(BagItem));
    MI_CpuCopy8(&work->items[b], &work->items[a], sizeof(BagItem));
    MI_CpuCopy8(&temp, &work->items[b], sizeof(BagItem));
}

static void ItemMenu_MoveItem(ItemMenuWork *work, s32 from, s32 to) {
    if (from == to) {
        return;
    }
    if (from < to) {
        for (; from < to; from++) {
            ItemMenu_SwapItems(work, from, from + 1);
        }
    } else {
        for (; from > to; from--) {
            ItemMenu_SwapItems(work, from, from - 1);
        }
    }
}

static void ItemMenu_ChangePocket(ItemMenuWork *work, u32 oldPocket, u32 newPocket) {
    s16 row;
    s16 scroll;

    BagCursor_SetPocket(work->cursor, oldPocket);
    BagCursor_SetPocketPosition(work->cursor, oldPocket, work->cursorRow, work->scroll + 1);
    BagCursor_GetPocketPosition(work->cursor, newPocket, &row, &scroll);
    work->cursorRow = row;
    work->scroll = scroll - 1;
    ItemMenuDisplay_UpdateScrollBar(work);
    ItemMenuDisplay_DrawPocketName(work, newPocket);
    ItemMenuDisplay_SetPocketTab(work, newPocket);
    ItemMenuDisplay_LoadPocketFrame(work, newPocket);
}

static BOOL ItemMenu_CursorDown(ItemMenuWork *work, s32 count, BOOL wrap) {
    s32 row;
    s32 scroll;

    if (count == 0) {
        return FALSE;
    }
    row = work->cursorRow;
    scroll = work->scroll;
    if (row == ITEM_MENU_LIST_ROWS - 1 && scroll + ITEM_MENU_LIST_ROWS + 1 < count) {
        work->scroll++;
    } else if (row != ITEM_MENU_LIST_ROWS - 1 && row + 1 < count) {
        work->cursorRow++;
    } else if (wrap == TRUE) {
        work->scroll = -1;
        work->cursorRow = 0;
    }
    if (row != work->cursorRow || scroll != work->scroll) {
        return TRUE;
    }
    return FALSE;
}

static BOOL ItemMenu_CursorUp(ItemMenuWork *work, s32 count, BOOL wrap) {
    s32 row;
    s32 scroll;

    if (count == 0) {
        return FALSE;
    }
    row = work->cursorRow;
    scroll = work->scroll;
    if (row == 0 && scroll != -1) {
        work->scroll--;
    } else if (row != 0) {
        work->cursorRow--;
    } else if (wrap == TRUE) {
        work->scroll = count - (ITEM_MENU_LIST_ROWS + 1);
        if (work->scroll < -1) {
            work->scroll = -1;
        }
        work->cursorRow = ITEM_MENU_LIST_ROWS - 1;
        if (work->cursorRow >= count) {
            work->cursorRow = count - 1;
        }
    }
    if (row != work->cursorRow || scroll != work->scroll) {
        return TRUE;
    }
    return FALSE;
}

// Scrolls the list with the scroll bar
static BOOL ItemMenu_TouchScrollBar(ItemMenuWork *work) {
    u32 x;
    u32 y;
    s32 count;
    s32 scroll;

    count = ItemMenu_GetItemCount(work);
    if (count >= ITEM_MENU_LIST_ROWS + 1 && GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        if (x >= 256 || x < 224) {
            return FALSE;
        }
        if (work->touchHeld == FALSE) {
            if (GFL_HIDIsTouchPressed() == TRUE) {
                if (y < 16 || y >= 152) {
                    return FALSE;
                }
                work->touchHeld = TRUE;
            } else {
                return FALSE;
            }
        }
        ItemMenu_SetKeyMode(work, FALSE);
        scroll = work->scroll;
        work->scroll = ScrollBar_GetValue(count - ITEM_MENU_LIST_ROWS, y, 26, 142, 0) - 1;
        ItemMenuDisplay_TouchScrollBar(work);
        if (work->scroll != scroll) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            return TRUE;
        }
    }
    return FALSE;
}

// Moves the item being moved with the keys
static BOOL ItemMenu_MoveItemByKeys(ItemMenuWork *work) {
    BOOL moved = FALSE;
    s32 from;
    s32 count;
    u32 i;

    from = ItemMenu_GetCursorIndex(work);
    count = ItemMenu_GetItemCount(work);
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        moved = ItemMenu_CursorDown(work, count, TRUE);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        moved = ItemMenu_CursorUp(work, count, TRUE);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
        for (i = 0; i < ITEM_MENU_LIST_ROWS; i++) {
            if (!ItemMenu_CursorDown(work, count, FALSE)) {
                break;
            }
        }
        if (i != 0) {
            moved = TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
        for (i = 0; i < ITEM_MENU_LIST_ROWS; i++) {
            if (!ItemMenu_CursorUp(work, count, FALSE)) {
                break;
            }
        }
        if (i != 0) {
            moved = TRUE;
        }
    }
    if (moved) {
        s32 to = ItemMenu_GetCursorIndex(work);

        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        ItemMenu_MoveItem(work, from, to);
    }
    return moved;
}

// Moves the cursor with the keys
static BOOL ItemMenu_MoveCursorByKeys(ItemMenuWork *work) {
    BOOL moved = FALSE;
    s32 count;
    u32 i;

    count = ItemMenu_GetItemCount(work);
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        moved = ItemMenu_CursorDown(work, count, TRUE);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        moved = ItemMenu_CursorUp(work, count, TRUE);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
        for (i = 0; i < ITEM_MENU_LIST_ROWS; i++) {
            if (!ItemMenu_CursorDown(work, count, FALSE)) {
                break;
            }
        }
        if (i != 0) {
            moved = TRUE;
        }
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
        for (i = 0; i < ITEM_MENU_LIST_ROWS; i++) {
            if (!ItemMenu_CursorUp(work, count, FALSE)) {
                break;
            }
        }
        if (i != 0) {
            moved = TRUE;
        }
    }
    return moved;
}

// Drags the item being moved to the touched row
static BOOL ItemMenu_MoveItemByTouch(ItemMenuWork *work) {
    u32 x;
    u32 y;
    s32 from;
    u32 row;
    s32 count;
    u32 steps;
    u32 i;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) == TRUE) {
        if (x < 144 || x > 231 || y < 12 || y > 155) {
            return FALSE;
        }
        row = (y - 12) / 24;
        if (work->cursorRow == row) {
            return FALSE;
        }
        count = ItemMenu_GetItemCount(work);
        from = ItemMenu_GetCursorIndex(work);
        steps = MATH_ABS(work->cursorRow - (s32)row);
        if (work->cursorRow < row) {
            for (i = 0; i < steps; i++) {
                if (!ItemMenu_CursorDown(work, count, FALSE)) {
                    break;
                }
            }
        } else if (work->cursorRow > row) {
            for (i = 0; i < steps; i++) {
                if (!ItemMenu_CursorUp(work, count, FALSE)) {
                    break;
                }
            }
        }
        if (i == 0) {
            return FALSE;
        }
        ItemMenu_MoveItem(work, from, ItemMenu_GetCursorIndex(work));
        ItemMenu_SetKeyMode(work, FALSE);
        return TRUE;
    }
    return FALSE;
}

// Whether the button that ends moving an item is touched
static BOOL ItemMenu_IsMoveDoneTouched(void) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) == TRUE && x >= 224 && x <= 247 && y >= 168 && y <= 191) {
        return TRUE;
    }
    return FALSE;
}

static void ItemMenu_EndMoveItem(ItemMenuWork *work) {
    ItemMenuDisplay_SetMoveButtons(work, TRUE);
    ItemMenu_ReturnToList(work);
}

// Moving an item
static void ItemMenu_StateMoveItem(ItemMenuWork *work) {
    s32 from;

    BlinkPaletteAnim_Main(work->paletteAnim);
    if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
        return;
    }
    from = ItemMenu_GetCursorIndex(work);
    if (ItemMenu_TouchScrollBar(work)) {
        ItemMenu_MoveItem(work, from, ItemMenu_GetCursorIndex(work));
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        return;
    }
    if (GFL_HIDIsTouchHeld() == FALSE) {
        work->touchHeld = FALSE;
        if (work->touchMoved == TRUE) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->touchMoved = FALSE;
            BagSave_CopyPocket(work->bag, work->items, work->pocket, FALSE);
            CellActor_SetSequence(work->listCursor, ITEM_MENU_LIST_ANIM_CURSOR);
            ItemMenuDisplay_SetMoveButtons(work, TRUE);
            work->movingItem = FALSE;
            ItemMenu_SetKeyMode(work, FALSE);
            ItemMenu_ReturnToList(work);
            return;
        }
    }
    if (work->touchHeld == TRUE) {
        return;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_SELECT)) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        BagSave_CopyPocket(work->bag, work->items, work->pocket, FALSE);
        CellActor_SetSequence(work->listCursor, ITEM_MENU_LIST_ANIM_CURSOR);
        ItemMenuDisplay_SetMoveButtons(work, TRUE);
        work->movingItem = FALSE;
        ItemMenu_SetKeyMode(work, TRUE);
        ItemMenu_ReturnToList(work);
        return;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(work->listCursor, ITEM_MENU_LIST_ANIM_CURSOR);
        work->movingItem = FALSE;
        ItemMenu_SetKeyMode(work, TRUE);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, ItemMenu_EndMoveItem);
        return;
    }
    if (ItemMenu_IsMoveDoneTouched() == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(work->listCursor, ITEM_MENU_LIST_ANIM_CURSOR);
        work->movingItem = FALSE;
        ItemMenu_SetKeyMode(work, FALSE);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, ItemMenu_EndMoveItem);
        return;
    }
    if (ItemMenu_MoveItemByTouch(work)) {
        work->touchMoved = TRUE;
        ItemMenuDisplay_UpdateScrollBar(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        return;
    }
    if (ItemMenu_MoveItemByKeys(work)) {
        ItemMenuDisplay_UpdateScrollBar(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
    }
}

static BOOL ItemMenu_IsRepel(u16 item) {
    return item == ITEM_SUPER_REPEL || item == ITEM_MAX_REPEL || item == ITEM_REPEL;
}

static u32 ItemMenu_GetFieldEffect(u16 item) {
    if (ItemMenu_IsRepel(item)) {
        return ITEM_MENU_FIELD_EFFECT_REPEL;
    }
    if (item == ITEM_LIGHT_STONE || item == ITEM_DARK_STONE) {
        return ITEM_MENU_FIELD_EFFECT_STONE;
    }
    return ITEM_MENU_FIELD_EFFECT_NONE;
}

static void ItemMenu_StateUseRepel(ItemMenuWork *work) {
    EncounterSave *encounter;

    if (ItemMenu_IsRepel(work->item)) {
        encounter = SaveControl_GetEncounterSave(GameData_GetSaveControl(work->gameData));
        if (EncounterSave_IsRepelDepleted(encounter)) {
            u8 steps = GetItemParam(work->item, ITEM_PARAM_HOLD_PARAM, work->heapId);

            EncounterSave_SetRepelSteps(encounter, steps);
            EncounterSave_SetUsedRepelItemID(encounter, work->item);
            ItemMenu_SubItem(work, 1);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Used, work->stringBuffer);
            copyVarForText(work->wordSet, 0, work->playerInfo);
            ItemMenu_SetItemName(work, 1, work->item);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_ShowMessage(work, TRUE);
            GFL_SoundSEPlay(SEQ_SE_SYS_92);
        } else {
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SinceRepelsEffectsStill,
                                            work->stringBuffer);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_ShowMessage(work, TRUE);
        }
        ItemMenu_SetState(work, ItemMenu_StateWaitMessage);
    }
}

// Waits for a message to be read
static void ItemMenu_StateWaitMessage(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work) &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GFL_BGSystemClearScript(3);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        work->listDirty = TRUE;
        ItemMenuDisplay_UpdateScrollBar(work);
        CellActor_SetAutoAnim(work->scrollBar, TRUE);
        ItemMenuDisplay_SetButtonsActive(work, TRUE);
        ItemMenu_ReturnToList(work);
    }
}

static void ItemMenu_StateUseLightStone(ItemMenuWork *work) {
    if (work->item == ITEM_LIGHT_STONE || work->item == ITEM_DARK_STONE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_JunipersWordsEchoedTheres, work->stringBuffer);
        copyVarForText(work->wordSet, 0, work->playerInfo);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_ShowMessage(work, TRUE);
        ItemMenu_SetState(work, ItemMenu_StateWaitMessage);
    }
}

static void ItemMenu_StateShowMessage(ItemMenuWork *work) {
    ItemMenuDisplay_ShowMessage(work, TRUE);
    ItemMenu_SetState(work, ItemMenu_StateWaitMessage);
}

// Shows a message about the item
static void ItemMenu_ShowItemMessage(ItemMenuWork *work, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(work->messageData, messageId, work->stringBuffer);
    copyVarForText(work->wordSet, 0, work->playerInfo);
    loadItemNameToStringBuffer(work->wordSet, 1, work->item);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenu_SetState(work, ItemMenu_StateShowMessage);
}

// Leaves the bag to use an item, if the player may
static BOOL ItemMenu_UseInField(ItemMenuWork *work, u32 action, u32 result, BOOL consume) {
    if (PlayerActionPerms_IsActionBlocked(work->perms, action) == FALSE) {
        if (consume) {
            ItemMenu_SubItem(work, 1);
        }
        work->result = result;
        ItemMenu_SetState(work, NULL);
        return TRUE;
    }
    ItemMenu_ShowItemMessage(work, BagMenu_Text_JunipersWordsEchoedTheres_2);
    return FALSE;
}

static BOOL ItemMenu_UseBicycle(ItemMenuWork *work) {
    u8 blocked = PlayerActionPerms_IsActionBlocked(work->perms, PLAYER_ACTION_BICYCLE);

    if (work->menuAction == ITEM_MENU_ACTION_USE) {
        if (blocked == FIELD_ACTION_ALLOWED) {
            work->result = BAG_RESULT_RIDE_BICYCLE;
            ItemMenu_SetState(work, NULL);
            return TRUE;
        }
        if (blocked == FIELD_ACTION_ALLOWED_PAIRED) {
            ItemMenu_ShowItemMessage(work, BagMenu_Text_CantUsedWhenHave);
        } else {
            ItemMenu_ShowItemMessage(work, BagMenu_Text_JunipersWordsEchoedTheres_2);
        }
        return FALSE;
    }
    if (work->menuAction == ITEM_MENU_ACTION_DISMOUNT) {
        if (blocked == FIELD_ACTION_ALLOWED) {
            work->result = BAG_RESULT_DISMOUNT_BICYCLE;
            ItemMenu_SetState(work, NULL);
            return TRUE;
        }
        ItemMenu_ShowItemMessage(work, BagMenu_Text_CantDismountBikeHere);
        return FALSE;
    }
    return FALSE;
}

static BOOL ItemMenu_UseTownMap(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_TOWN_MAP, BAG_RESULT_TOWN_MAP, FALSE);
}

static BOOL ItemMenu_UsePalettePad(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_PALETTE_PAD, BAG_RESULT_PALETTE_PAD, FALSE);
}

static BOOL ItemMenu_UseVsRecorder(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_VS_RECORDER, BAG_RESULT_VS_RECORDER, FALSE);
}

static BOOL ItemMenu_UseHoney(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_HONEY, BAG_RESULT_HONEY, TRUE);
}

static BOOL ItemMenu_UseSuperRod(ItemMenuWork *work) {
    u8 blocked = PlayerActionPerms_IsActionBlocked(work->perms, PLAYER_ACTION_FISHING);

    if (blocked == FIELD_ACTION_ALLOWED) {
        work->result = BAG_RESULT_FISH;
        ItemMenu_SetState(work, NULL);
        return TRUE;
    }
    if (blocked == FIELD_ACTION_ALLOWED_PAIRED) {
        ItemMenu_ShowItemMessage(work, BagMenu_Text_CantUsedWhenHave);
    } else {
        ItemMenu_ShowItemMessage(work, BagMenu_Text_JunipersWordsEchoedTheres_2);
    }
    return FALSE;
}

static BOOL ItemMenu_UseDowsingMchn(ItemMenuWork *work) {
    if (work->menuAction == ITEM_MENU_ACTION_USE) {
        return ItemMenu_UseInField(work, PLAYER_ACTION_DOWSING, BAG_RESULT_DOWSING, FALSE);
    }
    return FALSE;
}

static BOOL ItemMenu_UseEscapeRope(ItemMenuWork *work) {
    if (work->menuAction == ITEM_MENU_ACTION_USE) {
        return ItemMenu_UseInField(work, PLAYER_ACTION_ESCAPE_ROPE, BAG_RESULT_ESCAPE_ROPE, TRUE);
    }
    return FALSE;
}

static BOOL ItemMenu_UseXtransceiver(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_XTRANSCEIVER, BAG_RESULT_XTRANSCEIVER, FALSE);
}

static BOOL ItemMenu_UseMedalBox(ItemMenuWork *work) {
    return ItemMenu_UseInField(work, PLAYER_ACTION_MEDAL_BOX, BAG_RESULT_MEDAL_BOX, FALSE);
}

// The entry of the key items an item uses, or -1
static s32 ItemMenu_FindFieldUse(u16 item) {
    u32 i;

    for (i = 0; i < NELEMS(sItemMenuFieldUses); i++) {
        const ItemMenuFieldUse *use = &sItemMenuFieldUses[i];

        if (item >= use->item && item < use->item + use->count) {
            return i;
        }
    }
    return -1;
}

// The item menu, once the player picked from it
static void ItemMenu_StateItemMenu(ItemMenuWork *work) {
    BOOL done = FALSE;
    u32 pocket;
    u32 fieldUse;

    if (ItemMenuDisplay_IsMessageDone(work) == FALSE) {
        return;
    }
    if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
        work->menuAction = work->itemMenuActions[AppTaskMenu_GetCursorPosition(work->taskMenu)];
        switch (work->menuAction) {
        case ITEM_MENU_ACTION_USE:
            pocket = BagSave_GetExistingItemPocket(work->bag, work->item);
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            if (pocket != BAG_POCKET_FREE_SPACE) {
                if (pocket != BAG_POCKET_KEY_ITEMS) {
                    GameBeaconSystem_SendItemUse(work->item);
                }
            } else if (GetItemParam(work->item, ITEM_PARAM_IMPORTANT, work->heapId) == 0) {
                GameBeaconSystem_SendItemUse(work->item);
            }
            if (pocket == BAG_POCKET_TMS_HMS) {
                ItemMenu_SetState(work, ItemMenu_StateUseTM);
            } else if (GetItemParam(work->item, ITEM_PARAM_EVOLVE, work->heapId) == TRUE) {
                work->result = BAG_RESULT_EVOLVE_ITEM;
                ItemMenu_SetState(work, NULL);
            } else if (ItemMenu_FindFieldUse(work->item) >= 0) {
                sItemMenuFieldUses[ItemMenu_FindFieldUse(work->item)].use(work);
            } else {
                fieldUse = ItemMenu_GetFieldEffect(work->item);
                if (fieldUse == ITEM_MENU_FIELD_EFFECT_REPEL) {
                    ItemMenu_SetState(work, ItemMenu_StateUseRepel);
                } else if (fieldUse == ITEM_MENU_FIELD_EFFECT_STONE) {
                    ItemMenu_SetState(work, ItemMenu_StateUseLightStone);
                } else {
                    work->result = BAG_RESULT_USE_ITEM;
                    ItemMenu_SetState(work, NULL);
                }
            }
            break;
        case ITEM_MENU_ACTION_DISMOUNT:
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            if (PlayerActionPerms_IsActionBlocked(work->perms, PLAYER_ACTION_BICYCLE) == FALSE) {
                work->result = BAG_RESULT_DISMOUNT_BICYCLE;
                ItemMenu_SetState(work, NULL);
            } else {
                GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_CantDismountBikeHere,
                                                work->stringBuffer);
                copyVarForText(work->wordSet, 0, work->playerInfo);
                GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
                ItemMenu_SetState(work, ItemMenu_StateShowMessage);
            }
            break;
        case ITEM_MENU_ACTION_TOSS:
            ItemMenu_SetState(work, ItemMenu_StateToss);
            break;
        case ITEM_MENU_ACTION_MOVE_FREE_SPACE:
        case ITEM_MENU_ACTION_RETURN_POCKET:
            ItemMenu_SetState(work, ItemMenu_StateMoveFreeSpace);
            break;
        case ITEM_MENU_ACTION_REGISTER:
        case ITEM_MENU_ACTION_UNREGISTER:
            if (ItemMenu_CanRegister(work) == TRUE) {
                ItemMenu_ToggleItemRegistration(work, work->cursorRow);
                ItemMenu_UpdateList(work);
                ItemMenuDisplay_SetButtonsActive(work, TRUE);
                CellActor_SetAutoAnim(work->scrollBar, TRUE);
                ItemMenu_ReturnToList(work);
            }
            break;
        case ITEM_MENU_ACTION_READ_MAIL:
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            if (work->item >= ITEM_GREET_MAIL && work->item <= ITEM_BRIDGE_MAIL_M) {
                work->result = BAG_RESULT_READ_MAIL;
                ItemMenu_SetState(work, NULL);
            }
            break;
        case ITEM_MENU_ACTION_CANCEL:
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                ItemMenuDisplay_HideItemInfo(work);
            } else {
                ItemMenuDisplay_DrawItemInfo(work);
            }
            ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
            ItemMenuDisplay_SetButtonsActive(work, TRUE);
            CellActor_SetAutoAnim(work->scrollBar, TRUE);
            ItemMenu_ReturnToList(work);
            break;
        case ITEM_MENU_ACTION_BACK:
            work->result = BAG_RESULT_BACK;
            ItemMenu_SetState(work, NULL);
            break;
        case ITEM_MENU_ACTION_GIVE:
            work->result = BAG_RESULT_GIVE_ITEM;
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            ItemMenu_SetState(work, NULL);
            break;
        case ITEM_MENU_ACTION_CONFIRM:
            break;
        }
        done = TRUE;
    }
    if (done) {
        ItemMenuDisplay_ClearMessageWindow(work);
        AppTaskMenu_Free(work->taskMenu);
        work->taskMenu = NULL;
    }
}

// The item under the cursor was picked
static void ItemMenu_StateSelectItem(ItemMenuWork *work) {
    BagItem *slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));

    work->item = ITEM_NONE;
    if (slot != NULL) {
        work->item = slot->item;
    }
    if (work->mode == BAG_MODE_GIVE_ITEM) {
        if (GetItemParam(work->item, ITEM_PARAM_IMPORTANT, work->heapId) == 0 &&
            PML_ItemIsNotSpecialMonsball(work->item) == TRUE) {
            if (PML_ItemIsMail(work->item)) {
                work->result = BAG_RESULT_GIVE_MAIL;
            } else {
                work->result = BAG_RESULT_SELECT_ITEM;
            }
            ItemMenu_SetState(work, NULL);
            return;
        }
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_CantHeld, work->stringBuffer);
        ItemMenu_SetItemName(work, 0, work->item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_ShowMessageNow(work);
        ItemMenuDisplay_SetButtonsActive(work, FALSE);
        ItemMenuDisplay_SetBackButtonActive(work, FALSE);
        ItemMenu_SetState(work, ItemMenu_StateReturnToList);
    } else if (work->mode == BAG_MODE_SELECT_ITEM) {
        work->result = BAG_RESULT_BACK;
        ItemMenu_SetState(work, NULL);
    } else if (work->mode == BAG_MODE_SELL) {
        ItemMenu_SetState(work, ItemMenu_StateSell);
    } else {
        ItemMenu_OpenItemMenu(work);
        ItemMenuDisplay_SetItemMenuMessage(work, work->item);
        ItemMenuDisplay_ShowMessageNow(work);
        CellActor_SetAutoAnim(work->scrollBar, FALSE);
        ItemMenu_SetState(work, ItemMenu_StateItemMenu);
    }
}

// The list
static void ItemMenu_StateList(ItemMenuWork *work) {
    u32 keys;
    s32 pocket;

    if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
        return;
    }
    if (GFL_HIDIsTouchHeld() == FALSE) {
        work->touchHeld = FALSE;
    }
    GFL_BMN_Main(work->buttonManager);
    BlinkPaletteAnim_Main(work->paletteAnim);
    if (work->state != ItemMenu_StateList) {
        return;
    }
    if (ItemMenu_TouchScrollBar(work)) {
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        return;
    }
    if (work->touchHeld == TRUE) {
        return;
    }
    if (GCTX_HIDIsUsingTouch() == TRUE) {
        keys = GCTX_HIDGetPressedKeys();
        if (keys == 0) {
            return;
        }
        if (ItemMenu_GetItemCount(work) != 0) {
            if (!(keys & (PAD_BUTTON_B | PAD_BUTTON_START | PAD_BUTTON_X | PAD_BUTTON_Y))) {
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
                ItemMenuDisplay_DrawItemInfo(work);
                ItemMenu_SetKeyMode(work, TRUE);
                return;
            }
        } else {
            ItemMenu_SetKeyMode(work, TRUE);
            if (keys & (PAD_BUTTON_A | PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_KEY_UP | PAD_KEY_DOWN)) {
                return;
            }
        }
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        work->result = BAG_RESULT_BACK;
        work->item = ITEM_NONE;
        GCTX_HIDSetUsingTouch(FALSE);
        ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, NULL);
        return;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        if (work->mode == BAG_MODE_GIVE_ITEM) {
            return;
        }
        work->result = BAG_RESULT_CLOSE;
        work->item = ITEM_NONE;
        GCTX_HIDSetUsingTouch(FALSE);
        ItemMenu_PressButton(work, ITEM_MENU_BUTTON_CLOSE, NULL);
        return;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_Y) {
        if (ItemMenu_CanRegister(work) == TRUE) {
            if (ItemMenu_ToggleItemRegistration(work, work->cursorRow) == TRUE) {
                ItemMenu_UpdateList(work);
            } else {
                ItemMenu_TogglePocketRegistration(work);
            }
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                ItemMenuDisplay_DrawItemInfo(work);
                ItemMenu_SetKeyMode(work, TRUE);
            }
        }
        return;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_START) {
        if (work->pocket != BAG_POCKET_FREE_SPACE) {
            if (ItemMenu_GetItemCount(work) > 1) {
                ItemMenu_PressSortButton(work);
                ItemMenu_SetKeyMode(work, TRUE);
                ItemMenuDisplay_SetBackButtonActive(work, FALSE);
                work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
                ItemMenu_UpdateList(work);
                ItemMenu_SetState(work, ItemMenu_StateOpenSortMenu);
                return;
            }
        } else if (ItemMenu_CountFilterActions(work) > 2) {
            ItemMenu_PressSortButton(work);
            ItemMenu_SetKeyMode(work, TRUE);
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
            ItemMenu_UpdateList(work);
            ItemMenu_SetState(work, ItemMenu_StateOpenFilterMenu);
            return;
        }
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (ItemMenu_GetItemCount(work) > 0) {
            ItemMenu_SetState(work, ItemMenu_StateFlashCursor);
            return;
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_SELECT) {
        if (work->pocket == BAG_POCKET_FREE_SPACE) {
            return;
        }
        if (ItemMenu_GetItemCount(work) <= 1) {
            return;
        }
        MI_CpuFill8(work->items, 0, sizeof(work->items));
        BagSave_CopyPocket(work->bag, work->items, work->pocket, TRUE);
        CellActor_SetSequence(work->listCursor, ITEM_MENU_LIST_ANIM_MOVE_CURSOR);
        ItemMenuDisplay_SetMoveButtons(work, FALSE);
        work->movingItem = TRUE;
        ItemMenu_StartMoveItem(work);
        return;
    } else if (ItemMenu_MoveCursorByKeys(work)) {
        ItemMenuDisplay_UpdateScrollBar(work);
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        ItemMenu_UpdateList(work);
        return;
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        pocket = work->pocket;
        if (++work->pocket >= BAG_POCKET_NONE) {
            work->pocket = BAG_POCKET_ITEMS;
        }
        GCTX_HIDSetUsingTouch(FALSE);
        ItemMenu_PressPocketArrow(work, pocket, TRUE, ItemMenu_StatePocketArrowDone);
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        pocket = work->pocket;
        if (--work->pocket < 0) {
            work->pocket = BAG_POCKET_FREE_SPACE;
        }
        GCTX_HIDSetUsingTouch(FALSE);
        ItemMenu_PressPocketArrow(work, pocket, FALSE, ItemMenu_StatePocketArrowDone);
    }
}

// Whether to boot up the TM
static void ItemMenu_StateTMBootUp(ItemMenuWork *work) {
    if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
        if (AppTaskMenu_GetCursorPosition(work->taskMenu) == ITEM_MENU_CONFIRM_YES) {
            ItemMenuDisplay_ClearMessageWindow(work);
            work->result = BAG_RESULT_TEACH_TM;
            ItemMenu_SetState(work, NULL);
        } else {
            ItemMenuDisplay_ClearMessageWindow(work);
            GFL_BGSystemClearScript(3);
            CellActor_SetAutoAnim(work->scrollBar, TRUE);
            ItemMenuDisplay_SetButtonsActive(work, TRUE);
            if (GCTX_HIDIsUsingTouch() == TRUE) {
                ItemMenuDisplay_HideItemInfo(work);
                ItemMenu_SetKeyMode(work, FALSE);
            } else {
                ItemMenu_SetKeyMode(work, TRUE);
            }
            ItemMenu_ReturnToList(work);
        }
        ItemMenuDisplay_CloseMenu(work);
    }
}

static void ItemMenu_StateTMAskBootUp(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work)) {
        ItemMenuDisplay_OpenYesNoMenu(work);
        ItemMenu_SetState(work, ItemMenu_StateTMBootUp);
    }
}

// Asks whether to teach the TM's move
static void ItemMenu_StateTMShowMove(ItemMenuWork *work) {
    if (GFL_SoundPlayerIsActiveAny() != TRUE &&
        ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed())) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_ContainedTeachPokemon, work->stringBuffer);
        loadMoveNameToStringBuffer(work->wordSet, 0, PML_ItemGetTMMoveID(work->item));
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_ShowMessage(work, TRUE);
        ItemMenu_SetState(work, ItemMenu_StateTMAskBootUp);
    }
}

static void ItemMenu_StateTMBootUpSound(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work)) {
        GFL_SoundSEPlay(SEQ_SE_PC_LOGIN);
        ItemMenu_SetState(work, ItemMenu_StateTMShowMove);
    }
}

// Boots up a TM or HM
static void ItemMenu_StateUseTM(ItemMenuWork *work) {
    if (PML_ItemGetHMID(work->item) == ITEM_TM_HM_NONE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_BootedUpTm, work->expandBuf);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_BootedUpHm, work->expandBuf);
    }
    ItemMenuDisplay_ShowMessage(work, TRUE);
    ItemMenu_SetState(work, ItemMenu_StateTMBootUpSound);
}

// Waits for a message to be read, then goes back to the list
static void ItemMenu_StateReturnToList(ItemMenuWork *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
        GFL_BGSystemClearScript(3);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        work->listDirty = TRUE;
        ItemMenuDisplay_UpdateScrollBar(work);
        CellActor_SetAutoAnim(work->scrollBar, TRUE);
        ItemMenuDisplay_SetButtonsActive(work, TRUE);
        ItemMenu_ReturnToList(work);
    }
}

static void ItemMenu_StateWaitTossMessage(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work)) {
        ItemMenu_SetState(work, ItemMenu_StateReturnToList);
    }
}

// Whether to toss the items
static void ItemMenu_StateTossConfirm(ItemMenuWork *work) {
    u32 pos;

    if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
        pos = AppTaskMenu_GetCursorPosition(work->taskMenu);
        ItemMenuDisplay_CloseMenu(work);
        GFL_BGSystemClearScript(3);
        if (pos == ITEM_MENU_CONFIRM_YES) {
            GFL_SoundSEPlay(SEQ_SE_SYS_08);
            ItemMenu_SubItem(work, work->quantity);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_ThrewAway, work->stringBuffer);
            ItemMenu_SetItemText(work, 0, work->item, work->quantity > 1, FALSE);
            WordSetNumber(work->wordSet, 1, work->quantity, 3, 0, TRUE);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_ShowMessageNow(work);
            ItemMenu_SetState(work, ItemMenu_StateWaitTossMessage);
        } else {
            CellActor_SetAutoAnim(work->scrollBar, TRUE);
            ItemMenuDisplay_SetButtonsActive(work, TRUE);
            ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
            ItemMenu_ReturnToList(work);
        }
    }
}

static void ItemMenu_StateTossAsk(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work)) {
        ItemMenuDisplay_OpenYesNoMenu(work);
        ItemMenu_SetState(work, ItemMenu_StateTossConfirm);
    }
}

// Tossing an item: asks how many
static void ItemMenu_StateToss(ItemMenuWork *work) {
    work->quantity = 1;
    ItemMenu_ShowQuantity(work, ITEM_MENU_QUANTITY_TOSS);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_ThrowAwayHowMany, work->stringBuffer);
    ItemMenu_SetItemText(work, 0, work->item, TRUE, FALSE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_ShowMessageNow(work);
    ItemMenu_SetState(work, ItemMenu_StateTossQuantity);
}

// The number of items to toss
static void ItemMenu_StateTossQuantity(ItemMenuWork *work) {
    s32 result;

    if (ItemMenuDisplay_IsMessageDone(work) && ItemMenu_UpdateQuantity(work) != TRUE) {
        result = ItemMenu_GetQuantityButton();
        if (result == TOUCH_RECT_NONE) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                result = ITEM_MENU_QUANTITY_CONFIRM;
                GCTX_HIDSetUsingTouch(FALSE);
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                GCTX_HIDSetUsingTouch(FALSE);
                result = ITEM_MENU_QUANTITY_CANCEL;
            }
        }
        if (result == ITEM_MENU_QUANTITY_CONFIRM) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ItemMenu_HideQuantity(work);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_OkThrowAway, work->stringBuffer);
            ItemMenu_SetItemText(work, 0, work->item, work->quantity > 1, FALSE);
            WordSetNumber(work->wordSet, 1, work->quantity, 3, 0, TRUE);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_ShowMessageNow(work);
            ItemMenu_SetState(work, ItemMenu_StateTossAsk);
        } else if (result == ITEM_MENU_QUANTITY_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, ItemMenu_StateTossCancel);
        }
    }
}

// Selling an item
static void ItemMenu_StateSell(ItemMenuWork *work) {
    s32 price;
    u32 important;

    CellActor_SetAutoAnim(work->scrollBar, FALSE);
    price = GetItemParam(work->item, ITEM_PARAM_PRICE, work->heapId);
    important = GetItemParam(work->item, ITEM_PARAM_IMPORTANT, work->heapId);
    if (price == 0 || important != 0) {
        ItemMenuDisplay_SetButtonsActive(work, FALSE);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_OhNoCantBuy, work->stringBuffer);
        ItemMenu_SetItemName(work, 0, work->item);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        ItemMenuDisplay_ShowMessageNow(work);
        ItemMenuDisplay_SetBackButtonActive(work, FALSE);
        ItemMenu_SetState(work, ItemMenu_StateSellWaitMessage);
        return;
    }
    work->quantity = 1;
    ItemMenuDisplay_ShowMoney(work);
    ItemMenuDisplay_SetButtonsActive(work, FALSE);
    if (ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work))->count == 1) {
        ItemMenu_SetState(work, ItemMenu_StateSellAsk);
        return;
    }
    ItemMenu_ShowQuantity(work, ITEM_MENU_QUANTITY_SELL);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_HowManyWillSell, work->stringBuffer);
    ItemMenu_SetItemName(work, 0, work->item);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_ShowMessageNow(work);
    ItemMenu_SetState(work, ItemMenu_StateSellQuantity);
}

// The number of items to sell
static void ItemMenu_StateSellQuantity(ItemMenuWork *work) {
    s32 result;

    if (ItemMenuDisplay_IsMessageDone(work) && ItemMenu_UpdateQuantity(work) != TRUE) {
        result = ItemMenu_GetQuantityButton();
        if (result == TOUCH_RECT_NONE) {
            if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                result = ITEM_MENU_QUANTITY_CONFIRM;
                GCTX_HIDSetUsingTouch(FALSE);
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
                GCTX_HIDSetUsingTouch(FALSE);
                result = ITEM_MENU_QUANTITY_CANCEL;
            }
        }
        if (result == ITEM_MENU_QUANTITY_CONFIRM) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            ItemMenu_HideQuantity(work);
            ItemMenu_SetState(work, ItemMenu_StateSellAsk);
        } else if (result == ITEM_MENU_QUANTITY_CANCEL) {
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
            ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, ItemMenu_StateSellCancel);
        }
    }
}

// Asks whether to sell the items for their price
static void ItemMenu_StateSellAsk(ItemMenuWork *work) {
    s32 price;

    ItemMenuDisplay_OpenYesNoMenu(work);
    price = ItemMenu_GetSellPrice(work->item, work->quantity, work->heapId);
    GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_CanPayWouldOk, work->stringBuffer);
    WordSetNumber(work->wordSet, 0, price, 7, 0, TRUE);
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_ShowMessageNow(work);
    ItemMenu_SetState(work, ItemMenu_StateSellConfirm);
}

// Whether to sell the items
static void ItemMenu_StateSellConfirm(ItemMenuWork *work) {
    u32 pos;
    s32 price;

    if (ItemMenuDisplay_IsMessageDone(work) && AppTaskMenu_IsFlashFinished(work->taskMenu)) {
        pos = AppTaskMenu_GetCursorPosition(work->taskMenu);
        ItemMenuDisplay_CloseMenu(work);
        switch (pos) {
        case ITEM_MENU_CONFIRM_YES:
            price = ItemMenu_GetSellPrice(work->item, work->quantity, work->heapId);
            ItemMenu_SubItem(work, work->quantity);
            addCashToTotal(getTrainerCardDataBlkAddress(work->gameData), price);
            GFL_SoundSEPlay(SEQ_SE_SYS_22);
            ItemMenuDisplay_DrawMoney(work);
            GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_TurnedOverReceived, work->stringBuffer);
            ItemMenu_SetItemText(work, 0, work->item, work->quantity > 1, FALSE);
            WordSetNumber(work->wordSet, 1, price, 7, 0, TRUE);
            GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
            ItemMenuDisplay_ShowMessageNow(work);
            ItemMenu_SetState(work, ItemMenu_StateSellWaitMessage);
            break;
        case ITEM_MENU_CONFIRM_COUNT:
            ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
            ItemMenu_SetState(work, ItemMenu_StateSellEnd);
            break;
        }
    }
}

static void ItemMenu_StateSellWaitMessage(ItemMenuWork *work) {
    if (ItemMenuDisplay_IsMessageDone(work)) {
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            ItemMenu_SetKeyMode(work, TRUE);
            ItemMenu_SetState(work, ItemMenu_StateSellEnd);
        } else if (GFL_HIDIsTouchPressed()) {
            ItemMenu_SetKeyMode(work, FALSE);
            ItemMenu_SetState(work, ItemMenu_StateSellEnd);
        }
    }
}

// Goes back to the list after selling
static void ItemMenu_StateSellEnd(ItemMenuWork *work) {
    GFL_BGSystemClearScript(3);
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    ItemMenu_UpdateList(work);
    work->listDirty = TRUE;
    ItemMenuDisplay_UpdateScrollBar(work);
    ItemMenuDisplay_HideMoney(work);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    ItemMenuDisplay_SetButtonsActive(work, TRUE);
    ItemMenu_ReturnToList(work);
}

// Takes a count of the item under the cursor out of the bag
static void ItemMenu_SubItem(ItemMenuWork *work, u32 count) {
    // The slot isn't used, but the original looks it up
    BagItem *slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));
    BOOL inFreeSpace = BagSave_IsItemInFreeSpace(work->bag, work->item);

    BagSave_SubItem(work->bag, work->item, count, work->heapId);
    if (BagSave_GetItemCountByID(work->bag, work->item, work->heapId) == 0) {
        if (inFreeSpace == TRUE) {
            BagItemList_Remove(&work->itemList, ItemMenu_GetCursorIndex(work), FALSE);
        }
        ItemMenu_FixCursorAfterRemove(work);
    }
}

// Moves the cursor up after the list got shorter
static void ItemMenu_FixCursorAfterRemove(ItemMenuWork *work) {
    s32 pos = ItemMenu_GetCursorIndex(work);
    s32 count = ItemMenu_GetItemCount(work) + 1;
    BOOL atEnd = FALSE;
    BOOL atScrollEnd = FALSE;
    s32 scroll;
    s32 next;

    if (count == pos + 1) {
        atEnd = TRUE;
    }
    scroll = work->scroll;
    if (scroll == count - (ITEM_MENU_LIST_ROWS + 1)) {
        atScrollEnd = TRUE;
    }
    if (count < ITEM_MENU_LIST_ROWS + 1) {
        if (atEnd == TRUE) {
            next = work->cursorRow - 1;
            if (next <= 0) {
                next = 0;
            }
            work->cursorRow = next;
        }
    } else if (atScrollEnd) {
        if (atEnd == FALSE) {
            work->cursorRow++;
            next = work->scroll - 1;
            if (next < -1) {
                next = -1;
            }
            work->scroll = next;
        } else {
            next = scroll - 1;
            if (next < -1) {
                next = -1;
            }
            work->scroll = next;
        }
    }
}

// Shows the quantity
static void ItemMenu_ShowQuantity(ItemMenuWork *work, u32 mode) {
    work->quantityMode = mode;
    ItemMenuDisplay_DrawQuantityFrame(work);
    ItemMenuDisplay_DrawQuantity(work, work->quantity);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_QUANTITY_UP], TRUE);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_QUANTITY_DOWN], TRUE);
}

static void ItemMenu_HideQuantity(ItemMenuWork *work) {
    GFL_BGSystemClearScript(3);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_QUANTITY_UP], FALSE);
    CellActor_SetVisible(work->buttons[ITEM_MENU_BUTTON_QUANTITY_DOWN], FALSE);
}

// Changes the quantity with the keys or the arrows. Returns whether it was changed
static BOOL ItemMenu_UpdateQuantity(ItemMenuWork *work) {
    s32 old = work->quantity;
    BOOL changed = FALSE;
    BagItem *slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));
    // The right edge of the arrows, the screen's, doesn't fit in a u8
    TouchRect rects[] = {
        { 92, 116, 234, 0 },
        { 116, 140, 234, 0 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };
    s32 hit = GFL_HIDGetTouchHeldRect(rects);
    u32 down;

    if (hit != TOUCH_RECT_NONE) {
        work->quantityRepeat++;
        changed = TRUE;
    } else {
        work->quantityRepeat = 0;
    }
    if (work->quantityRepeat == 1 || work->quantityRepeat > 30) {
        switch (hit) {
        case ITEM_MENU_QUANTITY_ARROW_UP:
            if (work->quantityRepeat > 120) {
                work->quantity += 10;
            } else {
                work->quantity += 1;
            }
            down = FALSE;
            break;
        case ITEM_MENU_QUANTITY_ARROW_DOWN:
            if (work->quantityRepeat > 120) {
                work->quantity -= 10;
            } else {
                work->quantity -= 1;
            }
            down = TRUE;
            break;
        }
    }
    if (hit == TOUCH_RECT_NONE) {
        if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            work->quantity += 1;
            down = FALSE;
            changed = TRUE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            work->quantity -= 1;
            down = TRUE;
            changed = TRUE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
            work->quantity += 10;
            down = FALSE;
            changed = TRUE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
            work->quantity -= 10;
            down = TRUE;
            changed = TRUE;
        }
    }
    if (slot->count < work->quantity) {
        work->quantity = 1;
    } else if (work->quantity < 1) {
        work->quantity = slot->count;
    }
    if (work->quantity != old) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        if (down == FALSE) {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_QUANTITY_UP],
                                  ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_UP_PRESS);
        } else {
            CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_QUANTITY_DOWN],
                                  ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_DOWN_PRESS);
        }
        ItemMenuDisplay_DrawQuantity(work, work->quantity);
    }
    return changed;
}

// Moves the item under the cursor to the Free Space, or back to its pocket
static void ItemMenu_StateMoveFreeSpace(ItemMenuWork *work) {
    BOOL inFreeSpace = BagSave_IsItemInFreeSpace(work->bag, work->item);
    u32 pocket = BagSave_GetExistingItemPocket(work->bag, work->item);
    BOOL plural = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work))->count == 1 ? FALSE : TRUE;

    if (inFreeSpace == FALSE) {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Moved, work->stringBuffer);
        ItemMenu_SetItemText(work, 1, work->item, plural, FALSE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_FREE_SPACE);
        BagItemList_Add(&work->itemList, work->item, pocket);
    } else {
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_Returned, work->stringBuffer);
        ItemMenu_SetItemText(work, 1, work->item, plural, FALSE);
        ItemMenu_SetPocketName(work, 0, pocket);
        BagItemList_Remove(&work->itemList, ItemMenu_GetCursorIndex(work), TRUE);
    }
    GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
    ItemMenuDisplay_ShowMessage(work, FALSE);
    GFL_SoundSEPlay(SEQ_SE_SYS_36);
    ItemMenuDisplay_SetBackButtonActive(work, FALSE);
    ItemMenu_FixCursorAfterRemove(work);
    ItemMenu_SetState(work, ItemMenu_StateFreeSpaceWaitMessage);
}

static void ItemMenu_StateFreeSpaceWaitMessage(ItemMenuWork *work) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        ItemMenu_SetKeyMode(work, TRUE);
    } else if (GFL_HIDIsTouchPressed()) {
        ItemMenu_SetKeyMode(work, FALSE);
    } else {
        return;
    }
    GFL_BGSystemClearScript(3);
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    ItemMenu_UpdateList(work);
    work->listDirty = TRUE;
    ItemMenuDisplay_UpdateScrollBar(work);
    ItemMenuDisplay_ClearMessageWindow(work);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    ItemMenuDisplay_SetButtonsActive(work, TRUE);
    ItemMenuDisplay_SetBackButtonActive(work, TRUE);
    ItemMenu_ReturnToList(work);
}

static s32 ItemMenu_CompareSortKey(void *a, void *b) {
    ItemMenuSortEntry *entryA = a;
    ItemMenuSortEntry *entryB = b;

    if (entryA->key == entryB->key) {
        return 0;
    }
    if (entryA->key > entryB->key) {
        return 1;
    }
    return -1;
}

// Sorts the pocket by the items' kinds
static void ItemMenu_SortByType(ItemMenuWork *work) {
    void *data;
    ItemMenuSortEntry *sort;
    s32 count;
    ArcTool *arc;
    BagItem *item;
    s32 i = 0;
    BagItem *items;

    sort = GFL_HeapAllocate(work->heapId, sizeof(ItemMenuSortEntry) * NELEMS(work->items), FALSE, "itemmenu.c", 3088);
    items = GFL_HeapAllocate(work->heapId, sizeof(BagItem) * NELEMS(work->items), FALSE, "itemmenu.c", 3089);
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, TRUE);
    count = BagSave_GetPocketItemCountCore(work->bag, work->pocket, TRUE);
    arc = PML_ItemArcHandleCreate(work->heapId);
    for (; i < count; i++) {
        item = &items[i];
        data = PML_ItemArcHandleReadFile(arc, item->item, work->heapId);
        sort[i].key = (PML_ItemGetParam(data, ITEM_PARAM_KIND) << 28) +
                      (PML_ItemGetParam(data, ITEM_PARAM_SORT_INDEX) << 16) + item->item;
        sort[i].item.item = item->item;
        sort[i].item.count = item->count;
        GFL_HeapFree(data);
    }
    GFL_ArcToolFree(arc);
    MATH_QSort(sort, count, sizeof(ItemMenuSortEntry), ItemMenu_CompareSortKey, NULL);
    for (i = 0; i < count; i++) {
        items[i] = sort[i].item;
    }
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, FALSE);
    GFL_HeapFree(items);
    GFL_HeapFree(sort);
}

// Each item's place in alphabetical order
// clang-format off
static const u16 sItemNameOrder[ITEM_LAST + 1] = {
    0, 263, 466, 184, 329, 400, 288, 117, 287, 381, 460, 255, 344, 134, 198, 353,
    55, 334, 7, 46, 211, 12, 308, 171, 266, 208, 449, 169, 388, 268, 167, 426,
    234, 279, 141, 142, 199, 387, 146, 265, 140, 264, 230, 18, 399, 207, 349, 216,
    48, 47, 360, 343, 516, 342, 299, 195, 114, 488, 492, 504, 484, 500, 496, 330,
    163, 33, 511, 369, 27, 477, 413, 414, 373, 36, 513, 186, 450, 267, 145, 382,
    448, 281, 158, 458, 473, 232, 461, 21, 313, 23, 439, 441, 292, 201, 206, 193,
    79, 438, 178, 394, 63, 204, 120, 297, 10, 421, 359, 412, 135, 110, 303, 296,
    190, 0, 0, 0, 121, 415, 45, 58, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 452, 3, 254, 187, 154, 397, 456, 214, 243, 383,
    40, 38, 41, 42, 39, 54, 56, 315, 361, 11, 235, 301, 317, 251, 420, 156,
    481, 261, 4, 209, 364, 37, 286, 476, 320, 333, 226, 352, 205, 188, 454, 73,
    262, 356, 290, 431, 305, 474, 133, 17, 294, 310, 471, 389, 510, 62, 225, 416,
    67, 312, 455, 53, 224, 196, 69, 14, 57, 238, 173, 401, 318, 8, 229, 440,
    143, 276, 78, 221, 396, 43, 478, 257, 151, 354, 428, 272, 59, 227, 418, 6,
    64, 429, 112, 111, 424, 147, 165, 249, 402, 273, 233, 126, 240, 427, 197, 278,
    28, 26, 260, 285, 408, 327, 289, 430, 465, 52, 124, 417, 468, 410, 403, 231,
    250, 274, 457, 443, 372, 35, 321, 185, 512, 480, 282, 482, 149, 241, 239, 339,
    463, 160, 355, 166, 517, 275, 217, 228, 113, 29, 213, 425, 202, 80, 189, 60,
    444, 338, 337, 340, 336, 335, 341, 409, 24, 61, 161, 432, 515, 269, 212, 159,
    464, 136, 422, 277, 215, 445, 433, 123, 128, 218, 295, 392, 170, 475, 395, 248,
    351, 348, 138, 258, 132, 365, 362, 363, 557, 532, 570, 526, 577, 609, 555, 524,
    612, 556, 598, 602, 559, 522, 558, 561, 567, 572, 603, 583, 551, 593, 591, 606,
    605, 535, 576, 529, 568, 586, 523, 531, 573, 590, 544, 589, 584, 542, 581, 519,
    608, 540, 543, 574, 521, 604, 562, 582, 536, 563, 520, 549, 538, 541, 585, 547,
    527, 588, 560, 571, 616, 518, 537, 539, 587, 564, 575, 552, 578, 545, 594, 613,
    607, 554, 601, 596, 569, 525, 550, 579, 618, 533, 617, 566, 534, 553, 600, 565,
    611, 597, 546, 610, 528, 548, 599, 595, 614, 530, 0, 0, 150, 245, 398, 331,
    326, 223, 405, 152, 404, 304, 483, 298, 172, 368, 462, 470, 68, 300, 177, 451,
    435, 325, 20, 447, 293, 252, 271, 13, 437, 72, 259, 306, 74, 75, 76, 446,
    407, 469, 179, 406, 9, 467, 19, 122, 32, 423, 65, 49, 16, 436, 371, 246,
    309, 256, 419, 358, 284, 366, 31, 514, 191, 324, 479, 30, 153, 236, 253, 203,
    247, 168, 280, 434, 307, 319, 174, 459, 357, 83, 84, 85, 86, 87, 88, 89,
    90, 91, 92, 93, 94, 95, 96, 97, 98, 99, 100, 101, 102, 103, 104, 105,
    106, 107, 108, 109, 222, 244, 370, 34, 144, 346, 148, 162, 393, 5, 367, 390,
    25, 2, 51, 137, 157, 472, 139, 183, 210, 155, 328, 192, 164, 350, 44, 391,
    176, 125, 81, 442, 291, 200, 283, 385, 175, 66, 453, 345, 77, 323, 237, 311,
    129, 332, 347, 127, 15, 22, 314, 71, 375, 378, 377, 380, 374, 379, 376, 50,
    115, 505, 501, 497, 493, 489, 485, 506, 502, 498, 494, 490, 486, 507, 503, 499,
    495, 491, 487, 1, 219, 220, 384, 116, 242, 82, 615, 580, 592, 508, 0, 180,
    181, 182, 509, 270, 118, 119, 316, 302, 411, 322, 194, 70, 130, 131, 386,
};

// clang-format on

// Sorts the pocket by the items' names
static void ItemMenu_SortByName(ItemMenuWork *work) {
    ItemMenuSortEntry *sort;
    BagItem *items;
    BagItem *item;
    s32 count;
    s32 i = 0;

    sort = GFL_HeapAllocate(work->heapId, sizeof(ItemMenuSortEntry) * NELEMS(work->items), FALSE, "itemmenu.c", 3141);
    items = GFL_HeapAllocate(work->heapId, sizeof(BagItem) * NELEMS(work->items), FALSE, "itemmenu.c", 3142);
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, TRUE);
    count = BagSave_GetPocketItemCountCore(work->bag, work->pocket, TRUE);
    for (; i < count; i++) {
        item = &items[i];
        sort[i].key = (sItemNameOrder[item->item] << 16) + item->item;
        sort[i].item.item = item->item;
        sort[i].item.count = item->count;
    }
    MATH_QSort(sort, count, sizeof(ItemMenuSortEntry), ItemMenu_CompareSortKey, NULL);
    for (i = 0; i < count; i++) {
        items[i] = sort[i].item;
    }
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, FALSE);
    GFL_HeapFree(items);
    GFL_HeapFree(sort);
}

// Sorts the TMs and HMs by their numbers
static void ItemMenu_SortByNumber(ItemMenuWork *work) {
    if (work->pocket == BAG_POCKET_TMS_HMS) {
        ItemMenuSortEntry *sort;
        s32 count;
        BagItem *item;
        s32 i = 0;
        BagItem *items;

        sort =
            GFL_HeapAllocate(work->heapId, sizeof(ItemMenuSortEntry) * NELEMS(work->items), FALSE, "itemmenu.c", 3194);
        items = GFL_HeapAllocate(work->heapId, sizeof(BagItem) * NELEMS(work->items), FALSE, "itemmenu.c", 3195);
        BagSave_CopyPocketRaw(work->bag, items, work->pocket, TRUE);
        count = BagSave_GetPocketItemCountCore(work->bag, work->pocket, TRUE);
        for (; i < count; i++) {
            item = &items[i];
            sort[i].key = PML_ItemGetTMBitMask(item->item);
            sort[i].item.item = item->item;
            sort[i].item.count = item->count;
        }
        MATH_QSort(sort, count, sizeof(ItemMenuSortEntry), ItemMenu_CompareSortKey, NULL);
        for (i = 0; i < count; i++) {
            items[i] = sort[i].item;
        }
        BagSave_CopyPocketRaw(work->bag, items, work->pocket, FALSE);
        GFL_HeapFree(items);
        GFL_HeapFree(sort);
    }
}

// Sorts the pocket by the items' held counts, most held first or last
static void ItemMenu_SortByCount(ItemMenuWork *work, BOOL mostHeldFirst) {
    BagItem *item;
    s32 count;
    ItemMenuSortEntry *sort;
    BagItem *items;
    ArcTool *arc;
    void *data;
    u32 heldCount;
    s32 i = 0;

    sort = GFL_HeapAllocate(work->heapId, sizeof(ItemMenuSortEntry) * NELEMS(work->items), FALSE, "itemmenu.c", 3241);
    items = GFL_HeapAllocate(work->heapId, sizeof(BagItem) * NELEMS(work->items), FALSE, "itemmenu.c", 3242);
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, TRUE);
    count = BagSave_GetPocketItemCountCore(work->bag, work->pocket, TRUE);
    arc = PML_ItemArcHandleCreate(work->heapId);
    for (; i < count; i++) {
        item = &items[i];
        data = PML_ItemArcHandleReadFile(arc, item->item, work->heapId);
        heldCount = BagSave_GetExistingItemCount(work->bag, item->item);
        if (mostHeldFirst == TRUE) {
            sort[i].key = ((u64)(999 - heldCount) << 40) + (PML_ItemGetParam(data, ITEM_PARAM_KIND) << 28) +
                          (PML_ItemGetParam(data, ITEM_PARAM_SORT_INDEX) << 16) + item->item;
        } else {
            sort[i].key = ((u64)heldCount << 40) + (PML_ItemGetParam(data, ITEM_PARAM_KIND) << 28) +
                          (PML_ItemGetParam(data, ITEM_PARAM_SORT_INDEX) << 16) + item->item;
        }
        sort[i].item = *item;
        GFL_HeapFree(data);
    }
    GFL_ArcToolFree(arc);
    MATH_QSort(sort, count, sizeof(ItemMenuSortEntry), ItemMenu_CompareSortKey, NULL);
    for (i = 0; i < count; i++) {
        items[i] = sort[i].item;
    }
    BagSave_CopyPocketRaw(work->bag, items, work->pocket, FALSE);
    GFL_HeapFree(items);
    GFL_HeapFree(sort);
}

static void ItemMenu_PressSortButton(ItemMenuWork *work) {
    GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    if (work->pocket != BAG_POCKET_FREE_SPACE) {
        CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_PRESS);
    } else {
        CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_PRESS);
    }
}

// Sorts the pocket
static void ItemMenu_Sort(ItemMenuWork *work, u32 sortType) {
    work->sortType = sortType;
    switch (sortType) {
    case ITEM_MENU_SORT_TYPE:
        ItemMenu_SortByType(work);
        break;
    case ITEM_MENU_SORT_NUMBER:
        ItemMenu_SortByNumber(work);
        break;
    case ITEM_MENU_SORT_NAME:
        ItemMenu_SortByName(work);
        break;
    case ITEM_MENU_SORT_MOST_HELD:
        ItemMenu_SortByCount(work, TRUE);
        break;
    case ITEM_MENU_SORT_FEWEST_HELD:
        ItemMenu_SortByCount(work, FALSE);
        break;
    }
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
}

// Changes the Free Space's filter
static void ItemMenu_ChangeFreeSpaceFilter(ItemMenuWork *work, u32 filter) {
    if (work->freeSpaceFilter != filter) {
        ItemMenu_SetFreeSpaceFilter(work, filter);
        work->cursorRow = 0;
        work->scroll = -1;
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        work->listDirty = TRUE;
        ItemMenuDisplay_UpdateScrollBar(work);
    }
}

static void ItemMenu_SetFreeSpaceFilter(ItemMenuWork *work, u32 filter) {
    work->freeSpaceFilter = filter;
    BagItemList_SetFilter(&work->itemList, filter);
}

static void ItemMenu_ResetFreeSpaceFilter(ItemMenuWork *work) {
    if (work->pocket == BAG_POCKET_FREE_SPACE) {
        ItemMenu_SetFreeSpaceFilter(work, BAG_ITEM_FILTER_ALL);
    }
    ItemMenuDisplay_UpdateSortButton(work);
}

// Shows the list's cursor for the keys, or hides it for the touch screen
static void ItemMenu_SetKeyMode(ItemMenuWork *work, BOOL keys) {
    if (work->movingItem == TRUE) {
        keys = TRUE;
    }
    if (keys) {
        GCTX_HIDSetUsingTouch(FALSE);
    } else {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    if (ItemMenu_GetItemCount(work) == 0) {
        keys = FALSE;
    }
    if (keys == FALSE) {
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_OFF);
    } else {
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_ON);
        BlinkPaletteAnim_InitAnim(work->paletteAnim);
    }
    ItemMenuDisplay_ShowTMIcons(work, keys);
}

// Whether the bag's mode lets items be registered
BOOL ItemMenu_CanRegister(ItemMenuWork *work) {
    if (work->mode == BAG_MODE_NORMAL || work->mode == BAG_MODE_UNION_ROOM || work->mode == BAG_MODE_COLOSSEUM) {
        return TRUE;
    }
    return FALSE;
}

// Registers the item on a row for the Y button, or unregisters it
static BOOL ItemMenu_ToggleItemRegistration(ItemMenuWork *work, s32 row) {
    BagItem *slot;
    u32 shortcut;

    row += work->scroll + 1;
    if (ItemMenu_GetItemCount(work) <= row) {
        return FALSE;
    }
    slot = ItemMenu_GetSlot(work, row);
    shortcut = ShortcutUtil_GetItemShortcut(slot->item);
    if (shortcut == SHORTCUT_NONE) {
        return FALSE;
    }
    if (ItemMenu_IsItemRegistered(work, slot->item) == TRUE) {
        GameData_SetKeyItemRegistration(work->gameData, shortcut, FALSE);
    } else {
        GameData_SetKeyItemRegistration(work->gameData, shortcut, TRUE);
    }
    GFL_SoundSEPlay(SEQ_SE_SYS_07);
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    return TRUE;
}

static u32 ItemMenu_GetPocketShortcut(s32 pocket) {
    return ItemMenuDisplay_GetPocketShortcut(pocket);
}

// Registers the pocket for the Y button, or unregisters it
static void ItemMenu_TogglePocketRegistration(ItemMenuWork *work) {
    u32 shortcut = ItemMenu_GetPocketShortcut(work->pocket);

    GameData_SetKeyItemRegistration(work->gameData, shortcut,
                                    GameData_IsShortcutRegistered(work->gameData, shortcut) ^ TRUE);
    GFL_SoundSEPlay(SEQ_SE_SYS_07);
    ItemMenu_UpdatePocketRegistration(work);
}

// Shows whether the pocket is registered
static void ItemMenu_UpdatePocketRegistration(ItemMenuWork *work) {
    if (work->movingItem != TRUE) {
        CellActor_SetSequence(work->buttons[ITEM_MENU_BUTTON_REGISTER],
                              GameData_IsShortcutRegistered(work->gameData, ItemMenu_GetPocketShortcut(work->pocket)) +
                                  ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF);
    }
}

// What the item menu's first action is: use, ride or read
static void ItemMenu_SetUseAction(ItemMenuWork *work, ItemData *data, BagItem *slot, u8 *actions) {
    if (PML_ItemGetParam(data, ITEM_PARAM_FIELD_FUNCTION)) {
        if (PML_ItemIsMail(slot->item) == TRUE) {
            actions[0] = ITEM_MENU_ACTION_READ_MAIL;
        } else if (slot->item == ITEM_BICYCLE && work->isCycling == TRUE) {
            actions[0] = ITEM_MENU_ACTION_DISMOUNT;
        } else {
            actions[0] = ITEM_MENU_ACTION_USE;
        }
    }
    if (slot->item == ITEM_LIGHT_STONE || slot->item == ITEM_DARK_STONE) {
        actions[0] = ITEM_MENU_ACTION_USE;
    }
}

// The actions of the item menu for the item under the cursor
static void ItemMenu_GetItemActions(ItemMenuWork *work, u8 *actions) {
    BagItem *slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));
    void *data;
    u8 fieldPocket;

    if (slot != NULL && slot->item != ITEM_NONE) {
        data = PML_ItemReadDataFile(slot->item, ITEM_FILE_DATA, work->heapId);
        fieldPocket = PML_ItemGetParam(data, ITEM_PARAM_FIELD_POCKET);
        ItemMenu_SetUseAction(work, data, slot, actions);
        if (ItemMenu_CanUseInMode(work, fieldPocket) == FALSE && actions[0] != ITEM_MENU_ACTION_READ_MAIL) {
            actions[0] = ITEM_MENU_ACTION_NONE;
        }
        if (PML_ItemGetParam(data, ITEM_PARAM_IMPORTANT) == 0) {
            if (PML_ItemIsNotSpecialMonsball(slot->item) == TRUE) {
                actions[1] = ITEM_MENU_ACTION_GIVE;
            }
            if (fieldPocket != BAG_POCKET_TMS_HMS) {
                actions[2] = ITEM_MENU_ACTION_TOSS;
            }
        }
        if (PML_ItemGetParam(data, ITEM_PARAM_REGISTRABLE)) {
            if (ItemMenu_IsItemRegistered(work, slot->item) == TRUE) {
                actions[2] = ITEM_MENU_ACTION_UNREGISTER;
            } else {
                actions[2] = ITEM_MENU_ACTION_REGISTER;
            }
        }
        if (work->pocket != BAG_POCKET_FREE_SPACE) {
            actions[3] = ITEM_MENU_ACTION_MOVE_FREE_SPACE;
        } else {
            actions[3] = ITEM_MENU_ACTION_RETURN_POCKET;
        }
        actions[4] = ITEM_MENU_ACTION_CANCEL;
        GFL_HeapFree(data);
    }
}

// Opens the item menu
static void ItemMenu_OpenItemMenu(ItemMenuWork *work) {
    u32 messageIds[] = { BagMenu_Text_Use,       BagMenu_Text_Walk,       BagMenu_Text_Check,  BagMenu_Text_Trash,
                         BagMenu_Text_Register,  BagMenu_Text_Deselect,   BagMenu_Text_Give,   BagMenu_Text_Confirm,
                         BagMenu_Text_FreeSpace, BagMenu_Text_ReturnCase, BagMenu_Text_Cancel, BagMenu_Text_Empty_59,
                         BagMenu_Text_Use };
    u32 menuMessageIds[5];
    u8 actions[5] = { ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE,
                      ITEM_MENU_ACTION_NONE };
    s32 i;
    s32 count;

    ItemMenu_GetItemActions(work, actions);
    for (i = 0, count = 0; i < 5; i++) {
        if (actions[i] != ITEM_MENU_ACTION_NONE) {
            work->itemMenuActions[count] = actions[i];
            menuMessageIds[count] = messageIds[actions[i]];
            count++;
        }
    }
    if (ItemMenu_IsDowsingOn(work)) {
        for (i = 0; i < 5; i++) {
            if (work->itemMenuActions[i] == ITEM_MENU_ACTION_USE) {
                menuMessageIds[i] = BagMenu_Text_PutAway;
                break;
            }
        }
    }
    ItemMenuDisplay_OpenItemMenu(work, menuMessageIds, count);
}

// Whether the item under the cursor is the Dowsing MCHN while it is on
static BOOL ItemMenu_IsDowsingOn(ItemMenuWork *work) {
    BagItem *slot = ItemMenu_GetSlot(work, ItemMenu_GetCursorIndex(work));

    if (slot == NULL) {
        return FALSE;
    }
    if (slot->item == ITEM_NONE) {
        return FALSE;
    }
    if (slot->item == ITEM_DOWSING_MCHN) {
        return work->dowsingActive;
    }
    return FALSE;
}

BOOL ItemMenu_IsItemRegistered(ItemMenuWork *work, u32 item) {
    return GameData_IsShortcutRegistered(work->gameData, ShortcutUtil_GetItemShortcut(item));
}

// The buttons of the touch screen
static void ItemMenu_ButtonCallback(u32 button, u32 event, void *data) {
    ItemMenuWork *work = data;
    s32 newPocket = -1;
    s32 count = ItemMenu_GetItemCount(work);
    s32 pocket;
    s32 row;
    s32 from;

    if (event != BMN_EVENT_TOUCH) {
        return;
    }
    if (button < ITEM_MENU_TOUCH_POCKET_LEFT) {
        s32 pockets[] = {
            BAG_POCKET_MEDICINE,  BAG_POCKET_TMS_HMS,    BAG_POCKET_BERRIES,
            BAG_POCKET_KEY_ITEMS, BAG_POCKET_FREE_SPACE, BAG_POCKET_ITEMS,
        };

        if (work->pocket != pockets[button]) {
            newPocket = pockets[button];
            ItemMenu_SetKeyMode(work, FALSE);
        }
    } else if (button == ITEM_MENU_TOUCH_POCKET_LEFT) {
        ItemMenu_SetKeyMode(work, FALSE);
        pocket = work->pocket;
        if (--work->pocket < 0) {
            work->pocket = BAG_POCKET_FREE_SPACE;
        }
        ItemMenu_PressPocketArrow(work, pocket, FALSE, ItemMenu_StatePocketArrowDone);
        return;
    } else if (button == ITEM_MENU_TOUCH_POCKET_RIGHT) {
        ItemMenu_SetKeyMode(work, FALSE);
        pocket = work->pocket;
        if (++work->pocket >= BAG_POCKET_NONE) {
            work->pocket = BAG_POCKET_ITEMS;
        }
        ItemMenu_PressPocketArrow(work, pocket, TRUE, ItemMenu_StatePocketArrowDone);
        return;
    } else if (button == ITEM_MENU_TOUCH_SORT) {
        if (work->pocket != BAG_POCKET_FREE_SPACE) {
            if (ItemMenu_GetItemCount(work) > 1) {
                ItemMenu_PressSortButton(work);
                ItemMenu_SetKeyMode(work, FALSE);
                ItemMenuDisplay_SetBackButtonActive(work, FALSE);
                work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
                ItemMenu_UpdateList(work);
                ItemMenu_SetState(work, ItemMenu_StateOpenSortMenu);
                return;
            }
        } else if (ItemMenu_CountFilterActions(work) > 2) {
            ItemMenu_PressSortButton(work);
            ItemMenu_SetKeyMode(work, FALSE);
            ItemMenuDisplay_SetBackButtonActive(work, FALSE);
            work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
            ItemMenu_UpdateList(work);
            ItemMenu_SetState(work, ItemMenu_StateOpenFilterMenu);
            return;
        }
    } else if (button == ITEM_MENU_TOUCH_REGISTER) {
        if (ItemMenu_CanRegister(work) == TRUE) {
            ItemMenu_TogglePocketRegistration(work);
            ItemMenu_SetKeyMode(work, FALSE);
            work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
            ItemMenu_UpdateList(work);
        }
    } else if (button == ITEM_MENU_TOUCH_CLOSE) {
        if (work->mode != BAG_MODE_GIVE_ITEM) {
            work->result = BAG_RESULT_CLOSE;
            work->item = ITEM_NONE;
            ItemMenu_PressButton(work, ITEM_MENU_BUTTON_CLOSE, NULL);
            GCTX_HIDSetUsingTouch(TRUE);
        }
    } else if (button == ITEM_MENU_TOUCH_BACK) {
        work->result = BAG_RESULT_BACK;
        work->item = ITEM_NONE;
        ItemMenu_PressButton(work, ITEM_MENU_BUTTON_BACK, NULL);
        GCTX_HIDSetUsingTouch(TRUE);
    } else if (button >= ITEM_MENU_TOUCH_ROW && button < ITEM_MENU_TOUCH_REGISTER_ROW) {
        if (work->state != ItemMenu_StateList) {
            return;
        }
        row = work->cursorRow;
        from = ItemMenu_GetCursorIndex(work);
        if (ItemMenu_GetItemCount(work) == 0) {
            return;
        }
        if (work->cursorRow != button - ITEM_MENU_TOUCH_ROW) {
            work->cursorRow = button - ITEM_MENU_TOUCH_ROW;
            if (count <= ItemMenu_GetCursorIndex(work)) {
                work->cursorRow = row;
                return;
            }
        }
        ItemMenu_MoveItem(work, from, ItemMenu_GetCursorIndex(work));
        ItemMenu_SetKeyMode(work, FALSE);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
        ItemMenuDisplay_DrawItemInfo(work);
        ItemMenu_SetState(work, ItemMenu_StateFlashCursor);
        return;
    } else if (button >= ITEM_MENU_TOUCH_REGISTER_ROW) {
        if (ItemMenu_CanRegister(work) == TRUE &&
            ItemMenu_ToggleItemRegistration(work, button - ITEM_MENU_TOUCH_REGISTER_ROW) == TRUE) {
            ItemMenu_SetKeyMode(work, FALSE);
            ItemMenu_UpdateList(work);
        }
    }
    if (newPocket != -1) {
        pocket = work->pocket;
        work->pocket = newPocket;
        GFL_SoundSEPlay(SEQ_SE_SYS_99);
        ItemMenu_ChangePocket(work, pocket, work->pocket);
        ItemMenu_ResetFreeSpaceFilter(work);
        ItemMenu_SetKeyMode(work, FALSE);
        work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
        ItemMenu_UpdateList(work);
    }
}

static void ItemMenu_VBlank(TCB *tcb, void *data) {
    ItemMenuWork *work = data;

    if (work->tmInfoRequest == ITEM_MENU_TM_INFO_SHOW) {
        ItemMenuDisplay_ShowTMInfoBGs(work, TRUE);
        work->tmInfoRequest = ITEM_MENU_TM_INFO_NONE;
    } else if (work->tmInfoRequest == ITEM_MENU_TM_INFO_HIDE) {
        ItemMenuDisplay_ShowTMInfoBGs(work, FALSE);
        work->tmInfoRequest = ITEM_MENU_TM_INFO_NONE;
    }
    PaletteFade_Transfer(work->paletteFade);
    CellActorSystem_VBlank();
}

// Fades the bag in
static void ItemMenu_StateFadeIn(ItemMenuWork *work) {
    if (PrintQueue_IsEmpty(work->printQueue)) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        GFL_SoundSEPlay(SEQ_SE_SYS_90);
        ItemMenu_SetState(work, ItemMenu_StateWaitFadeIn);
    }
}

static void ItemMenu_StateWaitFadeIn(ItemMenuWork *work) {
    BOOL finished = GFL_WipeIsFinished();
    BOOL busy = ItemMenuDisplay_SlidePocketTabs(work);

    if (finished == TRUE && busy == FALSE) {
        CellActor_SetAutoAnim(work->scrollBar, TRUE);
        ItemMenu_ReturnToList(work);
    }
}

// The buttons of the touch screen: the pockets, the arrows, sorting, registering, the exits, then the list's rows and
// their registration marks
// clang-format off
static const TouchRect sButtonRects[] = {
    { 102, 143, 0, 39 },
    { 112, 155, 36, 71 },
    { 109, 143, 68, 107 },
    { 72, 108, 59, 109 },
    { 8, 75, 50, 95 },
    { 36, 101, 0, 50 },
    { 168, 191, 0, 23 },
    { 168, 191, 120, 143 },
    { 168, 191, 152, 175 },
    { 168, 191, 176, 191 },
    { 168, 191, 192, 215 },
    { 168, 191, 224, 247 },
    { 12, 35, 144, 223 },
    { 36, 59, 144, 223 },
    { 60, 83, 144, 223 },
    { 84, 107, 144, 223 },
    { 108, 131, 144, 223 },
    { 132, 155, 144, 223 },
    { 12, 35, 120, 143 },
    { 36, 59, 120, 143 },
    { 60, 83, 120, 143 },
    { 84, 107, 120, 143 },
    { 108, 131, 120, 143 },
    { 132, 155, 120, 143 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// clang-format on

static BOOL ItemMenuProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BagProcessData *bag = param;
    ItemMenuWork *work;
    u16 pocket;
    s16 row;
    s16 scroll;
    u16 count;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_BAG, 0x34000);
    work = GFL_ProcInitSubsystem(proc, sizeof(ItemMenuWork), HEAPID_BAG);
    MI_CpuFill8(work, 0, sizeof(ItemMenuWork));
    GCTX_HIDGetRepeat(&work->savedRepeatWait, &work->savedRepeatStart);
    work->heapId = HEAPID_BAG;
    work->buttonsActive = TRUE;
    work->gameData = bag->gameData;
    work->playerInfo = bag->playerInfo;
    work->trainerData = bag->trainerData;
    work->cursor = bag->cursor;
    work->bag = bag->bag;
    work->perms = &bag->perms;
    work->mode = bag->mode;
    work->isCycling = bag->isCycling;
    work->dowsingActive = bag->dowsingActive;
    work->freeSpaceFilter = bag->freeSpaceFilter;
    sortItemBlocks(work->bag);
    BagItemList_Init(&work->itemList, bag->bag, work->freeSpaceFilter, work->heapId);
    work->pocket = BagCursor_GetPocket(work->cursor);
    for (pocket = 0; pocket < BAG_POCKET_NONE; pocket++) {
        BagCursor_GetPocketPosition(work->cursor, pocket, &row, &scroll);
        count = BagItemList_CountShown(&work->itemList, pocket);
        while (TRUE) {
            if (row == 0 && scroll == 0) {
                break;
            }
            if (scroll + ITEM_MENU_LIST_ROWS - 1 >= count && scroll != 0) {
                scroll--;
            } else if (row + scroll >= count) {
                if (scroll != 0) {
                    scroll--;
                } else {
                    row--;
                }
            } else {
                break;
            }
        }
        if (pocket == work->pocket) {
            work->cursorRow = row;
            work->scroll = scroll - 1;
        }
        BagCursor_SetPocketPosition(work->cursor, pocket, row, scroll);
    }
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_BAG_MENU, work->heapId);
    work->stringBuffer = GFL_StringBufCreate(200, work->heapId);
    work->expandBuf = GFL_StringBufCreate(200, work->heapId);
    work->tempBuf = GFL_StringBufCreate(64, work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    work->printQueue = PrintQueue_Create(0x1000, work->heapId);
    work->keyCursor = KeyCursor_Create(15, TRUE, TRUE, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    ItemMenuDisplay_Init(work);
    ItemMenuDisplay_CreateWindows(work);
    ItemMenuDisplay_LoadListResource(work);
    ItemMenuDisplay_CreatePocketTabs(work);
    ItemMenu_RedrawList(work);
    ItemMenuDisplay_CreateListActors(work);
    work->buttonManager = GFL_BMN_Create(sButtonRects, ItemMenu_ButtonCallback, work, work->heapId);
    ItemMenu_CreatePaletteAnim(work);
    ItemMenu_CreatePaletteFade(work);
    work->vblankTask = GFL_VBlankTCBAdd(ItemMenu_VBlank, work, 0);
    work->tcbManager = GFL_TCBExManagerCreate(work->heapId, work->heapId, 1, 0);
    ItemMenuDisplay_CreatePocketWindows(work);
    work->taskMenuResource = AppTaskMenuResource_Create(3, 9, work->font, work->printQueue, work->heapId);
    GFL_NetSetIconScreen(TRUE, work->heapId);
    ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
    ItemMenuDisplay_ShowBGs();
    ItemMenu_SetState(work, ItemMenu_StateFadeIn);
    return TRUE;
}

static BOOL ItemMenuProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    ItemMenuWork *work = data;

    if (work->state == NULL) {
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, work->heapId);
        return TRUE;
    }
    work->drawnScroll = work->scroll;
    work->state(work);
    if (work->listDirty) {
        ItemMenuDisplay_UpdateListCursor(work);
        work->listDirty = FALSE;
    }
    if (work->iconsDirty) {
        ItemMenuDisplay_UpdateListRows(work);
        work->iconsDirty = FALSE;
    }
    ItemMenuDisplay_Update(work);
    ItemMenuDisplay_FlushWindows(work);
    GFL_TCBExManagerUpdate(work->tcbManager);
    return FALSE;
}

static BOOL ItemMenuProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BagProcessData *bag = param;
    ItemMenuWork *work = data;

    if (GFL_WipeIsFinished() != TRUE) {
        return FALSE;
    }
    if (PrintQueue_IsEmpty(work->printQueue) == FALSE) {
        return FALSE;
    }
    GFL_TCBRemove(work->vblankTask);
    BagItemList_Exit(&work->itemList);
    BagCursor_SetPocket(work->cursor, work->pocket);
    BagCursor_SetPocketPosition(work->cursor, work->pocket, work->cursorRow, work->scroll + 1);
    AppTaskMenuResource_Free(work->taskMenuResource);
    ItemMenuDisplay_Exit(work);
    ItemMenuDisplay_FreeBGChars(work);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_MessageDataFree(work->messageData);
    GFL_StringBufFree(work->stringBuffer);
    GFL_StringBufFree(work->expandBuf);
    GFL_StringBufFree(work->tempBuf);
    GFL_WordSetSystemFree(work->wordSet);
    ItemMenuDisplay_FreePocketWindows(work);
    if (work->messageWindow.window != NULL) {
        GFL_BGSystemFreeCharMemory(3, CHAR_POSITION(work->cursorImageChars), CHAR_SIZE(work->cursorImageChars));
        BmpWindow_Free(work->messageWindow.window);
    }
    GFL_BGSystemFreeFilledChar(3, 1, 0);
    GFL_FontFree(work->font);
    KeyCursor_Free(work->keyCursor);
    PrintQueue_Clear(work->printQueue);
    PrintQueue_Free(work->printQueue);
    ItemMenu_FreePaletteFade(work);
    ItemMenu_FreePaletteAnim(work);
    GFL_BMN_Delete(work->buttonManager);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
    bag->result = work->result;
    bag->item = work->item;
    ItemMenu_SaveFreeSpaceFilter(work->cursor, bag->mode, bag->result, work->freeSpaceFilter);
    setKeypressFramecounts(work->savedRepeatWait, work->savedRepeatStart);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_BAG);
    return TRUE;
}

static void ItemMenu_ReturnToList(ItemMenuWork *work) {
    ItemMenu_SetState(work, ItemMenu_StateList);
    setKeypressFramecounts(3, 6);
}

static void ItemMenu_StartMoveItem(ItemMenuWork *work) {
    ItemMenu_SetState(work, ItemMenu_StateMoveItem);
    setKeypressFramecounts(3, 6);
}

static void ItemMenu_CreatePaletteAnim(ItemMenuWork *work) {
    ArcTool *arc;

    work->paletteAnim = BlinkPaletteAnim_Create(16, 16, BLINK_PALETTE_ANIM_OBJ_MAIN, work->heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_ITEMMENU, work->heapId);
    BlinkPaletteAnim_SetPaletteBufferArcTool(work->paletteAnim, arc, 21, 16, 32);
    GFL_ArcToolFree(arc);
}

static void ItemMenu_FreePaletteAnim(ItemMenuWork *work) {
    BlinkPaletteAnim_Free(work->paletteAnim);
}

// Flashes the cursor on the picked item, then opens the item's menu
static void ItemMenu_StateFlashCursor(ItemMenuWork *work) {
    switch (work->buttonAnim) {
    case ITEM_MENU_FLASH_OFF_FIRST:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        // fallthrough
    case ITEM_MENU_FLASH_OFF_SECOND:
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_OFF);
        work->buttonAnim++;
        break;
    case ITEM_MENU_FLASH_WAIT_FIRST:
    case ITEM_MENU_FLASH_WAIT_SECOND:
    case ITEM_MENU_FLASH_WAIT_RESTORE:
        work->buttonAnimTimer++;
        if (work->buttonAnimTimer == 4) {
            work->buttonAnimTimer = 0;
            work->buttonAnim++;
        }
        break;
    case ITEM_MENU_FLASH_PRESS_FIRST:
    case ITEM_MENU_FLASH_PRESS_SECOND:
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_PRESS);
        work->buttonAnim++;
        break;
    case ITEM_MENU_FLASH_RESTORE:
        work->buttonAnim = ITEM_MENU_FLASH_OFF_FIRST;
        ItemMenuDisplay_SetListCursorPalette(work, ITEM_MENU_CURSOR_PALETTE_ON);
        BlinkPaletteAnim_InitAnim(work->paletteAnim);
        BlinkPaletteAnim_Main(work->paletteAnim);
        ItemMenu_SetState(work, ItemMenu_StateSelectItem);
        break;
    }
}

// Presses a button of the lower screen, then goes on to next
static void ItemMenu_PressButton(ItemMenuWork *work, u32 button, ItemMenuState next) {
    u32 anim;

    if (button == ITEM_MENU_BUTTON_BACK) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        anim = ITEM_MENU_TOUCHBAR_ANIM_BACK_PRESS;
    } else if (button == ITEM_MENU_BUTTON_CLOSE) {
        GFL_SoundSEPlay(SEQ_SE_CLOSE1);
        anim = ITEM_MENU_TOUCHBAR_ANIM_CLOSE_PRESS;
    } else if (button == ITEM_MENU_BUTTON_POCKET_RIGHT) {
        GFL_SoundSEPlay(SEQ_SE_SYS_99);
        anim = ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_PRESS;
    } else if (button == ITEM_MENU_BUTTON_POCKET_LEFT) {
        GFL_SoundSEPlay(SEQ_SE_SYS_99);
        anim = ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_PRESS;
    }
    work->buttonAnim = button;
    CellActor_SetAnimTime(work->buttons[work->buttonAnim], 0);
    CellActor_SetSequence(work->buttons[work->buttonAnim], anim);
    CellActor_SetAutoAnim(work->buttons[work->buttonAnim], TRUE);
    work->buttonAnimNext = next;
    ItemMenu_SetState(work, ItemMenu_StateWaitButton);
}

static void ItemMenu_StateWaitButton(ItemMenuWork *work) {
    if (CellActor_IsAnimActive(work->buttons[work->buttonAnim]) == FALSE) {
        work->buttonAnim = 0;
        ItemMenu_SetState(work, work->buttonAnimNext);
    }
}

// Changes to the next pocket, or the previous one
static void ItemMenu_PressPocketArrow(ItemMenuWork *work, s32 oldPocket, BOOL right, ItemMenuState next) {
    u32 anim;

    ItemMenu_ChangePocket(work, oldPocket, work->pocket);
    ItemMenu_ResetFreeSpaceFilter(work);
    ItemMenu_UpdatePocketRegistration(work);
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    ItemMenu_UpdateList(work);
    if (right == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SYS_99);
        anim = ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_PRESS;
    } else if (right == FALSE) {
        GFL_SoundSEPlay(SEQ_SE_SYS_99);
        anim = ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_PRESS;
    }
    work->buttonAnim = right;
    work->buttonAnimTimer = 6;
    CellActor_SetAnimTime(work->buttons[work->buttonAnim], 0);
    CellActor_SetSequence(work->buttons[work->buttonAnim], anim);
    CellActor_SetAutoAnim(work->buttons[work->buttonAnim], TRUE);
    work->buttonAnimNext = next;
    ItemMenu_SetState(work, ItemMenu_StateWaitPocketArrow);
}

static void ItemMenu_StateWaitPocketArrow(ItemMenuWork *work) {
    if (work->buttonAnimTimer == 0) {
        work->buttonAnim = 0;
        ItemMenu_SetState(work, work->buttonAnimNext);
    } else {
        work->buttonAnimTimer--;
    }
}

// The quantity's confirm and cancel buttons
static const TouchRect sQuantityButtonRects[] = {
    { 96, 143, 128, 231 },
    { 168, 191, 224, 247 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

// The quantity's buttons: confirm and cancel
static s32 ItemMenu_GetQuantityButton(void) {
    s32 hit = GFL_HIDGetTouchPressedRect(sQuantityButtonRects);

    if (hit != TOUCH_RECT_NONE) {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    return hit;
}

static void ItemMenu_StateTossCancel(ItemMenuWork *work) {
    ItemMenu_HideQuantity(work);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    ItemMenuDisplay_SetButtonsActive(work, TRUE);
    ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
    ItemMenu_ReturnToList(work);
}

static void ItemMenu_StateSellCancel(ItemMenuWork *work) {
    ItemMenu_HideQuantity(work);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    ItemMenuDisplay_SetButtonsActive(work, TRUE);
    ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
    ItemMenu_SetState(work, ItemMenu_StateSellEnd);
}

static void ItemMenu_CreatePaletteFade(ItemMenuWork *work) {
    work->paletteFade = PaletteFade_Create(work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ, 0x200, work->heapId);
    PaletteFade_AllocBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG, 0x20, work->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, PALFADE_VRAM_MAIN_BG, 0, 0x20);
}

static void ItemMenu_FreePaletteFade(ItemMenuWork *work) {
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_BG);
    PaletteFade_FreeBuffer(work->paletteFade, PALFADE_BUFFER_MAIN_OBJ);
    PaletteFade_Free(work->paletteFade);
}

// Opens the sort menu once its button is up
static void ItemMenu_StateOpenSortMenu(ItemMenuWork *work) {
    if (CellActor_IsAnimActive(work->sortButton) == FALSE) {
        CellActor_SetSequence(work->sortButton, ITEM_MENU_SORT_ANIM_READY);
        CellActor_SetAutoAnim(work->scrollBar, FALSE);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_HowWantSortItems, work->expandBuf);
        ItemMenuDisplay_ShowMessage(work, FALSE);
        ItemMenuDisplay_SetButtonsActive(work, FALSE);
        ItemMenu_OpenSortMenu(work);
        ItemMenu_SetState(work, ItemMenu_StateSortMenu);
    }
}

static void ItemMenu_OpenSortMenu(ItemMenuWork *work) {
    u32 messageIds[] = { BagMenu_Text_ByType,   BagMenu_Text_ByNumber,   BagMenu_Text_ByName,
                         BagMenu_Text_FromMost, BagMenu_Text_FromFewest, BagMenu_Text_Cancel };
    u32 menuMessageIds[5];
    u8 actions[5] = { ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE,
                      ITEM_MENU_ACTION_NONE };
    s32 i;
    s32 count;

    ItemMenu_GetSortActions(work, actions);
    for (i = 0, count = 0; i < 5; i++) {
        if (actions[i] != ITEM_MENU_ACTION_NONE) {
            work->sortMenuActions[count] = actions[i];
            menuMessageIds[count] = messageIds[actions[i]];
            count++;
        }
    }
    ItemMenuDisplay_OpenSortMenu(work, menuMessageIds, count);
}

// The sorts a pocket offers
static void ItemMenu_GetSortActions(ItemMenuWork *work, u8 *actions) {
    if (work->pocket == BAG_POCKET_ITEMS || work->pocket == BAG_POCKET_MEDICINE || work->pocket == BAG_POCKET_BERRIES ||
        work->pocket == BAG_POCKET_KEY_ITEMS) {
        actions[0] = ITEM_MENU_SORT_TYPE;
    } else {
        actions[0] = ITEM_MENU_SORT_NUMBER;
    }
    if (work->pocket == BAG_POCKET_ITEMS || work->pocket == BAG_POCKET_MEDICINE || work->pocket == BAG_POCKET_BERRIES) {
        actions[2] = ITEM_MENU_SORT_MOST_HELD;
        actions[3] = ITEM_MENU_SORT_FEWEST_HELD;
    }
    actions[1] = ITEM_MENU_SORT_NAME;
    actions[4] = ITEM_MENU_SORT_CANCEL;
}

// The sort menu, once the player picked from it
static void ItemMenu_StateSortMenu(ItemMenuWork *work) {
    BOOL done = FALSE;

    if (ItemMenuDisplay_IsMessageDone(work)) {
        if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
            work->menuAction = work->sortMenuActions[AppTaskMenu_GetCursorPosition(work->taskMenu)];
            switch (work->menuAction) {
            case ITEM_MENU_SORT_TYPE:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_Sort(work, ITEM_MENU_SORT_TYPE);
                ItemMenu_SetState(work, ItemMenu_StateSortDone);
                done = TRUE;
                break;
            case ITEM_MENU_SORT_NUMBER:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_Sort(work, ITEM_MENU_SORT_NUMBER);
                ItemMenu_SetState(work, ItemMenu_StateSortDone);
                done = TRUE;
                break;
            case ITEM_MENU_SORT_NAME:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_Sort(work, ITEM_MENU_SORT_NAME);
                ItemMenu_SetState(work, ItemMenu_StateSortDone);
                done = TRUE;
                break;
            case ITEM_MENU_SORT_MOST_HELD:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_Sort(work, ITEM_MENU_SORT_MOST_HELD);
                ItemMenu_SetState(work, ItemMenu_StateSortDone);
                done = TRUE;
                break;
            case ITEM_MENU_SORT_FEWEST_HELD:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_Sort(work, ITEM_MENU_SORT_FEWEST_HELD);
                ItemMenu_SetState(work, ItemMenu_StateSortDone);
                done = TRUE;
                break;
            case ITEM_MENU_SORT_CANCEL:
                if (GCTX_HIDIsUsingTouch() == TRUE) {
                    ItemMenuDisplay_HideItemInfo(work);
                } else {
                    ItemMenuDisplay_DrawItemInfo(work);
                }
                ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
                ItemMenuDisplay_SetButtonsActive(work, TRUE);
                done = TRUE;
                CellActor_SetAutoAnim(work->scrollBar, TRUE);
                ItemMenu_ReturnToList(work);
                break;
            }
        }
        if (done) {
            ItemMenuDisplay_ClearMessageWindow(work);
            AppTaskMenu_Free(work->taskMenu);
            work->taskMenu = NULL;
        }
    }
}

// Says how the pocket was sorted
static void ItemMenu_StateSortDone(ItemMenuWork *work) {
    switch (work->sortType) {
    case ITEM_MENU_SORT_TYPE:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SortedItemsByType, work->expandBuf);
        break;
    case ITEM_MENU_SORT_NUMBER:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SortedItemsByNumber, work->expandBuf);
        break;
    case ITEM_MENU_SORT_NAME:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SortedItemsByName, work->expandBuf);
        break;
    case ITEM_MENU_SORT_MOST_HELD:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SortedItemsFromMost, work->expandBuf);
        break;
    case ITEM_MENU_SORT_FEWEST_HELD:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SortedItemsFromFewest, work->expandBuf);
        break;
    default:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_HowWantSortItems, work->expandBuf);
        break;
    }
    ItemMenuDisplay_ShowMessage(work, FALSE);
    ItemMenu_SetState(work, ItemMenu_StateSortWaitMessage);
}

// Says what the Free Space shows
static void ItemMenu_StateFilterDone(ItemMenuWork *work) {
    switch (work->freeSpaceFilter) {
    case BAG_ITEM_FILTER_ALL:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound_2, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    case BAG_ITEM_FILTER_ITEMS:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_ITEMS);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    case BAG_ITEM_FILTER_MEDICINE:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_MEDICINE);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    case BAG_ITEM_FILTER_TMS_HMS:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_TMS_HMS);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    case BAG_ITEM_FILTER_BERRIES:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_BERRIES);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    case BAG_ITEM_FILTER_KEY_ITEMS:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_NumberItemTypesFound, work->stringBuffer);
        WordSetNumber(work->wordSet, 1, ItemMenu_GetItemCount(work), 3, 0, TRUE);
        ItemMenu_SetPocketName(work, 0, BAG_POCKET_KEY_ITEMS);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, work->stringBuffer);
        break;
    default:
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_HowWantSortItems, work->expandBuf);
        break;
    }
    ItemMenuDisplay_ShowMessage(work, FALSE);
    ItemMenu_SetState(work, ItemMenu_StateSortWaitMessage);
}

// Opens the Free Space's filter menu once its button is up
static void ItemMenu_StateOpenFilterMenu(ItemMenuWork *work) {
    if (CellActor_IsAnimActive(work->filterButton) == FALSE) {
        CellActor_SetSequence(work->filterButton, ITEM_MENU_FILTER_ANIM_DISABLED);
        CellActor_SetAutoAnim(work->scrollBar, FALSE);
        GFL_MessageDataLoadStringBuffer(work->messageData, BagMenu_Text_SelectTypeItemWant, work->expandBuf);
        ItemMenuDisplay_ShowMessage(work, FALSE);
        ItemMenuDisplay_SetButtonsActive(work, FALSE);
        ItemMenu_OpenFilterMenu(work);
        ItemMenu_SetState(work, ItemMenu_StateFilterMenu);
    }
}

static void ItemMenu_OpenFilterMenu(ItemMenuWork *work) {
    u8 actions[7] = { ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE,
                      ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE, ITEM_MENU_ACTION_NONE };
    BmpWindow *window;
    s32 i;
    s32 count;

    ItemMenu_GetFilterActions(work, actions);
    for (i = 0, count = 0; i < 7; i++) {
        if (actions[i] != ITEM_MENU_ACTION_NONE) {
            work->freeSpaceMenuActions[count] = actions[i];
            count++;
        }
    }
    window = work->menuTitleWindow.window;
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    ItemMenuDisplay_OpenFilterMenu(work, count);
}

// The filters the Free Space offers: those of the pockets it holds items of, but not the current one
static void ItemMenu_GetFilterActions(ItemMenuWork *work, u8 *actions) {
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_ALL) {
        actions[0] = ITEM_MENU_FILTER_ACTION_ALL;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_ITEMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_ITEMS) > 0) {
        actions[1] = BAG_POCKET_ITEMS;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_MEDICINE &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_MEDICINE) > 0) {
        actions[2] = BAG_POCKET_MEDICINE;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_TMS_HMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_TMS_HMS) > 0) {
        actions[3] = BAG_POCKET_TMS_HMS;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_BERRIES &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_BERRIES) > 0) {
        actions[4] = BAG_POCKET_BERRIES;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_KEY_ITEMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_KEY_ITEMS) > 0) {
        actions[5] = BAG_POCKET_KEY_ITEMS;
    }
    actions[6] = ITEM_MENU_FILTER_ACTION_CANCEL;
}

// The number of entries of the Free Space's filter menu
s32 ItemMenu_CountFilterActions(ItemMenuWork *work) {
    s32 count = 1;

    if (work->freeSpaceFilter != BAG_ITEM_FILTER_ALL) {
        count++;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_ITEMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_ITEMS) > 0) {
        count++;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_MEDICINE &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_MEDICINE) > 0) {
        count++;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_TMS_HMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_TMS_HMS) > 0) {
        count++;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_BERRIES &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_BERRIES) > 0) {
        count++;
    }
    if (work->freeSpaceFilter != BAG_ITEM_FILTER_KEY_ITEMS &&
        BagItemList_CountInPocket(&work->itemList, BAG_POCKET_KEY_ITEMS) > 0) {
        count++;
    }
    return count;
}

// The Free Space's filter menu, once the player picked from it
static void ItemMenu_StateFilterMenu(ItemMenuWork *work) {
    BOOL done = FALSE;

    if (ItemMenuDisplay_IsMessageDone(work)) {
        if (AppTaskMenu_IsFlashFinished(work->taskMenu)) {
            work->menuAction = work->freeSpaceMenuActions[AppTaskMenu_GetCursorPosition(work->taskMenu)];
            switch (work->menuAction) {
            case ITEM_MENU_FILTER_ACTION_ALL:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_ALL);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case BAG_POCKET_ITEMS:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_ITEMS);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case BAG_POCKET_MEDICINE:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_MEDICINE);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case BAG_POCKET_TMS_HMS:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_TMS_HMS);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case BAG_POCKET_BERRIES:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_BERRIES);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case BAG_POCKET_KEY_ITEMS:
                GFL_SoundSEPlay(SEQ_SE_SYS_36);
                ItemMenu_ChangeFreeSpaceFilter(work, BAG_ITEM_FILTER_KEY_ITEMS);
                ItemMenu_SetState(work, ItemMenu_StateFilterDone);
                done = TRUE;
                break;
            case ITEM_MENU_FILTER_ACTION_CANCEL:
                if (GCTX_HIDIsUsingTouch() == TRUE) {
                    ItemMenuDisplay_HideItemInfo(work);
                } else {
                    ItemMenuDisplay_DrawItemInfo(work);
                }
                ItemMenu_SetKeyMode(work, GCTX_HIDIsUsingTouch() ? FALSE : TRUE);
                ItemMenuDisplay_SetButtonsActive(work, TRUE);
                done = TRUE;
                CellActor_SetAutoAnim(work->scrollBar, TRUE);
                ItemMenu_ReturnToList(work);
                break;
            }
        }
        if (done) {
            ItemMenuDisplay_ClearMessageWindow(work);
            AppTaskMenu_Free(work->taskMenu);
            work->taskMenu = NULL;
        }
    }
}

// Waits for the sort's message to be read
static void ItemMenu_StateSortWaitMessage(ItemMenuWork *work) {
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        ItemMenu_SetKeyMode(work, TRUE);
    } else if (GFL_HIDIsTouchPressed()) {
        ItemMenu_SetKeyMode(work, FALSE);
    } else {
        return;
    }
    work->drawnScroll = ITEM_MENU_DRAWN_SCROLL_INVALID;
    ItemMenuDisplay_UpdateScrollBar(work);
    ItemMenu_UpdateList(work);
    ItemMenuDisplay_ClearMessageWindow(work);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    ItemMenuDisplay_SetButtonsActive(work, TRUE);
    ItemMenu_ReturnToList(work);
}

// Whether an item of a field pocket can be used in the bag's mode
static BOOL ItemMenu_CanUseInMode(ItemMenuWork *work, u8 fieldPocket) {
    if (work->mode == BAG_MODE_COLOSSEUM || work->mode == BAG_MODE_UNION_ROOM) {
        return FALSE;
    }
    if (GameData_IsForceSeasonSync(work->gameData) == TRUE && fieldPocket == BAG_POCKET_KEY_ITEMS) {
        return FALSE;
    }
    return TRUE;
}

static void ItemMenu_StatePocketArrowDone(ItemMenuWork *work) {
    ItemMenu_ReturnToList(work);
}

// Whether the Free Space keeps its filter after the bag closes, by the bag's mode and the result
static void ItemMenu_SaveFreeSpaceFilter(BagCursor *cursor, u32 mode, u32 result, u32 freeSpaceFilter) {
    u8 keepFilter[6][23] = {
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,
          ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_RESET,
          ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_RESET,
          ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_CURRENT },
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED },
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,
          ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED },
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_CURRENT,
          ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_CURRENT,   ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED },
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED },
        { ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_RESET,     ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED,
          ITEM_MENU_FILTER_SAVE_UNCHANGED, ITEM_MENU_FILTER_SAVE_UNCHANGED },
    };

    switch (keepFilter[mode][result]) {
    case ITEM_MENU_FILTER_SAVE_UNCHANGED:
        break;
    case ITEM_MENU_FILTER_SAVE_RESET:
        BagCursor_SetFreeSpaceFilter(cursor, BAG_ITEM_FILTER_ALL);
        break;
    case ITEM_MENU_FILTER_SAVE_CURRENT:
        BagCursor_SetFreeSpaceFilter(cursor, freeSpaceFilter);
        break;
    }
}
