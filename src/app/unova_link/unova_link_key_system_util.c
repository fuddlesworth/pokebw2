// The ROM names this file key_system_util.c.
#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/unova_link/unova_link.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"

// Phases of KeySystemList_Update.
enum {
    KEY_LIST_STEP_INPUT = 0,
    KEY_LIST_STEP_BLINK_DECISION = 1,
    KEY_LIST_STEP_DECIDED = 2,
};

// The parts that Unova Link's screens are built from: message windows, menus and lists, the sequence of steps and the
// scenes it runs, text shown as OAM, moves over frames, the scrolling list, particles and palette fades

// The background color index of a PRINT_COLOR
#define COLOR_BACKGROUND(color) ((u8)((color) & 0x1f))

// A window that prints messages, all at once or a character at a time
struct KeySystemMessageWindow {
    u32 padding00;
    Font *font;
    PrintStream *stream;
    TCBExManager *tcbManager;
    WaitIcon *waitIcon;
    BmpWindow *window;
    StringBuf *str;
    // The low 5 bits are the background
    u16 color;
    u16 heapId;
    PrintWindow printWindow;
    PrintQueue *printQueue;
    // KEY_SYSTEM_MSG_*
    u32 mode;
    u16 done;
    u16 hasFrame;
    // Named after the ROM's assert
    KeyCursor *p_keyCursor;
    AppPrintSystemCommon printCommon;
    KeySystemPosition pos;
    // KEY_SYSTEM_ALIGN_*
    u32 align;
};

struct KeySystemMessageWindowGroup {
    u32 count;
    KeySystemMessageWindow *wins[];
};

struct KeySystemMenu {
    BmpWindow *window;
    PrintQueue *printQueue;
    PrintWindow printWindow;
    BmpMenuList *list;
    ListMenuOption *options;
    u32 cancelValue;
};

// The list's windows, in the palette of the setup or the next one for the cursor, which blinks in that palette
// between the list's palettes 1 and 2
struct KeySystemList {
    KeySystemListSetup setup;
    KeySystemMessageWindow *wins[KEY_SYSTEM_LIST_MAX];
    u32 state;
    BOOL decided;
    BOOL changed;
    int cursor;
    u16 palettes[3][16];
    u16 colors[16];
    u16 angle;
    u16 timer;
};

// The steps run as a stack: a step that pushes another runs again once that one is popped
typedef struct {
    KeySystemSequenceFunction func;
    int state;
    u32 padding8;
} KeySystemSequenceEntry;

struct KeySystemSequence {
    void *work;
    int current;
    u32 depth;
    KeySystemSequenceEntry entries[];
};

enum {
    KEY_SYSTEM_SCENE_NONE,
    KEY_SYSTEM_SCENE_INIT,
    KEY_SYSTEM_SCENE_MAIN,
    KEY_SYSTEM_SCENE_IDLE,
    KEY_SYSTEM_SCENE_EXIT,
    KEY_SYSTEM_SCENE_FREE,
};

struct KeySystemScene {
    void *work;
    // KEY_SYSTEM_SCENE_*
    u32 state;
    KeySystemSceneFuncs funcs;
    u16 heapId;
};

// Text printed into a bitmap that is shown as OAM
struct KeySystemOamText {
    GFLBitmap *bitmap;
    u16 color;
    BOOL printing;
    KeySystemPosition pos;
    u32 align;
    StringBuf *str;
    BmpOamActor *actor;
    PrintQueue *printQueue;
};

struct KeySystemScrollList {
    FrameList *list;
    KeySystemScrollListSetup setup;
    StringBuf *str;
    BOOL started;
};

#define PARTICLE_WORK_SIZE 0x4800

struct KeySystemParticle {
    ParticleSystem *system;
    u32 padding4;
    void *work;
};

static void KeySystemMessageWindow_Print(KeySystemMessageWindow *p_work, u32 mode);
static void KeySystemMessageWindow_SetPaletteNumber(KeySystemMessageWindow *win, u8 palette);
static void KeySystem_CalculationTextPosition(u32 align, const KeySystemPosition *pos, GFLBitmap *bitmap,
                                              const StringBuf *str, Font *font, KeySystemPosition *out);
static KeySystemSequenceEntry *KeySystemSequence_GetEntry(KeySystemSequence *seq, int index);
static void KeySystemScrollList_PrintItem(void *work, u32 index, PrintWindow *printWindow, s16 y, BOOL firstBG);
static void KeySystemScrollList_Select(void *work, u32 index, BOOL moved);
static void KeySystemScrollList_Scroll(void *work, s16 delta);
static void KeySystem_BlendColor(u32 type, u16 *dest, u16 angle, u8 palette, u8 index, u16 from, u16 to);

const u8 data_ov332_021c8d64[4] = { 10, 21, 0, 0 };

static const FrameListTouch sScrollListTouch[] = {
    { { TOUCH_RECT_END, 0, 0, 0 }, 0 },
};

static const FrameListCallbacks sScrollListCallbacks = {
    KeySystemScrollList_PrintItem,
    KeySystemScrollList_Select,
    KeySystemScrollList_Scroll,
};

static const FrameListSetup sScrollListSetup = {
    { 0, FRAMELIST_BG_NONE, 2, 4, 28, 5, 1, 1, 26, 2, 0, 20, 20, 10, 8, 5, 4, 0, 1, 0 },
    0,
    1,
    0,
    0,
    0,
    sScrollListTouch,
    NULL,
    NULL,
};

static const BmpMenuListHeader sMenuListHeader = {
    NULL, NULL, NULL, 0, 0, 0, 13, 0, 3, 1, 15, 2, 0, 1, 0, 0, 0, NULL, 12, 13, NULL, NULL, NULL, NULL, 20,
};

KeySystemMessageWindow *KeySystemMessageWindow_Create(u16 bg, u16 x, u16 y, u16 width, u16 height, u16 palette,
                                                      Font *font, HeapID heapId) {
    KeySystemMessageWindow *win =
        GFL_HeapAllocate(heapId, sizeof(KeySystemMessageWindow), FALSE, "key_system_util.c", 98);

    MI_CpuFill8(win, 0, sizeof(KeySystemMessageWindow));
    win->font = font;
    win->printQueue = PrintQueue_CreateDefault(heapId);
    win->mode = KEY_SYSTEM_MESSAGE_IDLE;
    win->heapId = heapId;
    win->str = GFL_StringBufCreate(0x300, heapId);
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->printWindow.window = win->window;
    win->printWindow.flushPending = FALSE;
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), COLOR_BACKGROUND(win->color));
    BmpWindow_FlushChar(win->window);
    BmpWindow_FlushMap(win->window);
    win->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 32);
    return win;
}

void KeySystemMessageWindow_Free(KeySystemMessageWindow *win) {
    if (win->stream != NULL) {
        PrintStream_Delete(win->stream);
        win->stream = NULL;
    }
    if (win->waitIcon != NULL) {
        WaitIcon_Free(win->waitIcon);
        win->waitIcon = NULL;
    }
    if (win->p_keyCursor != NULL) {
        KeyCursor_Free(win->p_keyCursor);
    }
    GFL_TCBExManagerFree(win->tcbManager);
    KeySystemMessageWindow_ClearFrame(win);
    BmpWindow_Free(win->window);
    GFL_StringBufFree(win->str);
    PrintQueue_Free(win->printQueue);
    GFL_HeapFree(win);
}

void KeySystemMessageWindow_Update(KeySystemMessageWindow *win) {
    BOOL done;

    PrintQueue_Main(win->printQueue);
    switch (win->mode) {
    case KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON:
        PrintWindow_Flush(&win->printWindow, win->printQueue);
        break;
    case KEY_SYSTEM_MESSAGE_PRINT:
        PrintWindow_Flush(&win->printWindow, win->printQueue);
        win->done = !win->printWindow.flushPending;
        break;
    case KEY_SYSTEM_MESSAGE_STREAM:
    case KEY_SYSTEM_MESSAGE_STREAM_FAST:
        if (win->stream != NULL) {
            if (win->p_keyCursor != NULL) {
                KeyCursor_Update(win->p_keyCursor, win->stream, win->window);
            }
            if (AppPrintSystemCommon_Update(&win->printCommon, win->stream)) {
                win->done = TRUE;
            }
        }
        break;
    case KEY_SYSTEM_MESSAGE_STREAM_NO_CURSOR:
        if (win->stream != NULL) {
            done = FALSE;
            if (win->p_keyCursor != NULL) {
                KeyCursor_Update(win->p_keyCursor, win->stream, win->window);
                done = AppPrintSystemCommon_Update(&win->printCommon, win->stream);
            }
            if (done) {
                win->done = TRUE;
            }
        }
        break;
    case KEY_SYSTEM_MESSAGE_IDLE:
        break;
    }
    GFL_TCBExManagerUpdate(win->tcbManager);
}

void KeySystemMessageWindow_PrintMessage(KeySystemMessageWindow *win, MessageData *messageData, u32 messageId,
                                         u32 mode) {
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->str);
    KeySystemMessageWindow_Print(win, mode);
}

void KeySystemMessageWindow_PrintString(KeySystemMessageWindow *win, const StringBuf *str, u32 mode) {
    GFL_StringBufCopy(win->str, str);
    KeySystemMessageWindow_Print(win, mode);
}

void KeySystemMessageWindow_SetColor(KeySystemMessageWindow *win, u16 color) {
    win->color = color;
}

void KeySystemMessageWindow_SetPosition(KeySystemMessageWindow *win, s32 x, s32 y, u32 align) {
    win->pos.x = x;
    win->pos.y = y;
    win->align = align;
}

static void KeySystemMessageWindow_Print(KeySystemMessageWindow *p_work, u32 mode) {
    KeySystemPosition pos;
    s32 wait;

    PrintQueue_Clear(p_work->printQueue);
    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->window), COLOR_BACKGROUND(p_work->color));
    if (p_work->stream != NULL) {
        PrintStream_Delete(p_work->stream);
        p_work->stream = NULL;
    }
    if (p_work->p_keyCursor != NULL) {
        KeyCursor_Free(p_work->p_keyCursor);
        p_work->p_keyCursor = NULL;
    }
    KeySystemMessageWindow_StopWaitIcon(p_work);
    KeySystem_CalculationTextPosition(p_work->align, &p_work->pos, BmpWindow_GetBitmap(p_work->window), p_work->str,
                                      p_work->font, &pos);
    switch (mode) {
    case KEY_SYSTEM_MESSAGE_PRINT_WAIT_ICON:
        p_work->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), p_work->window, COLOR_BACKGROUND(p_work->color),
                                           16, p_work->heapId);
        PrintWindow_Print(&p_work->printWindow, p_work->printQueue, pos.x, pos.y, p_work->str, p_work->font,
                          p_work->color);
        p_work->mode = KEY_SYSTEM_MESSAGE_PRINT;
        break;
    case KEY_SYSTEM_MESSAGE_PRINT:
        PrintWindow_Print(&p_work->printWindow, p_work->printQueue, pos.x, pos.y, p_work->str, p_work->font,
                          p_work->color);
        p_work->mode = KEY_SYSTEM_MESSAGE_PRINT;
        break;
    case KEY_SYSTEM_MESSAGE_STREAM_FAST:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(p_work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&p_work->printCommon, 0x402);
        p_work->p_keyCursor = KeyCursor_Create(COLOR_BACKGROUND(p_work->color), 1, 0, p_work->heapId);
        wait = TextSpeed_GetWait(1);
        p_work->stream = PrintStream_Create(p_work->window, pos.x, pos.y, p_work->str, p_work->font, wait,
                                            p_work->tcbManager, 0, p_work->heapId, COLOR_BACKGROUND(p_work->color));
        p_work->mode = KEY_SYSTEM_MESSAGE_STREAM;
        break;
    case KEY_SYSTEM_MESSAGE_STREAM:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(p_work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&p_work->printCommon, 2);
        p_work->p_keyCursor = KeyCursor_Create(COLOR_BACKGROUND(p_work->color), 1, 0, p_work->heapId);
        wait = TextSpeed_GetCurrentWait();
        p_work->stream = PrintStream_Create(p_work->window, pos.x, pos.y, p_work->str, p_work->font, wait,
                                            p_work->tcbManager, 0, p_work->heapId, COLOR_BACKGROUND(p_work->color));
        p_work->mode = KEY_SYSTEM_MESSAGE_STREAM;
        break;
    case KEY_SYSTEM_MESSAGE_STREAM_NO_CURSOR:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(p_work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&p_work->printCommon, 2);
        wait = TextSpeed_GetCurrentWait();
        p_work->stream = PrintStream_Create(p_work->window, pos.x, pos.y, p_work->str, p_work->font, wait,
                                            p_work->tcbManager, 0, p_work->heapId, COLOR_BACKGROUND(p_work->color));
        p_work->mode = KEY_SYSTEM_MESSAGE_STREAM_NO_CURSOR;
        break;
    }
    p_work->done = FALSE;
}

BOOL KeySystemMessageWindow_IsDone(KeySystemMessageWindow *win) {
    return win->done;
}

void KeySystemMessageWindow_StopWaitIcon(KeySystemMessageWindow *win) {
    win->done = TRUE;
    if (win->waitIcon != NULL) {
        WaitIcon_Free(win->waitIcon);
        win->waitIcon = NULL;
        BmpWindow_FlushMap(win->window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win->window));
    }
}

void KeySystemMessageWindow_DrawFrame(KeySystemMessageWindow *win, u16 frameChar, u8 framePalette) {
    BmpWindow_DrawFrame(win->window, WINDOW_FRAME_TRANSFER_NONE, frameChar, framePalette);
    win->hasFrame = TRUE;
}

void KeySystemMessageWindow_Clear(KeySystemMessageWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), COLOR_BACKGROUND(win->color));
}

void KeySystemMessageWindow_ClearFrame(KeySystemMessageWindow *win) {
    if (win->hasFrame) {
        BmpWindow_ClearFrame(win->window, WINDOW_FRAME_TRANSFER_NONE);
        win->hasFrame = FALSE;
    } else {
        BmpWindow_ClearScreen(win->window);
    }
}

static void KeySystemMessageWindow_SetPaletteNumber(KeySystemMessageWindow *win, u8 palette) {
    u8 x = BmpWindow_GetPositionX(win->window);
    u8 y = BmpWindow_GetPositionY(win->window);
    u8 width = BmpWindow_GetSizeX(win->window);
    u8 height = BmpWindow_GetSizeY(win->window);

    if (win->hasFrame) {
        x--;
        y--;
        width += 2;
        height += 2;
    }
    GFL_BGSystemSetScriptPaletteNumber(BmpWindow_GetBGIndex(win->window), x, y, width, height, palette);
}

void KeySystemMessageWindow_CreateCursor(KeySystemMessageWindow *win) {
    if (win->p_keyCursor == NULL) {
        win->p_keyCursor = KeyCursor_Create(COLOR_BACKGROUND(win->color), 1, 0, win->heapId);
    }
}

static void KeySystem_CalculationTextPosition(u32 align, const KeySystemPosition *pos, GFLBitmap *bitmap,
                                              const StringBuf *str, Font *font, KeySystemPosition *out) {
    u32 x;
    u32 y;
    s32 right;

    switch (align) {
    case KEY_SYSTEM_ALIGN_TOP_LEFT:
        *out = *pos;
        break;
    case KEY_SYSTEM_ALIGN_CENTER:
        x = GFL_BitmapGetWidth(bitmap) / 2;
        y = GFL_BitmapGetHeight(bitmap) / 2;
        x -= GFL_FontGetBlockWidth(str, font, 0) / 2;
        y -= GFL_FontGetBlockHeight(str, font) / 2;
        out->x = x + pos->x;
        out->y = y + pos->y;
        break;
    case KEY_SYSTEM_ALIGN_CENTER_Y:
        y = GFL_BitmapGetHeight(bitmap) / 2;
        y -= GFL_FontGetBlockHeight(str, font) / 2;
        out->x = pos->x;
        out->y = y + pos->y;
        break;
    case KEY_SYSTEM_ALIGN_RIGHT:
        right = GFL_BitmapGetWidth(bitmap) - GFL_FontGetBlockWidth(str, font, 0);
        if (right < 0) {
            right = 0;
        }
        out->x = right + pos->x;
        out->y = pos->y;
        break;
    }
}

KeySystemMessageWindowGroup *KeySystemMessageWindowGroup_Create(const KeySystemMessageWindowTemplate *templates,
                                                                u16 count, u16 bg, u16 palette, Font *font,
                                                                MessageData *messageData, HeapID heapId) {
    KeySystemMessageWindowGroup *group = GFL_HeapAllocate(
        heapId, sizeof(KeySystemMessageWindow *) * count + sizeof(u32), TRUE, "key_system_util.c", 605);
    u32 i;

    group->count = count;
    for (i = 0; i < group->count; i++) {
        const KeySystemMessageWindowTemplate *template = &templates[i];

        group->wins[i] = KeySystemMessageWindow_Create(bg, template->x, template->y, template->width, template->height,
                                                       palette, font, heapId);
        KeySystemMessageWindow_SetColor(group->wins[i], PRINT_COLOR(1, 2, 0));
        KeySystemMessageWindow_PrintMessage(group->wins[i], messageData, template->messageId, KEY_SYSTEM_MESSAGE_PRINT);
    }
    return group;
}

void KeySystemMessageWindowGroup_Free(KeySystemMessageWindowGroup *group) {
    u32 i;

    for (i = 0; i < group->count; i++) {
        KeySystemMessageWindow_Free(group->wins[i]);
    }
    GFL_HeapFree(group);
}

void KeySystemMessageWindowGroup_Update(KeySystemMessageWindowGroup *group) {
    u32 i;

    for (i = 0; i < group->count; i++) {
        KeySystemMessageWindow_Update(group->wins[i]);
    }
}

BOOL KeySystemMessageWindowGroup_IsDone(KeySystemMessageWindowGroup *group) {
    BOOL done = TRUE;
    u32 i;

    for (i = 0; i < group->count; i++) {
        // BUG: TRUE ORed with anything stays TRUE, so the windows are never waited for
#ifdef BUGFIX
        done &= KeySystemMessageWindow_IsDone(group->wins[i]);
#else
        done |= KeySystemMessageWindow_IsDone(group->wins[i]);
#endif
    }
    return done;
}

KeySystemMenu *KeySystemMenu_Create(const KeySystemMenuSetup *setup, HeapID heapId) {
    u8 height = setup->count * 2;

    return KeySystemMenu_CreateAt(setup, 21, 17 - height, 10, height, heapId);
}

KeySystemMenu *KeySystemMenu_CreateAt(const KeySystemMenuSetup *setup, u8 x, u8 y, u8 width, u8 height, HeapID heapId) {
    u32 i;
    KeySystemMenu *menu = GFL_HeapAllocate(heapId, sizeof(KeySystemMenu), FALSE, "key_system_util.c", 741);
    BmpMenuListHeader header;

    MI_CpuFill8(menu, 0, sizeof(KeySystemMenu));
    menu->printQueue = setup->printQueue;
    menu->cancelValue = setup->cancelValue;
    menu->window = BmpWindow_CreateDynamic(setup->bg, x, y, width, height, setup->palette, TRUE);
    BmpWindow_DrawFrame(menu->window, WINDOW_FRAME_TRANSFER_NONE, setup->frameChar, setup->framePalette);
    BmpWindow_FlushChar(menu->window);
    BmpWindow_FlushMap(menu->window);
    menu->printWindow.window = menu->window;
    menu->printWindow.flushPending = FALSE;
    menu->options = ListMenuCore_CreateOptionList(setup->count, heapId);
    for (i = 0; i < setup->count; i++) {
        ListMenuCore_AppendMessageOption(menu->options, setup->messageData, setup->messageIds[i], i, heapId);
    }
    header = sMenuListHeader;
    header.options = menu->options;
    header.count = setup->count;
    header.maxShown = setup->count;
    header.messageData = setup->messageData;
    header.printWindow = &menu->printWindow;
    header.queue = setup->printQueue;
    header.font = setup->font;
    menu->list = BmpMenuList_Create(&header, 0, setup->cursor, heapId);
    BmpMenuList_LoadCursor(menu->list, heapId);
    if (setup->cancelable) {
        BmpMenuList_SetCancelDisabled(menu->list, FALSE);
    } else {
        BmpMenuList_SetCancelDisabled(menu->list, TRUE);
    }
    return menu;
}

void KeySystemMenu_Free(KeySystemMenu *menu) {
    BmpMenuList_Free(menu->list, NULL, NULL);
    ListMenuCore_FreeOptionList(menu->options);
    BmpWindow_ClearFrame(menu->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_ClearScreen(menu->window);
    BmpWindow_Free(menu->window);
    GFL_HeapFree(menu);
}

s32 KeySystemMenu_Update(KeySystemMenu *menu) {
    s32 result;

    KeySystemMenu_UpdatePrint(menu);
    result = BmpMenuList_Update(menu->list);
    if (result == BMPMENULIST_CANCEL) {
        result = menu->cancelValue;
    }
    return result;
}

BOOL KeySystemMenu_UpdatePrint(KeySystemMenu *menu) {
    PrintWindow_Flush(&menu->printWindow, menu->printQueue);
    if (!menu->printWindow.flushPending) {
        return TRUE;
    }
    return FALSE;
}

KeySystemList *KeySystemList_Create(const KeySystemListSetup *setup, HeapID heapId) {
    KeySystemList *list = GFL_HeapAllocate(heapId, sizeof(KeySystemList), TRUE, "key_system_util.c", 932);
    NNSG2dPaletteData *palette;
    void *file;
    u16 *colors;
    u32 i;

    list->setup = *setup;
    list->cursor = setup->cursor;
    file = GFL_G2DIOReadNCLR(ARCID_KEY_SYSTEM, 1, &palette, heapId);
    colors = palette->pRawData;
    MI_CpuCopy8(&colors[0], list->palettes[0], sizeof(list->palettes[0]));
    MI_CpuCopy8(&colors[16], list->palettes[1], sizeof(list->palettes[1]));
    MI_CpuCopy8(&colors[32], list->palettes[2], sizeof(list->palettes[2]));
    GFL_HeapFree(file);
    for (i = 0; i < setup->count; i++) {
        list->wins[i] =
            KeySystemMessageWindow_Create(setup->bg, setup->items[i].x, setup->items[i].y, setup->items[i].width,
                                          setup->items[i].height, setup->palette, setup->font, heapId);
        KeySystemMessageWindow_SetColor(list->wins[i], PRINT_COLOR(14, 15, 1));
        KeySystemMessageWindow_Clear(list->wins[i]);
        KeySystemMessageWindow_DrawFrame(list->wins[i], setup->frameChar, setup->palette);
        KeySystemMessageWindow_PrintMessage(list->wins[i], setup->messageData, setup->items[i].messageId,
                                            KEY_SYSTEM_MESSAGE_PRINT);
    }
    KeySystemMessageWindow_SetPaletteNumber(list->wins[list->cursor], setup->palette + 1);
    return list;
}

void KeySystemList_Free(KeySystemList *list) {
    u32 i;

    for (i = 0; i < list->setup.count; i++) {
        KeySystemMessageWindow_Free(list->wins[i]);
    }
    GFL_HeapFree(list);
}

void KeySystemList_Update(KeySystemList *list) {
    BOOL moved = FALSE;
    BOOL decided;
    u8 palette;
    u32 repeat;
    u32 pressed;
    u32 i;

    list->changed = FALSE;
    switch (list->state) {
    case KEY_LIST_STEP_INPUT:
        repeat = GCTX_HIDGetTypedKeys();
        pressed = GCTX_HIDGetPressedKeys();
        decided = FALSE;
        if (repeat & PAD_KEY_UP) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            list->cursor--;
            list->cursor = list->cursor < 0 ? list->setup.count - 1 : list->cursor;
            moved = TRUE;
        } else if (repeat & PAD_KEY_DOWN) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            list->cursor++;
            list->cursor %= list->setup.count;
            moved = TRUE;
        } else if (pressed & PAD_BUTTON_A) {
            decided = TRUE;
            if (list->setup.select != NULL && !list->setup.select(list->cursor, list->setup.arg)) {
                decided = FALSE;
            }
            if (decided) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            } else {
                GFL_SoundSEPlay(SEQ_SE_BEEP);
            }
        } else if (pressed & PAD_BUTTON_B) {
            decided = TRUE;
            list->cursor = list->setup.count - 1;
            list->changed = TRUE;
            GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        }
        if (list->angle + 0x400 >= 0x10000) {
            list->angle = list->angle + 0x400 - 0x10000;
        } else {
            list->angle += 0x400;
        }
        if (moved) {
            for (i = 0; i < list->setup.count; i++) {
                if (i == list->cursor) {
                    palette = list->setup.palette + 1;
                } else {
                    palette = list->setup.palette;
                }
                KeySystemMessageWindow_SetPaletteNumber(list->wins[i], palette);
            }
            list->changed = TRUE;
            list->angle = 0;
            GFL_BGSystemQueueScriptLoad(list->setup.bg);
        }
        if (decided) {
            for (i = 0; i < list->setup.count; i++) {
                KeySystemMessageWindow_SetPaletteNumber(list->wins[i], list->setup.palette);
            }
            GFL_BGSystemUploadStdPalette(list->setup.bg, list->palettes[1], sizeof(list->palettes[1]),
                                         (list->setup.palette + 1) * 32);
            list->state++;
            list->angle = 0;
            list->timer = 0;
        }
        break;
    case KEY_LIST_STEP_BLINK_DECISION:
        if ((list->timer / 4) % 2) {
            palette = list->setup.palette + 1;
        } else {
            palette = list->setup.palette;
        }
        KeySystemMessageWindow_SetPaletteNumber(list->wins[list->cursor], palette);
        GFL_BGSystemQueueScriptLoad(list->setup.bg);
        list->angle = 0;
        if (list->timer++ > 16) {
            list->state++;
        }
        break;
    case KEY_LIST_STEP_DECIDED:
        list->decided = TRUE;
        break;
    }
}

void KeySystemList_Draw(KeySystemList *list) {
    u32 i;
    int j;

    for (i = 0; i < list->setup.count; i++) {
        KeySystemMessageWindow_Update(list->wins[i]);
    }
    for (j = 0; j < 16; j++) {
        KeySystem_BlendColor(15, &list->colors[j], list->angle, list->setup.palette + 1, j, list->palettes[2][j],
                             list->palettes[1][j]);
    }
}

BOOL KeySystemList_IsPrinted(KeySystemList *list) {
    BOOL done = TRUE;
    u32 i;

    for (i = 0; i < list->setup.count; i++) {
        // BUG: The same as in KeySystemMessageWindowGroup_IsDone
#ifdef BUGFIX
        done &= KeySystemMessageWindow_IsDone(list->wins[i]);
#else
        done |= KeySystemMessageWindow_IsDone(list->wins[i]);
#endif
    }
    return done;
}

BOOL KeySystemList_IsDecided(KeySystemList *list) {
    return list->decided;
}

// Takes a choice back, to choose again
void KeySystemList_Reset(KeySystemList *list) {
    list->state = KEY_LIST_STEP_INPUT;
    list->decided = FALSE;
    KeySystemMessageWindow_SetPaletteNumber(list->wins[list->cursor], list->setup.palette + 1);
    GFL_BGSystemQueueScriptLoad(list->setup.bg);
}

const KeySystemListSetup *KeySystemList_GetSetup(KeySystemList *list) {
    return &list->setup;
}

u32 KeySystemList_GetCursor(KeySystemList *list) {
    return list->cursor;
}

BOOL KeySystemList_IsChanged(KeySystemList *list) {
    return list->changed;
}

KeySystemSequence *KeySystemSequence_Create(u32 depth, void *data, KeySystemSequenceFunction func, HeapID heapId) {
    u32 size = sizeof(KeySystemSequenceEntry) * (depth + 1);
    KeySystemSequence *seq = GFL_HeapAllocate(heapId, size, FALSE, "key_system_util.c", 1294);

    MI_CpuFill8(seq, 0, size);
    seq->work = data;
    seq->depth = depth;
    KeySystemSequence_Set(seq, func);
    return seq;
}

void KeySystemSequence_Free(KeySystemSequence *seq) {
    GFL_HeapFree(seq);
}

void KeySystemSequence_Run(KeySystemSequence *seq) {
    KeySystemSequenceEntry *entry = KeySystemSequence_GetEntry(seq, seq->current);

    if (entry->func != NULL) {
        entry->func(seq, &entry->state, seq->work);
    }
}

BOOL KeySystemSequence_IsEmpty(KeySystemSequence *seq) {
    BOOL empty = FALSE;

    if (KeySystemSequence_GetEntry(seq, 0)->func == NULL) {
        empty = TRUE;
    }
    return empty;
}

void KeySystemSequence_Set(KeySystemSequence *seq, KeySystemSequenceFunction func) {
    KeySystemSequenceEntry *entry = KeySystemSequence_GetEntry(seq, seq->current);

    MI_CpuFill8(entry, 0, sizeof(KeySystemSequenceEntry));
    entry->func = func;
}

void KeySystemSequence_Push(KeySystemSequence *seq, KeySystemSequenceFunction func) {
    if (KeySystemSequence_GetEntry(seq, seq->current)->func != NULL) {
        seq->current++;
    }
    KeySystemSequence_Set(seq, func);
}

void KeySystemSequence_Reset(KeySystemSequence *seq) {
    seq->current = 0;
    KeySystemSequence_Set(seq, NULL);
}

void KeySystemSequence_Pop(KeySystemSequence *seq) {
    KeySystemSequence_Set(seq, NULL);
    if (seq->current > 0) {
        seq->current--;
    }
}

BOOL KeySystemSequence_IsCurrent(KeySystemSequence *seq, KeySystemSequenceFunction func) {
    if (KeySystemSequence_GetEntry(seq, seq->current)->func == func) {
        return TRUE;
    }
    return FALSE;
}

void KeySystemSequence_AddState(KeySystemSequence *seq, int add) {
    KeySystemSequence_GetEntry(seq, seq->current)->state += add;
}

void KeySystemSequence_PopTo(KeySystemSequence *seq, KeySystemSequenceFunction func) {
    while (seq->current > 0) {
        if (KeySystemSequence_GetEntry(seq, seq->current)->func == func) {
            break;
        }
        KeySystemSequence_Pop(seq);
    }
}

static KeySystemSequenceEntry *KeySystemSequence_GetEntry(KeySystemSequence *seq, int index) {
    return &seq->entries[index];
}

KeySystemScene *KeySystemScene_Create(void *data, HeapID heapId) {
    KeySystemScene *scene = GFL_HeapAllocate(heapId, sizeof(KeySystemScene), TRUE, "key_system_util.c", 1561);

    scene->work = data;
    return scene;
}

void KeySystemScene_Free(KeySystemScene *scene) {
    GFL_HeapFree(scene);
}

void KeySystemScene_Update(KeySystemScene *scene) {
    switch (scene->state) {
    case KEY_SYSTEM_SCENE_NONE:
        break;
    case KEY_SYSTEM_SCENE_INIT:
        if (scene->funcs.init != NULL) {
            scene->funcs.init(scene->work, scene->heapId);
        }
        scene->state = KEY_SYSTEM_SCENE_MAIN;
    case KEY_SYSTEM_SCENE_MAIN:
        if (scene->funcs.main == NULL || scene->funcs.main(scene->work)) {
            scene->state = KEY_SYSTEM_SCENE_IDLE;
        }
        break;
    case KEY_SYSTEM_SCENE_IDLE:
        break;
    case KEY_SYSTEM_SCENE_EXIT:
        if (scene->funcs.exit != NULL) {
            scene->funcs.exit(scene->work);
        }
        scene->state = KEY_SYSTEM_SCENE_FREE;
    case KEY_SYSTEM_SCENE_FREE:
        if (scene->funcs.free != NULL) {
            scene->funcs.free(scene->work);
        }
        scene->state = KEY_SYSTEM_SCENE_NONE;
        break;
    }
}

void KeySystemScene_Start(KeySystemScene *scene, const KeySystemSceneFuncs *funcs, HeapID heapId) {
    if (scene->state == KEY_SYSTEM_SCENE_NONE) {
        scene->funcs = *funcs;
        scene->heapId = heapId;
        scene->state = KEY_SYSTEM_SCENE_INIT;
    }
}

void KeySystemScene_RequestEnd(KeySystemScene *scene) {
    if (scene->state == KEY_SYSTEM_SCENE_IDLE) {
        scene->state = KEY_SYSTEM_SCENE_EXIT;
    }
}

BOOL KeySystemScene_IsIdle(KeySystemScene *scene) {
    BOOL idle = TRUE;

    if (scene->state != KEY_SYSTEM_SCENE_NONE && scene->state != KEY_SYSTEM_SCENE_IDLE) {
        idle = FALSE;
    }
    return idle;
}

void KeySystemScene_Abort(KeySystemScene *scene) {
    if (scene->state == KEY_SYSTEM_SCENE_IDLE) {
        if (scene->funcs.exit != NULL) {
            scene->funcs.exit(scene->work);
        }
        scene->state = KEY_SYSTEM_SCENE_NONE;
    }
}

KeySystemOamText *KeySystemOamText_Create(const CellActorSetup *setup, u16 width, u16 height, u32 palette,
                                          u8 paletteOffset, u32 surface, BmpOamSystem *oamSystem, HeapID heapId) {
    KeySystemOamText *text = GFL_HeapAllocate(heapId, sizeof(KeySystemOamText), FALSE, "key_system_util.c", 1742);
    BmpOamActorSetup actorSetup;

    MI_CpuFill8(text, 0, sizeof(KeySystemOamText));
    text->printQueue = PrintQueue_CreateDefault(heapId);
    text->str = GFL_StringBufCreate(128, heapId);
    text->bitmap = GFL_BitmapCreate(width, height, 32, heapId);
    MI_CpuFill8(&actorSetup, 0, sizeof(BmpOamActorSetup));
    actorSetup.bitmap = text->bitmap;
    actorSetup.x = setup->x;
    actorSetup.y = setup->y;
    actorSetup.palette = palette;
    actorSetup.priority = setup->priority;
    actorSetup.surface = surface;
    actorSetup.vramType = surface;
    actorSetup.bgPriority = setup->bgPriority;
    actorSetup.paletteOffset = paletteOffset;
    text->actor = BmpOam_ActorAdd(oamSystem, &actorSetup);
    return text;
}

void KeySystemOamText_Free(KeySystemOamText *text) {
    BmpOam_ActorDel(text->actor);
    GFL_BitmapFree(text->bitmap);
    GFL_StringBufFree(text->str);
    PrintQueue_Free(text->printQueue);
    GFL_HeapFree(text);
}

void KeySystemOamText_Print(KeySystemOamText *text, MessageData *messageData, u32 messageId, Font *font) {
    KeySystemPosition pos;

    GFL_BitmapFill(text->bitmap, COLOR_BACKGROUND(text->color));
    GFL_MessageDataLoadStringBuffer(messageData, messageId, text->str);
    KeySystem_CalculationTextPosition(text->align, &text->pos, text->bitmap, text->str, font, &pos);
    PrintQueue_PrintColor(text->printQueue, text->bitmap, pos.x, pos.y, text->str, font, text->color);
    text->printing = TRUE;
}

void KeySystemOamText_SetColor(KeySystemOamText *text, u16 color) {
    text->color = color;
}

void KeySystemOamText_Update(KeySystemOamText *text) {
    PrintQueue_Main(text->printQueue);
    if (text->printing && !PrintQueue_IsBitmapPending(text->printQueue, text->bitmap)) {
        BmpOam_ActorBmpTrans(text->actor);
        text->printing = FALSE;
    }
}

BOOL KeySystemOamText_IsDone(KeySystemOamText *text) {
    if (!text->printing) {
        return TRUE;
    }
    return FALSE;
}

BmpOamActor *KeySystemOamText_GetActor(KeySystemOamText *text) {
    return text->actor;
}

void KeySystemTween_Init(KeySystemTween *tween, const KeySystemPosition *start, const KeySystemPosition *end,
                         int frames) {
    tween->pos = *start;
    tween->start = *start;
    tween->end = *end;
    tween->frames = frames;
    if (frames != 0) {
        tween->stepX = FX32_CONST(tween->end.x - tween->start.x) / frames;
        tween->stepY = FX32_CONST(tween->end.y - tween->start.y) / frames;
        tween->frame = 0;
    } else {
        tween->frame = frames - 2;
    }
}

BOOL KeySystemTween_Update(KeySystemTween *tween) {
    if (tween->frame < tween->frames - 1) {
        tween->frame++;
        tween->pos.x = tween->start.x + ((tween->stepX * tween->frame) >> FX32_SHIFT);
        tween->pos.y = tween->start.y + ((tween->stepY * tween->frame) >> FX32_SHIFT);
        return FALSE;
    }
    tween->pos = tween->end;
    return TRUE;
}

void KeySystemTween_GetPosition(const KeySystemTween *tween, CellActorPosition *pos) {
    pos->x = tween->pos.x;
    pos->y = tween->pos.y;
}

void KeySystemAccelMove_Init(KeySystemAccelMove *move, const KeySystemPosition *start, const KeySystemPosition *end,
                             fx32 speed, int frames) {
    fx32 distance;
    fx32 accel;

    VEC_Set(&move->pos, FX32_CONST(start->x), FX32_CONST(start->y), 0);
    VEC_Set(&move->start, FX32_CONST(start->x), FX32_CONST(start->y), 0);
    VEC_Set(&move->end, FX32_CONST(end->x), FX32_CONST(end->y), 0);
    distance = VEC_Distance(&move->end, &move->start);
    VEC_Subtract(&move->end, &move->start, &move->dir);
    VEC_Normalize(&move->dir, &move->dir);
    accel = FX_Div((distance - speed * frames) * 2, frames * frames * FX32_ONE);
    move->speed = speed;
    move->accel = accel;
    move->frame = 0;
    move->frames = frames;
}

BOOL KeySystemAccelMove_Update(KeySystemAccelMove *move) {
    fx32 distance;

    if (move->frame < move->frames - 1) {
        move->frame++;
        distance =
            FX_MUL(move->speed, move->frame * FX32_ONE) + FX_MUL(move->accel, move->frame * move->frame * FX32_ONE) / 2;
        VEC_MultAdd(distance, &move->dir, &move->start, &move->pos);
        return FALSE;
    }
    move->pos = move->end;
    return TRUE;
}

void KeySystemAccelMove_GetPosition(const KeySystemAccelMove *move, CellActorPosition *pos) {
    pos->x = move->pos.x >> FX32_SHIFT;
    pos->y = move->pos.y >> FX32_SHIFT;
}

KeySystemScrollList *KeySystemScrollList_Create(const KeySystemScrollListSetup *setup, HeapID heapId) {
    KeySystemScrollList *list = GFL_HeapAllocate(heapId, sizeof(KeySystemScrollList), TRUE, "key_system_util.c", 2128);
    FrameListSetup listSetup;
    ArcTool *arc;
    u32 i;

    list->str = GFL_StringBufCreate(128, heapId);
    list->setup = *setup;
    listSetup = sScrollListSetup;
    listSetup.layout.bg = setup->bg;
    listSetup.layout.windowPalette = setup->palette;
    listSetup.layout.palette = setup->palette + 1;
    listSetup.count = setup->count;
    listSetup.cursorPos = setup->cursor;
    listSetup.visibleRows = 4;
    listSetup.scroll = 0;
    listSetup.work = list;
    listSetup.callbacks = &sScrollListCallbacks;
    list->list = FrameList_Create(&listSetup, heapId);
    FrameList_SetKeyMask(list->list, PAD_KEY_UP | PAD_KEY_DOWN | PAD_BUTTON_A);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_KEY_SYSTEM, heapId);
    FrameList_LoadScreenPalette(list->list, arc, 12, FALSE, 0, setup->frameChar, setup->palette);
    FrameList_LoadCursorPalette(list->list, arc, 1, 1, 2);
    GFL_ArcToolFree(arc);
    for (i = 0; i < setup->count; i++) {
        FrameList_AddItem(list->list, 0, i);
    }
    return list;
}

void KeySystemScrollList_Free(KeySystemScrollList *list) {
    FrameList_Free(list->list);
    GFL_StringBufFree(list->str);
    GFL_BGSystemMoveBG(list->setup.bg, BG_MOVE_SET_Y, 0);
    GFL_HeapFree(list);
}

u32 KeySystemScrollList_Update(KeySystemScrollList *list) {
    u32 result = FrameList_Main(list->list);

    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        result = list->setup.values[list->setup.count - 1];
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (result >= (u32)-16) {
        result = FRAMELIST_NONE;
    } else {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        result = list->setup.values[FrameList_GetSelected(list->list)];
    }
    return result;
}

BOOL KeySystemScrollList_Start(KeySystemScrollList *list) {
    if (list->started) {
        return TRUE;
    }
    if (!FrameList_Draw(list->list)) {
        FrameList_SetCursor(list->list, list->setup.cursor);
        if (FrameList_CanScrollDown(list->list)) {
            FrameList_ScrollBlocking(list->list, list->setup.scroll);
        }
        list->started = TRUE;
        return TRUE;
    }
    return FALSE;
}

void KeySystemScrollList_GetPosition(KeySystemScrollList *list, u32 *cursor, u32 *top) {
    if (cursor != NULL) {
        *cursor = FrameList_GetCursor(list->list);
    }
    if (top != NULL) {
        *top = FrameList_GetScroll(list->list);
    }
}

static void KeySystemScrollList_PrintItem(void *data, u32 index, PrintWindow *printWindow, s16 y, BOOL firstBG) {
    KeySystemScrollList *list = data;
    PrintQueue *queue = FrameList_GetPrintQueue(list->list);
    CellActorPosition pos;

    GFL_MessageDataLoadStringBuffer(list->setup.messageData, list->setup.messageIds[index], list->str);
    PrintWindow_Print(printWindow, queue, 0, 0, list->str, list->setup.font, PRINT_COLOR(14, 15, 1));
    if (list->setup.icons[index] != NULL) {
        pos.x = 224;
        pos.y = y + 16;
        CellActor_SetPosition(list->setup.icons[index], &pos);
        CellActor_SetVisible(list->setup.icons[index], TRUE);
    }
    if (list->setup.arrowUp != NULL) {
        if (FrameList_GetScroll(list->list) != 0) {
            CellActor_SetVisible(list->setup.arrowUp, TRUE);
        } else {
            CellActor_SetVisible(list->setup.arrowUp, FALSE);
        }
    }
    if (list->setup.arrowDown != NULL) {
        if (FrameList_CanScrollDown(list->list)) {
            CellActor_SetVisible(list->setup.arrowDown, TRUE);
        } else {
            CellActor_SetVisible(list->setup.arrowDown, FALSE);
        }
    }
}

static void KeySystemScrollList_Select(void *data, u32 index, BOOL moved) {
}

static void KeySystemScrollList_Scroll(void *data, s16 delta) {
    KeySystemScrollList *list = data;
    u32 i;
    CellActorPosition pos;
    int top;
    int y;

    for (i = 0; i < list->setup.count; i++) {
        if (list->setup.icons[i] != NULL && CellActor_IsVisible(list->setup.icons[i])) {
            CellActor_GetPosition(list->setup.icons[i], &pos);
            pos.y = pos.y - delta;
            CellActor_SetPosition(list->setup.icons[i], &pos);
            if (pos.y <= -12 || pos.y >= 268) {
                CellActor_SetVisible(list->setup.icons[i], FALSE);
            }
        }
    }
    top = FrameList_GetScroll(list->list);
    y = top * 5;
    if (delta < 0) {
        GFL_BGSystemFillScriptArea(list->setup.bg, 0, 0, y, 32, 4, BGSYS_FILL_KEEP_PALETTE);
    } else if (delta > 0 && top != 0 && FrameList_GetScrollFrames(list->list) == 1) {
        GFL_BGSystemFillScriptArea(list->setup.bg, 0, 0, y, 32, 4, BGSYS_FILL_KEEP_PALETTE);
    }
}

KeySystemParticle *KeySystemParticle_Create(HeapID heapId) {
    KeySystemParticle *particle = GFL_HeapAllocate(heapId, sizeof(KeySystemParticle), TRUE, "key_system_util.c", 2470);

    particle->work = GFL_HeapAllocate(heapId, PARTICLE_WORK_SIZE, FALSE, "key_system_util.c", 2471);
    return particle;
}

void KeySystemParticle_Free(KeySystemParticle *particle) {
    GFL_HeapFree(particle->work);
    GFL_HeapFree(particle);
}

void KeySystemParticle_Load(KeySystemParticle *particle, u32 arcId, u32 fileId, HeapID heapId) {
    if (particle->system != NULL) {
        Particle_DeleteSystem(particle->system);
    }
    particle->system = Particle_CreateSystem(particle->work, PARTICLE_WORK_SIZE, TRUE, heapId);
    Particle_SetResource(particle->system, Particle_ReadResource(arcId, fileId, heapId), TRUE, NULL);
}

void KeySystemParticle_Emit(KeySystemParticle *particle, int resourceId) {
    Particle_CreateEmitterWithCallback(particle->system, resourceId, NULL, particle);
}

static void KeySystem_BlendColor(u32 type, u16 *dest, u16 angle, u8 palette, u8 index, u16 from, u16 to) {
    u8 fromG = (from & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    s16 t = (FX_CosIdx(angle) + FX32_ONE) / 2;
    u8 fromR = (from & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
    u8 fromB = (from & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 toB = (to & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 b = fromB + ((toB - fromB) * t >> FX32_SHIFT);
    u8 toR = (to & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
    u8 r = fromR + ((toR - fromR) * t >> FX32_SHIFT);
    u8 toG = (to & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 g = fromG + ((toG - fromG) * t >> FX32_SHIFT);

    *dest = GX_RGB(r, g, b);
    NNS_GfdRegisterNewVramTransferTask(type, palette * 32 + index * 2, dest, sizeof(u16));
}

void KeySystem_BlendPalette(u32 type, u16 *dest, u16 angle, u32 palette, const u16 *from, const u16 *to) {
    int i;

    for (i = 0; i < 16; i++) {
        fx16 cosine = FX_CosIdx(angle);
        s16 t = (cosine + FX32_ONE) / 2;
        u16 fromColor = from[i];
        u8 fromG = (fromColor & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u16 toColor = to[i];
        u8 fromR = (fromColor & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 fromB = (fromColor & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 toB = (toColor & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 b = fromB + ((toB - fromB) * t >> FX32_SHIFT);
        u8 toR = (toColor & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 r = fromR + ((toR - fromR) * t >> FX32_SHIFT);
        u8 toG = (toColor & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 g = fromG + ((toG - fromG) * t >> FX32_SHIFT);

        dest[i] = GX_RGB(r, g, b);
    }
    NNS_GfdRegisterNewVramTransferTask(type, palette * 32, dest, 32);
}

StringBuf *KeySystem_LoadFormattedString(WordSet *wordSet, MessageData *messageData, u32 messageId, HeapID heapId) {
    StringBuf *src = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    StringBuf *dest = GFL_StringBufCreate(GFL_StringBufGetCharCount(src) * 2, heapId);

    GFL_WordSetFormatStringBuffer(wordSet, dest, src);
    GFL_StringBufFree(src);
    return dest;
}
