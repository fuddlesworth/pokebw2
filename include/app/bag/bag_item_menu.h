#ifndef POKEBW2_APP_BAG_BAG_ITEM_MENU_H
#define POKEBW2_APP_BAG_BAG_ITEM_MENU_H

#include "types.h"
#include "app/bag/bag.h"
#include "app/bag/bag_item.h"
#include "app/ui/ui_touch_bar.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "struct_decls.h"
#include "system/save_data/save_data_bag.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The bag's work, in overlay 142 (itemmenu.c). itemmenu_disp.c draws it

// Forces the next list draw, outside the range of any scroll position
#define ITEM_MENU_DRAWN_SCROLL_INVALID 0xffff

// The quantity picker: tossing items or selling them
enum {
    ITEM_MENU_QUANTITY_TOSS = 1,
    ITEM_MENU_QUANTITY_SELL = 2,
};

// The TM panel change performed by the VBlank task
enum {
    ITEM_MENU_TM_INFO_NONE = 0,
    ITEM_MENU_TM_INFO_SHOW = 1,
    ITEM_MENU_TM_INFO_HIDE = 2,
};

// The palette of the row under the cursor
enum {
    ITEM_MENU_CURSOR_PALETTE_OFF = 0,
    ITEM_MENU_CURSOR_PALETTE_ON = 1,
    ITEM_MENU_CURSOR_PALETTE_PRESS = 2,
};

// The actors in buttons
enum {
    ITEM_MENU_BUTTON_POCKET_LEFT = 0,
    ITEM_MENU_BUTTON_POCKET_RIGHT = 1,
    ITEM_MENU_BUTTON_REGISTER = 2,
    ITEM_MENU_BUTTON_CLOSE = 3,
    ITEM_MENU_BUTTON_BACK = 4,
    ITEM_MENU_BUTTON_QUANTITY_UP = 5,
    ITEM_MENU_BUTTON_QUANTITY_DOWN = 6,
};

// The filter menu's extra actions; the others are BAG_POCKET_* values
enum {
    ITEM_MENU_FILTER_ACTION_ALL = 5,
    ITEM_MENU_FILTER_ACTION_CANCEL = 6,
};

// The list cursor resource's animation sequences
enum {
    ITEM_MENU_LIST_ANIM_SCROLL_BAR = 0,
    ITEM_MENU_LIST_ANIM_CURSOR = 1,
    ITEM_MENU_LIST_ANIM_MOVE_CURSOR = 2,
};

// The touch bar resource's animation sequences
enum {
    ITEM_MENU_TOUCHBAR_ANIM_CLOSE = TOUCHBAR_SEQUENCE_CLOSE,
    ITEM_MENU_TOUCHBAR_ANIM_BACK = TOUCHBAR_SEQUENCE_RETURN,
    ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_DOWN = TOUCHBAR_SEQUENCE_DOWN,
    ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_UP = TOUCHBAR_SEQUENCE_UP,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT = TOUCHBAR_SEQUENCE_LEFT,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT = TOUCHBAR_SEQUENCE_RIGHT,
    ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF = TOUCHBAR_SEQUENCE_CHECK_OFF,
    ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON = TOUCHBAR_SEQUENCE_CHECK_ON,
    ITEM_MENU_TOUCHBAR_ANIM_CLOSE_PRESS = TOUCHBAR_SEQUENCE_CLOSE_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_BACK_PRESS = TOUCHBAR_SEQUENCE_RETURN_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_DOWN_PRESS = TOUCHBAR_SEQUENCE_DOWN_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_QUANTITY_UP_PRESS = TOUCHBAR_SEQUENCE_UP_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_PRESS = TOUCHBAR_SEQUENCE_LEFT_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_PRESS = TOUCHBAR_SEQUENCE_RIGHT_PRESSED,
    ITEM_MENU_TOUCHBAR_ANIM_CLOSE_DISABLED = TOUCHBAR_SEQUENCE_CLOSE_INACTIVE,
    ITEM_MENU_TOUCHBAR_ANIM_BACK_DISABLED = TOUCHBAR_SEQUENCE_RETURN_INACTIVE,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_LEFT_DISABLED = TOUCHBAR_SEQUENCE_LEFT_INACTIVE,
    ITEM_MENU_TOUCHBAR_ANIM_POCKET_RIGHT_DISABLED = TOUCHBAR_SEQUENCE_RIGHT_INACTIVE,
    ITEM_MENU_TOUCHBAR_ANIM_REGISTER_OFF_DISABLED = TOUCHBAR_SEQUENCE_CHECK_OFF_INACTIVE,
    ITEM_MENU_TOUCHBAR_ANIM_REGISTER_ON_DISABLED = TOUCHBAR_SEQUENCE_CHECK_ON_INACTIVE,
};

// The sort button resource's animation sequences
// 1 and 3 are unused
enum {
    ITEM_MENU_SORT_ANIM_READY = 0,
    ITEM_MENU_SORT_ANIM_PRESS = 2,
    ITEM_MENU_SORT_ANIM_DISABLED = 4,
};

// The filter button resource's animation sequences
enum {
    ITEM_MENU_FILTER_ANIM_READY = 0,
    ITEM_MENU_FILTER_ANIM_PRESS = 1,
    ITEM_MENU_FILTER_ANIM_DISABLED = 2,
};

// The number of rows the item list shows
#define ITEM_MENU_LIST_ROWS 6
// The rows of OBJ the list draws its items with, one more above and below the rows it shows
#define ITEM_MENU_ROW_OBJS 8

typedef void (*ItemMenuState)(ItemMenuWork *work);

struct ItemMenuWork {
    GameData *gameData;
    TrainerDataSave *trainerData;
    PlayerInfo *playerInfo;
    PlayerActionPerms *perms;
    u32 mode;
    BagCursor *cursor;
    BagSave *bag;
    BOOL isCycling;
    BOOL dowsingActive;
    // A copy of the pocket, while its items are moved around
    BagItem items[310];
    ItemMenuState state;
    PrintWindow messageWindow;
    PrintWindow pocketNameWindow;
    PrintQueue *printQueue;
    PrintStream *printStream;
    // Whether the message was resumed after a pause
    BOOL streamResumed;
    KeyCursor *keyCursor;
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *expandBuf;
    StringBuf *tempBuf;
    Font *font;
    u8 unk538[0x14];
    u16 heapId;
    u32 selectIconPlt;
    u32 selectIconCharacter;
    u32 selectIconCel;
    u32 listCursorPlt;
    u32 padding560;
    u32 buttonPlt;
    u32 listCursorCharacter;
    u32 buttonCharacter;
    u32 filterButtonCharacter;
    u32 listCursorCel;
    u32 rowNameCel;
    u32 buttonCel;
    u32 filterButtonCel;
    u32 rowMarkPlt;
    u32 rowMarkCharacter;
    u32 rowMarkCel;
    u32 sortButtonPlt;
    u32 sortButtonCharacter;
    u32 rowNamePlt;
    u32 sortButtonCel;
    u32 pocketTabPlt;
    u32 pocketTabCharacter;
    u32 pocketTabCel;
    u32 typeIconCharacter[17];
    u32 typeIconPlt;
    u32 typeIconCel;
    u32 categoryIconCharacter[3];
    u32 rowNameCharacter[ITEM_MENU_ROW_OBJS];
    GFLBitmap *rowNameBitmaps[ITEM_MENU_ROW_OBJS];
    CellActor *rowNames[ITEM_MENU_ROW_OBJS];
    u32 rowMarkTypes[ITEM_MENU_ROW_OBJS];
    CellActor *rowMarks[ITEM_MENU_ROW_OBJS];
    ButtonManager *buttonManager;
    TCB *vblankTask;
    CellActorUnit *actorUnit;
    CellActor *selectIcon;
    CellActor *listCursor;
    CellActor *scrollBar;
    CellActor *pocketTabs[6];
    CellActor *categoryIcons[3];
    CellActor *typeIcons[17];
    CellActor *buttons[7];
    CellActor *filterButton;
    CellActor *sortButton;
    TCBExManager *tcbManager;
    PrintWindow tmInfoWindow;
    PrintWindow itemNameWindow;
    PrintWindow countWindow;
    PrintWindow descWindow;
    PrintWindow pocketLabelWindow;
    PrintWindow quantityWindow;
    PrintWindow moneyWindow;
    PrintWindow moneyValueWindow;
    PrintWindow priceWindow;
    PrintWindow menuTitleWindow;
    AppTaskMenu *taskMenu;
    AppTaskMenuItem menuItems[APP_TASKMENU_ITEM_MAX];
    AppTaskMenuResource *taskMenuResource;
    u8 padding804[8];
    u32 quantityMode;
    s32 quantityRepeat;
    s32 quantity;
    u32 bg0Chars;
    u32 bg4Chars;
    u32 bg5Chars;
    u32 bg1Chars;
    u32 bg3Chars;
    s32 pocket;
    // The cursor's row on the screen, and the list's scroll, one less than the index of the top row
    s32 cursorRow;
    s32 scroll;
    // The scroll the list was last drawn at
    s32 drawnScroll;
    // Whether the list shows the copy in items, while items are moved around
    BOOL movingItem;
    u8 padding840[8];
    u32 itemMenuActions[5];
    u32 sortMenuActions[5];
    u32 freeSpaceMenuActions[7];
    u32 cursorImageChars;
    u16 iconsDirty;
    u16 listDirty;
    u32 tmInfoRequest;
    u32 result;
    u32 menuAction;
    s32 item;
    BlinkPaletteAnim *paletteAnim;
    PaletteFade *paletteFade;
    BOOL buttonsActive;
    BOOL touchHeld;
    // Whether the item being moved was dragged
    BOOL touchMoved;
    u16 buttonAnim;
    u16 buttonAnimTimer;
    ItemMenuState buttonAnimNext;
    u32 savedRepeatWait;
    u32 savedRepeatStart;
    BagItemList itemList;
    u32 sortType;
    u32 freeSpaceFilter;
};

// The slot of an item of the list
BagItem *ItemMenu_GetSlot(ItemMenuWork *work, u32 index);
// What a count of an item sells for
s32 ItemMenu_GetSellPrice(u32 item, s32 count, HeapID heapId);
// The index of the item under the cursor
s32 ItemMenu_GetCursorIndex(ItemMenuWork *work);
// The number of items the list shows
s32 ItemMenu_GetItemCount(ItemMenuWork *work);
void ItemMenu_SetItemName(ItemMenuWork *work, u32 index, u32 item);
void ItemMenu_SetPocketName(ItemMenuWork *work, u32 index, u32 pocket);
BOOL ItemMenu_CanRegister(ItemMenuWork *work);
// Whether an item is registered for the Y button
BOOL ItemMenu_IsItemRegistered(ItemMenuWork *work, u32 item);
s32 ItemMenu_CountFilterActions(ItemMenuWork *work);

#endif // POKEBW2_APP_BAG_BAG_ITEM_MENU_H
