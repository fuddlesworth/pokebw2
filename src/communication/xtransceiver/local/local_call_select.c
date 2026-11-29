// The ROM names this file local_tvt_callselect.c.
#include "communication/xtransceiver/local/local_call_select.h"
#include "types.h"
#include "communication/xtransceiver/local/local_common.h"
#include "communication/xtransceiver/local/local_message.h"
#include "communication/xtransceiver/local/local_util.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/save_data/save_data_save_control.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_word_set.h"

// The list of the persons the player can call on the Xtransceiver's lower screen, named after the ROM's
// "local_tvt_callselect.c": the plates of the persons, of which the player picks one, the scroll bar of a list
// longer than the screen, and the button that makes the call. Every name here is ours

// The plates that fit on the screen
#define LIST_VISIBLE 5
#define ITEM_HEIGHT 32
// How far the scroll bar's knob moves, and how fast
#define SCROLL_BAR_RANGE 120
#define SCROLL_BAR_SPEED 8

// The sequences of the list's actors
enum {
    LIST_ANIM_PLATE,
    LIST_ANIM_ICON,
    LIST_ANIM_ICON_SELECTED,
    LIST_ANIM_ICON_DARK,
    LIST_ANIM_SCROLL_BAR,
    LIST_ANIM_SCROLL_BAR_HELD,
    LIST_ANIM_PLATE_DECIDE,
    LIST_ANIM_PLATE_CURSOR,
};

// The steps of LocalXtransceiverCallSelect_Main
enum {
    SEQ_SELECT,
    SEQUENCE_CALL,
    SEQ_EXIT,
    SEQ_END,
};

// A person of the list
struct LocalTvtCallItem {
    BOOL selected;
    BOOL cursor;
    // Dark while another person is selected
    BOOL bright;
    BOOL disabled;
    CellActor *plate;
    CellActor *icon;
    u32 unk18;
    BmpWin *window;
    int index;
};

struct LocalTvtCallScrollBar {
    // Only a list longer than the screen has it
    BOOL enabled;
    BOOL held;
    BOOL moved;
    // The knob moves to the target on its own
    BOOL scrolling;
    CellActor *actor;
    int pos;
    int target;
};

// The bottom of the screen: a message while nobody is selected, then the button that makes the call
struct LocalTvtCallButton {
    BmpWin *window;
    AppTaskMenuWin *button;
    AppTaskMenuRes *res;
    LocalTvtMessage *message;
    StrBuf *callString;
    StrBuf *promptString;
    u16 heapId;
    BOOL shown;
    BOOL active;
};

struct LocalTvtCallList {
    u16 scroll;
    u16 count;
    // The button's when it is the count
    int cursor;
    BOOL changed;
    LocalTvtCallItem items[LOCAL_XTRANSCEIVER_SELECT_MAX];
    LocalTvtCallScrollBar scrollBar;
    LocalTvtCallButton button;
    // The next key moves the cursor to the button
    BOOL cursorToButton;
};

struct LocalTvtCallSelect {
    u32 palette;
    u32 chars;
    u32 cellAnims;
    int seq;
    u32 result;
    LocalTvtCallSelectSetup setup;
    LocalTvtCallList list;
    LocalTvtReturnBar *returnBar;
    LocalTvtKeyTouch *keyTouch;
};

static void LocalXtransceiverCallSelect_LoadResources(LocalTvtCallSelect *select, HeapID heapId);
static void LocalXtransceiverCallSelect_FreeResources(LocalTvtCallSelect *select);
static int LocalXtransceiverCallSelect_Touch(void *work);
static int LocalXtransceiverCallSelect_Key(void *work);
static void LocalXtransceiverCallSelect_DrawCursor(void *work, BOOL touchMode);
static void LocalXtransceiverCallList_Init(LocalTvtCallList *list, const LocalTvtCallSelect *select, HeapID heapId);
static void LocalXtransceiverCallList_Exit(LocalTvtCallList *list);
static void LocalXtransceiverCallList_Main(LocalTvtCallList *list);
static void LocalXtransceiverCallList_UpdateButton(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_Touch(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_Key(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_GetTouchedItem(LocalTvtCallList *list, int *index);
static int LocalXtransceiverCallList_GetSelected(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_IsAnySelected(LocalTvtCallList *list);
static void LocalXtransceiverCallList_DrawCursor(LocalTvtCallList *list, BOOL touchMode);
static BOOL LocalXtransceiverCallList_IsButtonFlashing(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_IsButtonFlashFinished(LocalTvtCallList *list);
static BOOL LocalXtransceiverCallList_IsScrolling(LocalTvtCallList *list);
static void LocalXtransceiverCallItem_Init(LocalTvtCallItem *item, const LocalTvtCallSelect *select,
                                           CellActorUnit *unit, int index, StrBuf *name, LocalTvtMessage *message,
                                           BOOL disabled, HeapID heapId);
static void LocalXtransceiverCallItem_Exit(LocalTvtCallItem *item);
static void LocalXtransceiverCallItem_Update(LocalTvtCallItem *item, u16 scroll);
static void LocalXtransceiverCallItem_StartDecideAnim(LocalTvtCallItem *item);
static BOOL LocalXtransceiverCallItem_SetSelected(LocalTvtCallItem *item, BOOL selected);
static BOOL LocalXtransceiverCallItem_IsSelected(LocalTvtCallItem *item);
static void LocalXtransceiverCallItem_SetBright(LocalTvtCallItem *item, BOOL bright);
static BOOL LocalXtransceiverCallItem_IsBright(LocalTvtCallItem *item);
static void LocalXtransceiverCallItem_SetCursor(LocalTvtCallItem *item, BOOL cursor);
static void LocalXtransceiverCallScrollBar_Init(LocalTvtCallScrollBar *bar, const LocalTvtCallSelect *select,
                                                HeapID heapId);
static void LocalXtransceiverCallScrollBar_Exit(LocalTvtCallScrollBar *bar);
static void LocalXtransceiverCallScrollBar_Main(LocalTvtCallScrollBar *bar);
static BOOL LocalXtransceiverCallScrollBar_Touch(LocalTvtCallScrollBar *bar);
static BOOL LocalXtransceiverCallScrollBar_IsScrolling(LocalTvtCallScrollBar *bar);
static BOOL LocalXtransceiverCallScrollBar_IsMoved(LocalTvtCallScrollBar *bar);
static fx32 LocalXtransceiverCallScrollBar_GetRate(LocalTvtCallScrollBar *bar);
static void LocalXtransceiverCallScrollBar_SetTarget(LocalTvtCallScrollBar *bar, fx32 rate);
static void LocalXtransceiverCallButton_Init(LocalTvtCallButton *button, const LocalTvtCallSelect *select,
                                             HeapID heapId);
static void LocalXtransceiverCallButton_Exit(LocalTvtCallButton *button);
static void LocalXtransceiverCallButton_Main(LocalTvtCallButton *button);
static void LocalXtransceiverCallButton_Update(LocalTvtCallButton *button, LocalTvtCallList *list);
static void LocalXtransceiverCallButton_Decide(LocalTvtCallButton *button);
static void LocalXtransceiverCallButton_SetShown(LocalTvtCallButton *button, BOOL shown);
static void LocalXtransceiverCallButton_SetActive(LocalTvtCallButton *button, BOOL active);
static BOOL LocalXtransceiverCallButton_IsShown(LocalTvtCallButton *button);
static BOOL LocalXtransceiverCallButton_IsFlashing(LocalTvtCallButton *button);
static BOOL LocalXtransceiverCallButton_IsFlashFinished(LocalTvtCallButton *button);

LocalTvtCallSelect *LocalXtransceiverCallSelect_Create(const LocalTvtCallSelectSetup *setup, HeapID heapId) {
    LocalTvtCallSelect *select =
        GFL_HeapAllocate(heapId, sizeof(LocalTvtCallSelect), TRUE, "local_tvt_callselect.c", 241);
    LocalTvtKeyTouchSetup keyTouchSetup;

    select->setup = *setup;
    LocalXtransceiverCallSelect_LoadResources(select, heapId);
    select->returnBar = LocalXtransceiverReturnBar_Create(select->setup.unit, heapId);
    LocalXtransceiverCallList_Init(&select->list, select, heapId);
    MI_CpuFill8(&keyTouchSetup, 0, sizeof(keyTouchSetup));
    keyTouchSetup.work = select;
    keyTouchSetup.touch = LocalXtransceiverCallSelect_Touch;
    keyTouchSetup.key = LocalXtransceiverCallSelect_Key;
    keyTouchSetup.draw = LocalXtransceiverCallSelect_DrawCursor;
    select->keyTouch = LocalXtransceiverKeyTouch_Create(&keyTouchSetup, heapId);
    return select;
}

void LocalXtransceiverCallSelect_Free(LocalTvtCallSelect *select) {
    LocalXtransceiverKeyTouch_Free(select->keyTouch);
    LocalXtransceiverCallList_Exit(&select->list);
    LocalXtransceiverReturnBar_Free(select->returnBar);
    LocalXtransceiverCallSelect_FreeResources(select);
    GFL_HeapFree(select);
}

void LocalXtransceiverCallSelect_Main(LocalTvtCallSelect *select) {
    switch (select->seq) {
    case SEQ_SELECT:
        LocalXtransceiverCallList_Main(&select->list);
        if (!LocalXtransceiverCallList_IsScrolling(&select->list)) {
            if (select->setup.count != 0) {
                LocalXtransceiverKeyTouch_Main(select->keyTouch);
            }
            LocalXtransceiverReturnBar_Main(select->returnBar);
        }
        if (LocalXtransceiverKeyTouch_IsDecided(select->keyTouch)) {
            select->seq = SEQUENCE_CALL;
        }
        if (LocalXtransceiverReturnBar_IsPressed(select->returnBar)) {
            select->seq = SEQ_EXIT;
        }
        break;
    case SEQUENCE_CALL:
        if (LocalXtransceiverCallList_IsButtonFlashFinished(&select->list)) {
            select->result = LOCAL_XTRANSCEIVER_SELECT_CALL;
            select->seq = SEQ_END;
        }
        break;
    case SEQ_EXIT:
        if (LocalXtransceiverReturnBar_IsAnimEnd(select->returnBar)) {
            select->result = LOCAL_XTRANSCEIVER_SELECT_EXIT;
            select->seq = SEQ_END;
        }
        break;
    case SEQ_END:
        break;
    }
    LocalXtransceiverCallList_UpdateButton(&select->list);
}

u32 LocalXtransceiverCallSelect_GetResult(LocalTvtCallSelect *select) {
    return select->result;
}

int LocalXtransceiverCallSelect_GetSelected(LocalTvtCallSelect *select) {
    return LocalXtransceiverCallList_GetSelected(&select->list);
}

static void LocalXtransceiverCallSelect_LoadResources(LocalTvtCallSelect *select, HeapID heapId) {
    ArcTool *arc = GFL_ArcSysCreateFileHandle(ARCID_TVT, heapId);

    LoadSysMsgBox(4, 0x140, 9, 0, heapId);
    select->palette = ClActSys_LoadPlttEx(arc, 3, 1, 0, heapId);
    select->chars = ClActSys_LoadChars(arc, 25, FALSE, 1, heapId);
    select->cellAnims = ClActSys_LoadCellAnims(arc, 19, 22, heapId);
    GFL_BGSysLoadArcNCGRStatic(arc, 12, 4, 0, 0x2800, FALSE, heapId);
    loadBGScrToVramByFileNoReserveNegAlign(arc, 18, 4, 0, 0, FALSE, heapId);
    GFL_BGSysLoadScr(4);
    GFL_ArcToolFree(arc);
}

static void LocalXtransceiverCallSelect_FreeResources(LocalTvtCallSelect *select) {
    GFL_BGSysClearScr(4);
    GFL_BGSysLoadScr(4);
    ClActSys_FreeCellAnims(select->cellAnims);
    ClActSys_FreeChars(select->chars);
    ClActSys_FreePltt(select->palette);
}

static int LocalXtransceiverCallSelect_Touch(void *work) {
    LocalTvtCallSelect *select = work;
    int result = LOCAL_XTRANSCEIVER_INPUT_NONE;

    if (LocalXtransceiverCallList_Touch(&select->list)) {
        result = LOCAL_XTRANSCEIVER_INPUT_MOVE;
    }
    if (LocalXtransceiverCallList_IsButtonFlashing(&select->list)) {
        result = LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    return result;
}

static int LocalXtransceiverCallSelect_Key(void *work) {
    LocalTvtCallSelect *select = work;
    int result = LOCAL_XTRANSCEIVER_INPUT_NONE;

    if (LocalXtransceiverCallList_Key(&select->list)) {
        result = LOCAL_XTRANSCEIVER_INPUT_MOVE;
    }
    if (LocalXtransceiverCallList_IsButtonFlashing(&select->list)) {
        result = LOCAL_XTRANSCEIVER_INPUT_DECIDE;
    }
    return result;
}

static void LocalXtransceiverCallSelect_DrawCursor(void *work, BOOL touchMode) {
    LocalTvtCallSelect *select = work;

    LocalXtransceiverCallList_DrawCursor(&select->list, touchMode);
}

static void LocalXtransceiverCallList_Init(LocalTvtCallList *list, const LocalTvtCallSelect *select, HeapID heapId) {
    int i;
    WordSet *wordSet;

    MI_CpuFill8(list, 0, sizeof(LocalTvtCallList));
    list->count = select->setup.count;
    LocalXtransceiverCallScrollBar_Init(&list->scrollBar, select, heapId);
    LocalXtransceiverCallButton_Init(&list->button, select, heapId);
    wordSet = GFL_WordSetSystemCreateDefault(heapId);
    GFL_WordSetLoadStr(wordSet, 1, getPtrToRivalName(select->setup.rival));
    for (i = 0; i < list->count; i++) {
        StrBuf *format = GFL_MsgDataLoadStrbufNew(select->setup.msgData, select->setup.names[i]);
        StrBuf *name = GFL_StrBufCreate(64, heapId);
        BOOL disabled;

        GFL_WordSetFormatStrbuf(wordSet, name, format);
        disabled = select->setup.enabled[i] ? FALSE : TRUE;
        LocalXtransceiverCallItem_Init(&list->items[i], select, select->setup.unit, i, name, select->setup.message,
                                       disabled, heapId);
        GFL_StrBufFree(format);
        GFL_StrBufFree(name);
    }
    GFL_WordSetSystemFree(wordSet);
    GFL_BGSysMoveBGReq(6, BG_MOVE_SET_Y, list->scroll);
}

static void LocalXtransceiverCallList_Exit(LocalTvtCallList *list) {
    int i;

    GFL_BGSysClearScr(6);
    GFL_BGSysLoadScr(6);
    GFL_BGSysMoveBGReq(6, BG_MOVE_SET_Y, 0);
    for (i = 0; i < list->count; i++) {
        LocalXtransceiverCallItem_Exit(&list->items[i]);
    }
    LocalXtransceiverCallButton_Exit(&list->button);
    LocalXtransceiverCallScrollBar_Exit(&list->scrollBar);
    MI_CpuFill8(list, 0, sizeof(LocalTvtCallList));
}

static void LocalXtransceiverCallList_Main(LocalTvtCallList *list) {
    int i;
    BOOL scrolled = FALSE;

    LocalXtransceiverCallButton_Update(&list->button, list);
    if (LocalXtransceiverCallScrollBar_IsMoved(&list->scrollBar)) {
        int range = (list->count - LIST_VISIBLE) * ITEM_HEIGHT;

        list->scroll = (LocalXtransceiverCallScrollBar_GetRate(&list->scrollBar) * range) >> FX32_SHIFT;
        scrolled = TRUE;
    }
    LocalXtransceiverCallScrollBar_Main(&list->scrollBar);
    if (list->changed) {
        list->changed = FALSE;
        if (!LocalXtransceiverCallList_IsAnySelected(list)) {
            for (i = 0; i < list->count; i++) {
                if (!LocalXtransceiverCallItem_IsBright(&list->items[i])) {
                    LocalXtransceiverCallItem_SetBright(&list->items[i], TRUE);
                }
            }
        } else {
            for (i = 0; i < list->count; i++) {
                if (i != LocalXtransceiverCallList_GetSelected(list)) {
                    LocalXtransceiverCallItem_SetBright(&list->items[i], FALSE);
                }
            }
        }
    }
    for (i = 0; i < list->count; i++) {
        LocalXtransceiverCallItem_Update(&list->items[i], list->scroll);
    }
    if (scrolled) {
        GFL_BGSysMoveBGReq(6, BG_MOVE_SET_Y, list->scroll);
    }
}

static void LocalXtransceiverCallList_UpdateButton(LocalTvtCallList *list) {
    LocalXtransceiverCallButton_Main(&list->button);
}

// Selects the person touched, or takes the selection back
static BOOL LocalXtransceiverCallList_Touch(LocalTvtCallList *list) {
    u32 x;
    u32 y;
    int i;
    BOOL wasSelected;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && LocalXtransceiverCallList_GetTouchedItem(list, &list->cursor)) {
        wasSelected = LocalXtransceiverCallItem_IsSelected(&list->items[list->cursor]);
        if (LocalXtransceiverCallItem_SetSelected(&list->items[list->cursor], wasSelected ? FALSE : TRUE)) {
            for (i = 0; i < list->count; i++) {
                if (list->cursor != i) {
                    LocalXtransceiverCallItem_SetSelected(&list->items[i], FALSE);
                }
            }
            if (!wasSelected) {
                GFL_SndSEPlay(SEQ_SE_SYS_69);
            } else {
                GFL_SndSEPlay(SEQ_SE_SYS_70);
            }
            LocalXtransceiverCallItem_StartDecideAnim(&list->items[list->cursor]);
            list->changed = TRUE;
            return TRUE;
        }
    }
    if (LocalXtransceiverCallScrollBar_Touch(&list->scrollBar)) {
        return TRUE;
    }
    return FALSE;
}

// Moves the cursor over the persons and the button, and selects the person or presses the button at the cursor
static BOOL LocalXtransceiverCallList_Key(LocalTvtCallList *list) {
    BOOL anySelected = LocalXtransceiverCallList_IsAnySelected(list);
    BOOL decided = FALSE;
    BOOL moved = FALSE;
    u32 count = list->count;
    int i;
    BOOL wasSelected;

    if (LocalXtransceiverCallButton_IsShown(&list->button)) {
        count++;
    }
    if (anySelected) {
        LocalXtransceiverCallList_GetSelected(list);
    }
    if (list->cursorToButton) {
        list->cursorToButton = FALSE;
        moved = TRUE;
        list->cursor = list->count;
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        list->cursor--;
        if (list->cursor < 0) {
            list->cursor = count - 1;
        }
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        list->cursor++;
        list->cursor %= count;
        GFL_SndSEPlay(SEQ_SE_SELECT1);
        moved = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (list->cursor == list->count) {
            LocalXtransceiverCallButton_Decide(&list->button);
            moved = TRUE;
            decided = TRUE;
            list->changed = TRUE;
        } else {
            wasSelected = LocalXtransceiverCallItem_IsSelected(&list->items[list->cursor]);
            if (LocalXtransceiverCallItem_SetSelected(&list->items[list->cursor], wasSelected ? FALSE : TRUE)) {
                for (i = 0; i < list->count; i++) {
                    if (list->cursor != i) {
                        LocalXtransceiverCallItem_SetSelected(&list->items[i], FALSE);
                    }
                }
                LocalXtransceiverCallItem_StartDecideAnim(&list->items[list->cursor]);
                if (!wasSelected) {
                    list->cursorToButton = TRUE;
                    GFL_SndSEPlay(SEQ_SE_SYS_69);
                } else {
                    GFL_SndSEPlay(SEQ_SE_SYS_70);
                }
                moved = TRUE;
                decided = TRUE;
                list->changed = TRUE;
            }
        }
    }
    if (moved) {
        for (i = 0; i < list->count; i++) {
            if (list->cursor == i) {
                LocalXtransceiverCallItem_SetCursor(&list->items[i], TRUE);
            } else {
                LocalXtransceiverCallItem_SetCursor(&list->items[i], FALSE);
            }
        }
        if (list->count >= LIST_VISIBLE + 1) {
            if (list->cursor <= 0) {
                LocalXtransceiverCallScrollBar_SetTarget(&list->scrollBar, 0);
            } else if (list->cursor >= LIST_VISIBLE) {
                LocalXtransceiverCallScrollBar_SetTarget(&list->scrollBar, FX32_ONE);
            }
        }
        if (list->cursor == list->count) {
            LocalXtransceiverCallButton_SetActive(&list->button, TRUE);
        } else {
            LocalXtransceiverCallButton_SetActive(&list->button, FALSE);
        }
    }
    return decided;
}

static BOOL LocalXtransceiverCallList_GetTouchedItem(LocalTvtCallList *list, int *index) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && x > 8 && x < 224 && y < 168) {
        int item = (y + list->scroll) / ITEM_HEIGHT;

        if (item >= 0 && item < list->count) {
            *index = item;
            return TRUE;
        }
    }
    return FALSE;
}

static int LocalXtransceiverCallList_GetSelected(LocalTvtCallList *list) {
    int i;

    for (i = 0; i < list->count; i++) {
        if (LocalXtransceiverCallItem_IsSelected(&list->items[i])) {
            return i;
        }
    }
    return 0;
}

static BOOL LocalXtransceiverCallList_IsAnySelected(LocalTvtCallList *list) {
    int i;

    for (i = 0; i < list->count; i++) {
        if (LocalXtransceiverCallItem_IsSelected(&list->items[i])) {
            return TRUE;
        }
    }
    return FALSE;
}

// Shows the cursor of the keys, and hides it for the touch screen
static void LocalXtransceiverCallList_DrawCursor(LocalTvtCallList *list, BOOL touchMode) {
    int i;

    if (touchMode == TRUE) {
        for (i = 0; i < list->count; i++) {
            LocalXtransceiverCallItem_SetCursor(&list->items[i], FALSE);
        }
        return;
    }
    for (i = 0; i < list->count; i++) {
        if (list->cursor == i) {
            LocalXtransceiverCallItem_SetCursor(&list->items[i], TRUE);
        } else {
            LocalXtransceiverCallItem_SetCursor(&list->items[i], FALSE);
        }
    }
    if (list->cursor == list->count) {
        LocalXtransceiverCallButton_SetActive(&list->button, TRUE);
    } else {
        LocalXtransceiverCallButton_SetActive(&list->button, FALSE);
    }
    if (list->count >= LIST_VISIBLE + 1) {
        if (list->cursor <= 0) {
            LocalXtransceiverCallScrollBar_SetTarget(&list->scrollBar, 0);
        } else if (list->cursor >= LIST_VISIBLE) {
            LocalXtransceiverCallScrollBar_SetTarget(&list->scrollBar, FX32_ONE);
        }
    }
}

static BOOL LocalXtransceiverCallList_IsButtonFlashing(LocalTvtCallList *list) {
    return LocalXtransceiverCallButton_IsFlashing(&list->button);
}

static BOOL LocalXtransceiverCallList_IsButtonFlashFinished(LocalTvtCallList *list) {
    return LocalXtransceiverCallButton_IsFlashFinished(&list->button);
}

static BOOL LocalXtransceiverCallList_IsScrolling(LocalTvtCallList *list) {
    return LocalXtransceiverCallScrollBar_IsScrolling(&list->scrollBar);
}

static void LocalXtransceiverCallItem_Init(LocalTvtCallItem *item, const LocalTvtCallSelect *select,
                                           CellActorUnit *unit, int index, StrBuf *name, LocalTvtMessage *message,
                                           BOOL disabled, HeapID heapId) {
    ClActorSetup setup;

    MI_CpuFill8(item, 0, sizeof(LocalTvtCallItem));
    item->index = index;
    item->disabled = disabled;
    setup.bgPriority = 3;
    setup.x = 128;
    setup.y = index * ITEM_HEIGHT + 16;
    setup.sequence = LIST_ANIM_PLATE;
    setup.priority = 32;
    item->plate = ClActor_Create(unit, select->chars, select->palette, select->cellAnims, &setup, 1, heapId);
    ClActor_SetVisible(item->plate, TRUE);
    ClActor_SetAutoAnim(item->plate, TRUE);
    setup.x = 18;
    setup.sequence = LIST_ANIM_ICON;
    setup.priority = 16;
    item->icon = ClActor_Create(unit, select->chars, select->palette, select->cellAnims, &setup, 1, heapId);
    ClActor_SetVisible(item->icon, TRUE);
    item->window = BmpWin_CreateDynamic(6, 3, index * 4 + 1, 25, 2, 15, 1);
    LocalXtransceiverMessage_SetColor(message, 0x3c40);
    LocalXtransceiverMessage_SetPosition(message, 6, 0, LOCAL_XTRANSCEIVER_ALIGN_LEFT);
    LocalXtransceiverMessage_Print(message, item->window, name);
    BmpWin_Transfer(item->window);
    LocalXtransceiverCallItem_SetBright(item, TRUE);
}

static void LocalXtransceiverCallItem_Exit(LocalTvtCallItem *item) {
    BmpWin_Free(item->window);
    ClActor_Delete(item->icon);
    ClActor_Delete(item->plate);
    MI_CpuFill8(item, 0, sizeof(LocalTvtCallItem));
}

// Moves the plate with the list
static void LocalXtransceiverCallItem_Update(LocalTvtCallItem *item, u16 scroll) {
    static const u8 sLocalXtransceiverCallItemPlateSequences[] = { LIST_ANIM_PLATE, LIST_ANIM_PLATE_CURSOR };
    ClActorPos pos;
    s16 y;

    if (!ClActor_IsAnimActive(item->plate)) {
        ClActor_SetSequence(item->plate, sLocalXtransceiverCallItemPlateSequences[item->cursor]);
    }
    y = item->index * ITEM_HEIGHT - scroll;
    if (y >= -ITEM_HEIGHT && y <= 160) {
        pos.x = 128;
        pos.y = y + 16;
        ClActor_SetSurfacePos(item->plate, &pos, 1);
        ClActor_SetVisible(item->plate, TRUE);
        pos.x = 18;
        ClActor_SetSurfacePos(item->icon, &pos, 1);
        ClActor_SetVisible(item->icon, TRUE);
        // The position of something the plate has no more
        pos.x = 200;
    }
}

static void LocalXtransceiverCallItem_StartDecideAnim(LocalTvtCallItem *item) {
    ClActor_SetSequence(item->plate, LIST_ANIM_PLATE_DECIDE);
}

// Returns whether it changed, which a person who cannot be called never does
static BOOL LocalXtransceiverCallItem_SetSelected(LocalTvtCallItem *item, BOOL selected) {
    if (item->disabled == TRUE || item->selected == selected) {
        return FALSE;
    }
    item->selected = selected;
    LocalXtransceiverCallItem_SetBright(item, TRUE);
    return TRUE;
}

static BOOL LocalXtransceiverCallItem_IsSelected(LocalTvtCallItem *item) {
    return item->selected;
}

static void LocalXtransceiverCallItem_SetBright(LocalTvtCallItem *item, BOOL bright) {
    item->bright = bright;
    if (bright && !item->disabled) {
        if (item->selected) {
            ClActor_SetSequence(item->icon, LIST_ANIM_ICON_SELECTED);
        } else {
            ClActor_SetSequence(item->icon, LIST_ANIM_ICON);
        }
    } else {
        ClActor_SetSequence(item->icon, LIST_ANIM_ICON_DARK);
    }
}

static BOOL LocalXtransceiverCallItem_IsBright(LocalTvtCallItem *item) {
    return item->bright;
}

static void LocalXtransceiverCallItem_SetCursor(LocalTvtCallItem *item, BOOL cursor) {
    static const u8 sLocalXtransceiverCallItemCursorSequences[] = { LIST_ANIM_PLATE, LIST_ANIM_PLATE_CURSOR };

    item->cursor = cursor;
    if (ClActor_GetSequence(item->plate) != LIST_ANIM_PLATE_DECIDE) {
        ClActor_SetSequence(item->plate, sLocalXtransceiverCallItemCursorSequences[item->cursor]);
    }
}

static void LocalXtransceiverCallScrollBar_Init(LocalTvtCallScrollBar *bar, const LocalTvtCallSelect *select,
                                                HeapID heapId) {
    ClActorSetup setup;

    MI_CpuFill8(bar, 0, sizeof(LocalTvtCallScrollBar));
    if (select->setup.count > LIST_VISIBLE) {
        bar->enabled = TRUE;
    }
    setup.priority = 0;
    setup.bgPriority = 0;
    setup.x = 248;
    setup.y = 24;
    setup.sequence = LIST_ANIM_SCROLL_BAR;
    bar->actor =
        ClActor_Create(select->setup.unit, select->chars, select->palette, select->cellAnims, &setup, 1, heapId);
    if (bar->enabled) {
        ClActor_SetVisible(bar->actor, TRUE);
    } else {
        ClActor_SetVisible(bar->actor, FALSE);
    }
}

static void LocalXtransceiverCallScrollBar_Exit(LocalTvtCallScrollBar *bar) {
    ClActor_Delete(bar->actor);
    MI_CpuFill8(bar, 0, sizeof(LocalTvtCallScrollBar));
}

static void LocalXtransceiverCallScrollBar_Main(LocalTvtCallScrollBar *bar) {
    if (!bar->enabled) {
        return;
    }
    if (bar->moved) {
        ClActorPos pos;

        bar->moved = FALSE;
        pos.x = 248;
        pos.y = bar->pos + 24;
        ClActor_SetSurfacePos(bar->actor, &pos, 1);
    }
    if (bar->scrolling) {
        if (bar->pos > bar->target) {
            if (bar->pos - bar->target < SCROLL_BAR_SPEED) {
                bar->pos = bar->target;
            } else {
                bar->pos -= SCROLL_BAR_SPEED;
            }
        } else if (bar->pos < bar->target) {
            if (bar->target - bar->pos < SCROLL_BAR_SPEED) {
                bar->pos = bar->target;
            } else {
                bar->pos += SCROLL_BAR_SPEED;
            }
        }
        if (bar->target == bar->pos) {
            bar->scrolling = FALSE;
        }
        bar->moved = TRUE;
    }
}

// The player takes the knob and drags it
static BOOL LocalXtransceiverCallScrollBar_Touch(LocalTvtCallScrollBar *bar) {
    u32 x;
    u32 y;
    u32 heldX;
    u32 heldY;
    BOOL touched;
    BOOL held;

    if (!bar->enabled) {
        return FALSE;
    }
    touched = GFL_HIDGetTouchPressedPoint(&x, &y);
    held = GFL_HIDGetTouchHeldPoint(&heldX, &heldY);
    if (touched && x >= 236 && x <= 260 && y >= bar->pos + 12 && y <= bar->pos + 36) {
        bar->held = TRUE;
        ClActor_SetSequence(bar->actor, LIST_ANIM_SCROLL_BAR_HELD);
        GFL_SndSEPlay(SEQ_SE_SYS_45);
        return TRUE;
    }
    if (held && bar->held) {
        if (heldX >= 236 && heldX <= 260 && heldY >= 12 && heldY <= 156) {
            int pos = heldY - 24;

            if (pos > SCROLL_BAR_RANGE) {
                pos = SCROLL_BAR_RANGE;
            } else if (pos < 0) {
                pos = 0;
            }
            bar->pos = pos;
            bar->moved = TRUE;
            return TRUE;
        }
    } else {
        bar->held = FALSE;
        ClActor_SetSequence(bar->actor, LIST_ANIM_SCROLL_BAR);
    }
    return FALSE;
}

static BOOL LocalXtransceiverCallScrollBar_IsScrolling(LocalTvtCallScrollBar *bar) {
    return bar->scrolling;
}

static BOOL LocalXtransceiverCallScrollBar_IsMoved(LocalTvtCallScrollBar *bar) {
    return bar->moved;
}

// How far down the knob is, up to FX32_ONE
static fx32 LocalXtransceiverCallScrollBar_GetRate(LocalTvtCallScrollBar *bar) {
    return (bar->pos << FX32_SHIFT) / SCROLL_BAR_RANGE;
}

static void LocalXtransceiverCallScrollBar_SetTarget(LocalTvtCallScrollBar *bar, fx32 rate) {
    bar->target = (SCROLL_BAR_RANGE * rate) >> FX32_SHIFT;
    bar->scrolling = TRUE;
}

static void LocalXtransceiverCallButton_Init(LocalTvtCallButton *button, const LocalTvtCallSelect *select,
                                             HeapID heapId) {
    MsgData *msgData;

    MI_CpuFill8(button, 0, sizeof(LocalTvtCallButton));
    button->message = select->setup.message;
    button->heapId = heapId;
    button->res = AppTaskMenuRes_Create(4, 7, LocalXtransceiverMessage_GetFont(button->message),
                                        LocalXtransceiverMessage_GetPrintQueue(button->message), heapId);
    button->window = BmpWin_CreateDynamic(4, 1, 21, 21, 2, 15, 1);
    msgData = LocalXtransceiverMessage_GetTalkMessageData(button->message);
    button->callString = GFL_MsgDataLoadStrbufNew(msgData, 1);
    button->promptString = GFL_MsgDataLoadStrbufNew(msgData, 0);
    LocalXtransceiverMessage_SetColor(button->message, 0x44f);
    LocalXtransceiverMessage_Print(button->message, button->window, button->promptString);
    BmpWin_Transfer(button->window);
    LocalXtransceiverMessage_DrawFrame(button->message, button->window);
    GFL_BGSysLoadScr(4);
}

static void LocalXtransceiverCallButton_Exit(LocalTvtCallButton *button) {
    if (button->button != NULL) {
        AppTaskMenuWin_Free(button->button);
        button->button = NULL;
    }
    GFL_StrBufFree(button->promptString);
    GFL_StrBufFree(button->callString);
    BmpWin_Free(button->window);
    GFL_BGSysClearScr(4);
    GFL_BGSysLoadScr(4);
    GFL_BGSysMoveBGReq(4, BG_MOVE_SET_Y, 0);
    AppTaskMenuRes_Free(button->res);
    MI_CpuFill8(button, 0, sizeof(LocalTvtCallButton));
}

static void LocalXtransceiverCallButton_Main(LocalTvtCallButton *button) {
    if (button->button != NULL) {
        if (!AppTaskMenuWin_IsFlashing(button->button) && AppTaskMenuWin_IsTouched(button->button) == TRUE) {
            GFL_SndSEPlay(SEQ_SE_DECIDE1);
            AppTaskMenuWin_SetFlashing(button->button, TRUE);
        }
        AppTaskMenuWin_Update(button->button);
    }
}

// The button is there while a person is selected
static void LocalXtransceiverCallButton_Update(LocalTvtCallButton *button, LocalTvtCallList *list) {
    BOOL shown = LocalXtransceiverCallList_IsAnySelected(list);

    if (button->shown != shown) {
        button->shown = shown;
        LocalXtransceiverCallButton_SetShown(button, shown);
    }
}

static void LocalXtransceiverCallButton_Decide(LocalTvtCallButton *button) {
    GFL_SndSEPlay(SEQ_SE_DECIDE1);
    AppTaskMenuWin_SetFlashing(button->button, TRUE);
}

// Takes the window off the screen, which is copied at the next VBlank
static inline void LocalXtransceiverCallButton_ClearWindow(BmpWin *window) {
    BmpWin_ClearScreen(window);
    GFL_BGSysQueueScrLoad(BmpWin_GetBGIndex(window));
}

static void LocalXtransceiverCallButton_SetShown(LocalTvtCallButton *button, BOOL shown) {
    if (shown) {
        LocalXtransceiverCallButton_ClearWindow(button->window);
        LocalXtransceiverMessage_ClearFrame(button->message, button->window);
        if (button->button == NULL) {
            AppTaskMenuItem item;

            MI_CpuFill8(&item, 0, sizeof(item));
            item.str = button->callString;
            item.color = 0x39e3;
            item.type = 0;
            button->button = AppTaskMenuWin_Create(button->res, &item, 0, 21, 21, button->heapId);
        }
    } else {
        if (button->button != NULL) {
            AppTaskMenuWin_Free(button->button);
            button->button = NULL;
        }
        LocalXtransceiverMessage_SetColor(button->message, 0x44f);
        LocalXtransceiverMessage_Print(button->message, button->window, button->promptString);
        BmpWin_Transfer(button->window);
        LocalXtransceiverMessage_DrawFrame(button->message, button->window);
    }
    GFL_BGSysLoadScr(4);
}

static void LocalXtransceiverCallButton_SetActive(LocalTvtCallButton *button, BOOL active) {
    if (LocalXtransceiverCallButton_IsShown(button)) {
        button->active = active;
        AppTaskMenuWin_SetActive(button->button, active);
    }
}

static BOOL LocalXtransceiverCallButton_IsShown(LocalTvtCallButton *button) {
    if (button->button != NULL) {
        return TRUE;
    }
    return FALSE;
}

static BOOL LocalXtransceiverCallButton_IsFlashing(LocalTvtCallButton *button) {
    if (button->button != NULL) {
        return AppTaskMenuWin_IsFlashing(button->button);
    }
    return FALSE;
}

static BOOL LocalXtransceiverCallButton_IsFlashFinished(LocalTvtCallButton *button) {
    if (button->button != NULL) {
        return AppTaskMenuWin_IsFlashFinished(button->button);
    }
    return FALSE;
}
