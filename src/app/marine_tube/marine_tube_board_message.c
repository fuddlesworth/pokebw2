#include "types.h"
#include "app/marine_tube/marine_tube_board.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"

// The Marine Tube board's message window and the printing of its message. The file name is a guess: the ROM has no
// string for it

#define BG_MESSAGE MARINE_TUBE_BOARD_BG_MESSAGE
#define FRAME_CHAR MARINE_TUBE_BOARD_FRAME_CHAR
#define FRAME_PALETTE MARINE_TUBE_BOARD_FRAME_PALETTE
#define BACKGROUND_COLOR 15

void MarineTubeBoardMessageWindow_Init(MarineTubeBoardMessageWindow *win, Font *font, MessageData *messageData,
                                       PrintQueue *printQueue, WordSet *wordSet, HeapID heapId) {
    BmpWindow *window;

    MI_CpuFill8(win, 0, sizeof(MarineTubeBoardMessageWindow));
    win->color = BACKGROUND_COLOR;
    win->font = font;
    win->wordSet = wordSet;
    win->messageData = messageData;
    win->printQueue = printQueue;
    win->stringBuf = GFL_StringBufCreate(512, heapId);
    win->window = BmpWindow_CreateDynamic(BG_MESSAGE, 1, 1, 30, 6, BACKGROUND_COLOR, TRUE);
    BmpWindow_DrawFrame(win->window, WINDOW_FRAME_TRANSFER_NONE, FRAME_CHAR, FRAME_PALETTE);
    win->window2 = win->window;
    win->paddingC = 0;
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    window = win->window;
    BmpWindow_FlushChar(window);
    BmpWindow_FlushMap(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

void MarineTubeBoardMessageWindow_Free(MarineTubeBoardMessageWindow *win) {
    BmpWindow_Free(win->window);
    GFL_StringBufFree(win->stringBuf);
    MI_CpuFill8(win, 0, sizeof(MarineTubeBoardMessageWindow));
}

void MarineTubeBoardPrinter_Init(MarineTubeBoardPrinter *printer, HeapID heapId) {
    MI_CpuFill8(printer, 0, sizeof(MarineTubeBoardPrinter));
    printer->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 2, 0);
    printer->keyCursor = KeyCursor_Create(BACKGROUND_COLOR, TRUE, TRUE, heapId);
}

void MarineTubeBoardPrinter_Free(MarineTubeBoardPrinter *printer) {
    if (printer->stream != NULL) {
        PrintStream_Delete(printer->stream);
    }
    KeyCursor_Free(printer->keyCursor);
    GFL_TCBExManagerFree(printer->tcbManager);
    MI_CpuFill8(printer, 0, sizeof(MarineTubeBoardPrinter));
}

void MarineTubeBoardPrinter_Print(MarineTubeBoardPrinter *printer, MarineTubeBoardMessageWindow *win, u32 messageId,
                                  HeapID heapId) {
    GFL_MessageDataLoadStringBuffer(win->messageData, messageId, win->stringBuf);
    if (printer->stream != NULL) {
        PrintStream_Delete(printer->stream);
    }
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_FlushChar(win->window);
    printer->stream = PrintStream_Create(win->window, 0, 0, win->stringBuf, win->font, TextSpeed_GetCurrentWait(),
                                         printer->tcbManager, 2, heapId, win->color);
    BmpWindow_FlushMap(win->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(win->window));
    AppPrintSystemCommon_Init(&printer->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_TOUCH);
    printer->unk0C = 0;
    printer->unk0E = 0;
    printer->unk08 = 0;
}

BOOL MarineTubeBoardPrinter_Update(MarineTubeBoardPrinter *printer, MarineTubeBoardMessageWindow *win) {
    GFL_TCBExManagerUpdate(printer->tcbManager);
    if (printer->stream != NULL && win->window != NULL) {
        KeyCursor_Update(printer->keyCursor, printer->stream, win->window);
        if (AppPrintSystemCommon_Update(&printer->printCommon, printer->stream) == TRUE) {
            PrintStream_Delete(printer->stream);
            printer->stream = NULL;
            return TRUE;
        }
    }
    return FALSE;
}
