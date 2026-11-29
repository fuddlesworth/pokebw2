// The ROM names this file wbt_download_net_util.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/save_data/save_data_extra_block.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_time_icon.h"
#include "system/ui/ui_word_set.h"
#include "tournament/world_tournament/world_tournament_download_net_graphic.h"
#include "tournament/world_tournament/world_tournament_download_net_util.h"
#include "wifi/net/net_common_download.h"
#include <stddef.h>

// The process that downloads the tournaments: it shows messages over the animated background of the Dream World
// account screens while overlay 196's NetCommonDownload receives the file, then checks the file. The name is the ROM's
// string, from GFL_HeapAllocate's call. Function names are ours

// The tournaments in the file, and the size of the file
#define WORLD_TOURNAMENT_DOWNLOAD_NET_TOURNAMENT_COUNT 12
#define WORLD_TOURNAMENT_DOWNLOAD_NET_FILE_SIZE 0xd8f4
#define WORLD_TOURNAMENT_DOWNLOAD_NET_BUFFER_SIZE 0xe000

// Selects the frame characters loaded for main BG 1 or BG 2.
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_FRAME_BG1 = 0,
    WORLD_TOURNAMENT_DOWNLOAD_NET_FRAME_BG2 = 1,
};

// The messages of text bank 404
#define WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_CONNECTING 0xd
#define WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_RECEIVED 0x16
#define WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_INVALID 0x24
#define WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_TIMEOUT 0x26
#define WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_NO_FILE 0x25

// How WorldTournamentDownloadNetMessage_Print prints a message
enum {
    // At once, through the print queue
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_PRINT,
    // A character at a time, with a key cursor that A and B and the touch screen continue
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM,
    // At once, with the wait icon over the window
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_PRINT_WAIT,
    // The same stream, that can't be sped up
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM_NO_SKIP,
};

// Where a message goes in its window
enum {
    WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_ORIGIN,
    WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_CENTER,
    WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_CENTER_Y,
    WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_RIGHT,
};

// The states of a message
enum {
    // Printed through the queue
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_QUEUE,
    // Printing as a stream
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_STREAM,
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_2,
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_3,
    WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_IDLE,
};

typedef struct {
    int x;
    int y;
} WorldTournamentDownloadNetMessagePosition;

// A window that shows the messages
typedef struct {
    u32 unk0;
    Font *font;
    PrintStream *stream;
    TCBExManager *tcbManager;
    WaitIcon *waitIcon;
    BmpWindow *window;
    StringBuf *stringBuffer;
    u16 color;
    u16 heapId;
    PrintWindow printWindow;
    PrintQueue *queue;
    u32 state;
    // Whether the message is printed
    u16 done;
    // Set when the window's frame is drawn
    u16 frameDrawn;
    KeyCursor *p_keyCursor;
    AppPrintSystemCommon printSystem;
    WorldTournamentDownloadNetMessagePosition origin;
    u32 align;
} WorldTournamentDownloadNetMessage;

typedef struct WorldTournamentDownloadNetStack WorldTournamentDownloadNetStack;

// A step of the stack, which gets the stack, its state and the user data
typedef void (*WorldTournamentDownloadNetStackFunction)(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                        void *userData);

typedef struct {
    WorldTournamentDownloadNetStackFunction func;
    u32 state;
    u32 unk8;
} WorldTournamentDownloadNetStackEntry;

// The steps that the process runs one at a time: the last one pushed runs, and when it pops itself the one below it
// goes on
struct WorldTournamentDownloadNetStack {
    void *userData;
    int depth;
    int capacity;
    WorldTournamentDownloadNetStackEntry entries[1];
};

// What the Dream World account screens' palette cycle, which the background of the download copies, keeps
#define WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT 15
#define WORLD_TOURNAMENT_DOWNLOAD_NET_BLEND_STEPS 4

// Palette 1's colors 4 to 10 cycle through blends of 15 palettes, a step every other frame, with a scrolling BG
typedef struct {
    TCB *task;
    BOOL active;
    u16 palettes[WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT][16];
    u16 blended[WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT * WORLD_TOURNAMENT_DOWNLOAD_NET_BLEND_STEPS][16];
    s16 frame;
    u8 unk96A;
    u8 skip;
    u8 scrollBg;
    u8 unk96D[3];
} WorldTournamentDownloadNetPaletteCycle;

typedef struct {
    WorldTournamentDownloadNetPaletteCycle cycle;
    // The characters of the windows' frames on BG 1 and BG 2
    u32 frameChars1;
    u32 frameChars2;
} WorldTournamentDownloadNetBG;

typedef struct {
    WorldTournamentDownloadNetNetParam *param;
    WorldTournamentDownloadNetStack *stack;
    WorldTournamentDownloadNetGraphic *graphic;
    NetCommonDownload *download;
    WorldTournamentDownloadNetBG bg;
    Font *font;
    PrintQueue *queue;
    MessageData *messageData;
    WordSet *wordSet;
    WorldTournamentDownloadNetMessage *message;
} WorldTournamentDownloadNetNetWork;

typedef struct {
    WorldTournamentDownloadNetData tournaments[WORLD_TOURNAMENT_DOWNLOAD_NET_TOURNAMENT_COUNT];
    u32 checksum;
} WorldTournamentDownloadNetFile;

static BOOL WorldTournamentDownloadNetNet_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownloadNetNet_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentDownloadNetNet_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WorldTournamentDownloadNetNet_FirstStep(WorldTournamentDownloadNetStack *stack, u32 *state, void *userData);
static void WorldTournamentDownloadNetNet_DownloadStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                       void *userData);
static void WorldTournamentDownloadNetNet_FadeInStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                     void *userData);
static void WorldTournamentDownloadNetNet_FadeOutStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                      void *userData);
static u32 WorldTournamentDownloadNetNet_SelectFile(DWCNdFileInfo *files, u32 count);
static WorldTournamentDownloadNetMessage *WorldTournamentDownloadNetMessage_Create(u16 bg, u16 x, u16 y, u16 width,
                                                                                   u16 height, u16 palette, Font *font,
                                                                                   HeapID heapId);
static void WorldTournamentDownloadNetMessage_Free(WorldTournamentDownloadNetMessage *p_work);
static void WorldTournamentDownloadNetMessage_Update(WorldTournamentDownloadNetMessage *p_work);
static void WorldTournamentDownloadNetMessage_PrintMessage(WorldTournamentDownloadNetMessage *p_work,
                                                           MessageData *messageData, u32 messageId, u32 mode);
static void WorldTournamentDownloadNetMessage_SetColor(WorldTournamentDownloadNetMessage *p_work, u16 color);
static void WorldTournamentDownloadNetMessage_Print(WorldTournamentDownloadNetMessage *p_work, u32 mode);
static u16 WorldTournamentDownloadNetMessage_IsDone(WorldTournamentDownloadNetMessage *p_work);
static void WorldTournamentDownloadNetMessage_StopWaitIcon(WorldTournamentDownloadNetMessage *p_work);
static void WorldTournamentDownloadNetMessage_DrawFrame(WorldTournamentDownloadNetMessage *p_work, u16 frameChar,
                                                        u8 palette);
static void WorldTournamentDownloadNetMessage_Align(u32 align, const WorldTournamentDownloadNetMessagePosition *origin,
                                                    GFLBitmap *bitmap, const StringBuf *stringBuffer, Font *font,
                                                    WorldTournamentDownloadNetMessagePosition *out);
static WorldTournamentDownloadNetStack *
WorldTournamentDownloadNetStack_Create(int capacity, void *userData, WorldTournamentDownloadNetStackFunction func,
                                       HeapID heapId);
static void WorldTournamentDownloadNetStack_Free(WorldTournamentDownloadNetStack *stack);
static void WorldTournamentDownloadNetStack_Run(WorldTournamentDownloadNetStack *stack);
static BOOL WorldTournamentDownloadNetStack_IsEmpty(WorldTournamentDownloadNetStack *stack);
static void WorldTournamentDownloadNetStack_SetFunction(WorldTournamentDownloadNetStack *stack,
                                                        WorldTournamentDownloadNetStackFunction func);
static void WorldTournamentDownloadNetStack_Push(WorldTournamentDownloadNetStack *stack,
                                                 WorldTournamentDownloadNetStackFunction func);
static void WorldTournamentDownloadNetStack_Pop(WorldTournamentDownloadNetStack *stack);
static WorldTournamentDownloadNetStackEntry *
WorldTournamentDownloadNetStack_GetEntry(WorldTournamentDownloadNetStack *stack, int index);
static void WorldTournamentDownloadNetNetBG_Create(WorldTournamentDownloadNetBG *bg, HeapID heapId);
static void WorldTournamentDownloadNetNetBG_Free(WorldTournamentDownloadNetBG *bg);
static void WorldTournamentDownloadNetNetBG_Update(WorldTournamentDownloadNetBG *bg);
static void WorldTournamentDownloadNetNetBG_Load(WorldTournamentDownloadNetBG *bg, HeapID heapId);
static void WorldTournamentDownloadNetNetBG_CyclePalette(TCB *task, void *work);
static void WorldTournamentDownloadNetNetBG_Unload(WorldTournamentDownloadNetBG *bg);
static u32 WorldTournamentDownloadNetNetBG_GetFrameChars(WorldTournamentDownloadNetBG *bg, u32 which);

// The background color of the message's color
static inline u8 WorldTournamentDownloadNetMessage_GetBgColor(const WorldTournamentDownloadNetMessage *p_work) {
    return p_work->color & 0x1f;
}

const GameProcFunctions WORLD_TOURNAMENT_DOWNLOAD_NET_NET_PROC_FUNCTIONS = {
    WorldTournamentDownloadNetNet_Init,
    WorldTournamentDownloadNetNet_Main,
    WorldTournamentDownloadNetNet_Exit,
};

static WorldTournamentDownloadNetMessage *WorldTournamentDownloadNetMessage_Create(u16 bg, u16 x, u16 y, u16 width,
                                                                                   u16 height, u16 palette, Font *font,
                                                                                   HeapID heapId) {
    WorldTournamentDownloadNetMessage *p_work =
        GFL_HeapAllocate(heapId, sizeof(WorldTournamentDownloadNetMessage), FALSE, "wbt_download_net_util.c", 94);

    MI_CpuFill8(p_work, 0, sizeof(WorldTournamentDownloadNetMessage));
    p_work->font = font;
    p_work->queue = PrintQueue_CreateDefault(heapId);
    p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_IDLE;
    p_work->heapId = heapId;
    p_work->stringBuffer = GFL_StringBufCreate(0x300, heapId);
    p_work->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    PrintWindow_Init(&p_work->printWindow, p_work->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->window), WorldTournamentDownloadNetMessage_GetBgColor(p_work));
    BmpWindow_FlushChar(p_work->window);
    BmpWindow_FlushMap(p_work->window);
    p_work->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 1, 0x20);
    return p_work;
}

static void WorldTournamentDownloadNetMessage_Free(WorldTournamentDownloadNetMessage *p_work) {
    if (p_work->stream != NULL) {
        PrintStream_Delete(p_work->stream);
        p_work->stream = NULL;
    }
    if (p_work->waitIcon != NULL) {
        WaitIcon_Free(p_work->waitIcon);
        p_work->waitIcon = NULL;
    }
    if (p_work->p_keyCursor != NULL) {
        KeyCursor_Free(p_work->p_keyCursor);
    }
    GFL_TCBExManagerFree(p_work->tcbManager);
    BmpWindow_ClearFrame(p_work->window, 2);
    BmpWindow_Free(p_work->window);
    GFL_StringBufFree(p_work->stringBuffer);
    PrintQueue_Free(p_work->queue);
    GFL_HeapFree(p_work);
}

static void WorldTournamentDownloadNetMessage_Update(WorldTournamentDownloadNetMessage *p_work) {
    PrintQueue_Main(p_work->queue);
    switch (p_work->state) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_2:
        PrintWindow_Flush(&p_work->printWindow, p_work->queue);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_QUEUE:
        PrintWindow_Flush(&p_work->printWindow, p_work->queue);
        p_work->done = PrintWindow_IsPrinted(&p_work->printWindow);
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_STREAM:
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_3:
        if (p_work->stream != NULL) {
            if (p_work->p_keyCursor != NULL) {
                KeyCursor_Update(p_work->p_keyCursor, p_work->stream, p_work->window);
            }
            if (AppPrintSystemCommon_Update(&p_work->printSystem, p_work->stream)) {
                p_work->done = TRUE;
            }
        }
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_IDLE:
        break;
    }
    GFL_TCBExManagerUpdate(p_work->tcbManager);
}

static void WorldTournamentDownloadNetMessage_PrintMessage(WorldTournamentDownloadNetMessage *p_work,
                                                           MessageData *messageData, u32 messageId, u32 mode) {
    GFL_MessageDataLoadStringBuffer(messageData, messageId, p_work->stringBuffer);
    WorldTournamentDownloadNetMessage_Print(p_work, mode);
}

static void WorldTournamentDownloadNetMessage_SetColor(WorldTournamentDownloadNetMessage *p_work, u16 color) {
    p_work->color = color;
}

static void WorldTournamentDownloadNetMessage_Print(WorldTournamentDownloadNetMessage *p_work, u32 mode) {
    WorldTournamentDownloadNetMessagePosition pos;
    int wait;

    PrintQueue_Clear(p_work->queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(p_work->window), WorldTournamentDownloadNetMessage_GetBgColor(p_work));
    if (p_work->stream != NULL) {
        PrintStream_Delete(p_work->stream);
        p_work->stream = NULL;
    }
    if (p_work->p_keyCursor != NULL) {
        KeyCursor_Free(p_work->p_keyCursor);
        p_work->p_keyCursor = NULL;
    }
    WorldTournamentDownloadNetMessage_StopWaitIcon(p_work);
    WorldTournamentDownloadNetMessage_Align(p_work->align, &p_work->origin, BmpWindow_GetBitmap(p_work->window),
                                            p_work->stringBuffer, p_work->font, &pos);
    switch (mode) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_PRINT_WAIT:
        p_work->waitIcon = WaitIcon_Create(GFL_VBlankGetTCBManager(), p_work->window,
                                           WorldTournamentDownloadNetMessage_GetBgColor(p_work), 16, p_work->heapId);
        PrintWindow_Print(&p_work->printWindow, p_work->queue, pos.x, pos.y, p_work->stringBuffer, p_work->font,
                          p_work->color);
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_QUEUE;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_PRINT:
        PrintWindow_Print(&p_work->printWindow, p_work->queue, pos.x, pos.y, p_work->stringBuffer, p_work->font,
                          p_work->color);
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_QUEUE;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM_NO_SKIP:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(p_work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&p_work->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS | APP_PRINT_SYSTEM_COMMON_NO_SKIP);
        p_work->p_keyCursor =
            KeyCursor_Create(WorldTournamentDownloadNetMessage_GetBgColor(p_work), TRUE, FALSE, p_work->heapId);
        wait = TextSpeed_GetWait(1);
        p_work->stream = PrintStream_Create(p_work->window, pos.x, pos.y, p_work->stringBuffer, p_work->font, wait,
                                            p_work->tcbManager, 0, p_work->heapId,
                                            WorldTournamentDownloadNetMessage_GetBgColor(p_work));
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_STREAM;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM:
        // GFL_ASSERT written out: the game prints the names this code had before, for p_keyCursor (p_keycursor), p_work
        // (p_wk)
        if (!(p_work->p_keyCursor == NULL)) {
            GFL_DebugAssertFail("", 0, "p_wk->p_keycursor == NULL");
        }
        AppPrintSystemCommon_Init(&p_work->printSystem, APP_PRINT_SYSTEM_COMMON_KEYS);
        p_work->p_keyCursor =
            KeyCursor_Create(WorldTournamentDownloadNetMessage_GetBgColor(p_work), TRUE, FALSE, p_work->heapId);
        wait = TextSpeed_GetCurrentWait();
        p_work->stream = PrintStream_Create(p_work->window, pos.x, pos.y, p_work->stringBuffer, p_work->font, wait,
                                            p_work->tcbManager, 0, p_work->heapId,
                                            WorldTournamentDownloadNetMessage_GetBgColor(p_work));
        p_work->state = WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STATE_STREAM;
        break;
    }
    p_work->done = FALSE;
}

static u16 WorldTournamentDownloadNetMessage_IsDone(WorldTournamentDownloadNetMessage *p_work) {
    return p_work->done;
}

static void WorldTournamentDownloadNetMessage_StopWaitIcon(WorldTournamentDownloadNetMessage *p_work) {
    p_work->done = TRUE;
    if (p_work->waitIcon != NULL) {
        WaitIcon_Free(p_work->waitIcon);
        p_work->waitIcon = NULL;
        BmpWindow_FlushMap(p_work->window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(p_work->window));
    }
}

static void WorldTournamentDownloadNetMessage_DrawFrame(WorldTournamentDownloadNetMessage *p_work, u16 frameChar,
                                                        u8 palette) {
    BmpWindow_DrawFrame(p_work->window, 2, frameChar, palette);
    p_work->frameDrawn = TRUE;
}

static void WorldTournamentDownloadNetMessage_Align(u32 align, const WorldTournamentDownloadNetMessagePosition *origin,
                                                    GFLBitmap *bitmap, const StringBuf *stringBuffer, Font *font,
                                                    WorldTournamentDownloadNetMessagePosition *out) {
    switch (align) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_ORIGIN:
        *out = *origin;
        break;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_CENTER: {
        u32 x = GFL_BitmapGetWidth(bitmap) / 2;
        u32 y = GFL_BitmapGetHeight(bitmap) / 2;

        x -= GFL_FontGetBlockWidth(stringBuffer, font, 0) / 2;
        y -= GFL_FontGetBlockHeight(stringBuffer, font) / 2;

        out->x = x + origin->x;
        out->y = y + origin->y;
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_CENTER_Y: {
        u32 y = GFL_BitmapGetHeight(bitmap) / 2;

        y -= GFL_FontGetBlockHeight(stringBuffer, font) / 2;
        out->x = origin->x;
        out->y = y + origin->y;
        break;
    }
    case WORLD_TOURNAMENT_DOWNLOAD_NET_ALIGN_RIGHT: {
        int x = GFL_BitmapGetWidth(bitmap) - GFL_FontGetBlockWidth(stringBuffer, font, 0);

        if (x < 0) {
            x = 0;
        }
        out->x = x + origin->x;
        out->y = origin->y;
        break;
    }
    }
}

static WorldTournamentDownloadNetStack *
WorldTournamentDownloadNetStack_Create(int capacity, void *userData, WorldTournamentDownloadNetStackFunction func,
                                       HeapID heapId) {
    u32 size = (capacity + 1) * sizeof(WorldTournamentDownloadNetStackEntry);
    WorldTournamentDownloadNetStack *stack = GFL_HeapAllocate(heapId, size, FALSE, "wbt_download_net_util.c", 1236);

    MI_CpuFill8(stack, 0, size);
    stack->userData = userData;
    stack->capacity = capacity;
    WorldTournamentDownloadNetStack_SetFunction(stack, func);
    return stack;
}

static void WorldTournamentDownloadNetStack_Free(WorldTournamentDownloadNetStack *stack) {
    GFL_HeapFree(stack);
}

static void WorldTournamentDownloadNetStack_Run(WorldTournamentDownloadNetStack *stack) {
    WorldTournamentDownloadNetStackEntry *entry = WorldTournamentDownloadNetStack_GetEntry(stack, stack->depth);

    if (entry->func != NULL) {
        entry->func(stack, &entry->state, stack->userData);
    }
}

static BOOL WorldTournamentDownloadNetStack_IsEmpty(WorldTournamentDownloadNetStack *stack) {
    BOOL empty = FALSE;

    if (WorldTournamentDownloadNetStack_GetEntry(stack, 0)->func == NULL) {
        empty = TRUE;
    }
    return empty;
}

static void WorldTournamentDownloadNetStack_SetFunction(WorldTournamentDownloadNetStack *stack,
                                                        WorldTournamentDownloadNetStackFunction func) {
    WorldTournamentDownloadNetStackEntry *entry = WorldTournamentDownloadNetStack_GetEntry(stack, stack->depth);

    MI_CpuFill8(entry, 0, sizeof(WorldTournamentDownloadNetStackEntry));
    entry->func = func;
}

static void WorldTournamentDownloadNetStack_Push(WorldTournamentDownloadNetStack *stack,
                                                 WorldTournamentDownloadNetStackFunction func) {
    stack->depth++;
    WorldTournamentDownloadNetStack_SetFunction(stack, func);
}

static void WorldTournamentDownloadNetStack_Pop(WorldTournamentDownloadNetStack *stack) {
    WorldTournamentDownloadNetStack_SetFunction(stack, NULL);
    if (stack->depth > 0) {
        stack->depth--;
    }
}

// The steps of the stack's functions, in their states
enum {
    FADE_IN_START,
    FADE_IN_WAIT,
    FADE_IN_END,
};

enum {
    FADE_OUT_START,
    FADE_OUT_WAIT,
    FADE_OUT_END,
};

enum {
    FIRST_FADE_IN,
    FIRST_DOWNLOAD,
    FIRST_FADE_OUT,
    FIRST_END,
};

enum {
    DOWNLOAD_REQUEST,
    DOWNLOAD_WAIT,
    DOWNLOAD_CHECK,
    DOWNLOAD_WAIT_MESSAGE,
    DOWNLOAD_END,
};

static void WorldTournamentDownloadNetNet_FadeInStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                     void *userData) {
    switch (*state) {
    case FADE_IN_START:
        GFL_FadeSet(3, 16, 0, 0);
        (*state)++;
        break;
    case FADE_IN_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case FADE_IN_END:
        WorldTournamentDownloadNetStack_Pop(stack);
        break;
    }
}

static void WorldTournamentDownloadNetNet_FadeOutStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                      void *userData) {
    switch (*state) {
    case FADE_OUT_START:
        GFL_FadeSet(3, 0, 16, 0);
        (*state)++;
        break;
    case FADE_OUT_WAIT:
        if (!GFL_FadeIsRunning()) {
            (*state)++;
        }
        break;
    case FADE_OUT_END:
        WorldTournamentDownloadNetStack_Pop(stack);
        break;
    }
}

static WorldTournamentDownloadNetStackEntry *
WorldTournamentDownloadNetStack_GetEntry(WorldTournamentDownloadNetStack *stack, int index) {
    return &stack->entries[index];
}

static BOOL WorldTournamentDownloadNetNet_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetNetWork *work;
    NetCommonDownloadParam downloadParam;

    GFL_OvlLoad(OVERLAY_ID(196));
    GFL_OvlLoad(OVERLAY_ID(189));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI, 0x50000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WorldTournamentDownloadNetNetWork),
                                 HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    MI_CpuFill8(work, 0, sizeof(WorldTournamentDownloadNetNetWork));
    work->param = param;
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    work->queue = PrintQueue_CreateDefault(HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_DOWNLOAD,
                                                  HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    work->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    work->graphic = WorldTournamentDownloadNetGraphic_Create(1, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    WorldTournamentDownloadNetNetBG_Create(&work->bg, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    MI_CpuFill8(&downloadParam, 0, sizeof(NetCommonDownloadParam));
    downloadParam.mode = 0;
    downloadParam.gameData = work->param->gameData;
    downloadParam.dataSize = WORLD_TOURNAMENT_DOWNLOAD_NET_BUFFER_SIZE;
    downloadParam.heapId = HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI;
    work->download = NetCommonDownload_Create(&downloadParam);
    GFL_NetSetIconScreen(TRUE, HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    work->message = WorldTournamentDownloadNetMessage_Create(1, 1, 0x13, 0x1e, 4, 0xc, work->font,
                                                             HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    WorldTournamentDownloadNetMessage_SetColor(work->message, PRINT_COLOR(1, 2, 15));
    WorldTournamentDownloadNetMessage_DrawFrame(
        work->message,
        WorldTournamentDownloadNetNetBG_GetFrameChars(&work->bg, WORLD_TOURNAMENT_DOWNLOAD_NET_FRAME_BG1), 0xd);
    WorldTournamentDownloadNetMessage_PrintMessage(work->message, work->messageData,
                                                   WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_CONNECTING,
                                                   WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_PRINT_WAIT);
    work->stack = WorldTournamentDownloadNetStack_Create(5, work, WorldTournamentDownloadNetNet_FirstStep,
                                                         HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    return TRUE;
}

static BOOL WorldTournamentDownloadNetNet_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetNetWork *work = data;

    WorldTournamentDownloadNetStack_Free(work->stack);
    WorldTournamentDownloadNetMessage_Free(work->message);
    NetCommonDownload_Free(work->download);
    WorldTournamentDownloadNetNetBG_Free(&work->bg);
    WorldTournamentDownloadNetGraphic_Free(work->graphic);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    PrintQueue_Free(work->queue);
    GFL_FontFree(work->font);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_WORLD_TOURNAMENT_DOWNLOAD_NET_WIFI);
    GFL_OvlUnload(OVERLAY_ID(189));
    GFL_OvlUnload(OVERLAY_ID(196));
    return TRUE;
}

static BOOL WorldTournamentDownloadNetNet_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WorldTournamentDownloadNetNetWork *work = data;

    switch (NetCommonDownload_Update(work->download)) {
    case NET_COMMON_DOWNLOAD_UPDATE_RUNNING:
    default:
        break;
    case NET_COMMON_DOWNLOAD_UPDATE_ENDED:
        NetCommonDownload_ResetUpdate(work->download);
        return FALSE;
    case NET_COMMON_DOWNLOAD_UPDATE_ERROR:
        work->param->result = WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_RETRY_LOGIN;
        return TRUE;
    }
    NetCommonDownload_Start(work->download);
    WorldTournamentDownloadNetStack_Run(work->stack);
    WorldTournamentDownloadNetGraphic_Update(work->graphic);
    WorldTournamentDownloadNetNetBG_Update(&work->bg);
    PrintQueue_Main(work->queue);
    WorldTournamentDownloadNetMessage_Update(work->message);
    NetCommonDownload_Step(work->download);
    if (WorldTournamentDownloadNetStack_IsEmpty(work->stack)) {
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetNet_FirstStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                    void *userData) {
    switch (*state) {
    case FIRST_FADE_IN:
        WorldTournamentDownloadNetStack_Push(stack, WorldTournamentDownloadNetNet_FadeInStep);
        (*state)++;
        break;
    case FIRST_DOWNLOAD:
        WorldTournamentDownloadNetStack_Push(stack, WorldTournamentDownloadNetNet_DownloadStep);
        (*state)++;
        break;
    case FIRST_FADE_OUT:
        WorldTournamentDownloadNetStack_Push(stack, WorldTournamentDownloadNetNet_FadeOutStep);
        (*state)++;
        break;
    case FIRST_END:
        WorldTournamentDownloadNetStack_Pop(stack);
        break;
    }
}

#ifdef BLACK2
#define WORLD_TOURNAMENT_DOWNLOAD_NET_IS_BLACK2 TRUE
#define WORLD_TOURNAMENT_DOWNLOAD_NET_IS_WHITE2 FALSE
#else
#define WORLD_TOURNAMENT_DOWNLOAD_NET_IS_BLACK2 FALSE
#define WORLD_TOURNAMENT_DOWNLOAD_NET_IS_WHITE2 TRUE
#endif

// Whether a tournament of this kind is for this version
static inline BOOL WorldTournamentDownloadNetData_IsForThisVersion(u32 kind) {
    switch (kind) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_WHITE2:
        return WORLD_TOURNAMENT_DOWNLOAD_NET_IS_WHITE2;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_BLACK2:
        return WORLD_TOURNAMENT_DOWNLOAD_NET_IS_BLACK2;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_KIND_BOTH:
        return TRUE;
    default:
        return FALSE;
    }
}

static inline BOOL WorldTournamentDownloadNetData_IsChecksumValid(const WorldTournamentDownloadNetData *tournament) {
    if (tournament->crc == getCRC16(tournament, offsetof(WorldTournamentDownloadNetData, crc))) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL WorldTournamentDownloadNetData_IsValid(const WorldTournamentDownloadNetData *tournament) {
    if (tournament->id != 0 && WorldTournamentDownloadNetData_IsForThisVersion(tournament->kind) &&
        tournament->state == WORLD_TOURNAMENT_DOWNLOAD_NET_STATE_VALID &&
        WorldTournamentDownloadNetData_IsChecksumValid(tournament)) {
        return TRUE;
    }
    return FALSE;
}

static void WorldTournamentDownloadNetNet_DownloadStep(WorldTournamentDownloadNetStack *stack, u32 *state,
                                                       void *userData) {
    WorldTournamentDownloadNetNetWork *work = userData;

    switch (*state) {
    case DOWNLOAD_REQUEST: {
        NetCommonDownloadFileListArgs args;

        MI_CpuFill8(&args, 0, sizeof(NetCommonDownloadFileListArgs));
        args.fileCount = 1;
        args.attr1 = "WBT_E";
        // The ROM's strings for these are two bytes long, not one: they hold two NULs
        args.attr2 = "\0";
        args.attr3 = "\0";
        args.select = WorldTournamentDownloadNetNet_SelectFile;
        args.fileSize = WORLD_TOURNAMENT_DOWNLOAD_NET_FILE_SIZE;
        if (NetCommonDownload_Request(work->download, NET_COMMON_DOWNLOAD_FILE_LIST, &args)) {
            (*state)++;
        }
        break;
    }
    case DOWNLOAD_WAIT:
        if (NetCommonDownload_GetKind(work->download) == NET_COMMON_DOWNLOAD_KIND_IDLE) {
            void *data = NetCommonDownload_GetData(work->download);

            if (NetCommonDownload_GetStatus(work->download) == NET_COMMON_DOWNLOAD_STATUS_DONE) {
                MI_CpuCopy8(data, work->param->buffer, WORLD_TOURNAMENT_DOWNLOAD_NET_BUFFER_SIZE);
            }
            (*state)++;
        }
        break;
    case DOWNLOAD_CHECK: {
        WorldTournamentDownloadNetFile *file = NetCommonDownload_GetData(work->download);
        BOOL success = FALSE;

        switch (NetCommonDownload_GetStatus(work->download)) {
        case NET_COMMON_DOWNLOAD_STATUS_DONE: {
            int validCount;
            int i;
            BOOL fileValid = file->checksum == getCRC16(file, WORLD_TOURNAMENT_DOWNLOAD_NET_FILE_SIZE - sizeof(u32))
                                 ? TRUE
                                 : success;

            if (fileValid) {
                validCount = 0;
                for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_TOURNAMENT_COUNT; i++) {
                    if (WorldTournamentDownloadNetData_IsValid(&file->tournaments[i])) {
                        validCount++;
                    }
                }
            } else {
                validCount = 0;
            }
            if (validCount > 0) {
                success = TRUE;
                WorldTournamentDownloadNetMessage_PrintMessage(work->message, work->messageData,
                                                               WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_RECEIVED,
                                                               WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM);
            } else {
                WorldTournamentDownloadNetMessage_PrintMessage(work->message, work->messageData,
                                                               WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_INVALID,
                                                               WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM);
            }
            break;
        }
        case NET_COMMON_DOWNLOAD_STATUS_TIMEOUT:
            WorldTournamentDownloadNetMessage_PrintMessage(work->message, work->messageData,
                                                           WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_TIMEOUT,
                                                           WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM);
            break;
        case NET_COMMON_DOWNLOAD_STATUS_NONE:
        case NET_COMMON_DOWNLOAD_STATUS_NO_FILE:
        case NET_COMMON_DOWNLOAD_STATUS_CANCELLED:
        case NET_COMMON_DOWNLOAD_STATUS_ERROR:
        default:
            WorldTournamentDownloadNetMessage_PrintMessage(work->message, work->messageData,
                                                           WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_NO_FILE,
                                                           WORLD_TOURNAMENT_DOWNLOAD_NET_MESSAGE_STREAM);
            break;
        }
        if (success) {
            work->param->result = WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_VALID_FILE;
        } else {
            work->param->result = WORLD_TOURNAMENT_DOWNLOAD_NET_NET_RESULT_NO_VALID_FILE;
        }
        (*state)++;
        break;
    }
    case DOWNLOAD_WAIT_MESSAGE:
        if (WorldTournamentDownloadNetMessage_IsDone(work->message)) {
            (*state)++;
        }
        break;
    case DOWNLOAD_END:
        WorldTournamentDownloadNetStack_Pop(stack);
        break;
    }
}

static void WorldTournamentDownloadNetNetBG_Create(WorldTournamentDownloadNetBG *bg, HeapID heapId) {
    MI_CpuFill8(bg, 0, sizeof(WorldTournamentDownloadNetBG));
    WorldTournamentDownloadNetNetBG_Load(bg, heapId);
}

static void WorldTournamentDownloadNetNetBG_Free(WorldTournamentDownloadNetBG *bg) {
    WorldTournamentDownloadNetNetBG_Unload(bg);
}

static void WorldTournamentDownloadNetNetBG_Update(WorldTournamentDownloadNetBG *bg) {
}

// Loads the palettes the cycle blends between, makes the blends and starts the cycle
static inline void WorldTournamentDownloadNetNetBG_InitCycle(WorldTournamentDownloadNetBG *bg, ArcTool *arc,
                                                             u32 heapId) {
    int i;
    int count = 0;
    NNSG2dPaletteData *palette;
    void *file;

    MI_CpuFill8(&bg->cycle, 0, sizeof(bg->cycle));
    file = GFL_G2DIOReadNCLRArc(arc, 2, &palette, heapId);
    MI_CpuCopy8(palette->pRawData, bg->cycle.palettes, sizeof(bg->cycle.palettes));
    MI_CpuCopy8(palette->pRawData, bg->cycle.blended, sizeof(bg->cycle.palettes));
    GFL_HeapFree(file);

    // Colors 4 to 10 of each palette, blended into the next in 4 steps
    for (i = 0; i < WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT; i++) {
        int next = i + 1;
        fx32 fraction;
        BOOL done;

        if (next >= WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT) {
            next -= WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT;
        }
        fraction = 0;
        done = FALSE;
        while (TRUE) {
            int j;

            for (j = 4; j < 11; j++) {
                BlendColors(&bg->cycle.palettes[i][j], &bg->cycle.blended[count][j], 1, fraction >> 8,
                            bg->cycle.palettes[next][j]);
            }
            count++;
            if (done == TRUE) {
                break;
            }
            fraction += FX32_ONE * 6 / 16;
            if (fraction >= FX32_ONE) {
                fraction = FX32_ONE;
                done = TRUE;
            }
        }
    }
    DC_FlushRange(bg->cycle.blended, sizeof(bg->cycle.blended));
    bg->cycle.active = TRUE;
    bg->cycle.task = GFL_VBlankTCBAdd(WorldTournamentDownloadNetNetBG_CyclePalette, &bg->cycle, 20);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG0, GX_BLEND_PLANEMASK_BG3, 8, 16);
    bg->cycle.scrollBg = 0;
}

static void WorldTournamentDownloadNetNetBG_Load(WorldTournamentDownloadNetBG *bg, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PDWACC, heapId);
    u32 chars;

    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_SUB_BG, 0, 0, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 4, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 6, 4, 0, (u16)chars, 0, FALSE, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, PALTYPE_MAIN_BG, 0, 0, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 0, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 5, 0, 0, (u16)chars, 0, FALSE, heapId);
    chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 4, 3, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 7, 3, 0, (u16)chars, 0, FALSE, heapId);
    WorldTournamentDownloadNetNetBG_InitCycle(bg, arc, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemAllocChar(1, 0x20, 0);
    GFL_BGSystemAllocChar(2, 0x20, 0);
    bg->frameChars1 = LoadCursorImageEndOfHeap(1, 13, 0, heapId);
    bg->frameChars2 = LoadCursorImageEndOfHeap(2, 13, 0, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x180, 0x20, heapId);
}

static void WorldTournamentDownloadNetNetBG_CyclePalette(TCB *task, void *data) {
    WorldTournamentDownloadNetPaletteCycle *cycle = data;

    if (cycle->active) {
        cycle->skip ^= 1;
        if (!(cycle->skip & 1)) {
            GX_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            GXS_LoadBGPltt(&cycle->blended[cycle->frame][4], 0x20 + 4 * 2, 7 * 2);
            cycle->frame++;
            if (cycle->frame >=
                WORLD_TOURNAMENT_DOWNLOAD_NET_PALETTE_COUNT * WORLD_TOURNAMENT_DOWNLOAD_NET_BLEND_STEPS) {
                cycle->frame = 0;
            }
            GFL_BGSystemMoveBG(cycle->scrollBg, BG_MOVE_LEFT, 7);
        }
    }
}

static void WorldTournamentDownloadNetNetBG_Unload(WorldTournamentDownloadNetBG *bg) {
    GFL_BGSystemFreeCharMemory(1, (u16)bg->frameChars1, (u16)(bg->frameChars1 >> 16));
    GFL_BGSystemFreeCharMemory(2, (u16)bg->frameChars2, (u16)(bg->frameChars2 >> 16));
    if (bg->cycle.task != NULL) {
        GFL_TCBRemove(bg->cycle.task);
        bg->cycle.task = NULL;
        bg->cycle.active = FALSE;
    }
    *(vu16 *)REG_BLDCNT_ADDR = 0;
}

static u32 WorldTournamentDownloadNetNetBG_GetFrameChars(WorldTournamentDownloadNetBG *bg, u32 which) {
    switch (which) {
    case WORLD_TOURNAMENT_DOWNLOAD_NET_FRAME_BG1:
        return (u16)bg->frameChars1;
    case WORLD_TOURNAMENT_DOWNLOAD_NET_FRAME_BG2:
        return (u16)bg->frameChars2;
    default:
        return 0;
    }
}

static u32 WorldTournamentDownloadNetNet_SelectFile(DWCNdFileInfo *files, u32 count) {
    DWCNdFileInfo empty = { 0 };
    u32 i;

    for (i = 0; i < count; i++) {
        if (GFL_STD_MemCmp(&empty, &files[i], sizeof(DWCNdFileInfo)) != 0) {
            return i;
        }
    }
    return 0;
}
