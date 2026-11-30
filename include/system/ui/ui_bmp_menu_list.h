#ifndef POKEBW2_SYSTEM_UI_UI_BMP_MENU_LIST_H
#define POKEBW2_SYSTEM_UI_UI_BMP_MENU_LIST_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_print_system.h"

// BmpMenuList_Create, BmpMenuList_Update, BmpMenuList_Free, BmpMenuList_Scroll and BmpMenuList_CycleCursor are swan's
// names (https://github.com/ds-pokemon-hacking/swan, GPL-3.0); the others are ours

// Scrolling lists of options in a window, with a cursor (bmp_menulist.c)

// Called as the cursor moves to an option (init is TRUE when the list is made), and to print more of an option at a
// row of the window
typedef void (*BmpMenuListCursorCallback)(BmpMenuList *list, s32 value, u8 init);
typedef void (*BmpMenuListPrintCallback)(BmpMenuList *list, s32 value, u8 y);

// BmpMenuList_Update's results when nothing was chosen and when the menu was cancelled, and the value of a label: an
// option printed at labelX that the cursor skips
enum {
    BMP_MENU_LIST_NULL = -1,
    BMP_MENU_LIST_CANCEL = -2,
    BMP_MENU_LIST_LABEL = -3,
};

// The keys that move the cursor a page
enum {
    BMP_MENU_LIST_SKIP_NONE,
    BMP_MENU_LIST_SKIP_LR_KEY,
    BMP_MENU_LIST_SKIP_LR_BUTTON,
};

// The header's cursorDisplay: whether the cursor is drawn. 2 and 3 hide it too
enum {
    BMP_MENU_LIST_CURSOR_SHOW,
    BMP_MENU_LIST_CURSOR_HIDE,
};

typedef struct {
    ListMenuOption *options;
    BmpMenuListCursorCallback cursorCallback;
    BmpMenuListPrintCallback printCallback;
    u16 count;
    // The rows the window shows
    u16 maxShown;
    u8 labelX;
    u8 itemX;
    u8 cursorX;
    // The y of the first row
    u8 y : 4;
    u8 fgColor : 4;
    u8 bgColor : 4;
    u8 shadowColor : 4;
    u16 letterSpacing : 3;
    u16 lineSpacing : 4;
    u16 pageSkip : 2;
    u16 fontId : 6;
    u16 cursorDisplay : 1;
    // For the callbacks, which BmpMenuList_GetWork returns
    void *work;
    u16 fontSizeX;
    u16 fontSizeY;
    MessageData *messageData;
    PrintWindow *printWindow;
    PrintQueue *queue;
    Font *font;
    // Frames before the cursor appears, 2 for 0
    u32 wait;
} BmpMenuListHeader;

// BmpMenuList_GetParam's parameters, in the order of the header's fields from the callbacks on. 4 and 18 give -1
enum {
    BMP_MENU_LIST_PARAM_CURSOR_CALLBACK,
    BMP_MENU_LIST_PARAM_PRINT_CALLBACK,
    BMP_MENU_LIST_PARAM_COUNT,
    BMP_MENU_LIST_PARAM_MAX_SHOWN,
    BMP_MENU_LIST_PARAM_4,
    BMP_MENU_LIST_PARAM_LABEL_X,
    BMP_MENU_LIST_PARAM_ITEM_X,
    BMP_MENU_LIST_PARAM_CURSOR_X,
    BMP_MENU_LIST_PARAM_Y,
    BMP_MENU_LIST_PARAM_ROW_HEIGHT,
    BMP_MENU_LIST_PARAM_FG_COLOR,
    BMP_MENU_LIST_PARAM_BG_COLOR,
    BMP_MENU_LIST_PARAM_SHADOW_COLOR,
    BMP_MENU_LIST_PARAM_LETTER_SPACING,
    BMP_MENU_LIST_PARAM_LINE_SPACING,
    BMP_MENU_LIST_PARAM_PAGE_SKIP,
    BMP_MENU_LIST_PARAM_FONT_ID,
    BMP_MENU_LIST_PARAM_CURSOR_DISPLAY,
    // Gives -1, as PARAM_4 does; nothing asks for it
    BMP_MENU_LIST_PARAM_18,
    BMP_MENU_LIST_PARAM_WORK,
};

// A list showing the options from listTop, with the cursor on cursorRow of the window
BmpMenuList *BmpMenuList_Create(const BmpMenuListHeader *header, u16 listTop, u16 cursorRow, HeapID heapId);
// Reads the keys and moves the cursor; returns the chosen option's value, BMP_MENU_LIST_CANCEL or BMP_MENU_LIST_NULL
s32 BmpMenuList_Update(BmpMenuList *list);
// Frees the list, giving back where it was
void BmpMenuList_Free(BmpMenuList *list, u16 *listTop, u16 *cursorRow);
void BmpMenuList_Redraw(BmpMenuList *list);
void BmpMenuList_SetColors(BmpMenuList *list, u8 fgColor, u8 bgColor, u8 shadowColor);
// Prints the options in these colors from then on
void BmpMenuList_SetOverrideColors(BmpMenuList *list, u8 fgColor, u8 bgColor, u8 shadowColor);
// The index of the option under the cursor
void BmpMenuList_GetCursorIndex(BmpMenuList *list, u16 *index);
void BmpMenuList_GetPosition(BmpMenuList *list, u16 *listTop, u16 *cursorRow);
u16 BmpMenuList_GetCursorY(BmpMenuList *list);
u16 BmpMenuList_GetRowY(BmpMenuList *list, u16 row);
s32 BmpMenuList_GetOptionValue(BmpMenuList *list, u16 index);
// A field of the list's header, or -1
s32 BmpMenuList_GetParam(BmpMenuList *list, u8 param);
// Makes the cursor the ROM's triangle bitmap
void BmpMenuList_LoadCursor(BmpMenuList *list, u32 heapId);
void *BmpMenuList_GetWork(BmpMenuList *list);
// Whether B is ignored
void BmpMenuList_SetCancelDisabled(BmpMenuList *list, u8 disabled);

#endif // POKEBW2_SYSTEM_UI_UI_BMP_MENU_LIST_H
