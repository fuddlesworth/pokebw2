// The ROM names this file mystery_util.c.
#include "types.h"
#include "app/mystery_gift/mystery_gift_mystery_util.h"
#include "constants/sound.h"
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
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"

// Mystery Gift's windows, menus, sequences and palette fades. Our names; swan has none for this overlay

// A position, and how the text is placed against it
typedef struct {
    s32 x;
    s32 y;
} MysteryPosition;

enum {
    ALIGN_LEFT,
    ALIGN_CENTER,
    ALIGN_CENTER_Y,
    ALIGN_RIGHT,
};

// A window that prints one string
struct MysteryTextLine {
    PrintWindow printWindow;
    PrintQueue *queue;
    BmpWindow *window;
    StringBuf *str;
    u16 bg;
    u16 color;
    MysteryPosition pos;
    u32 align;
    // The window's screen is sent to VRAM by MysteryTextLine_Flush rather than when it is made
    BOOL deferFlush;
};

struct MysteryTextWindow {
    const MysteryTextWindowEntry *entries;
    u32 count;
    Font *font;
    MessageData *messageData;
    MysteryTextLine *lines[0];
};

// A copy of the bitmaps of a MysteryTextWindow's windows
struct MysteryTextWindowCopy {
    HeapID heapId;
    MysteryTextWindow *textWindow;
    GFLBitmap *bitmaps[0];
};

struct MysteryMessageWindow {
    u32 unk0;
    Font *font;
    PrintStream *stream;
    TCBExManager *tcbManager;
    BmpWindow *window;
    StringBuf *str;
    u16 bgColor;
    // BUG: Never set, so the key cursor, the wait icon and the stream allocate from heap 0 (the system heap); with
    // BUGFIX the create functions set it
    HeapID heapId;
    PrintWindow printWindow;
    PrintQueue *queue;
    u32 mode;
    BOOL done;
    KeyCursor *keyCursor;
    AppPrintSystemCommon printCommon;
    WaitIcon *waitIcon;
};

struct MysteryYesNumber {
    BmpWindow *window;
    PrintQueue *queue;
    PrintWindow printWindow;
    BmpMenuList *menu;
    ListMenuOption *options;
};

struct MysteryList {
    MysteryTextWindow *textWindow;
    CellActor *cursor;
    u32 pos;
    u32 count;
    u16 unk10;
    u16 baseColors[4];
    u16 colors[4];
    u16 grayColor;
    u16 paletteFrame;
    u16 palette;
    u16 bg;
    u16 unk2A;
    u16 bgPalette;
    s16 offsetY;
    u16 cursorSequence;
    void (*onMove)(void *work);
    void *work;
    BOOL grayed[4];
    BOOL grayedNext[4];
    u32 unk5C;
    u32 *cursorPos;
};

struct MysterySequence {
    MysterySequenceFunction func;
    BOOL end;
    u32 state;
    void *work;
    u32 returnState;
};

struct MysteryOamText {
    GFLBitmap *bitmap;
    u16 color;
    BOOL printing;
    MysteryPosition pos;
    u32 align;
    StringBuf *str;
    BmpOamActor *actor;
    PrintQueue *queue;
};

static void MysteryTextLine_ClearScreen(MysteryTextLine *line);
static void MysteryTextLine_PrintMessage(MysteryTextLine *line, MessageData *messageData, u32 messageId, Font *font);
static void MysteryTextLine_Flush(MysteryTextLine *line);
static void MysteryTextLine_GetPosition(const MysteryTextLine *line, Font *font, MysteryPosition *pos);
static void Mystery_AlignText(u32 align, const MysteryPosition *pos, GFLBitmap *bitmap, const StringBuf *str,
                              Font *font, MysteryPosition *out);
static void MysteryMessageWindow_PrintString(MysteryMessageWindow *win, u32 mode);
static void MysteryMessageWindow_EndWait(MysteryMessageWindow *win);
static void MysteryOamText_GetPosition(MysteryOamText *oamText, Font *font, MysteryPosition *pos);

// The width and the x of the yes/no menu's window, in tiles. No code loads from it: its reads have constant indices
static const u8 sYesNoWindow[2] = { 12, 19 };

static const BmpMenuListHeader sYesNoHeader = {
    NULL, NULL, NULL, 0, 0, 0, 13, 0, 3, 1, 15, 2, 0, 1, 0, 0, 0, NULL, 12, 13, NULL, NULL, NULL, NULL, 20,
};

static const MysteryPosition sListCursorPositions[4] = {
    { 128, 16 },
    { 128, 44 },
    { 128, 72 },
    { 128, 104 },
};

static inline void MysteryMessageWindow_PrintQueue(PrintWindow *printWindow, PrintQueue *queue, const StringBuf *str,
                                                   Font *font) {
    PrintQueue_Print(queue, BmpWindow_GetBitmap(printWindow->window), 0, 0, str, font);
    printWindow->flushPending = TRUE;
}

MysteryTextLine *MysteryTextLine_Create(BOOL deferFlush, u16 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                        PrintQueue *queue, HeapID heapId) {
    MysteryTextLine *line = GFL_HeapAllocate(heapId, sizeof(MysteryTextLine), FALSE, "mystery_util.c", 85);

    MI_CpuFill8(line, 0, sizeof(MysteryTextLine));
    line->queue = queue;
    line->bg = bg;
    line->color = PRINT_COLOR(1, 2, 0);
    line->deferFlush = deferFlush;
    line->str = GFL_StringBufCreate(512, heapId);
    line->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    PrintWindow_Init(&line->printWindow, line->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(line->window), line->color & 0x1f);
    if (!line->deferFlush) {
        BmpWindow_FlushChar(line->window);
        BmpWindow_FlushMap(line->window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(line->window));
    }
    return line;
}

void MysteryTextLine_Delete(MysteryTextLine *line) {
    BmpWindow_Free(line->window);
    GFL_StringBufFree(line->str);
    GFL_HeapFree(line);
}

static void MysteryTextLine_ClearScreen(MysteryTextLine *line) {
    BmpWindow_ClearScreen(line->window);
}

static void MysteryTextLine_PrintMessage(MysteryTextLine *line, MessageData *messageData, u32 messageId, Font *font) {
    MysteryPosition pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(line->window), line->color & 0x1f);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, line->str);
    MysteryTextLine_GetPosition(line, font, &pos);
    PrintWindow_Print(&line->printWindow, line->queue, pos.x, pos.y, line->str, font, line->color);
}

void MysteryTextLine_PrintString(MysteryTextLine *line, const StringBuf *str, Font *font) {
    MysteryPosition pos;

    GFL_BitmapFill(BmpWindow_GetBitmap(line->window), line->color & 0x1f);
    GFL_StringBufCopy(line->str, str);
    MysteryTextLine_GetPosition(line, font, &pos);
    PrintWindow_Print(&line->printWindow, line->queue, pos.x, pos.y, line->str, font, line->color);
}

void MysteryTextLine_SetColor(MysteryTextLine *line, u16 color) {
    line->color = color;
}

void MysteryTextLine_SetPosition(MysteryTextLine *line, s32 x, s32 y, u32 align) {
    line->pos.x = x;
    line->pos.y = y;
    line->align = align;
}

BOOL MysteryTextLine_Update(MysteryTextLine *line) {
    if (!line->deferFlush) {
        PrintWindow_Flush(&line->printWindow, line->queue);
        if (!line->printWindow.flushPending) {
            return TRUE;
        }
        return FALSE;
    } else {
        if (line->printWindow.flushPending &&
            !PrintQueue_IsBitmapPending(line->queue, BmpWindow_GetBitmap(line->printWindow.window))) {
            line->printWindow.flushPending = FALSE;
        }
        if (!line->printWindow.flushPending) {
            return TRUE;
        }
        return FALSE;
    }
}

static void MysteryTextLine_Flush(MysteryTextLine *line) {
    BmpWindow_FlushChar(line->window);
    if (line->deferFlush == TRUE) {
        BmpWindow_FlushMap(line->window);
        GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(line->window));
    }
}

static void MysteryTextLine_GetPosition(const MysteryTextLine *line, Font *font, MysteryPosition *pos) {
    Mystery_AlignText(line->align, &line->pos, BmpWindow_GetBitmap(line->window), line->str, font, pos);
}

static void Mystery_AlignText(u32 align, const MysteryPosition *pos, GFLBitmap *bitmap, const StringBuf *str,
                              Font *font, MysteryPosition *out) {
    s32 x;
    s32 y;
    s32 height;

    switch (align) {
    case ALIGN_LEFT:
        *out = *pos;
        break;
    case ALIGN_CENTER:
        x = GFL_BitmapGetWidth(bitmap) / 2;
        height = GFL_BitmapGetHeight(bitmap) / 2;
        x -= GFL_FontGetBlockWidth(str, font, 0) / 2;
        y = height - GFL_FontGetBlockHeight(str, font) / 2;
        out->x = x + pos->x;
        out->y = y + pos->y;
        break;
    case ALIGN_CENTER_Y:
        height = GFL_BitmapGetHeight(bitmap) / 2;
        y = height - GFL_FontGetBlockHeight(str, font) / 2;
        out->x = pos->x;
        out->y = y + pos->y;
        break;
    case ALIGN_RIGHT:
        x = GFL_BitmapGetWidth(bitmap) - GFL_FontGetBlockWidth(str, font, 0);
        if (x < 0) {
            x = 0;
        }
        out->x = x + pos->x;
        out->y = pos->y;
        break;
    }
}

MysteryMessageWindow *MysteryMessageWindow_Create(u16 bg, u8 palette, PrintQueue *queue, Font *font, HeapID heapId) {
    MysteryMessageWindow *win = GFL_HeapAllocate(heapId, sizeof(MysteryMessageWindow), FALSE, "mystery_util.c", 388);
    BmpWindow *window;

    MI_CpuFill8(win, 0, sizeof(MysteryMessageWindow));
    win->bgColor = 15;
    win->font = font;
#ifdef BUGFIX
    win->heapId = heapId;
#endif
    win->queue = queue;
    win->mode = MYSTERY_PRINT_NONE;
    win->str = GFL_StringBufCreate(768, heapId);
    win->window = BmpWindow_CreateDynamic(bg, 1, 19, 30, 4, palette, TRUE);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->bgColor);
    window = win->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    win->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 32);
    return win;
}

MysteryMessageWindow *MysteryMessageWindow_CreateSmall(u16 bg, u8 palette, PrintQueue *queue, Font *font,
                                                       HeapID heapId) {
    MysteryMessageWindow *win = GFL_HeapAllocate(heapId, sizeof(MysteryMessageWindow), FALSE, "mystery_util.c", 430);
    BmpWindow *window;

    MI_CpuFill8(win, 0, sizeof(MysteryMessageWindow));
    win->bgColor = 15;
    win->font = font;
#ifdef BUGFIX
    win->heapId = heapId;
#endif
    win->queue = queue;
    win->mode = MYSTERY_PRINT_NONE;
    AppPrintSystemCommon_Init(&win->printCommon, 2);
    win->str = GFL_StringBufCreate(512, heapId);
    win->window = BmpWindow_CreateDynamic(bg, 1, 21, 30, 2, palette, TRUE);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->bgColor);
    window = win->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    win->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 32);
    return win;
}

void MysteryMessageWindow_Delete(MysteryMessageWindow *win) {
    if (win->stream != NULL) {
        PrintStream_Delete(win->stream);
        win->stream = NULL;
    }
    if (win->waitIcon != NULL) {
        WaitIcon_Free(win->waitIcon);
        win->waitIcon = NULL;
    }
    if (win->keyCursor != NULL) {
        KeyCursor_Free(win->keyCursor);
    }
    GFL_TCBExManagerFree(win->tcbManager);
    BmpWindow_ClearFrame(win->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_Free(win->window);
    GFL_StringBufFree(win->str);
    GFL_HeapFree(win);
}

void MysteryMessageWindow_Update(MysteryMessageWindow *win) {
    switch (win->mode) {
    case MYSTERY_PRINT_WAIT_ICON:
        PrintWindow_Flush(&win->printWindow, win->queue);
        break;
    case MYSTERY_PRINT_QUEUE:
        PrintWindow_Flush(&win->printWindow, win->queue);
        win->done = !win->printWindow.flushPending ? TRUE : FALSE;
        break;
    case MYSTERY_PRINT_STREAM:
        if (win->stream != NULL) {
            if (win->keyCursor != NULL) {
                KeyCursor_Update(win->keyCursor, win->stream, win->window);
            }
            if (AppPrintSystemCommon_Update(&win->printCommon, win->stream)) {
                win->done = TRUE;
            }
        }
        break;
    case MYSTERY_PRINT_NONE:
        break;
    }
    GFL_TCBExManagerUpdate(win->tcbManager);
}

void MysteryMessageWindow_Print(MysteryMessageWindow *win, MessageData *messageData, u32 messageId, u32 mode) {
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->str);
    MysteryMessageWindow_PrintString(win, mode);
}

static void MysteryMessageWindow_PrintString(MysteryMessageWindow *win, u32 mode) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->bgColor);
    if (win->stream != NULL) {
        PrintStream_Delete(win->stream);
        win->stream = NULL;
    }
    if (win->keyCursor != NULL) {
        KeyCursor_Free(win->keyCursor);
        win->keyCursor = NULL;
    }
    MysteryMessageWindow_EndWait(win);
    switch (mode) {
    case MYSTERY_PRINT_WAIT_ICON:
        win->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), win->window, (u8)win->bgColor, 16, win->heapId);
        MysteryMessageWindow_PrintQueue(&win->printWindow, win->queue, win->str, win->font);
        win->mode = MYSTERY_PRINT_QUEUE;
        break;
    case MYSTERY_PRINT_QUEUE:
        MysteryMessageWindow_PrintQueue(&win->printWindow, win->queue, win->str, win->font);
        win->mode = MYSTERY_PRINT_QUEUE;
        break;
    case MYSTERY_PRINT_STREAM:
        AppPrintSystemCommon_Init(&win->printCommon, 2);
        win->keyCursor = KeyCursor_Create(win->bgColor, TRUE, TRUE, win->heapId);
        win->stream = PrintStream_Create(win->window, 0, 0, win->str, win->font, TextSpeed_GetCurrentWait(),
                                         win->tcbManager, 0, win->heapId, win->bgColor);
        win->mode = MYSTERY_PRINT_STREAM;
        break;
    default:
        break;
    }
    win->done = FALSE;
}

BOOL MysteryMessageWindow_IsDone(MysteryMessageWindow *win) {
    return win->done;
}

void MysteryMessageWindow_DrawFrame(MysteryMessageWindow *win, u16 frameChar, u8 framePalette) {
    BmpWindow_DrawFrame(win->window, WINDOW_FRAME_TRANSFER_NOW, frameChar, framePalette);
}

static void MysteryMessageWindow_EndWait(MysteryMessageWindow *win) {
    win->done = TRUE;
    if (win->waitIcon != NULL) {
        WaitIcon_Free(win->waitIcon);
        win->waitIcon = NULL;
        BmpWindow_FlushMap(win->window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win->window));
    }
}

MysteryYesNumber *MysteryYesNo_Create(const MysteryYesNoSetup *setup, HeapID heapId) {
    u32 i = 0;
    MysteryYesNumber *menu = GFL_HeapAllocate(heapId, sizeof(MysteryYesNumber), FALSE, "mystery_util.c", 727);
    u8 height;
    BmpWindow *window;
    BmpMenuListHeader header;

    MI_CpuFill8(menu, 0, sizeof(MysteryYesNumber));
    menu->queue = setup->queue;
    height = setup->count * 2;
    menu->window =
        BmpWindow_CreateDynamic(setup->bg, sYesNoWindow[1], 17 - height, sYesNoWindow[0], height, setup->palette, TRUE);
    BmpWindow_DrawFrame(menu->window, WINDOW_FRAME_TRANSFER_NONE, setup->frameChar, setup->framePalette);
    window = menu->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    PrintWindow_Init(&menu->printWindow, menu->window);
    menu->options = ListMenuCore_CreateOptionList(setup->count, heapId);
    for (i = 0; i < setup->count; i++) {
        ListMenuCore_AppendMessageOption(menu->options, setup->messageData, setup->messageIds[i], i, heapId);
    }
    header = sYesNoHeader;
    header.options = menu->options;
    header.count = setup->count;
    header.maxShown = setup->count;
    header.messageData = setup->messageData;
    header.printWindow = &menu->printWindow;
    header.queue = setup->queue;
    header.font = setup->font;
    menu->menu = BmpMenuList_Create(&header, 0, 0, heapId);
    BmpMenuList_LoadCursor(menu->menu, heapId);
    BmpMenuList_SetCancelDisabled(menu->menu, FALSE);
    return menu;
}

void MysteryYesNo_Delete(MysteryYesNumber *menu) {
    BmpMenuList_Free(menu->menu, NULL, NULL);
    ListMenuCore_FreeOptionList(menu->options);
    BmpWindow_ClearFrame(menu->window, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_ClearScreen(menu->window);
    BmpWindow_Free(menu->window);
    GFL_HeapFree(menu);
}

u32 MysteryYesNo_Update(MysteryYesNumber *menu) {
    s32 result;

    PrintWindow_Flush(&menu->printWindow, menu->queue);
    result = BmpMenuList_Update(menu->menu);
    if (result == BMP_MENU_LIST_CANCEL) {
        result = BmpMenuList_GetParam(menu->menu, 2) - 1;
    }
    return result;
}

MysteryTextWindow *MysteryTextWindow_Create(BOOL deferFlush, const MysteryTextWindowEntry *entries, u32 count, u16 bg,
                                            u8 palette, PrintQueue *queue, MessageData *messageData, Font *font,
                                            HeapID heapId) {
    u32 i = 0;
    MysteryTextWindow *win = GFL_HeapAllocate(heapId, sizeof(MysteryTextWindow) + count * sizeof(MysteryTextLine *),
                                              FALSE, "mystery_util.c", 894);

    MI_CpuFill8(win, 0, sizeof(MysteryTextWindow) + count * sizeof(MysteryTextLine *));
    win->entries = entries;
    win->count = count;
    win->font = font;
    win->messageData = messageData;
    for (i = 0; i < win->count; i++) {
        const MysteryTextWindowEntry *entry = &entries[i];

        win->lines[i] = MysteryTextLine_Create(deferFlush, bg, entry->x, entry->y, entry->width, entry->height, palette,
                                               queue, heapId);
        MysteryTextLine_SetPosition(win->lines[i], entry->textX, entry->textY, entry->align);
        MysteryTextLine_SetColor(win->lines[i], entry->color);
        if (entry->str != NULL) {
            MysteryTextLine_PrintString(win->lines[i], entry->str, win->font);
        } else {
            MysteryTextLine_PrintMessage(win->lines[i], messageData, entry->messageId, win->font);
        }
    }
    return win;
}

void MysteryTextWindow_Delete(MysteryTextWindow *win) {
    u32 i;

    for (i = 0; i < win->count; i++) {
        MysteryTextLine_Delete(win->lines[i]);
    }
    GFL_HeapFree(win);
}

void MysteryTextWindow_Clear(MysteryTextWindow *win) {
    u32 i;

    for (i = 0; i < win->count; i++) {
        MysteryTextLine_ClearScreen(win->lines[i]);
    }
}

BOOL MysteryTextWindow_Update(MysteryTextWindow *win) {
    BOOL done = TRUE;
    u32 i;

    for (i = 0; i < win->count; i++) {
        done &= MysteryTextLine_Update(win->lines[i]);
    }
    return done;
}

void MysteryTextWindow_ClearLine(MysteryTextWindow *win, u32 index) {
    MysteryTextLine *line = win->lines[index];

    GFL_BitmapFill(BmpWindow_GetBitmap(line->window), line->color & 0x1f);
    BmpWindow_FlushChar(win->lines[index]->window);
}

void MysteryTextWindow_Flush(MysteryTextWindow *win) {
    u32 i;

    for (i = 0; i < win->count; i++) {
        MysteryTextLine_Flush(win->lines[i]);
    }
}

MysteryTextWindowCopy *MysteryTextWindowCopy_Create(MysteryTextWindow *textWindow, HeapID heapId) {
    u32 i = 0;
    u32 size = sizeof(MysteryTextWindowCopy) + textWindow->count * sizeof(GFLBitmap *);
    MysteryTextWindowCopy *copy = GFL_HeapAllocate(heapId, size, FALSE, "mystery_util.c", 1080);
    GFLBitmap *bitmap;

    MI_CpuFill8(copy, 0, size);
    copy->textWindow = textWindow;
    copy->heapId = heapId;
    for (i = 0; i < textWindow->count; i++) {
        bitmap = BmpWindow_GetBitmap(textWindow->lines[i]->window);
        copy->bitmaps[i] = GFL_BitmapCreate(GFL_BitmapGetWidth(bitmap) / 8, GFL_BitmapGetHeight(bitmap) / 8,
                                            GFL_BitmapGetBytesPerTile(bitmap), heapId);
    }
    return copy;
}

void MysteryTextWindowCopy_Delete(MysteryTextWindowCopy *copy) {
    u32 i;

    for (i = 0; i < copy->textWindow->count; i++) {
        GFL_BitmapFree(copy->bitmaps[i]);
    }
    GFL_HeapFree(copy);
}

void MysteryTextWindowCopy_Print(MysteryTextWindowCopy *copy, const MysteryTextWindowUpdate *updates,
                                 PrintQueue *queue) {
    StringBuf *str = GFL_StringBufCreate(512, copy->heapId);
    u32 i;

    for (i = 0; i < copy->textWindow->count; i++) {
        const MysteryTextWindowUpdate *update = &updates[i];

        if (updates[i].update) {
            MysteryPosition textPosition;
            MysteryPosition pos;

            GFL_BitmapFill(copy->bitmaps[i], update->color & 0x1f);
            textPosition.x = update->textX;
            textPosition.y = update->textY;
            Mystery_AlignText(update->align, &textPosition, copy->bitmaps[i], str, copy->textWindow->font, &pos);
            if (update->str != NULL) {
                GFL_StringBufCopy(str, update->str);
            } else {
                GFL_MessageDataLoadStringBuffer(copy->textWindow->messageData, update->messageId, str);
            }
            PrintQueue_PrintColor(queue, copy->bitmaps[i], pos.x, pos.y, str, copy->textWindow->font, update->color);
        }
    }
    GFL_HeapFree(str);
}

void MysteryTextWindowCopy_Apply(MysteryTextWindowCopy *copy) {
    u32 i;

    for (i = 0; i < copy->textWindow->count; i++) {
        GFLBitmap *bitmap = copy->bitmaps[i];

        GFL_BitmapCopy(bitmap, BmpWindow_GetBitmap(copy->textWindow->lines[i]->window));
    }
}

MysteryList *MysteryList_Create(const MysteryListSetup *setup, HeapID heapId) {
    MysteryList *list = GFL_HeapAllocate(heapId, sizeof(MysteryList), FALSE, "mystery_util.c", 1265);
    u32 i;
    CellActorPosition pos;

    MI_CpuFill8(list, 0, sizeof(MysteryList));
    list->count = setup->count;
    list->cursor = setup->cursor;
    list->palette = setup->palette;
    list->unk2A = setup->unk28;
    list->bgPalette = setup->bgPalette;
    list->bg = setup->bg;
    list->onMove = setup->onMove;
    list->work = setup->work;
    list->offsetY = setup->offsetY;
    list->cursorSequence = setup->cursorSequence;
    list->cursorPos = setup->cursorPos;
    if (setup->cursorPos != NULL) {
        list->pos = *setup->cursorPos;
        list->pos = list->pos > list->count - 1 ? list->count - 1 : list->pos;
    }
    for (i = 0; i < list->count; i++) {
        list->baseColors[i] = *(u16 *)(HW_BG_PLTT + setup->bgPalette * 32 + (i + 10) * 2);
    }
    list->grayColor = *(u16 *)(HW_BG_PLTT + setup->bgPalette * 32 + 15 * 2);
    {
        MysteryTextWindowEntry entries[4] = {
            { 5, 2, 27, 2, 0, NULL, ALIGN_CENTER_Y, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 5, 5, 27, 3, 0, NULL, ALIGN_CENTER_Y, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 5, 9, 27, 2, 0, NULL, ALIGN_CENTER_Y, 0, 0, PRINT_COLOR(15, 2, 0) },
            { 5, 13, 5, 2, 0, NULL, ALIGN_CENTER_Y, 0, 0, PRINT_COLOR(15, 2, 0) },
        };

        for (i = 0; i < list->count; i++) {
            MysteryTextWindowEntry *entry = &entries[i];

            entry->y += setup->offsetY;
            entries[i].x += setup->offsetX;
            if (setup->messageData != NULL) {
                entry->str = GFL_MessageDataLoadStringBufferNew(setup->messageData, setup->items[i]);
            } else {
                entry->str = GFL_StringBufClone((StringBuf *)setup->items[i], HEAPID_TAIL(heapId));
            }
        }
        list->textWindow = MysteryTextWindow_Create(FALSE, entries, list->count, setup->bg, setup->palette,
                                                    setup->queue, setup->messageData, setup->font, heapId);
        for (i = 0; i < list->count; i++) {
            if (entries[i].str != NULL) {
                GFL_StringBufFree(entries[i].str);
            }
        }
    }
    pos.x = sListCursorPositions[list->pos].x;
    pos.y = sListCursorPositions[list->pos].y + setup->offsetY * 8;
    CellActor_SetSurfacePosition(list->cursor, &pos, 0);
    CellActor_SetVisible(list->cursor, TRUE);
    CellActor_SetSequence(list->cursor, list->cursorSequence);
    CellActor_SetAutoAnim(list->cursor, TRUE);
    return list;
}

void MysteryList_Delete(MysteryList *list) {
    if (list->cursorPos != NULL && list->pos != MYSTERY_LIST_BACK) {
        *list->cursorPos = list->pos;
    }
    CellActor_SetVisible(list->cursor, FALSE);
    MysteryTextWindow_Clear(list->textWindow);
    MysteryTextWindow_Delete(list->textWindow);
    GFL_BGSystemLoadScript(list->bg);
    GFL_HeapFree(list);
}

u32 MysteryList_Update(MysteryList *list) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 typed = GCTX_HIDGetTypedKeys();
    BOOL moved = FALSE;
    CellActorPosition pos;
    int i;

    if (typed & PAD_KEY_UP) {
        if (list->pos == 0) {
            list->pos = list->count - 1;
        } else {
            list->pos = list->pos - 1;
        }
        if (list->count != 1) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        moved = TRUE;
    } else if (typed & PAD_KEY_DOWN) {
        if (list->count != 1) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        }
        list->pos++;
        list->pos %= list->count;
        moved = TRUE;
    } else if (pressed & PAD_BUTTON_A) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return list->pos;
    } else if (pressed & PAD_BUTTON_B) {
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        if (list->count == 1) {
            return MYSTERY_MENU_CANCEL;
        }
        if (list->pos != MYSTERY_LIST_BACK) {
            *list->cursorPos = list->pos;
        }
        list->pos = list->count - 1;
        return list->pos;
    }
    if (moved) {
        pos.x = sListCursorPositions[list->pos].x;
        pos.y = sListCursorPositions[list->pos].y + list->offsetY * 8;
        CellActor_SetSurfacePosition(list->cursor, &pos, 0);
        if (list->pos == MYSTERY_LIST_BACK) {
            CellActor_SetSequence(list->cursor, 2);
        } else {
            CellActor_SetSequence(list->cursor, list->cursorSequence);
        }
        if (list->onMove != NULL) {
            list->onMove(list->work);
        }
    }
    if (list->paletteFrame + 0x400 >= 0x10000) {
        list->paletteFrame = list->paletteFrame + 0x400 - 0x10000;
    } else {
        list->paletteFrame += 0x400;
    }
    for (i = 0; i < 4; i++) {
        if (list->grayedNext[i] != list->grayed[i] && list->paletteFrame >= 0x7dff && list->paletteFrame <= 0x81ff) {
            list->grayed[i] = list->grayedNext[i];
        }
        if (list->grayed[i]) {
            MysteryPalette_BlendOne(15, &list->colors[i], list->paletteFrame, list->bgPalette, i + 10,
                                    list->baseColors[i], list->grayColor);
        }
    }
    return MYSTERY_MENU_NONE;
}

void MysteryList_UpdatePrint(MysteryList *list) {
    MysteryTextWindow_Update(list->textWindow);
}

void MysteryList_SetItemGrayed(MysteryList *list, u32 item, BOOL grayed) {
    list->grayedNext[item] = grayed;
}

MysterySequence *MysterySequence_Create(void *work, MysterySequenceFunction func, HeapID heapId) {
    MysterySequence *seq = GFL_HeapAllocate(heapId, sizeof(MysterySequence), FALSE, "mystery_util.c", 1574);

    MI_CpuFill8(seq, 0, sizeof(MysterySequence));
    seq->work = work;
    MysterySequence_SetNext(seq, func);
    return seq;
}

void MysterySequence_Delete(MysterySequence *seq) {
    GFL_HeapFree(seq);
}

void MysterySequence_Main(MysterySequence *seq) {
    if (!seq->end) {
        seq->func(seq, &seq->state, seq->work);
    }
}

BOOL MysterySequence_IsEnd(MysterySequence *seq) {
    return seq->end;
}

void MysterySequence_SetNext(MysterySequence *seq, MysterySequenceFunction func) {
    seq->func = func;
    seq->state = 0;
}

void MysterySequence_End(MysterySequence *seq) {
    seq->end = TRUE;
}

void MysterySequence_SetReturn(MysterySequence *seq, u32 state) {
    seq->returnState = state;
}

void MysterySequence_Return(MysterySequence *seq) {
    seq->state = seq->returnState;
}

MysteryOamText *MysteryOamText_Create(const CellActorSetup *setup, u16 width, u16 height, u32 palette, u8 paletteOffset,
                                      u32 surface, BmpOamSystem *bmpOam, PrintQueue *queue, HeapID heapId) {
    MysteryOamText *oamText = GFL_HeapAllocate(heapId, sizeof(MysteryOamText), FALSE, "mystery_util.c", 1723);
    BmpOamActorSetup actorSetup;

    MI_CpuFill8(oamText, 0, sizeof(MysteryOamText));
    oamText->queue = queue;
    oamText->str = GFL_StringBufCreate(128, heapId);
    oamText->bitmap = GFL_BitmapCreate(width, height, 32, heapId);
    MI_CpuFill8(&actorSetup, 0, sizeof(BmpOamActorSetup));
    actorSetup.bitmap = oamText->bitmap;
    actorSetup.x = setup->x;
    actorSetup.y = setup->y;
    actorSetup.palette = palette;
    actorSetup.priority = setup->priority;
    actorSetup.surface = surface;
    actorSetup.vramType = surface;
    actorSetup.bgPriority = setup->bgPriority;
    actorSetup.paletteOffset = paletteOffset;
    oamText->actor = BmpOam_ActorAdd(bmpOam, &actorSetup);
    return oamText;
}

void MysteryOamText_Delete(MysteryOamText *oamText) {
    BmpOam_ActorDel(oamText->actor);
    GFL_BitmapFree(oamText->bitmap);
    GFL_StringBufFree(oamText->str);
    GFL_HeapFree(oamText);
}

void MysteryOamText_Clear(MysteryOamText *oamText) {
    GFL_BitmapFill(oamText->bitmap, oamText->color & 0x1f);
    BmpOam_ActorBmpTrans(oamText->actor);
}

void MysteryOamText_Print(MysteryOamText *oamText, MessageData *messageData, u32 messageId, Font *font) {
    MysteryPosition pos;

    GFL_BitmapFill(oamText->bitmap, oamText->color & 0x1f);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, oamText->str);
    MysteryOamText_GetPosition(oamText, font, &pos);
    PrintQueue_PrintColor(oamText->queue, oamText->bitmap, pos.x, pos.y, oamText->str, font, oamText->color);
    oamText->printing = TRUE;
}

void MysteryOamText_SetColor(MysteryOamText *oamText, u16 color) {
    oamText->color = color;
}

void MysteryOamText_SetAlign(MysteryOamText *oamText, s32 x, s32 y, u32 align) {
    oamText->pos.x = x;
    oamText->pos.y = y;
    oamText->align = align;
}

BOOL MysteryOamText_Update(MysteryOamText *oamText) {
    if (oamText->printing && !PrintQueue_IsBitmapPending(oamText->queue, oamText->bitmap)) {
        BmpOam_ActorBmpTrans(oamText->actor);
        oamText->printing = FALSE;
    }
    if (!oamText->printing) {
        return TRUE;
    }
    return FALSE;
}

static void MysteryOamText_GetPosition(MysteryOamText *oamText, Font *font, MysteryPosition *pos) {
    u32 x;
    u32 y;

    switch (oamText->align) {
    case ALIGN_LEFT:
        *pos = oamText->pos;
        break;
    case ALIGN_CENTER:
        x = GFL_BitmapGetWidth(oamText->bitmap) / 2;
        y = GFL_BitmapGetHeight(oamText->bitmap) / 2;
        x -= (u32)GFL_FontGetBlockWidth(oamText->str, font, 0) / 2;
        y -= GFL_FontGetBlockHeight(oamText->str, font) / 2;
        pos->x = x + oamText->pos.x;
        pos->y = y + oamText->pos.y;
        break;
    case ALIGN_CENTER_Y:
        y = GFL_BitmapGetHeight(oamText->bitmap) / 2;
        y -= GFL_FontGetBlockHeight(oamText->str, font) / 2;
        pos->x = oamText->pos.x;
        pos->y = y + oamText->pos.y;
        break;
    }
}

void MysteryPalette_BlendOne(u32 type, u16 *dest, u16 angle, u8 palette, u8 index, u16 from, u16 to) {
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

void MysteryPalette_Blend(u32 type, u16 *dest, u16 angle, u32 palette, const u16 *from, const u16 *to) {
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
