// The ROM names this file field_msgbg.c.
// The field's message BG: its message windows, money and list windows, the message balloons over actors, and their
// cursors and input. The ROM names the file in its heap allocations. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0). First written by mariano54 on their parallel-decomp branch
// Additional checker-window APIs, helpers and table names are our descriptive guesses.
#include "field/menu/menu_message_bg.h"
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "field/menu/menu_talk_message_window.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_menu_list.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "text/system/yes_no.h"

// The value of a BG index that has not been created
#define MESSAGE_BG_NO_BG 0xff

// The BGs of the windows: the talk windows' and the second, which is alpha blended over the field
#define MESSAGE_BG_BG 1
#define MESSAGE_BG_BG2 2

// The palettes: the sign and checker windows', the frame of the first BG's windows, the talk windows' and the first
// BG's, the talk windows' frame, and the frame and the windows of the second BG, which is alpha blended
#define MESSAGE_BG_PLTT_SIGN 9
#define MESSAGE_BG_PLTT_FRAME 10
#define MESSAGE_BG_PLTT_TALK 11
#define MESSAGE_BG_PLTT_TALK_FRAME 12
#define MESSAGE_BG_PLTT_BG2_FRAME 13
#define MESSAGE_BG_PLTT_BG2 14

// The size of a palette of 16 colors, in bytes
#define MESSAGE_BG_PLTT_SIZE 0x20

// The first characters of the frames in the BGs: the system message window's, the talk windows', the list window's and
// the sign's
#define MESSAGE_BG_CHAR_FRAME 1
#define MESSAGE_BG_CHAR_TALK_FRAME 0xb
#define MESSAGE_BG_CHAR_LIST_FRAME 0x24
#define MESSAGE_BG_CHAR_SIGN_FRAME 0x37

// The windows' background color, and a byte of two pixels of it, which the windows are cleared with
#define MESSAGE_BG_COLOR_BG 15
#define MESSAGE_BG_COLOR_BG_FILL 0xff

// The printers that the windows share, and the numbered talk windows, which take the talk windows after the balloons'
#define MESSAGE_BG_PRINTER_COUNT 4
#define MESSAGE_BG_NUMBERED_WIN_COUNT 8

// The length of the windows' strings, and of the numbered talk windows' messages
#define MESSAGE_BG_STRING_BUFFER_LEN 0xa0
#define MESSAGE_BG_NUMBERED_STRING_BUFFER_LEN 0x40

// The events of a message's commands that the print streams pass on: one plays a knock, and the other waits until the
// sounds have finished
#define MESSAGE_BG_EVENT_KNOCK 3
#define MESSAGE_BG_EVENT_WAIT_SOUND 6

// The sign window's states: print the first page, scroll in, check for another page, wait for the A or B button and
// print it, scroll to it, wait at the last page, scroll out, and closed
enum {
    SIGN_STATE_PRINT,
    SIGN_STATE_SCROLL_IN,
    SIGN_STATE_CHECK_PAGE,
    SIGN_STATE_WAIT_PAGE,
    SIGN_STATE_SCROLL_PAGE,
    SIGN_STATE_WAIT_END,
    SIGN_STATE_SCROLL_OUT,
    SIGN_STATE_CLOSED,
};

// The sign window's styles, each a palette of its frame
#define SIGN_STYLE_COUNT 4

// How far below its place the sign window is when hidden, and how many pixels it scrolls in or out and to the next
// page in a frame
#define SIGN_HIDDEN_Y (-0x30)
#define SIGN_SCROLL_SPEED 0xc
#define SIGN_PAGE_SCROLL_SPEED 4

// The checker window's frame characters in their WINFRAME file, eight to a row
// The sheet's other tiles are never loaded
typedef enum {
    CHECKER_FRAME_TOP_LEFT,
    CHECKER_FRAME_TOP,
    CHECKER_FRAME_TOP_RIGHT,
    CHECKER_FRAME_LEFT = 8,
    CHECKER_FRAME_CENTER,
    CHECKER_FRAME_RIGHT,
    CHECKER_FRAME_BOTTOM_LEFT = 0x10,
    CHECKER_FRAME_BOTTOM,
    CHECKER_FRAME_BOTTOM_RIGHT,
} CheckerFrameTile;

// The planes that the second BG's windows are alpha blended over
#define MESSAGE_BG_BLEND_PLANES_UNDER                                                                                  \
    (GX_BLEND_PLANEMASK_BG0 | GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ)

// How the player advances a message: automatically, or with a held button
typedef struct {
    u8 autoAdvance;
    u8 timer;
    u8 held;
    u8 pad;
} MessageBGInput;

// The state of a window's wait-for-input cursor
struct MessageBGCursor {
    u8 shown;
    u8 frame;
    u8 timer;
    GFLBitmap *bitmap;
};

// Prints strings in a window through the system's print queue
typedef struct {
    FieldMessageBG *sys;
    BOOL idle;
    Font *font;
    PrintQueue *queue;
    MessageData *messageData;
    BmpWindow *window;
    StringBuf *stringBuffer;
    PrintWindow printWindow;
} MessageBGPrinter;

// A message balloon over an actor, which shakes as it opens
struct ActorMessageWindow {
    u8 unk0;
    u8 type;
    s16 shake;
    StringBuf *stringBuffer;
    TalkMessageWindowSystem *talk;
    MessageBGCursor cursor;
    FieldMessageBG *sys;
    const VecFx32 *positionSource;
    VecFx32 pos;
    u8 unk28[12];
};

// A message in a numbered talk window
typedef struct {
    StringBuf *stringBuffer;
    u32 userId;
    u32 index;
    TalkMessageWindowSystem *talk;
    u32 unk10[2];
} NumberedMessageWindow;

// The numbered windows' text origin in pixels, also included in their measured bounds
typedef struct {
    u8 x;
    u8 y;
} NumberedMessageWindowTextOrigin;

struct FieldMessageBG {
    HeapID heapId;
    u16 bg;
    u16 bg2;
    u16 palette;
    Font *font;
    PrintQueue *queue;
    MessageBGPrinter printers[MESSAGE_BG_PRINTER_COUNT];
    NumberedMessageWindow *numberedWins[MESSAGE_BG_NUMBERED_WIN_COUNT];
    ActorMessageWindow actorWins[ACTOR_MESSAGE_WIN_COUNT];
    TalkMessageWindowSystem *talk;
    MessageBGInput input;
    TCBExManager *tcbManager;
    G3DCamera *camera;
    TCB *vblankTcb;
    u8 resetBG2;
    u8 alphaBlend;
    void *bgCharFile;
    NNSG2dCharacterData *charData;
};

// A message printed a character at a time
typedef struct {
    u16 unk0;
    u16 wait;
    PrintStream *stream;
    FieldMessageBG *sys;
} MessageStream;

// The talk and system message windows
struct FieldMessageWindow {
    BmpWindow *window;
    MessageStream *stream;
    MessageBGPrinter *printer;
    MessageData *messageData;
    StringBuf *stringBuffer;
    FieldMessageBG *sys;
    MessageBGCursor cursor;
};

// The money and list windows
struct MoneyWindow {
    BmpWindow *window;
    MessageBGPrinter *printer;
    FieldMessageBG *sys;
};

struct ListMenuUI {
    FieldMessageBG *sys;
    MessageBGPrinter *printer;
    BmpWindow *window;
    ListMenuOption *options;
    BmpMenuList *list;
};

// The info message window, drawn with the talk window's frame, which shakes as it opens
struct InfoMessageWindow {
    MessageBGCursor cursor;
    StringBuf *stringBuffer;
    FieldMessageBG *sys;
    TalkMessageWindowSystem *talk;
    MessageData *messageData;
    BmpWindow *window;
    MessageStream *stream;
    MessageBGPrinter *printer;
    u32 state;
    s16 shake;
};

// The sign window, which scrolls in from below and shows its message two lines at a time
struct SignMessageWindow {
    FieldMessageBG *sys;
    BmpWindow *window;
    GFLBitmap *nextPage;
    GFLBitmap *page;
    const StringBuf *src;
    StringBuf *line;
    u32 state;
    s32 scroll;
    u32 pageScroll;
    u32 lineNumber;
    MessageBGCursor cursor;
    Font *font;
};

// The checker window, whose frame is drawn in its own bitmap
struct CheckerMessageWindow {
    BmpWindow *window;
    u32 unk4;
    FieldMessageBG *sys;
    GFLBitmap *cursorBack;
    MessageBGCursor cursor;
};

static MessageBGPrinter *MessageBGPrinter_Create(FieldMessageBG *sys, MessageData *messageData, BmpWindow *window);
static void MessageBGPrinter_Free(MessageBGPrinter *printer);
static void MessageBGPrinter_PrintMessage(MessageBGPrinter *printer, u16 x, u16 y, u32 messageId);
static void MessageBGPrinter_PrintStringBuf(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer);
static void MessageBGPrinter_PrintColorFont(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer, u16 color,
                                            Font *font);
static void MessageBGPrinter_PrintColor(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer, u16 color);
static BOOL MessageBGPrinter_IsIdle(MessageBGPrinter *printer);
static void MessageBGPrinter_Clear(MessageBGPrinter *printer);
static void MessageBGPrinter_ClearArea(MessageBGPrinter *printer, u32 x, u32 y, u32 width, u32 height);
static PrintQueue *MessageBGPrinter_GetQueue(MessageBGPrinter *printer);
static PrintWindow *MessageBGPrinter_GetPrintWindow(MessageBGPrinter *printer);
static MoneyWindow *MoneyWindow_Create(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y, u16 width,
                                       u16 height, u16 palette);
static ListMenuUI *ListMenuUI_CreateCore(FieldMessageBG *sys, const ListMenuRequest *request, ListMenuOption *options,
                                         u16 listTop, u16 cursorRow, u16 palette,
                                         BmpMenuListCursorCallback cursorCallback,
                                         BmpMenuListPrintCallback printCallback, void *work);
static ListMenuUI *MessageBGPrinter_CreateMenuFunctionPosition(FieldMessageBG *sys, const ListMenuRequest *request,
                                                               ListMenuOption *options, u16 listTop, u16 cursorRow);
static u32 FieldMessageBG_GetWidestOption(FieldMessageBG *sys, ListMenuOption *options, u32 *widestIndex, u32 spacing);
static void BmpMenuListSetup_Init(BmpMenuListHeader *header, const ListMenuRequest *request);

// The yes/no menu's request, which MessageBGPrinter_CreateYesNoMenu copies and sets the menu's position and size in. It
// is defined after the BG setup functions, where the size sort lays it out after their setups, as the ROM has it
static const ListMenuRequest sYesNoMenuRequest;

static MessageStream *MessageBGPrinter_CreateMessageStreamColor(FieldMessageBG *sys, StringBuf *stringBuffer,
                                                                BmpWindow *window, u16 x, u16 y, u32 wait,
                                                                u16 backgroundColor);
static BOOL MessageBGPrinter_MessageStreamCallback(u32 event);
static MessageStream *MessageBGPrinter_CreateMessageStream(FieldMessageBG *sys, StringBuf *stringBuffer,
                                                           BmpWindow *window, u16 x, u16 y, u32 wait);
static void MessageStream_Free(MessageStream *stream);
static u32 MessageStream_Update(MessageStream *stream);
static FieldMessageWindow *MessageBGPrinter_CreateSystemWindow(FieldMessageBG *sys, MessageData *messageData, u16 x,
                                                               u16 y, u16 width, u16 height);
static void ActorMessageWindow_Create(FieldMessageBG *sys, ActorMessageWindow *win, u32 type, const VecFx32 *pos,
                                      StringBuf *stringBuffer, u32 frameType, u32 tail);
static void MessageBGPrinter_SetupPlainWindow(FieldMessageBG *sys, InfoMessageWindow *win, u32 x, u32 y, u16 width,
                                              u16 height, u32 frameType);
static void MessageBGPrinter_SetupSubMessageWindow(FieldMessageBG *sys, NumberedMessageWindow *win,
                                                   StringBuf *stringBuffer, u16 index, u8 x, u8 y, u8 width, u8 height,
                                                   u32 userId, u32 frameType);
static void MessageBGPrinter_FreeSubMessageWindow(NumberedMessageWindow *win);
static BOOL MessageBGPrinter_SubMessageWindowMain(NumberedMessageWindow *win);
static void MessageBGPrinter_LoadBgWindowGraphics(u32 bg, u32 paletteSlot, u32 style, HeapID heapId);
static void MessageBGPrinter_DrawBgWindowFrame(u8 bg, u8 x, u8 y, u8 w, u8 h, u16 tile, u8 palette);
static void MessageBGPrinter_ClearBgWindowFrame(u8 bg, u8 x, u8 y, u8 w, u8 h, u16 tile, u8 palette);
static BOOL MessageBGPrinter_IsLineMissing(const StringBuf *src, StringBuf *dest, u32 line);
static BOOL MessageBGPrinter_PrintTwoLines(GFLBitmap *bitmap, Font *font, const StringBuf *src, StringBuf *dest,
                                           u32 *line, u8 color);
static BOOL MessageBGPrinter_RollLines(GFLBitmap *dest, GFLBitmap *src1, GFLBitmap *src2, int amount, u16 color);
static void CheckerMessageWindow_LoadPalette(u32 bg, u32 slot, HeapID heapId);
static void CheckerMessageWindow_LoadFrameTile(GFLBitmap *bitmap, u32 style, HeapID heapId, CheckerFrameTile tile);
static void CheckerMessageWindow_DrawFrame(GFLBitmap *bitmap, u32 style, HeapID heapId);
static void FieldMessageBG_DrawTextLines(u16 x, u16 y, GFLBitmap *bitmap, Font *font, const StringBuf *text,
                                         HeapID heapId);
static void MessageBGCursor_Init(MessageBGCursor *cursor, FieldMessageBG *sys);
static void MessageBGCursor_Free(MessageBGCursor *cursor);
static BOOL MessageBGCursor_IsShown(MessageBGCursor *cursor);
static void MessageBGCursor_Clear(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color);
static void MessageBGCursor_Draw(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color);
static void MessageBGPrinter_AnimateCursorOnFrame(MessageBGCursor *cursor, GFLBitmap *bitmap, GFLBitmap *dest);
static void MessageBGPrinter_LoadSystemWindowFrameGraphics(HeapID heapId);
static void MessageBGPrinter_DrawSystemWindowFrame(BmpWindow *win);
static BmpWindow *MessageBGPrinter_CreateSystemFrameWindow(u8 x, u8 y, u8 w, u8 h, HeapID heapId);
static void MessageBGPrinter_ClearSystemWindowFrame(BmpWindow *win);
static void MessageBGPrinter_DeleteSystemFrameWindow(BmpWindow *win);
static void MessageBGPrinter_InitBgTwoLayerTalk(FieldMessageBG *sys, BOOL loadFrame);
static void MessageBGPrinter_InitBgTwoLayer(FieldMessageBG *sys, BOOL loadFrame);
static void MessageBGPrinter_InitBgOneLayer(FieldMessageBG *sys);
static void MessageBGPrinter_VblankTalkSystemTask(TCB *tcb, void *data);
static void MessageBGPrinter_SetupSystemFrameBg(u32 create, u32 alphaBlend);
static void MessageBGPrinter_SetupSystemFrame(FieldMessageBG *sys);
static void MessageBGPrinter_LoadWindowGraphicsAll(u32 bg, HeapID heapId);
static void MessageBGPrinter_LoadWindowGraphicsStepFn(u32 bg, HeapID heapId, u32 step);
static void setAlphaBlend(BOOL on);
static BmpWindow *FieldMessageBG_CreateBmpWindow(u32 bg, u32 heapId, u32 x, u32 y, u16 w, u16 h, u16 palette);
static void MessageBGPrinter_DeleteWindow(BmpWindow *win);
static void MessageBGPrinter_LoadMenuGraphicsLower(u32 heapId);
static void loadPltt(u32 heapId);
static int FieldMessageBG_AddNumberedWindow(FieldMessageBG *sys, NumberedMessageWindow *win);
static NumberedMessageWindow *FieldMessageBG_TakeNumberedWindow(FieldMessageBG *sys, u32 userId);
static void MessageBGInput_Init(MessageBGInput *input);
static void MessageBGInput_Reset(MessageBGInput *input);
static void MessageBGInput_SetAutoAdvance(MessageBGInput *input, BOOL value);
static BOOL MessageBGInput_GetAutoAdvance(MessageBGInput *input);
static s32 MessageBGInput_GetTextWait(MessageBGInput *input);
static BOOL MessageBGPrinter_KeyWaitCheckSkip(MessageBGInput *input);
static BOOL MessageBGPrinter_KeyWaitCheckAdvance(MessageBGInput *input, BOOL fast);
static void MessageBGPrinter_StreamSetSpeed(PrintStream *stream, BOOL fast);

FieldMessageBG *CreateFieldMessageBGSystem(HeapID heapId, G3DCamera *camera) {
    FieldMessageBG *sys = GFL_HeapAllocate(heapId, sizeof(FieldMessageBG), TRUE, "field_msgbg.c", 422);

    sys->heapId = heapId;
    sys->bg = MESSAGE_BG_NO_BG;
    sys->bg2 = MESSAGE_BG_NO_BG;
    sys->camera = camera;
    sys->alphaBlend = TRUE;
    sys->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, sys->heapId);
    sys->queue = PrintQueue_CreateDefault(sys->heapId);
    sys->tcbManager = GFL_TCBExManagerCreate(sys->heapId, sys->heapId, 1, 4);
    MessageBGInput_Init(&sys->input);
    sys->bgCharFile = GFL_ArcSystemReadHeapNewLZ(ARCID_WINFRAME, 11, FALSE, heapId);
    NNS_G2dGetUnpackedBGCharacterData(sys->bgCharFile, &sys->charData);
    return sys;
}

void MessageBGPrinter_SetupBg(FieldMessageBG *sys) {
    MessageBGPrinter_InitBgTwoLayerTalk(sys, TRUE);
}

void MessageBGPrinter_SetupBgDelayed(FieldMessageBG *sys) {
    MessageBGPrinter_InitBgTwoLayer(sys, FALSE);
    if (sys->vblankTcb == NULL) {
        sys->vblankTcb = GFL_VBlankTCBAdd(MessageBGPrinter_VblankTalkSystemTask, sys, 0);
    }
}

void MessageBGPrinter_LoadWindowGraphics(u32 bg, HeapID heapId) {
    MessageBGPrinter_LoadWindowGraphicsAll(bg, heapId);
}

void MessageBGPrinter_LoadWindowGraphicsStep(FieldMessageBG *sys, u32 step) {
    MessageBGPrinter_LoadWindowGraphicsStepFn(sys->bg, sys->heapId, step);
}

void MessageBGPrinter_Delete(FieldMessageBG *sys) {
    int i = 0;
    MessageBGPrinter *printer = sys->printers;

    if (sys->bgCharFile != NULL) {
        GFL_HeapFree(sys->bgCharFile);
    }
    if (sys->talk != NULL) {
        TalkMessageWindowSystem_Free(sys->talk);
    }
    if (sys->tcbManager != NULL) {
        GFL_TCBExManagerFree(sys->tcbManager);
    }
    if (sys->bg != MESSAGE_BG_NO_BG) {
        GFL_BGSystemFreeFilledChar(sys->bg, 1, 0);
        GFL_BGSystemReleaseBG(sys->bg);
    }
    if (sys->bg2 != MESSAGE_BG_NO_BG) {
        GFL_BGSystemReleaseBG(sys->bg2);
    }
    for (; i < MESSAGE_BG_PRINTER_COUNT; i++, printer++) {
        if (printer->stringBuffer != NULL) {
            GFL_StringBufFree(printer->stringBuffer);
        }
    }
    if (sys->queue != NULL) {
        PrintQueue_Free(sys->queue);
    }
    if (sys->font != NULL) {
        GFL_FontFree(sys->font);
    }
    GFL_HeapFree(sys);
}

void MessageBGPrinter_ReleaseBg(FieldMessageBG *sys) {
    if (sys->talk != NULL) {
        TalkMessageWindowSystem_Free(sys->talk);
        sys->talk = NULL;
    }
    if (sys->bg != MESSAGE_BG_NO_BG) {
        GFL_BGSystemFreeFilledChar(sys->bg, 1, 0);
        GFL_BGSystemReleaseBG(sys->bg);
        sys->bg = MESSAGE_BG_NO_BG;
    }
}

BOOL MessageBGPrinter_ReleaseSystemFrame(FieldMessageBG *sys) {
    if (sys->bg2 != MESSAGE_BG_NO_BG) {
        GFL_BGSystemReleaseBG(sys->bg2);
        sys->bg2 = MESSAGE_BG_NO_BG;
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_SetupBgSingle(FieldMessageBG *sys) {
    if (sys->talk != NULL) {
        TalkMessageWindowSystem_Free(sys->talk);
    }
    MessageBGPrinter_InitBgOneLayer(sys);
    if (sys->vblankTcb == NULL) {
        sys->vblankTcb = GFL_VBlankTCBAdd(MessageBGPrinter_VblankTalkSystemTask, sys, 0);
    }
}

BOOL MessageBGPrinter_IsSetupDone(FieldMessageBG *sys) {
    if (sys->vblankTcb == NULL) {
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_Main(FieldMessageBG *sys) {
    MessageBGPrinter *printer;
    int i;
    NumberedMessageWindow **numberedWindow;

    PrintQueue_Main(sys->queue);
    numberedWindow = sys->numberedWins;
    for (i = 0; i < MESSAGE_BG_NUMBERED_WIN_COUNT; i++, numberedWindow++) {
        if (*numberedWindow != NULL) {
            MessageBGPrinter_SubMessageWindowMain(*numberedWindow);
        }
    }
    printer = sys->printers;
    for (i = 0; i < MESSAGE_BG_PRINTER_COUNT; i++, printer++) {
        if (printer->queue != NULL) {
            PrintWindow_Flush(&printer->printWindow, printer->queue);
            printer->idle = PrintWindow_IsPrinted(&printer->printWindow);
        }
    }
    GFL_TCBExManagerUpdate(sys->tcbManager);
    if (sys->talk != NULL) {
        TalkMessageWindowSystem_Update(sys->talk);
        TalkMessageWindow_EndUpdate(sys->talk);
    }
}

void MessageBGPrinter_DrawTalkSystem(FieldMessageBG *sys) {
    if (sys->talk != NULL) {
        TalkMessageWindowSystem_Draw(sys->talk);
    }
}

void MessageBGPrinter_ClearPrintQue(FieldMessageBG *sys) {
    PrintQueue_Clear(sys->queue);
}

BOOL MessageBGPrinter_IsPrintQueFinished(FieldMessageBG *sys) {
    return PrintQueue_IsEmpty(sys->queue);
}

PrintQueue *MessageBGPrinter_GetPrintQue(FieldMessageBG *sys) {
    return sys->queue;
}

Font *MessageBGPrinter_GetFont(FieldMessageBG *sys) {
    return sys->font;
}

MessageData *MessageBGPrinter_CreateMessageData(FieldMessageBG *sys, u32 fileId) {
    return GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, fileId, sys->heapId);
}

void MessageBGPrinter_DeleteMessageData(MessageData *messageData) {
    GFL_MessageDataFree(messageData);
}

void MessageBGPrinter_RequestSystemFrame(FieldMessageBG *sys) {
    sys->resetBG2 = TRUE;
}

void MessageBGPrinter_SetAutoMode(FieldMessageBG *sys, BOOL enable) {
    MessageBGInput_SetAutoAdvance(&sys->input, enable);
}

static MessageBGPrinter *MessageBGPrinter_Create(FieldMessageBG *sys, MessageData *messageData, BmpWindow *window) {
    int i = 0;
    MessageBGPrinter *printer = sys->printers;

    for (; i < MESSAGE_BG_PRINTER_COUNT; i++, printer++) {
        if (printer->queue == NULL) {
            printer->sys = sys;
            printer->window = window;
            printer->idle = TRUE;
            printer->font = sys->font;
            printer->queue = sys->queue;
            printer->stringBuffer = GFL_StringBufCreate(MESSAGE_BG_STRING_BUFFER_LEN, sys->heapId);
            printer->messageData = messageData;
            printer->printWindow.window = window;
            printer->printWindow.flushPending = FALSE;
            return printer;
        }
    }
    return NULL;
}

static void MessageBGPrinter_Free(MessageBGPrinter *printer) {
    printer->font = NULL;
    printer->queue = NULL;
    GFL_StringBufFree(printer->stringBuffer);
    printer->stringBuffer = NULL;
    printer->messageData = NULL;
}

static void MessageBGPrinter_PrintMessage(MessageBGPrinter *printer, u16 x, u16 y, u32 messageId) {
    GFL_MessageDataLoadStringBuffer(printer->messageData, messageId, printer->stringBuffer);
    PrintWindow_PrintNoColor(&printer->printWindow, printer->queue, x, y, printer->stringBuffer, printer->font);
}

static void MessageBGPrinter_PrintStringBuf(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer) {
    PrintWindow_PrintNoColor(&printer->printWindow, printer->queue, x, y, stringBuffer, printer->font);
}

static void MessageBGPrinter_PrintColorFont(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer, u16 color,
                                            Font *font) {
    PrintWindow_Print(&printer->printWindow, printer->queue, x, y, stringBuffer, font, color);
}

static void MessageBGPrinter_PrintColor(MessageBGPrinter *printer, u16 x, u16 y, StringBuf *stringBuffer, u16 color) {
    MessageBGPrinter_PrintColorFont(printer, x, y, stringBuffer, color, printer->font);
}

static BOOL MessageBGPrinter_IsIdle(MessageBGPrinter *printer) {
    return printer->idle;
}

static void MessageBGPrinter_Clear(MessageBGPrinter *printer) {
    GFL_BitmapFill(BmpWindow_GetBitmap(printer->window), MESSAGE_BG_COLOR_BG_FILL);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(printer->window));
}

static void MessageBGPrinter_ClearArea(MessageBGPrinter *printer, u32 x, u32 y, u32 width, u32 height) {
    GFL_BitmapFillArea(BmpWindow_GetBitmap(printer->window), x, y, width, height, MESSAGE_BG_COLOR_BG_FILL);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(printer->window));
}

static PrintQueue *MessageBGPrinter_GetQueue(MessageBGPrinter *printer) {
    return printer->queue;
}

static PrintWindow *MessageBGPrinter_GetPrintWindow(MessageBGPrinter *printer) {
    return &printer->printWindow;
}

static MoneyWindow *MoneyWindow_Create(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y, u16 width,
                                       u16 height, u16 palette) {
    u8 bg = sys->bg;
    MoneyWindow *win;

    MessageBGPrinter_SetupSystemFrame(sys);
    if (palette == MESSAGE_BG_PLTT_BG2) {
        bg = sys->bg2;
    }
    win = GFL_HeapAllocate(sys->heapId, sizeof(MoneyWindow), TRUE, "field_msgbg.c", 1158);
    win->sys = sys;
    win->window = FieldMessageBG_CreateBmpWindow(bg, sys->heapId, x, y, width, height, palette);
    win->printer = MessageBGPrinter_Create(sys, messageData, win->window);
    if (palette == MESSAGE_BG_PLTT_BG2) {
        MessageBGPrinter_LoadMenuGraphicsLower(sys->heapId);
        setAlphaBlend(sys->alphaBlend);
    } else {
        loadPltt(sys->heapId);
    }
    return win;
}

MoneyWindow *FieldMessageBG_CreateMoneyWindow(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y, u16 width,
                                              u16 height) {
    sys->palette = MESSAGE_BG_PLTT_BG2;
    return MoneyWindow_Create(sys, messageData, x, y, width, height, sys->palette);
}

void MessageBGPrinter_DeleteMessageWindow(MoneyWindow *win) {
    MessageBGPrinter_DeleteWindow(win->window);
    MessageBGPrinter_Free(win->printer);
    GFL_HeapFree(win);
}

void MessageBGPrinter_MessageWindowPrintMessage(MoneyWindow *win, u16 x, u16 y, u32 messageId) {
    MessageBGPrinter_PrintMessage(win->printer, x, y, messageId);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win->window));
}

void MessageBGPrinter_MessageWindowPrintString(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    MessageBGPrinter_PrintStringBuf(win->printer, x, y, stringBuffer);
}

void MessageBGPrinter_MessageWindowPrintStringColorFont(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer,
                                                        u16 color, Font *font) {
    MessageBGPrinter_PrintColorFont(win->printer, x, y, stringBuffer, color, font);
}

BOOL MessageBGPrinter_IsMessageWindowTransDone(MoneyWindow *win) {
    return MessageBGPrinter_IsIdle(win->printer);
}

void MessageBGPrinter_ClearMessageWindow(MoneyWindow *win) {
    MessageBGPrinter_Clear(win->printer);
}

void MessageBGPrinter_FillMessageWindow(MoneyWindow *win, u32 x, u32 y, u32 width, u32 height) {
    MessageBGPrinter_ClearArea(win->printer, x, y, width, height);
}

BmpWindow *MessageBGPrinter_GetMessageWindowBmpWindow(MoneyWindow *win) {
    return win->window;
}

MoneyWindow *MessageBGPrinter_CreateInfoMessageWindow(FieldMessageBG *sys, MessageData *messageData, u16 x, u16 y,
                                                      u16 width, u16 height) {
    MoneyWindow *win;

    sys->palette = MESSAGE_BG_PLTT_BG2;
    MessageBGPrinter_SetupSystemFrame(sys);
    win = GFL_HeapAllocate(sys->heapId, sizeof(MoneyWindow), TRUE, "field_msgbg.c", 1379);
    win->sys = sys;
    win->window = MessageBGPrinter_CreateSystemFrameWindow(x, y, width, height, sys->heapId);
    win->printer = MessageBGPrinter_Create(sys, messageData, win->window);
    setAlphaBlend(sys->alphaBlend);
    return win;
}

void MessageBGPrinter_DeleteInfoMessageWindow(MoneyWindow *win) {
    MessageBGPrinter_DeleteSystemFrameWindow(win->window);
    MessageBGPrinter_Free(win->printer);
    GFL_HeapFree(win);
}

void MessageBGPrinter_InfoMessageWindowPrintString(MoneyWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    MessageBGPrinter_PrintStringBuf(win->printer, x + 8, y, stringBuffer);
}

void MessageBGPrinter_ClearInfoMessageWindow(MoneyWindow *win) {
    MessageBGPrinter_Clear(win->printer);
}

static ListMenuUI *ListMenuUI_CreateCore(FieldMessageBG *sys, const ListMenuRequest *request, ListMenuOption *options,
                                         u16 listTop, u16 cursorRow, u16 palette,
                                         BmpMenuListCursorCallback cursorCallback,
                                         BmpMenuListPrintCallback printCallback, void *work) {
    u8 bg = sys->bg;
    ListMenuUI *menu;
    BmpMenuListHeader header;

    MessageBGPrinter_SetupSystemFrame(sys);
    if (palette == MESSAGE_BG_PLTT_BG2) {
        bg = sys->bg2;
    }
    menu = GFL_HeapAllocate(sys->heapId, sizeof(ListMenuUI), TRUE, "field_msgbg.c", 1545);
    BmpMenuListSetup_Init(&header, request);
    menu->sys = sys;
    menu->options = options;
    menu->window = FieldMessageBG_CreateBmpWindow(bg, sys->heapId, request->x, request->y, request->width,
                                                  request->height, palette);
    menu->printer = MessageBGPrinter_Create(sys, NULL, menu->window);
    header.messageData = NULL;
    header.printWindow = MessageBGPrinter_GetPrintWindow(menu->printer);
    header.queue = MessageBGPrinter_GetQueue(menu->printer);
    header.font = sys->font;
    header.options = options;
    header.printCallback = printCallback;
    header.cursorCallback = cursorCallback;
    header.work = work;
    menu->list = BmpMenuList_Create(&header, listTop, cursorRow, sys->heapId);
    BmpMenuList_LoadCursor(menu->list, sys->heapId);
    if (palette == MESSAGE_BG_PLTT_BG2) {
        MessageBGPrinter_LoadMenuGraphicsLower(sys->heapId);
        setAlphaBlend(sys->alphaBlend);
    } else {
        loadPltt(sys->heapId);
    }
    return menu;
}

ListMenuUI *MessageBGPrinter_CreateMenuFunctionCallback(FieldMessageBG *sys, const ListMenuRequest *request,
                                                        ListMenuOption *options, u16 listTop, u16 cursorRow,
                                                        BmpMenuListCursorCallback cursorCallback,
                                                        BmpMenuListPrintCallback printCallback, void *work) {
    sys->palette = MESSAGE_BG_PLTT_BG2;
    return ListMenuUI_CreateCore(sys, request, options, listTop, cursorRow, sys->palette, cursorCallback, printCallback,
                                 work);
}

static ListMenuUI *MessageBGPrinter_CreateMenuFunctionPosition(FieldMessageBG *sys, const ListMenuRequest *request,
                                                               ListMenuOption *options, u16 listTop, u16 cursorRow) {
    return MessageBGPrinter_CreateMenuFunctionCallback(sys, request, options, listTop, cursorRow, NULL,
                                                       request->printCallback, NULL);
}

ListMenuUI *MessageBGPrinter_CreateMenuFunction(FieldMessageBG *sys, const ListMenuRequest *request,
                                                ListMenuOption *options) {
    return MessageBGPrinter_CreateMenuFunctionPosition(sys, request, options, 0, 0);
}

ListMenuUI *ListMenuUI_Create(FieldMessageBG *sys, ListMenuRequest *request, ListMenuOption *options,
                              BmpMenuListCursorCallback callback, void *work, u16 listTop, u16 cursorRow,
                              u32 cancelable) {
    ListMenuUI *menu =
        ListMenuUI_CreateCore(sys, request, options, listTop, cursorRow, sys->palette, callback, NULL, work);

    if (cancelable == FALSE) {
        BmpMenuList_SetCancelDisabled(menu->list, TRUE);
    }
    return menu;
}

void MessageBGPrinter_DeleteMenuFunction(ListMenuUI *menu) {
    BmpMenuList_Free(menu->list, NULL, NULL);
    ListMenuCore_FreeOptionList(menu->options);
    MessageBGPrinter_DeleteWindow(menu->window);
    MessageBGPrinter_Free(menu->printer);
    GFL_HeapFree(menu);
}

s32 ListMenuUI_Update(ListMenuUI *menu) {
    s32 result;

    if (!MessageBGPrinter_IsPrintQueFinished(menu->sys)) {
        return BMP_MENU_LIST_NULL;
    }
    result = BmpMenuList_Update(menu->list);
    if (result == BMP_MENU_LIST_NULL) {
        return BMP_MENU_LIST_NULL;
    }
    if (result == BMP_MENU_LIST_CANCEL) {
        return BMP_MENU_LIST_CANCEL;
    }
    return result;
}

void MessageBGPrinter_RewriteMenuFunction(ListMenuUI *menu) {
    BmpMenuList_Redraw(menu->list);
}

ListMenuOption *InitListMenuOptionHeap(u32 count, HeapID heapId) {
    return ListMenuCore_CreateOptionList(count, heapId);
}

ListMenuOption *MessageBGPrinter_CreateMenuItemsFromTable(const ListMenuRow *rows, s32 count, MessageData *messageData,
                                                          HeapID heapId) {
    ListMenuOption *options = InitListMenuOptionHeap(count, heapId);
    s32 i;

    for (i = 0; i < count; i++) {
        ListMenuCore_AppendMessageOption(options, messageData, rows[i].messageId, rows[i].value, heapId);
    }
    return options;
}

void AppendListMenuOption(ListMenuOption *options, StringBuf *text, u32 value, HeapID heapId) {
    ListMenuCore_AppendStringBufOption(options, text, value, heapId);
}

void MessageBGPrinter_DeleteMenuItems(ListMenuOption *options) {
    ListMenuCore_FreeStringBufs(options);
}

static u32 FieldMessageBG_GetWidestOption(FieldMessageBG *sys, ListMenuOption *options, u32 *widestIndex, u32 spacing) {
    u32 widest = 0;
    u32 index = 0;
    u32 i = 0;

    while (options->text != LIST_MENU_END) {
        u32 width;

        if (options->text == NULL) {
            break;
        }
        width = GFL_FontGetBlockWidth(options->text, sys->font, spacing);
        if (width > widest) {
            widest = width;
            index = i;
        }
        options++;
        i++;
    }
    *widestIndex = index;
    return widest;
}

u32 ListMenuCore_GetOptionCount(ListMenuOption *options) {
    return ListMenuCore_GetFirstFreeIndex(options);
}

u32 CalculationListMenuWidth(FieldMessageBG *sys, ListMenuOption *options, u32 fontSizeX, u32 letterSpacing) {
    u32 widestIndex;
    u32 width = FieldMessageBG_GetWidestOption(sys, options, &widestIndex, letterSpacing);
    u32 tiles;

    width += letterSpacing + 16;
    tiles = width / 8;

    if (width % 8) {
        tiles++;
    }
    return tiles;
}

u32 CalculationListMenuHeight(u32 rows, u32 rowHeight, u32 lineSpacing, BOOL scrolls) {
    u32 lineHeight = rowHeight + lineSpacing;
    u32 pixels = rows * lineHeight;
    u32 tiles;

    if (lineHeight < 15) {
        pixels += 15 - lineHeight;
    }
    tiles = (pixels + 7) / 8;
    if (scrolls && tiles * 8 - pixels < 6) {
        tiles++;
    }
    return tiles;
}

void ListMenuRequest_Set(ListMenuRequest *request, u16 count, u16 x, u16 y, u16 width, u16 height) {
    request->count = count;
    request->y = y;
    request->x = x;
    request->width = width;
    request->height = height;
}

void MessageBGPrinter_DrawMenuFunctionFrame(ListMenuUI *menu) {
    BmpWindow_DrawFrame(menu->window, WINDOW_FRAME_TRANSFER_NOW, MESSAGE_BG_CHAR_FRAME, MESSAGE_BG_PLTT_BG2_FRAME);
}

static void BmpMenuListSetup_Init(BmpMenuListHeader *header, const ListMenuRequest *request) {
    MI_CpuFill8(header, 0, sizeof(BmpMenuListHeader));
    header->count = request->count;
    header->maxShown = request->maxShown;
    header->labelX = request->labelX;
    header->itemX = request->itemX;
    header->cursorX = request->cursorX;
    header->y = request->listY;
    header->fgColor = request->fgColor;
    header->bgColor = request->bgColor;
    header->shadowColor = request->shadowColor;
    header->letterSpacing = request->letterSpacing;
    header->lineSpacing = request->lineSpacing;
    header->pageSkip = request->pageSkip;
    header->fontSizeX = request->fontSizeX;
    header->fontSizeY = request->rowHeight;
    header->printCallback = request->printCallback;
    header->wait = 20;
}

ListMenuUI *MessageBGPrinter_CreateYesNoMenu(FieldMessageBG *sys, u32 cursorRow) {
    ListMenuRequest request = sYesNoMenuRequest;
    ListMenuRow rows[2] = { { YesNo_Text_Yes, { MESSAGE_BG_YES_NO_YES } },
                            { YesNo_Text_No, { MESSAGE_BG_YES_NO_NUMBER } } };
    MessageData *messageData = MessageBGPrinter_CreateMessageData(sys, TEXT_BANK_YES_NO);
    ListMenuOption *options = MessageBGPrinter_CreateMenuItemsFromTable(rows, 2, messageData, sys->heapId);
    ListMenuUI *menu;

    GFL_MessageDataFree(messageData);
    ListMenuRequest_Set(&request, 2, 24, 10, 7, 4);
    menu = ListMenuUI_CreateCore(sys, &request, options, 0, cursorRow, sys->palette, NULL, NULL, NULL);
    BmpMenuList_SetCancelDisabled(menu->list, FALSE);
    return menu;
}

u32 MessageBGPrinter_YesNoMenuMain(ListMenuUI *menu) {
    s32 result = ListMenuUI_Update(menu);

    if (result == BMP_MENU_LIST_NULL) {
        return MESSAGE_BG_YES_NO_WAITING;
    }
    if (result == BMP_MENU_LIST_CANCEL) {
        return MESSAGE_BG_YES_NO_NUMBER;
    }
    return result;
}

static MessageStream *MessageBGPrinter_CreateMessageStreamColor(FieldMessageBG *sys, StringBuf *stringBuffer,
                                                                BmpWindow *window, u16 x, u16 y, u32 wait,
                                                                u16 backgroundColor) {
    MessageStream *stream = GFL_HeapAllocate(sys->heapId, sizeof(MessageStream), TRUE, "field_msgbg.c", 2179);

    stream->sys = sys;
    stream->wait = wait;
    stream->stream =
        PrintStream_CreateWithCallback(window, x, y, stringBuffer, sys->font, wait, sys->tcbManager, 0, sys->heapId,
                                       backgroundColor, MessageBGPrinter_MessageStreamCallback);
    MessageBGInput_Reset(&stream->sys->input);
    return stream;
}

static BOOL MessageBGPrinter_MessageStreamCallback(u32 event) {
    switch (event) {
    case MESSAGE_BG_EVENT_KNOCK:
        GFL_SoundSEPlay(SEQ_SE_KON);
        break;
    case MESSAGE_BG_EVENT_WAIT_SOUND:
        return GFL_SoundPlayerIsActiveAny();
    }
    return FALSE;
}

static MessageStream *MessageBGPrinter_CreateMessageStream(FieldMessageBG *sys, StringBuf *stringBuffer,
                                                           BmpWindow *window, u16 x, u16 y, u32 wait) {
    return MessageBGPrinter_CreateMessageStreamColor(sys, stringBuffer, window, x, y, wait, 15);
}

static void MessageStream_Free(MessageStream *stream) {
    PrintStream_Delete(stream->stream);
    GFL_HeapFree(stream);
}

static u32 MessageStream_Update(MessageStream *stream) {
    u32 state = PrintStream_GetState(stream->stream);

    switch (state) {
    case PRINT_STREAM_RUNNING:
        if (MessageBGPrinter_KeyWaitCheckSkip(&stream->sys->input)) {
            MessageBGPrinter_StreamSetSpeed(stream->stream, TRUE);
        } else {
            MessageBGPrinter_StreamSetSpeed(stream->stream, FALSE);
        }
        break;
    case PRINT_STREAM_PAUSED:
        if (MessageBGPrinter_KeyWaitCheckAdvance(&stream->sys->input, PrintStream_GetPageMode(stream->stream))) {
            if (!MessageBGInput_GetAutoAdvance(&stream->sys->input)) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            }
            PrintStream_Continue(stream->stream);
            state = PRINT_STREAM_RUNNING;
            MessageBGPrinter_StreamSetSpeed(stream->stream, FALSE);
        }
        break;
    case PRINT_STREAM_DONE:
        break;
    }
    return state;
}

static FieldMessageWindow *MessageBGPrinter_CreateSystemWindow(FieldMessageBG *sys, MessageData *messageData, u16 x,
                                                               u16 y, u16 width, u16 height) {
    FieldMessageWindow *win;

    sys->palette = MESSAGE_BG_PLTT_BG2;
    MessageBGPrinter_SetupSystemFrame(sys);
    win = GFL_HeapAllocate(sys->heapId, sizeof(FieldMessageWindow), TRUE, "field_msgbg.c", 2340);
    win->sys = sys;
    win->messageData = messageData;
    win->window = FieldMessageBG_CreateBmpWindow(sys->bg2, sys->heapId, x, y, width, height, sys->palette);
    win->stringBuffer = GFL_StringBufCreate(MESSAGE_BG_STRING_BUFFER_LEN, sys->heapId);
    MessageBGCursor_Init(&win->cursor, sys);
    MessageBGPrinter_LoadMenuGraphicsLower(sys->heapId);
    setAlphaBlend(sys->alphaBlend);
    return win;
}

void MessageBGPrinter_DeleteSystemWindow(FieldMessageWindow *win) {
    MessageBGPrinter_DeleteWindow(win->window);
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    GFL_StringBufFree(win->stringBuffer);
    MessageBGCursor_Free(&win->cursor);
    GFL_HeapFree(win);
}

void MessageBGPrinter_SystemWindowPrintMessage(FieldMessageWindow *win, u16 x, u16 y, u32 messageId) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    GFL_MessageDataLoadStringBuffer(win->messageData, messageId, win->stringBuffer);
    win->stream = MessageBGPrinter_CreateMessageStream(win->sys, win->stringBuffer, win->window, x, y,
                                                       MessageBGInput_GetTextWait(&win->sys->input));
}

void MessageBGPrinter_SystemWindowPrintString(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    win->stream = MessageBGPrinter_CreateMessageStream(win->sys, stringBuffer, win->window, x, y,
                                                       MessageBGInput_GetTextWait(&win->sys->input));
}

BOOL MessageBGPrinter_SystemWindowMain(FieldMessageWindow *win) {
    u32 state = MessageStream_Update(win->stream);

    GCTX_HIDGetPressedKeys();
    GCTX_HIDGetHeldKeys();
    switch (state) {
    case PRINT_STREAM_RUNNING:
        if (MessageBGCursor_IsShown(&win->cursor) == TRUE) {
            MessageBGCursor_Clear(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_PAUSED:
        if (!MessageBGInput_GetAutoAdvance(&win->sys->input)) {
            MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_DONE:
        return TRUE;
    }
    return FALSE;
}

FieldMessageWindow *MessageBGPrinter_CreateBottomSystemWindow(FieldMessageBG *sys, MessageData *messageData) {
    return MessageBGPrinter_CreateSystemWindow(sys, messageData, 1, 19, 30, 4);
}

void MessageBGPrinter_ClearSystemWindow(FieldMessageWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG_FILL);
    GFL_BGSystemLoadScript(win->sys->bg);
}

BmpWindow *MessageBGPrinter_GetSystemWindowBmpWindow(FieldMessageWindow *win) {
    return win->window;
}

FieldMessageWindow *MessageBGPrinter_CreateInfoSystemWindow(FieldMessageBG *sys, MessageData *messageData, u32 y) {
    FieldMessageWindow *win;

    sys->palette = MESSAGE_BG_PLTT_BG2;
    MessageBGPrinter_SetupSystemFrame(sys);
    win = GFL_HeapAllocate(sys->heapId, sizeof(FieldMessageWindow), TRUE, "field_msgbg.c", 2585);
    win->sys = sys;
    win->messageData = messageData;
    win->window = MessageBGPrinter_CreateSystemFrameWindow(1, y, 30, 4, sys->heapId);
    win->stringBuffer = GFL_StringBufCreate(MESSAGE_BG_STRING_BUFFER_LEN, sys->heapId);
    MessageBGCursor_Init(&win->cursor, sys);
    MessageBGPrinter_LoadMenuGraphicsLower(sys->heapId);
    setAlphaBlend(sys->alphaBlend);
    return win;
}

void MessageBGPrinter_DeleteInfoSystemWindow(FieldMessageWindow *win) {
    MessageBGPrinter_DeleteSystemFrameWindow(win->window);
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    GFL_StringBufFree(win->stringBuffer);
    MessageBGCursor_Free(&win->cursor);
    GFL_HeapFree(win);
}

void MessageBGPrinter_InfoSystemWindowPrintMessage(FieldMessageWindow *win, u16 x, u16 y, u32 messageId) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    GFL_MessageDataLoadStringBuffer(win->messageData, messageId, win->stringBuffer);
    win->stream = MessageBGPrinter_CreateMessageStream(win->sys, win->stringBuffer, win->window, x + 8, y,
                                                       MessageBGInput_GetTextWait(&win->sys->input));
}

void MessageBGPrinter_InfoSystemWindowPrintString(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    win->stream = MessageBGPrinter_CreateMessageStream(win->sys, stringBuffer, win->window, x + 8, y,
                                                       MessageBGInput_GetTextWait(&win->sys->input));
}

BOOL MessageBGPrinter_InfoSystemWindowMain(FieldMessageWindow *win) {
    u32 state = MessageStream_Update(win->stream);

    GCTX_HIDGetPressedKeys();
    GCTX_HIDGetHeldKeys();
    switch (state) {
    case PRINT_STREAM_RUNNING:
        if (MessageBGCursor_IsShown(&win->cursor) == TRUE) {
            MessageBGCursor_Clear(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_PAUSED:
        if (!MessageBGInput_GetAutoAdvance(&win->sys->input)) {
            MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_DONE:
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_SystemWindowDrawCursor(FieldMessageWindow *win) {
    if (!MessageBGInput_GetAutoAdvance(&win->sys->input)) {
        MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
        BmpWindow_FlushChar(win->window);
    }
}

void MessageBGPrinter_ClearInfoSystemWindow(FieldMessageWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG_FILL);
    GFL_BGSystemLoadScript(win->sys->bg);
}

void MessageBGPrinter_InfoSystemWindowPrintStringNow(FieldMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    win->printer = MessageBGPrinter_Create(win->sys, NULL, win->window);
    MessageBGPrinter_PrintStringBuf(win->printer, x + 8, y, stringBuffer);
}

BmpWindow *MessageBGPrinter_GetInfoSystemWindowBmpWindow(FieldMessageWindow *win) {
    return win->window;
}

static void ActorMessageWindow_Create(FieldMessageBG *sys, ActorMessageWindow *win, u32 type, const VecFx32 *pos,
                                      StringBuf *stringBuffer, u32 frameType, u32 tail) {
    win->positionSource = pos;
    win->pos = *pos;
    sys->palette = MESSAGE_BG_PLTT_TALK;
    win->sys = sys;
    win->talk = sys->talk;
    win->type = type;
    loadPltt(sys->heapId);
    setAlphaBlend(FALSE);
    switch (type) {
    case ACTOR_MESSAGE_WINDOW_TOP:
        ActorMessageWindow_CreateAtTop(win->talk, ACTOR_MESSAGE_WINDOW_TOP, pos, stringBuffer, 15, frameType, tail,
                                       MessageBGInput_GetTextWait(&sys->input));
        break;
    case ACTOR_MESSAGE_WINDOW_BOTTOM:
        ActorMessageWindow_CreateAtBottom(win->talk, ACTOR_MESSAGE_WINDOW_BOTTOM, pos, stringBuffer, 15, frameType,
                                          tail, MessageBGInput_GetTextWait(&sys->input));
        break;
    default:
        ActorMessageWindow_CreateAtAutoPosition(win->talk, ACTOR_MESSAGE_WINDOW_AUTO, pos, stringBuffer, 15, frameType,
                                                MessageBGInput_GetTextWait(&sys->input));
        break;
    }
    MessageBGInput_Reset(&sys->input);
    TalkMessageWindow_Open(win->talk, win->type);
    MessageBGCursor_Init(&win->cursor, sys);
    if (frameType == TALKMSG_WINDOW_FRAME_SPIKY) {
        win->shake = 8;
        GFL_SoundSEPlay(SEQ_SE_SYS_58);
    }
}

ActorMessageWindow *ActorMessageWindow_CheckAndCreate(FieldMessageBG *sys, s32 type, const VecFx32 *pos,
                                                      StringBuf *stringBuffer, u32 frameType, u32 tail) {
    if (type < ACTOR_MESSAGE_WIN_COUNT) {
        ActorMessageWindow *win = &sys->actorWins[type];

        if (win->talk == NULL) {
            ActorMessageWindow_Create(sys, win, type, pos, stringBuffer, frameType, tail);
            return win;
        }
    }
    return NULL;
}

void MessageBGPrinter_DeleteTalkWindow(ActorMessageWindow *win) {
    if (win->stringBuffer != NULL) {
        GFL_StringBufFree(win->stringBuffer);
    }
    MessageBGCursor_Free(&win->cursor);
    TalkMessageWindow_Close(win->talk, win->type);
}

BOOL MessageBGPrinter_WaitTalkWindowClose(ActorMessageWindow *win) {
    if (TalkMessageWindow_IsWindowFree(win->talk, win->type)) {
        MI_CpuFill8(win, 0, sizeof(ActorMessageWindow));
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_ClearTalkWindow(ActorMessageWindow *win) {
    if (win->stringBuffer != NULL) {
        GFL_StringBufFree(win->stringBuffer);
    }
    TalkMessageWindow_Release(win->talk, win->type);
    MessageBGCursor_Free(&win->cursor);
    MI_CpuFill8(win, 0, sizeof(ActorMessageWindow));
}

void MessageBGPrinter_TalkWindowPrintString(ActorMessageWindow *actorWindow, StringBuf *stringBuffer) {
    BmpWindow *win = TalkMessageWindow_GetBmpWindow(actorWindow->talk, actorWindow->type);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), MESSAGE_BG_COLOR_BG_FILL);
    TalkMessageWindow_Reprint(actorWindow->talk, actorWindow->type, stringBuffer,
                              MessageBGInput_GetTextWait(&actorWindow->sys->input));
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

BOOL MessageBGPrinter_TalkWindowMain(ActorMessageWindow *actorWindow) {
    BmpWindow *win;
    GFLBitmap *bitmap;
    PrintStream *stream;
    u32 state;

    if (!TalkMessageWindow_IsWindowShown(actorWindow->talk, actorWindow->type)) {
        return FALSE;
    }
    stream = TalkMessageWindow_GetPrintStream(actorWindow->talk, actorWindow->type);
    state = PrintStream_GetState(stream);
    GFL_BGSystemMoveBG(MESSAGE_BG_BG, BG_MOVE_SET_Y, actorWindow->shake);
    if (actorWindow->shake < 0) {
        actorWindow->shake += 2;
        if (actorWindow->shake > 0) {
            actorWindow->shake = 0;
        }
    }
    actorWindow->shake = -actorWindow->shake;
    switch (state) {
    case PRINT_STREAM_RUNNING:
        if (MessageBGCursor_IsShown(&actorWindow->cursor) == TRUE) {
            win = TalkMessageWindow_GetBmpWindow(actorWindow->talk, actorWindow->type);
            MessageBGCursor_Clear(&actorWindow->cursor, BmpWindow_GetBitmap(win), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win);
        }
        if (MessageBGPrinter_KeyWaitCheckSkip(&actorWindow->sys->input)) {
            MessageBGPrinter_StreamSetSpeed(stream, TRUE);
        } else {
            MessageBGPrinter_StreamSetSpeed(stream, FALSE);
        }
        break;
    case PRINT_STREAM_PAUSED:
        win = TalkMessageWindow_GetBmpWindow(actorWindow->talk, actorWindow->type);
        bitmap = BmpWindow_GetBitmap(win);
        if (MessageBGInput_GetAutoAdvance(&actorWindow->sys->input) == FALSE) {
            MessageBGPrinter_AnimateCursor(&actorWindow->cursor, bitmap, MESSAGE_BG_COLOR_BG);
        }
        if (MessageBGPrinter_KeyWaitCheckAdvance(&actorWindow->sys->input, PrintStream_GetPageMode(stream))) {
            if (MessageBGInput_GetAutoAdvance(&actorWindow->sys->input) == FALSE) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
            }
            PrintStream_Continue(stream);
            MessageBGCursor_Clear(&actorWindow->cursor, bitmap, MESSAGE_BG_COLOR_BG);
            MessageBGPrinter_StreamSetSpeed(stream, FALSE);
        }
        BmpWindow_FlushChar(win);
        break;
    case PRINT_STREAM_DONE:
        if (actorWindow->shake != 0) {
            actorWindow->shake = 0;
            GFL_BGSystemMoveBG(MESSAGE_BG_BG, BG_MOVE_SET_Y, actorWindow->shake);
        }
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_TalkWindowDrawCursor(ActorMessageWindow *actorWindow) {
    BmpWindow *win;

    if (MessageBGInput_GetAutoAdvance(&actorWindow->sys->input) == FALSE) {
        win = TalkMessageWindow_GetBmpWindow(actorWindow->talk, actorWindow->type);
        MessageBGPrinter_AnimateCursor(&actorWindow->cursor, BmpWindow_GetBitmap(win), MESSAGE_BG_COLOR_BG);
        BmpWindow_FlushChar(win);
    }
}

static void MessageBGPrinter_SetupPlainWindow(FieldMessageBG *sys, InfoMessageWindow *win, u32 x, u32 y, u16 width,
                                              u16 height, u32 frameType) {
    sys->palette = MESSAGE_BG_PLTT_TALK;
    win->talk = sys->talk;
    loadPltt(sys->heapId);
    setAlphaBlend(FALSE);
    win->window = TalkMessageWindow_AddFrameWindow(win->talk, x, y, width, height, frameType);
    MessageBGCursor_Init(&win->cursor, sys);
}

InfoMessageWindow *MessageBGPrinter_CreatePlainWindow(FieldMessageBG *sys, MessageData *messageData, u32 frameType,
                                                      u16 x, u16 y, u16 width, u16 height) {
    InfoMessageWindow *win = GFL_HeapAllocate(sys->heapId, sizeof(InfoMessageWindow), TRUE, "field_msgbg.c", 3276);

    win->sys = sys;
    win->messageData = messageData;
    win->stringBuffer = GFL_StringBufCreate(MESSAGE_BG_STRING_BUFFER_LEN, sys->heapId);
    MessageBGPrinter_SetupPlainWindow(sys, win, x, y, width, height, frameType);
    if (frameType == TALKMSG_WINDOW_FRAME_SPIKY) {
        win->shake = 8;
    }
    return win;
}

void MessageBGPrinter_DeletePlainWindow(InfoMessageWindow *win) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    if (win->stringBuffer != NULL) {
        GFL_StringBufFree(win->stringBuffer);
    }
    TalkMessageWindow_DeleteFrameWindow(win->talk, win->window);
    MessageBGCursor_Free(&win->cursor);
    GFL_HeapFree(win);
}

void MessageBGPrinter_ClearPlainWindow(InfoMessageWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG_FILL);
    GFL_BGSystemLoadScript(win->sys->bg);
}

void MessageBGPrinter_OpenPlainWindow(InfoMessageWindow *win) {
    TalkMessageWindow_ClearWindowFrame(win->talk, win->window);
}

void MessageBGPrinter_PlainWindowPrintMessage(InfoMessageWindow *win, u16 x, u16 y, u32 messageId) {
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    win->printer = MessageBGPrinter_Create(win->sys, win->messageData, win->window);
    MessageBGPrinter_PrintMessage(win->printer, x, y, messageId);
}

void MessageBGPrinter_PlainWindowPrintString(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    win->printer = MessageBGPrinter_Create(win->sys, NULL, win->window);
    MessageBGPrinter_PrintStringBuf(win->printer, x, y, stringBuffer);
}

void MessageBGPrinter_PlainWindowPrintStringColor(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer,
                                                  u16 color) {
    if (win->printer != NULL) {
        MessageBGPrinter_Free(win->printer);
    }
    win->printer = MessageBGPrinter_Create(win->sys, NULL, win->window);
    MessageBGPrinter_PrintColor(win->printer, x, y, stringBuffer, color);
}

void MessageBGPrinter_PlainWindowPrintStream(InfoMessageWindow *win, u16 x, u16 y, StringBuf *stringBuffer) {
    if (win->stream != NULL) {
        MessageStream_Free(win->stream);
    }
    win->stream = MessageBGPrinter_CreateMessageStream(win->sys, stringBuffer, win->window, x, y,
                                                       MessageBGInput_GetTextWait(&win->sys->input));
}

BOOL MessageBGPrinter_PlainWindowMain(InfoMessageWindow *win) {
    u32 result;

    GCTX_HIDGetPressedKeys();
    GCTX_HIDGetHeldKeys();
    result = MessageStream_Update(win->stream);
    win->state = PrintStream_GetState(win->stream->stream);
    GFL_BGSystemMoveBG(MESSAGE_BG_BG, BG_MOVE_SET_Y, win->shake);
    if (win->shake < 0) {
        win->shake += 2;
        if (win->shake > 0) {
            win->shake = 0;
        }
    }
    win->shake = -win->shake;
    switch (result) {
    case PRINT_STREAM_RUNNING:
        if (MessageBGCursor_IsShown(&win->cursor) == TRUE) {
            MessageBGCursor_Clear(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_PAUSED:
        if (MessageBGInput_GetAutoAdvance(&win->sys->input) == FALSE) {
            MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
        }
        break;
    case PRINT_STREAM_DONE:
        if (win->shake != 0) {
            win->shake = 0;
            GFL_BGSystemMoveBG(MESSAGE_BG_BG, BG_MOVE_SET_Y, win->shake);
        }
        return TRUE;
    }
    return FALSE;
}

void MessageBGPrinter_PlainWindowDrawCursor(InfoMessageWindow *win) {
    if (MessageBGInput_GetAutoAdvance(&win->sys->input) == FALSE) {
        MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
        BmpWindow_FlushChar(win->window);
    }
}

u32 MessageBGPrinter_GetPlainWindowStreamState(InfoMessageWindow *win) {
    return win->state;
}

static inline void NumberedMessageWindow_InitTextOrigin(NumberedMessageWindowTextOrigin *origin) {
    origin->x = 2;
    origin->y = 0;
}

static void MessageBGPrinter_SetupSubMessageWindow(FieldMessageBG *sys, NumberedMessageWindow *win,
                                                   StringBuf *stringBuffer, u16 index, u8 x, u8 y, u8 width, u8 height,
                                                   u32 userId, u32 frameType) {
    NumberedMessageWindowTextOrigin origin;

    NumberedMessageWindow_InitTextOrigin(&origin);
    sys->palette = MESSAGE_BG_PLTT_TALK;
    win->talk = sys->talk;
    win->index = index;
    win->userId = userId;
    loadPltt(sys->heapId);
    setAlphaBlend(FALSE);
    TalkMessageWindow_SetupPlainWindow(win->talk, win->index, stringBuffer, x, y, width, height, 0xff, frameType,
                                       MessageBGInput_GetTextWait(&sys->input), origin.x, origin.y);
    TalkMessageWindow_Open(win->talk, win->index);
}

void CalculationMessageWindowDimensions(FieldMessageBG *sys, StringBuf *str, u8 *width, u8 *height) {
    NumberedMessageWindowTextOrigin origin;
    u32 w;
    u32 h;
    u32 pixels;

    NumberedMessageWindow_InitTextOrigin(&origin);
    w = GFL_FontGetBlockWidth(str, sys->font, 0) + origin.x;
    h = GFL_FontGetBlockHeight(str, sys->font) + origin.y;

    // Each size becomes tiles in place, rounded up when its pixels don't fill the last tile
    pixels = w;
    w = pixels / 8;
    if (pixels % 8) {
        w++;
    }
    *width = w;
    pixels = h;
    h = pixels / 8;
    if (pixels % 8) {
        h++;
    }
    *height = h;
}

void MessageBGPrinter_AddSubMessageWindowMessage(FieldMessageBG *sys, MessageData *messageData, u32 messageId,
                                                 u16 userId, u8 x, u8 y, u8 width, u8 height) {
    NumberedMessageWindow *win =
        GFL_HeapAllocate(sys->heapId, sizeof(NumberedMessageWindow), TRUE, "field_msgbg.c", 3662);
    int slot = FieldMessageBG_AddNumberedWindow(sys, win);

    win->stringBuffer = GFL_StringBufCreate(MESSAGE_BG_NUMBERED_STRING_BUFFER_LEN, sys->heapId);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    MessageBGPrinter_SetupSubMessageWindow(sys, win, win->stringBuffer, slot + ACTOR_MESSAGE_WIN_COUNT, x, y, width,
                                           height, userId, TALKMSG_WINDOW_FRAME_NORMAL);
}

void MessageBGPrinter_AddSubMessageWindowString(FieldMessageBG *sys, StringBuf *stringBuffer, u16 userId, u8 x, u8 y,
                                                u8 width, u8 height) {
    MessageBGPrinter_AddSubMessageWindowStringFrame(sys, stringBuffer, userId, x, y, width, height,
                                                    TALKMSG_WINDOW_FRAME_NORMAL);
}

void MessageBGPrinter_AddSubMessageWindowStringFrame(FieldMessageBG *sys, StringBuf *stringBuffer, u16 userId, u8 x,
                                                     u8 y, u8 width, u8 height, u32 frameType) {
    NumberedMessageWindow *win =
        GFL_HeapAllocate(sys->heapId, sizeof(NumberedMessageWindow), TRUE, "field_msgbg.c", 3710);
    int slot = FieldMessageBG_AddNumberedWindow(sys, win);

    win->stringBuffer = GFL_StringBufCreate(GFL_StringBufGetCharCount(stringBuffer) + 1, sys->heapId);
    GFL_StringBufCopy(win->stringBuffer, stringBuffer);
    MessageBGPrinter_SetupSubMessageWindow(sys, win, win->stringBuffer, slot + ACTOR_MESSAGE_WIN_COUNT, x, y, width,
                                           height, userId, frameType);
}

static void MessageBGPrinter_FreeSubMessageWindow(NumberedMessageWindow *win) {
    if (win->stringBuffer != NULL) {
        GFL_StringBufFree(win->stringBuffer);
    }
    TalkMessageWindow_Release(win->talk, win->index);
    GFL_HeapFree(win);
}

void MessageBGPrinter_DeleteSubMessageWindow(FieldMessageBG *sys, u16 userId) {
    MessageBGPrinter_FreeSubMessageWindow(FieldMessageBG_TakeNumberedWindow(sys, userId));
}

void MessageBGPrinter_DeleteAllSubMessageWindow(FieldMessageBG *sys) {
    int i;
    NumberedMessageWindow *win;

    for (i = 0; i < MESSAGE_BG_NUMBERED_WIN_COUNT; i++) {
        if (sys->numberedWins[i] != NULL) {
            // BUG: The slot is cleared before the window is taken from it, so the window is never freed, and what is
            // freed is a window read from address 0
#ifdef BUGFIX
            win = sys->numberedWins[i];
            sys->numberedWins[i] = NULL;
#else
            sys->numberedWins[i] = NULL;
            win = sys->numberedWins[i];
            sys->numberedWins[i] = NULL;
#endif
            MessageBGPrinter_FreeSubMessageWindow(win);
        }
    }
}

BOOL MessageBGPrinter_ExistsSubMessageWindow(FieldMessageBG *sys) {
    int i;

    for (i = 0; i < MESSAGE_BG_NUMBERED_WIN_COUNT; i++) {
        if (sys->numberedWins[i] != NULL) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL MessageBGPrinter_SubMessageWindowMain(NumberedMessageWindow *win) {
    if (!TalkMessageWindow_IsWindowShown(win->talk, win->index)) {
        return FALSE;
    }
    GCTX_HIDGetPressedKeys();
    GCTX_HIDGetHeldKeys();
    switch (PrintStream_GetState(TalkMessageWindow_GetPrintStream(win->talk, win->index))) {
    case PRINT_STREAM_RUNNING:
    case PRINT_STREAM_PAUSED:
        break;
    case PRINT_STREAM_DONE:
        return TRUE;
    }
    return FALSE;
}

SignMessageWindow *MessageBGPrinter_CreateBgWindow(FieldMessageBG *sys, u16 style) {
    return MessageBGPrinter_CreateBgWindowFont(sys, style, sys->font);
}

SignMessageWindow *MessageBGPrinter_CreateBgWindowFont(FieldMessageBG *sys, u16 style, Font *font) {
    SignMessageWindow *win = GFL_HeapAllocate(sys->heapId, sizeof(SignMessageWindow), TRUE, "field_msgbg.c", 3862);

    win->sys = sys;
    win->font = font;
    win->scroll = SIGN_HIDDEN_Y;
    GFL_BGSystemMoveBG(sys->bg, BG_MOVE_SET_X, 0);
    GFL_BGSystemMoveBG(win->sys->bg, BG_MOVE_SET_Y, win->scroll);
    win->window = BmpWindow_CreateDynamic(sys->bg, 2, 0x13, 0x1c, 4, MESSAGE_BG_PLTT_SIGN, 1);
    win->nextPage = GFL_BitmapCreate(0x1c, 4, BGSYS_TILE_SIZE_16, sys->heapId);
    win->page = GFL_BitmapCreate(0x1c, 4, BGSYS_TILE_SIZE_16, sys->heapId);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
    BmpWindow_FlushMap(win->window);
    BmpWindow_FlushChar(win->window);
    MessageBGPrinter_LoadBgWindowGraphics(sys->bg, MESSAGE_BG_PLTT_SIGN, style, sys->heapId);
    MessageBGPrinter_DrawBgWindowFrame(sys->bg, BmpWindow_GetPositionX(win->window),
                                       BmpWindow_GetPositionY(win->window), BmpWindow_GetSizeX(win->window),
                                       BmpWindow_GetSizeY(win->window), MESSAGE_BG_CHAR_SIGN_FRAME,
                                       MESSAGE_BG_PLTT_SIGN);
    GFL_BGSystemLoadScript(sys->bg);
    MessageBGCursor_Init(&win->cursor, win->sys);
    sys->palette = MESSAGE_BG_PLTT_TALK;
    setAlphaBlend(FALSE);
    return win;
}

void MessageBGPrinter_DeleteBgWindow(SignMessageWindow *win) {
    BmpWindow_GetBitmap(win->window);
    MessageBGPrinter_ClearBgWindowFrame(win->sys->bg, BmpWindow_GetPositionX(win->window),
                                        BmpWindow_GetPositionY(win->window), BmpWindow_GetSizeX(win->window),
                                        BmpWindow_GetSizeY(win->window), 0, 0xf);
    BmpWindow_ClearScreen(win->window);
    GFL_BGSystemFillScriptArea(win->sys->bg, 0, BmpWindow_GetPositionX(win->window),
                               BmpWindow_GetPositionY(win->window), BmpWindow_GetSizeX(win->window),
                               BmpWindow_GetSizeY(win->window), BGSYS_FILL_TILE_PALETTE);
    BmpWindow_FlushChar(win->window);
    BmpWindow_Free(win->window);
    GFL_BGSystemLoadScript(win->sys->bg);
    GFL_BGSystemMoveBG(win->sys->bg, BG_MOVE_SET_Y, 0);
    GFL_BitmapFree(win->page);
    GFL_BitmapFree(win->nextPage);
    if (win->line != NULL) {
        GFL_StringBufFree(win->line);
    }
    MessageBGCursor_Free(&win->cursor);
    GFL_HeapFree(win);
}

BOOL MessageBGPrinter_BgWindowMain(SignMessageWindow *win, StringBuf *text) {
    switch (win->state) {
    case SIGN_STATE_PRINT:
        win->src = text;
        win->line = GFL_StringBufCreate(GFL_StringBufGetCharCount(text) + 2, win->sys->heapId);
        MessageBGPrinter_PrintTwoLines(BmpWindow_GetBitmap(win->window), win->font, win->src, win->line,
                                       &win->lineNumber, MESSAGE_BG_COLOR_BG);
        BmpWindow_FlushChar(win->window);
        GFL_BGSystemLoadScript(win->sys->bg);
        win->state++;
        break;
    case SIGN_STATE_SCROLL_IN:
        win->scroll += SIGN_SCROLL_SPEED;
        if (win->scroll >= 0) {
            win->scroll = 0;
            win->state++;
        }
        GFL_BGSystemMoveBG(win->sys->bg, BG_MOVE_SET_Y, win->scroll);
        break;
    case SIGN_STATE_CHECK_PAGE:
        if (MessageBGPrinter_IsLineMissing(win->src, win->line, win->lineNumber) == TRUE) {
            win->state = SIGN_STATE_WAIT_END;
            break;
        }
        win->state++;
        // fallthrough
    case SIGN_STATE_WAIT_PAGE:
        if (!(GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            MessageBGPrinter_AnimateCursor(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
            BmpWindow_FlushChar(win->window);
            break;
        }
        MessageBGCursor_Clear(&win->cursor, BmpWindow_GetBitmap(win->window), MESSAGE_BG_COLOR_BG);
        GFL_BitmapCopy(BmpWindow_GetBitmap(win->window), win->page);
        MessageBGPrinter_PrintTwoLines(win->nextPage, win->font, win->src, win->line, &win->lineNumber,
                                       MESSAGE_BG_COLOR_BG);
        win->pageScroll = 0;
        GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        win->state++;
        // fallthrough
    case SIGN_STATE_SCROLL_PAGE:
        if (MessageBGPrinter_RollLines(BmpWindow_GetBitmap(win->window), win->page, win->nextPage, win->pageScroll,
                                       MESSAGE_BG_COLOR_BG) == TRUE) {
            win->state = SIGN_STATE_CHECK_PAGE;
        } else {
            win->pageScroll += SIGN_PAGE_SCROLL_SPEED;
        }
        BmpWindow_FlushChar(win->window);
        GFL_BGSystemLoadScript(win->sys->bg);
        break;
    case SIGN_STATE_WAIT_END:
        if (!(GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_PLUS_KEY_MASK))) {
            break;
        }
        win->state++;
        // fallthrough
    case SIGN_STATE_SCROLL_OUT:
        win->scroll -= SIGN_SCROLL_SPEED;
        if (win->scroll <= SIGN_HIDDEN_Y) {
            win->scroll = SIGN_HIDDEN_Y;
        }
        GFL_BGSystemMoveBG(win->sys->bg, BG_MOVE_SET_Y, win->scroll);
        if (win->scroll == SIGN_HIDDEN_Y) {
            win->state++;
            return TRUE;
        }
        break;
    case SIGN_STATE_CLOSED:
        return TRUE;
    }
    return FALSE;
}

static void MessageBGPrinter_LoadBgWindowGraphics(u32 bg, u32 paletteSlot, u32 style, HeapID heapId) {
    if (style >= SIGN_STYLE_COUNT) {
        style = 0;
    }
    GFL_BGSystemLoadNCGRStatic(ARCID_WINFRAME, 6, bg, MESSAGE_BG_CHAR_SIGN_FRAME, 0, FALSE, heapId);
    GFL_G2DIOLoadNCLR(ARCID_WINFRAME, 1, PALTYPE_MAIN_BG, style * MESSAGE_BG_PLTT_SIZE,
                      paletteSlot * MESSAGE_BG_PLTT_SIZE, MESSAGE_BG_PLTT_SIZE, heapId);
}

static void MessageBGPrinter_DrawBgWindowFrame(u8 bg, u8 x, u8 y, u8 w, u8 h, u16 tile, u8 palette) {
    GFL_BGSystemFillScriptArea(bg, tile, x - 2, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 1, x - 1, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 2, x, y - 1, w, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 4, x + w, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 5, x + w + 1, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 6, x - 2, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 7, x - 1, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 10, x + w, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 11, x + w + 1, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 12, x - 2, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 13, x - 1, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 14, x, y + h, w, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 16, x + w, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile + 17, x + w + 1, y + h, 1, 1, palette);
}

static void MessageBGPrinter_ClearBgWindowFrame(u8 bg, u8 x, u8 y, u8 w, u8 h, u16 tile, u8 palette) {
    GFL_BGSystemFillScriptArea(bg, tile, x - 2, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x - 1, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x, y - 1, w, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w + 1, y - 1, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x - 2, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x - 1, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w + 1, y, 1, h, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x - 2, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x - 1, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x, y + h, w, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w, y + h, 1, 1, palette);
    GFL_BGSystemFillScriptArea(bg, tile, x + w + 1, y + h, 1, 1, palette);
}

static BOOL MessageBGPrinter_IsLineMissing(const StringBuf *src, StringBuf *dest, u32 line) {
    if (GFL_FontCopyLine(src, dest, line) == FALSE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL MessageBGPrinter_PrintTwoLines(GFLBitmap *bitmap, Font *font, const StringBuf *src, StringBuf *dest,
                                           u32 *line, u8 color) {
    s32 y = 1;

    GFL_BitmapFill(bitmap, color);
    if (GFL_FontCopyLine(src, dest, *line) == FALSE) {
        return TRUE;
    }
    GFL_TextRendererDrawToBitmap(bitmap, 1, y, dest, font);
    y += GFL_FontGetBlockHeight(dest, font) + 1;
    if (GFL_FontCopyLine(src, dest, ++*line) == FALSE) {
        return TRUE;
    }
    GFL_TextRendererDrawToBitmap(bitmap, 1, y, dest, font);
    (*line)++;
    return FALSE;
}

static BOOL MessageBGPrinter_RollLines(GFLBitmap *dest, GFLBitmap *src1, GFLBitmap *src2, int amount, u16 color) {
    int w = GFL_BitmapGetWidth(dest);
    int h = GFL_BitmapGetHeight(dest);
    int rest;
    BOOL done;

    GFL_BitmapFill(dest, color);
    if (amount > h) {
        amount = h;
    }
    rest = h - amount;
    GFL_BitmapCopyArea(src1, dest, 0, amount, 0, 0, w, rest, color);
    GFL_BitmapCopyArea(src2, dest, 0, 0, 0, rest, w, amount, color);
    done = TRUE;
    if (amount < h) {
        done = FALSE;
    }
    return done;
}

// The palette always targets main BG memory; bg is retained by the caller interface.
static void CheckerMessageWindow_LoadPalette(u32 bg, u32 slot, HeapID heapId) {
    GFL_G2DIOLoadNCLR(ARCID_WINFRAME, 2, PALTYPE_MAIN_BG, 0, slot * MESSAGE_BG_PLTT_SIZE, MESSAGE_BG_PLTT_SIZE, heapId);
}

// The checker frame uses fixed WINFRAME tiles: style no longer selects a block of them, and the block's first tile,
// which the tile is offset from, is always the first of the file
static void CheckerMessageWindow_LoadFrameTile(GFLBitmap *bitmap, u32 style, HeapID heapId, CheckerFrameTile tile) {
    NNSG2dCharacterData *charData;
    CheckerFrameTile first = CHECKER_FRAME_TOP_LEFT;
    u8 *pixels = GFL_BitmapGetPixelData(bitmap);
    void *file = GFL_ArcSystemReadHeapNewLZ(ARCID_WINFRAME, 7, FALSE, heapId);

    NNS_G2dGetUnpackedBGCharacterData(file, &charData);
    MI_CpuCopy((u8 *)charData->pRawData + first * BGSYS_TILE_SIZE_16 + tile * BGSYS_TILE_SIZE_16, pixels,
               BGSYS_TILE_SIZE_16);
    GFL_HeapFree(file);
}

static void CheckerMessageWindow_DrawFrame(GFLBitmap *bitmap, u32 style, HeapID heapId) {
    u16 x;
    u16 y;
    u16 tilesW = GFL_BitmapGetWidth(bitmap) >> 3;
    u16 tilesH = GFL_BitmapGetHeight(bitmap) >> 3;
    GFLBitmap *tile = GFL_BitmapCreate(1, 1, BGSYS_TILE_SIZE_16, heapId);

    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_CENTER);
    for (y = 0; y < tilesH; y++) {
        for (x = 0; x < tilesW; x++) {
            GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
        }
    }
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_TOP);
    for (x = 0; x < tilesW; x++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, 0, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    }
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_BOTTOM);
    y = tilesH - 1;
    for (x = 0; x < tilesW; x++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    }
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_LEFT);
    for (y = 0; y < tilesH; y++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, 0, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    }
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_RIGHT);
    x = tilesW - 1;
    for (y = 0; y < tilesH; y++) {
        GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    }
    x = 0;
    y = 0;
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_TOP_LEFT);
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    x = tilesW - 1;
    y = 0;
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_TOP_RIGHT);
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    x = 0;
    y = tilesH - 1;
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_BOTTOM_LEFT);
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    x = tilesW - 1;
    y = tilesH - 1;
    CheckerMessageWindow_LoadFrameTile(tile, style, heapId, CHECKER_FRAME_BOTTOM_RIGHT);
    GFL_BitmapCopyArea(tile, bitmap, 0, 0, x * 8, y * 8, 8, 8, GFL_BITMAP_NO_COLOR_KEY);
    GFL_BitmapFree(tile);
}

static void FieldMessageBG_DrawTextLines(u16 x, u16 y, GFLBitmap *bitmap, Font *font, const StringBuf *text,
                                         HeapID heapId) {
    int lineHeight = GFL_FontGetCharHeight(font) + 2;
    StringBuf *line = GFL_StringBufCreate(GFL_StringBufGetCharCount(text) + 1, heapId);
    u32 i = 0;

    if (GFL_FontCopyLine(text, line, 0) == TRUE) {
        do {
            GFL_TextRendererDrawToBitmap(bitmap, x, y, line, font);
            y += lineHeight;
            i++;
        } while (GFL_FontCopyLine(text, line, i) == TRUE);
    }
    GFL_StringBufFree(line);
}

CheckerMessageWindow *CheckerMessageWindow_Create(FieldMessageBG *sys, u16 style, u16 x, u16 y, u16 width, u16 height) {
    CheckerMessageWindow *win =
        GFL_HeapAllocate(sys->heapId, sizeof(CheckerMessageWindow), TRUE, "field_msgbg.c", 4568);

    win->sys = sys;
    win->window = BmpWindow_CreateDynamic(sys->bg, x, y, width, height, MESSAGE_BG_PLTT_SIGN, 1);
    win->cursorBack = GFL_BitmapCreate(1, 1, BGSYS_TILE_SIZE_16, sys->heapId);
    CheckerMessageWindow_LoadFrameTile(win->cursorBack, style, sys->heapId, 9);
    CheckerMessageWindow_DrawFrame(BmpWindow_GetBitmap(win->window), style, sys->heapId);
    CheckerMessageWindow_LoadPalette(sys->bg, MESSAGE_BG_PLTT_SIGN, sys->heapId);
    BmpWindow_FlushMap(win->window);
    BmpWindow_FlushChar(win->window);
    GFL_BGSystemLoadScript(sys->bg);
    MessageBGCursor_Init(&win->cursor, sys);
    sys->palette = MESSAGE_BG_PLTT_TALK;
    setAlphaBlend(FALSE);
    return win;
}

void CheckerMessageWindow_Free(CheckerMessageWindow *win) {
    BmpWindow_ClearScreen(win->window);
    GFL_BGSystemFillScriptArea(win->sys->bg, 0, BmpWindow_GetPositionX(win->window),
                               BmpWindow_GetPositionY(win->window), BmpWindow_GetSizeX(win->window),
                               BmpWindow_GetSizeY(win->window), BGSYS_FILL_TILE_PALETTE);
    BmpWindow_FlushChar(win->window);
    GFL_BGSystemLoadScript(win->sys->bg);
    MessageBGCursor_Free(&win->cursor);
    GFL_BitmapFree(win->cursorBack);
    BmpWindow_Free(win->window);
    GFL_HeapFree(win);
}

void CheckerMessageWindow_PrintStringBuf(CheckerMessageWindow *win, u16 x, u16 y, StringBuf *text) {
    FieldMessageBG *sys = win->sys;

    FieldMessageBG_DrawTextLines(x, y, BmpWindow_GetBitmap(win->window), sys->font, text, sys->heapId);
    BmpWindow_FlushChar(win->window);
    GFL_BGSystemLoadScript(win->sys->bg);
}

BOOL CheckerMessageWindow_Update(CheckerMessageWindow *win) {
    u32 pressed = GCTX_HIDGetPressedKeys();

    GCTX_HIDGetHeldKeys();
    if (pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        return TRUE;
    }
    MessageBGPrinter_AnimateCursorOnFrame(&win->cursor, BmpWindow_GetBitmap(win->window), win->cursorBack);
    BmpWindow_FlushChar(win->window);
    return FALSE;
}

u32 CheckerMessageWindow_CalculationWidth(FieldMessageBG *sys, StringBuf *str, u32 margin) {
    u32 w = GFL_FontGetBlockWidth(str, sys->font, 0) + margin * 2;
    u32 tiles = w / 8;

    if (w % 8) {
        tiles++;
    }
    return tiles;
}

u32 CheckerMessageWindow_CalculationHeight(FieldMessageBG *sys, StringBuf *str, u32 margin) {
    u32 h = margin * 2 + GFL_FontGetBlockHeight(str, sys->font);
    StringBuf *clone = GFL_StringBufClone(str, sys->heapId);
    u32 i = 0;

    if (GFL_FontCopyLine(str, clone, 0) == TRUE) {
        while (++i < 0x18 && GFL_FontCopyLine(str, clone, i) == TRUE) {
        }
    }
    GFL_StringBufFree(clone);
    // The lines after the first are 2 pixels apart
    h += (i - 1) * 2;
    if (h % 8) {
        h += 8;
    }
    return h / 8;
}

MessageBGCursor *MessageBGPrinter_CreateCursor(FieldMessageBG *sys) {
    MessageBGCursor *cursor = GFL_HeapAllocate(sys->heapId, sizeof(MessageBGCursor), TRUE, "field_msgbg.c", 4733);

    MessageBGCursor_Init(cursor, sys);
    return cursor;
}

void MessageBGPrinter_DeleteCursor(MessageBGCursor *cursor) {
    MessageBGCursor_Free(cursor);
    GFL_HeapFree(cursor);
}

static void MessageBGCursor_Init(MessageBGCursor *cursor, FieldMessageBG *sys) {
    MI_CpuFill8(cursor, 0, sizeof(MessageBGCursor));
    cursor->bitmap = GFL_BitmapWrap(sys->charData->pRawData, 1, 1, BGSYS_TILE_SIZE_16, sys->heapId);
}

static void MessageBGCursor_Free(MessageBGCursor *cursor) {
    cursor->shown = FALSE;
    GFL_BitmapFree(cursor->bitmap);
}

static BOOL MessageBGCursor_IsShown(MessageBGCursor *cursor) {
    return cursor->shown;
}

static void MessageBGCursor_Clear(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color) {
    u16 offsets[3] = { 0, 1, 2 };
    u16 x = GFL_BitmapGetWidth(bitmap) - 8;
    u16 y = GFL_BitmapGetHeight(bitmap) - 8 - offsets[cursor->frame];

    GFL_BitmapFillArea(bitmap, x, y, 8, 8, color);
    cursor->shown = FALSE;
}

static void MessageBGCursor_Draw(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color) {
    u16 offsets[3] = { 0, 1, 2 };
    u16 x = GFL_BitmapGetWidth(bitmap) - 8;
    u16 y = GFL_BitmapGetHeight(bitmap) - 8 - offsets[cursor->frame];

    GFL_BitmapCopyArea(cursor->bitmap, bitmap, 0, 0, x, y, 8, 8, 0);
    cursor->shown = TRUE;
}

void MessageBGPrinter_AnimateCursor(MessageBGCursor *cursor, GFLBitmap *bitmap, u32 color) {
    MessageBGCursor_Clear(cursor, bitmap, color);
    cursor->timer++;
    if (cursor->timer >= 4) {
        cursor->timer = 0;
        cursor->frame++;
        cursor->frame = cursor->frame % 3;
    }
    MessageBGCursor_Draw(cursor, bitmap, color);
}

static void MessageBGPrinter_AnimateCursorOnFrame(MessageBGCursor *cursor, GFLBitmap *bitmap, GFLBitmap *dest) {
    u16 offsets[3] = { 0, 1, 2 };
    s16 x = GFL_BitmapGetWidth(bitmap) - 8;
    s16 y = GFL_BitmapGetHeight(bitmap) - 8 - offsets[cursor->frame];
    s16 rem = y & 7;

    if (rem != 0) {
        GFL_BitmapCopyArea(dest, bitmap, 0, 8 - rem, x, y, 8, rem, GFL_BITMAP_NO_COLOR_KEY);
    }
    GFL_BitmapCopyArea(dest, bitmap, 0, 0, x, y + rem, 8, 8 - rem, GFL_BITMAP_NO_COLOR_KEY);
    cursor->timer++;
    if (cursor->timer >= 4) {
        cursor->timer = 0;
        cursor->frame++;
        cursor->frame = cursor->frame % 3;
    }
    x = GFL_BitmapGetWidth(bitmap) - 8;
    y = GFL_BitmapGetHeight(bitmap) - 8 - offsets[cursor->frame];
    GFL_BitmapCopyArea(cursor->bitmap, bitmap, 0, 0, x, y, 8, 8, 0);
    cursor->shown = TRUE;
}

static void MessageBGPrinter_LoadSystemWindowFrameGraphics(HeapID heapId) {
    GFL_BGSystemLoadNCGRStatic(ARCID_WINFRAME, 9, MESSAGE_BG_BG, MESSAGE_BG_CHAR_LIST_FRAME, 0, FALSE, heapId);
}

static void MessageBGPrinter_DrawSystemWindowFrame(BmpWindow *win) {
    u8 x = BmpWindow_GetPositionX(win);
    u8 y = BmpWindow_GetPositionY(win);
    u8 w = BmpWindow_GetSizeX(win);
    u8 h = BmpWindow_GetSizeY(win);
    u8 bg = BmpWindow_GetBGIndex(win);

    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME, x - 1, y - 1, 1, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 1, x, y - 1, w, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 5, x + w, y - 1, 1, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 6, x - 1, y, 1, h, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 0xb, x + w, y, 1, h, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 0xc, x - 1, y + h, 1, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 0xe, x, y + h, w, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemFillScriptArea(bg, MESSAGE_BG_CHAR_LIST_FRAME + 0x11, x + w, y + h, 1, 1, MESSAGE_BG_PLTT_BG2_FRAME);
    GFL_BGSystemLoadScript(bg);
}

static BmpWindow *MessageBGPrinter_CreateSystemFrameWindow(u8 x, u8 y, u8 w, u8 h, HeapID heapId) {
    BmpWindow *win = BmpWindow_CreateDynamic(MESSAGE_BG_BG2, x, y, w, h, MESSAGE_BG_PLTT_BG2, 1);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), MESSAGE_BG_COLOR_BG_FILL);
    BmpWindow_FlushMap(win);
    BmpWindow_FlushChar(win);
    MessageBGPrinter_DrawSystemWindowFrame(win);
    return win;
}

static void MessageBGPrinter_ClearSystemWindowFrame(BmpWindow *win) {
    u8 bg = BmpWindow_GetBGIndex(win);

    GFL_BGSystemFillScriptArea(bg, 0, BmpWindow_GetPositionX(win) - 1, BmpWindow_GetPositionY(win) - 1,
                               BmpWindow_GetSizeX(win) + 2, BmpWindow_GetSizeY(win) + 2, 0);
    GFL_BGSystemLoadScript(bg);
}

static void MessageBGPrinter_DeleteSystemFrameWindow(BmpWindow *win) {
    MessageBGPrinter_ClearSystemWindowFrame(win);
    BmpWindow_Free(win);
}

static void MessageBGPrinter_InitBgTwoLayerTalk(FieldMessageBG *sys, BOOL loadFrame) {
    sys->bg = MESSAGE_BG_BG;
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(sys->bg, &setup, BGMODE_TEXT);
    }
    sys->bg2 = MESSAGE_BG_BG2;
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0xf800,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(sys->bg2, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemFillChar(sys->bg, 0, 1, 0);
    GFL_BGSystemFillScriptArea(sys->bg, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(sys->bg2, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(sys->bg);
    GFL_BGSystemLoadScript(sys->bg2);
    if (loadFrame) {
        MessageBGPrinter_LoadWindowGraphicsAll(sys->bg, sys->heapId);
    }
    if (sys->camera != NULL) {
        TalkMessageWindowSetup init;

        init.heapId = sys->heapId;
        init.camera = sys->camera;
        init.font = sys->font;
        init.frameChar = MESSAGE_BG_CHAR_TALK_FRAME;
        init.bg = MESSAGE_BG_BG;
        init.framePalette = MESSAGE_BG_PLTT_TALK_FRAME;
        init.windowPalette = MESSAGE_BG_PLTT_TALK;
        sys->talk = TalkMessageWindowSystem_Create(&init);
        loadTexture_wrapper(sys->talk);
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, MESSAGE_BG_BLEND_PLANES_UNDER, 16, 4);
    GFL_BGSystemSetBGEnabled(sys->bg, 1);
    GFL_BGSystemSetBGEnabled(sys->bg2, 1);
    sys->palette = MESSAGE_BG_PLTT_BG2;
}

static void MessageBGPrinter_InitBgTwoLayer(FieldMessageBG *sys, BOOL loadFrame) {
    sys->bg = MESSAGE_BG_BG;
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(sys->bg, &setup, BGMODE_TEXT);
    }
    sys->bg2 = MESSAGE_BG_BG2;
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0xf800,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(sys->bg2, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemFillChar(sys->bg, 0, 1, 0);
    GFL_BGSystemFillScriptArea(sys->bg, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemFillScriptArea(sys->bg2, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(sys->bg);
    GFL_BGSystemLoadScript(sys->bg2);
    if (loadFrame) {
        MessageBGPrinter_LoadWindowGraphicsAll(sys->bg, sys->heapId);
    }
    if (sys->camera != NULL) {
        TalkMessageWindowSetup init;

        init.heapId = sys->heapId;
        init.camera = sys->camera;
        init.font = sys->font;
        init.frameChar = MESSAGE_BG_CHAR_TALK_FRAME;
        init.bg = MESSAGE_BG_BG;
        init.framePalette = MESSAGE_BG_PLTT_TALK_FRAME;
        init.windowPalette = MESSAGE_BG_PLTT_TALK;
        sys->talk = TalkMessageWindowSystem_Create(&init);
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, MESSAGE_BG_BLEND_PLANES_UNDER, 16, 4);
    GFL_BGSystemSetBGEnabled(sys->bg, 1);
    GFL_BGSystemSetBGEnabled(sys->bg2, 1);
    sys->palette = MESSAGE_BG_PLTT_BG2;
}

static void MessageBGPrinter_InitBgOneLayer(FieldMessageBG *sys) {
    sys->bg = MESSAGE_BG_BG;
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0x0000,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(sys->bg, &setup, BGMODE_TEXT);
    }
    GFL_BGSystemFillChar(sys->bg, 0, 1, 0);
    GFL_BGSystemFillScriptArea(sys->bg, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(sys->bg);
    MessageBGPrinter_LoadWindowGraphicsAll(sys->bg, sys->heapId);
    if (sys->camera != NULL) {
        TalkMessageWindowSetup init;

        init.heapId = sys->heapId;
        init.camera = sys->camera;
        init.font = sys->font;
        init.frameChar = MESSAGE_BG_CHAR_TALK_FRAME;
        init.bg = MESSAGE_BG_BG;
        init.framePalette = MESSAGE_BG_PLTT_TALK_FRAME;
        init.windowPalette = MESSAGE_BG_PLTT_TALK;
        sys->talk = TalkMessageWindowSystem_Create(&init);
    }
    GFL_BGSystemSetBGEnabled(sys->bg, 1);
    sys->palette = MESSAGE_BG_PLTT_BG2;
}

static void MessageBGPrinter_VblankTalkSystemTask(TCB *tcb, void *data) {
    FieldMessageBG *sys = data;

    if (!GFL_IRQCartDataTransferIsEnabled()) {
        loadTexture_wrapper(sys->talk);
        sys->vblankTcb = NULL;
        GFL_TCBRemove(tcb);
    }
}

static void MessageBGPrinter_SetupSystemFrameBg(u32 create, u32 alphaBlend) {
    GFL_BGSystemSetBGEnabled(MESSAGE_BG_BG2, 0);
    if (create == TRUE) {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE_0xf800,
                          GX_BG_CHARBASE_0x10000,
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
        GFL_BGSystemCreateBG(MESSAGE_BG_BG2, &setup, BGMODE_TEXT);
    } else {
        G2_SetBG2ControlText(GX_BG_SCRSIZE_TEXT_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE_0xf800,
                             GX_BG_CHARBASE_0x10000);
    }
    GFL_BGSystemFillScriptArea(MESSAGE_BG_BG2, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(MESSAGE_BG_BG2);
    if (alphaBlend != FALSE) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, MESSAGE_BG_BLEND_PLANES_UNDER, 16, 4);
    }
    GFL_BGSystemSetBGPriority(MESSAGE_BG_BG2, 2);
    GFL_BGSystemSetBGEnabled(MESSAGE_BG_BG2, 1);
}

static const ListMenuRequest sYesNoMenuRequest = {
    1, 10, 0, 13, 0, 3, 1, 0xf, 2, 0, 1, 0, 0, 12, 13, 0, 0, 0, 0, NULL
};

static void MessageBGPrinter_SetupSystemFrame(FieldMessageBG *sys) {
    if (sys->resetBG2 != FALSE) {
        sys->resetBG2 = FALSE;
        if (sys->bg2 == MESSAGE_BG_NO_BG) {
            GFL_BGSystemReleaseBG(MESSAGE_BG_BG2);
            MessageBGPrinter_SetupSystemFrameBg(TRUE, sys->alphaBlend);
            sys->bg2 = MESSAGE_BG_BG2;
        } else {
            MessageBGPrinter_SetupSystemFrameBg(FALSE, sys->alphaBlend);
        }
    }
}

static void MessageBGPrinter_LoadWindowGraphicsAll(u32 bg, HeapID heapId) {
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, MESSAGE_BG_PLTT_TALK * MESSAGE_BG_PLTT_SIZE,
                                MESSAGE_BG_PLTT_SIZE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, PALTYPE_MAIN_BG, MESSAGE_BG_PLTT_BG2 * MESSAGE_BG_PLTT_SIZE,
                                MESSAGE_BG_PLTT_SIZE, heapId);
    LoadSystemMessageBox(bg, MESSAGE_BG_CHAR_FRAME, MESSAGE_BG_PLTT_BG2_FRAME, 0, heapId);
    MessageBGPrinter_LoadSystemWindowFrameGraphics(heapId);
}

static void MessageBGPrinter_LoadWindowGraphicsStepFn(u32 bg, HeapID heapId, u32 step) {
    if (step == MESSAGE_BG_LOAD_PALETTES) {
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, MESSAGE_BG_PLTT_TALK * MESSAGE_BG_PLTT_SIZE,
                                    MESSAGE_BG_PLTT_SIZE, heapId);
        GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 7, PALTYPE_MAIN_BG, MESSAGE_BG_PLTT_BG2 * MESSAGE_BG_PLTT_SIZE,
                                    MESSAGE_BG_PLTT_SIZE, heapId);
    } else if (step == MESSAGE_BG_LOAD_SYSTEM_FRAME) {
        LoadSystemMessageBox(bg, MESSAGE_BG_CHAR_FRAME, MESSAGE_BG_PLTT_BG2_FRAME, 0, heapId);
    } else if (step == MESSAGE_BG_LOAD_LIST_FRAME) {
        MessageBGPrinter_LoadSystemWindowFrameGraphics(heapId);
    }
}

static void setAlphaBlend(BOOL on) {
    if (on == TRUE) {
        G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, MESSAGE_BG_BLEND_PLANES_UNDER, 16, 4);
    }
}

void setAlphaBlend_wrapper(BOOL on) {
    setAlphaBlend(on);
}

void MessageBGPrinter_ReloadBg(FieldMessageBG *sys) {
    GFL_BGSystemFreeFilledChar(sys->bg, 1, 0);
    GFL_BGSystemFillChar(sys->bg, 0, 1, 0);
    GFL_BGSystemFillScriptArea(sys->bg, 0, 0, 0, 0x20, 0x20, BGSYS_FILL_TILE_PALETTE);
    GFL_BGSystemLoadScript(sys->bg);
    MessageBGPrinter_LoadWindowGraphicsAll(sys->bg, sys->heapId);
    TalkMessageWindow_ReloadFrameGraphics(sys->talk);
}

static BmpWindow *FieldMessageBG_CreateBmpWindow(u32 bg, u32 heapId, u32 x, u32 y, u16 w, u16 h, u16 palette) {
    BmpWindow *win = BmpWindow_CreateDynamic(bg, x, y, w, h, palette, 1);

    GFL_BitmapFill(BmpWindow_GetBitmap(win), MESSAGE_BG_COLOR_BG_FILL);
    BmpWindow_FlushMap(win);
    BmpWindow_FlushChar(win);
    GFL_BGSystemLoadScript(bg);
    BmpWindow_DrawFrame(win, WINDOW_FRAME_TRANSFER_NOW, MESSAGE_BG_CHAR_FRAME,
                        palette == MESSAGE_BG_PLTT_BG2 ? MESSAGE_BG_PLTT_BG2_FRAME : MESSAGE_BG_PLTT_FRAME);
    return win;
}

static void MessageBGPrinter_DeleteWindow(BmpWindow *win) {
    BmpWindow_ClearFrame(win, WINDOW_FRAME_TRANSFER_NOW);
    BmpWindow_Free(win);
}

static void MessageBGPrinter_LoadMenuGraphicsLower(u32 heapId) {
    GFL_G2DIOLoadNCLR(ARCID_WINFRAME, GetSystemMessageBoxPaletteDataID(0), PALTYPE_MAIN_BG, MESSAGE_BG_PLTT_SIZE,
                      MESSAGE_BG_PLTT_BG2_FRAME * MESSAGE_BG_PLTT_SIZE, MESSAGE_BG_PLTT_SIZE, heapId);
}

static void loadPltt(u32 heapId) {
    GFL_G2DIOLoadNCLR(ARCID_WINFRAME, GetSystemMessageBoxPaletteDataID(0), PALTYPE_MAIN_BG, 0,
                      MESSAGE_BG_PLTT_FRAME * MESSAGE_BG_PLTT_SIZE, MESSAGE_BG_PLTT_SIZE, heapId);
}

static int FieldMessageBG_AddNumberedWindow(FieldMessageBG *sys, NumberedMessageWindow *win) {
    int i;

    for (i = 0; i < MESSAGE_BG_NUMBERED_WIN_COUNT; i++) {
        if (sys->numberedWins[i] == NULL) {
            sys->numberedWins[i] = win;
            return i;
        }
    }
    return i;
}

static NumberedMessageWindow *FieldMessageBG_TakeNumberedWindow(FieldMessageBG *sys, u32 userId) {
    int i;

    for (i = 0; i < MESSAGE_BG_NUMBERED_WIN_COUNT; i++) {
        if (sys->numberedWins[i] != NULL && userId == sys->numberedWins[i]->userId) {
            NumberedMessageWindow *win = sys->numberedWins[i];

            sys->numberedWins[i] = NULL;
            return win;
        }
    }
    return NULL;
}

static void MessageBGInput_Init(MessageBGInput *input) {
    MI_CpuFill8(input, 0, sizeof(MessageBGInput));
}

static void MessageBGInput_Reset(MessageBGInput *input) {
    input->timer = 0;
    input->held = 0;
}

static void MessageBGInput_SetAutoAdvance(MessageBGInput *input, BOOL value) {
    input->autoAdvance = value;
}

static BOOL MessageBGInput_GetAutoAdvance(MessageBGInput *input) {
    return input->autoAdvance;
}

static s32 MessageBGInput_GetTextWait(MessageBGInput *input) {
    if (input->autoAdvance != 0) {
        return TextSpeed_GetWait(1);
    }
    return TextSpeed_GetCurrentWait();
}

static BOOL MessageBGPrinter_KeyWaitCheckSkip(MessageBGInput *input) {
    u32 pressed = GCTX_HIDGetPressedKeys();
    u32 held = GCTX_HIDGetHeldKeys();

    if (input->autoAdvance != 0) {
        return FALSE;
    }
    if (pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        input->held = TRUE;
    }
    if (input->held != 0 && (held & (PAD_BUTTON_A | PAD_BUTTON_B))) {
        return TRUE;
    }
    return FALSE;
}

static BOOL MessageBGPrinter_KeyWaitCheckAdvance(MessageBGInput *input, BOOL fast) {
    int limit;
    u32 pressed;

    pressed = GCTX_HIDGetPressedKeys();
    limit = !fast ? 8 : 0x32;
    if (input->autoAdvance != 0) {
        input->timer++;
        if (input->timer >= limit) {
            input->timer = 0;
            return TRUE;
        }
        return FALSE;
    }
    if (pressed & (PAD_BUTTON_A | PAD_BUTTON_B)) {
        return TRUE;
    }
    return FALSE;
}

static void MessageBGPrinter_StreamSetSpeed(PrintStream *stream, BOOL fast) {
    if (fast == TRUE) {
        PrintStream_SetFastWait(stream, TextSpeed_GetWait(2));
    } else {
        PrintStream_ClearFast(stream);
    }
}
