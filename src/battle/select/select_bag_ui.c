#include "battle/select/select_bag_ui.h"
#include "battle/select/select_app_tool.h"
#include "battle/select/select_bag_main.h"
#include "system/ui/ui_cursor_move.h"

// The battle bag's key cursor: a CursorMove on the page's table of positions, whose callbacks move and show overlay
// 285's cursor. The file name is our guess, after the ROM's b_bag_main.c and Diamond and Pearl's b_bag_* files.

static void BattleBagUi_SetCursorVisible(BattleBagWork *work, BOOL visible);
static void BattleBagUi_PutCursor(BattleBagWork *work, int pos);
static void BattleBagUi_CallbackCursorOn(void *work, int pos, int previousPosition);
static void BattleBagUi_CallbackCursorOff(void *work, int pos, int previousPosition);
static void BattleBagUi_CallbackTouch(void *work, int pos, int previousPosition);
static void BattleBagUi_CallbackMove(void *work, int pos, int previousPosition);
static void BattleBagUi_CallbackItemsCursorOn(void *work, int pos, int previousPosition);

// The pockets
static const CursorMoveData sBattleBagPocketCursorData[7] = {
    { 64,
      42,
      132,
      60,
      BATTLE_BAG_POCKET_HP_PP,
      BATTLE_BAG_POCKET_STATUS,
      BATTLE_BAG_POCKET_HP_PP,
      BATTLE_BAG_POCKET_BALLS,
      { 8, 71, 0, 127 } },
    { 64,
      114,
      132,
      60,
      BATTLE_BAG_POCKET_HP_PP,
      BATTLE_BAG_UI_POCKET_LAST_ITEM,
      BATTLE_BAG_POCKET_STATUS,
      BATTLE_BAG_POCKET_BATTLE_ITEMS,
      { 80, 143, 0, 127 } },
    { 192,
      42,
      132,
      60,
      BATTLE_BAG_POCKET_BALLS,
      BATTLE_BAG_POCKET_BATTLE_ITEMS,
      BATTLE_BAG_POCKET_HP_PP,
      BATTLE_BAG_POCKET_BALLS,
      { 8, 71, 128, 255 } },
    { 192,
      114,
      132,
      60,
      BATTLE_BAG_POCKET_BALLS,
      BATTLE_BAG_UI_POCKET_CANCEL,
      BATTLE_BAG_POCKET_STATUS,
      BATTLE_BAG_POCKET_BATTLE_ITEMS,
      { 80, 143, 128, 255 } },
    { 108,
      176,
      204,
      40,
      BATTLE_BAG_POCKET_STATUS,
      BATTLE_BAG_UI_POCKET_LAST_ITEM,
      BATTLE_BAG_UI_POCKET_LAST_ITEM,
      BATTLE_BAG_UI_POCKET_CANCEL,
      { 152, 191, 8, 207 } },
    { 236,
      174,
      40,
      40,
      CURSOR_MOVE_LINK_RETURN | BATTLE_BAG_POCKET_BATTLE_ITEMS,
      BATTLE_BAG_UI_POCKET_CANCEL,
      BATTLE_BAG_UI_POCKET_LAST_ITEM,
      BATTLE_BAG_UI_POCKET_CANCEL,
      { 152, 191, 216, 255 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

// A pocket's items; 7 and 8, the page arrows, are touch only
static const CursorMoveData sBattleBagItemCursorData[10] = {
    { 64, 32, 132, 54, 0, 2, 0, 1, { 8, 55, 0, 127 } },
    { 192, 32, 132, 54, 1, 3, 0, 1, { 8, 55, 128, 255 } },
    { 64, 80, 132, 54, 0, 4, 2, 3, { 56, 103, 0, 127 } },
    { 192, 80, 132, 54, 1, 5, 2, 3, { 56, 103, 128, 255 } },
    { 64, 128, 132, 54, 2, BATTLE_BAG_UI_ITEM_CANCEL, 4, 5, { 104, 151, 0, 127 } },
    { 192, 128, 132, 54, 3, BATTLE_BAG_UI_ITEM_CANCEL, 4, 5, { 104, 151, 128, 255 } },
    { 236,
      174,
      40,
      40,
      CURSOR_MOVE_LINK_RETURN | 5,
      BATTLE_BAG_UI_ITEM_CANCEL,
      BATTLE_BAG_UI_ITEM_CANCEL,
      BATTLE_BAG_UI_ITEM_CANCEL,
      { 152, 191, 216, 255 } },
    { 0,
      0,
      20,
      16,
      BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE,
      BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE,
      BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE,
      BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE,
      { 152, 191, 0, 39 } },
    { 0,
      0,
      20,
      16,
      BATTLE_BAG_UI_ITEM_NEXT_PAGE,
      BATTLE_BAG_UI_ITEM_NEXT_PAGE,
      BATTLE_BAG_UI_ITEM_NEXT_PAGE,
      BATTLE_BAG_UI_ITEM_NEXT_PAGE,
      { 152, 191, 40, 79 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

// One item
static const CursorMoveData sBattleBagUseCursorData[3] = {
    { 108,
      176,
      204,
      40,
      BATTLE_BAG_UI_USE_ITEM,
      BATTLE_BAG_UI_USE_ITEM,
      BATTLE_BAG_UI_USE_ITEM,
      BATTLE_BAG_UI_USE_CANCEL,
      { 152, 191, 8, 207 } },
    { 236,
      174,
      40,
      40,
      BATTLE_BAG_UI_USE_CANCEL,
      BATTLE_BAG_UI_USE_CANCEL,
      BATTLE_BAG_UI_USE_ITEM,
      BATTLE_BAG_UI_USE_CANCEL,
      { 152, 191, 216, 255 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

static const CursorMoveCallbacks sBattleBagItemCursorCallbacks = {
    BattleBagUi_CallbackItemsCursorOn,
    BattleBagUi_CallbackCursorOff,
    BattleBagUi_CallbackMove,
    BattleBagUi_CallbackTouch,
};

static const CursorMoveCallbacks sBattleBagPocketCursorCallbacks = {
    BattleBagUi_CallbackCursorOn,
    BattleBagUi_CallbackCursorOff,
    BattleBagUi_CallbackMove,
    BattleBagUi_CallbackTouch,
};

static const CursorMoveCallbacks sBattleBagUseCursorCallbacks = {
    BattleBagUi_CallbackCursorOn,
    BattleBagUi_CallbackCursorOff,
    BattleBagUi_CallbackMove,
    BattleBagUi_CallbackTouch,
};

static const CursorMoveData *const sBattleBagPageCursorData[BATTLE_BAG_PAGE_COUNT] = {
    sBattleBagPocketCursorData,
    sBattleBagItemCursorData,
    sBattleBagUseCursorData,
};

static const CursorMoveCallbacks *const sBattleBagPageCursorCallbacks[BATTLE_BAG_PAGE_COUNT] = {
    &sBattleBagPocketCursorCallbacks,
    &sBattleBagItemCursorCallbacks,
    &sBattleBagUseCursorCallbacks,
};

void BattleBagUi_CreateCursor(BattleBagWork *data, u8 page, int pos) {
    data->cursorMove = CursorMove_Create(sBattleBagPageCursorData[page], sBattleBagPageCursorCallbacks[page], data,
                                         data->cursorVisible, pos, data->param->heapId);
    CursorMove_SetHideOnTouch(data->cursorMove);
    CursorMove_SetBOnlyShowsCursor(data->cursorMove);
    BattleBagUi_PutCursor(data, pos);
}

void BattleBagUi_DeleteCursor(BattleBagWork *data) {
    CursorMove_Delete(data->cursorMove);
}

void BattleBagUi_ChangeCursorPage(BattleBagWork *data, u8 page, int pos) {
    if (data->cursorVisible == FALSE) {
        pos = 0;
    } else {
        switch (page) {
        case BATTLE_BAG_PAGE_POCKETS:
            pos = data->pocket;
            break;
        case BATTLE_BAG_PAGE_ITEMS:
            pos = data->param->rows[data->pocket];
            break;
        case BATTLE_BAG_PAGE_USE:
            pos = 0;
            break;
        }
    }
    BattleBagUi_DeleteCursor(data);
    BattleBagUi_CreateCursor(data, page, pos);
}

static void BattleBagUi_SetCursorVisible(BattleBagWork *data, BOOL visible) {
    data->cursorVisible = visible;
    BattleAppCursor_SetVisible(data->cursor, visible);
}

static void BattleBagUi_PutCursor(BattleBagWork *data, int pos) {
    BattleAppCursor_SetPosition(data->cursor, CursorMove_GetData(data->cursorMove, pos));
}

static void BattleBagUi_CallbackCursorOn(void *data, int pos, int previousPosition) {
    BattleBagUi_PutCursor(data, pos);
    BattleBagUi_SetCursorVisible(data, TRUE);
}

static void BattleBagUi_CallbackCursorOff(void *data, int pos, int previousPosition) {
    BattleBagUi_SetCursorVisible(data, FALSE);
}

static void BattleBagUi_CallbackTouch(void *data, int pos, int previousPosition) {
    BattleBagUi_SetCursorVisible(data, FALSE);
}

static void BattleBagUi_CallbackMove(void *data, int pos, int previousPosition) {
    BattleBagUi_PutCursor(data, pos);
}

// On the items page, the cursor shown on a page arrow goes to the first item
static void BattleBagUi_CallbackItemsCursorOn(void *work, int pos, int previousPosition) {
    BattleBagWork *data = work;

    if (pos == BATTLE_BAG_UI_ITEM_PREVIOUS_PAGE || pos == BATTLE_BAG_UI_ITEM_NEXT_PAGE) {
        CursorMove_SetPosition(data->cursorMove, 0);
        pos = 0;
    }
    BattleBagUi_PutCursor(data, pos);
    BattleBagUi_SetCursorVisible(data, TRUE);
}
