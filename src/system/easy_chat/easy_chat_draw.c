// The ROM names this file pms_draw.c.
#include "system/easy_chat/easy_chat_draw.h"
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_ui.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/ui/ui_print_system.h"

// Draws sentences into windows: the text through a print queue, and the words that are icons as cell actors over the
// window. Our names

// The files of ARCID_PMSI the icons use
#define EASY_CHAT_INPUT_PALETTE_FILE 1
#define EASY_CHAT_INPUT_ICON_PALETTE_COUNT 5
#define EASY_CHAT_INPUT_ICON_CELL_FILE_1D_128K 0x20
#define EASY_CHAT_INPUT_ICON_CELL_FILE_1D_32K 0x21
#define EASY_CHAT_INPUT_ICON_CELL_FILE_1D_64K 0x22
#define EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_128K 0x26
#define EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_32K 0x27
#define EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_64K 0x28
#define EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_128K 0x2c
#define EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_32K 0x2d
#define EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_64K 0x2e

// The space a word that is left empty takes, in pixels
#define EASY_CHAT_DRAW_EMPTY_WORD_WIDTH 84
#define EASY_CHAT_DRAW_LINE_HEIGHT 16

// The icons' resources and the unit their actors are on
typedef struct {
    CellActorUnit *unit;
    u32 vramType;
    u32 palette;
    u32 chars;
    u32 cellAnims;
} EasyChatDrawResource;

// One sentence, with an actor for each word that may be an icon
typedef struct {
    BmpWindow *window;
    // Whether the text is still in the print queue
    u8 printing;
    CellActor *icons[EASY_CHAT_SENTENCE_WORD_MAX];
    // The BG's offset when the icons were last moved with it
    int scrollX;
    int scrollY;
    u32 drawn : 1;
    u32 visible : 1;
    u32 showIcons : 1;
    u32 padding1C;
    BOOL isIcon[EASY_CHAT_SENTENCE_WORD_MAX];
} EasyChatDrawSlot;

struct EasyChatDraw {
    u16 heapId;
    Font *font;
    PrintQueue *queue;
    EasyChatDrawSlot *slots;
    EasyChatDrawResource res;
    u16 color;
    BOOL printEnd;
    BOOL followScroll;
    u8 count;
    u8 backColor;
};

static void EasyChatDraw_GetIconPosition(BmpWindow *window, u32 width, u32 lines, const EasyChatDrawPosition *offset,
                                         EasyChatDrawPosition *pos);
static u32 EasyChatDraw_GetIconCellFile(u32 vramType);
static u32 EasyChatDraw_GetIconAnimFile(u32 vramType);
static u32 EasyChatDraw_GetIconCharFile(u32 vramType);
static void EasyChatDrawResource_Load(EasyChatDrawResource *res, u8 palette, HeapID heapId);
static void EasyChatDrawResource_Free(EasyChatDrawResource *res);
static CellActor *EasyChatDrawResource_CreateIcon(EasyChatDrawResource *res, HeapID heapId);
static void EasyChatDraw_SetIcon(CellActor *icon, BmpWindow *window, u32 width, u32 lines, u32 word,
                                 const EasyChatDrawPosition *offset);
static void EasyChatDrawSlot_Init(EasyChatDrawSlot *slot, EasyChatDrawResource *res, HeapID heapId);
static void EasyChatDrawSlot_Delete(EasyChatDrawSlot *slot);
static BOOL EasyChatDrawSlot_Main(EasyChatDrawSlot *slot, PrintQueue *queue, BOOL followScroll);
static void EasyChatDrawSlot_Print(EasyChatDrawSlot *slot, PrintQueue *queue, Font *font, BmpWindow *window,
                                   const EasyChatData *sentence, const EasyChatDrawPosition *offset, u16 color,
                                   u8 backColor, HeapID heapId);
static void EasyChatDrawSlot_Clear(EasyChatDrawSlot *slot, BOOL clearScreen);
static void EasyChatDrawSlot_SetVisible(EasyChatDrawSlot *slot, BOOL visible);
static u32 EasyChatDraw_GetSurface(u32 bg);

EasyChatDraw *EasyChatDraw_Create(CellActorUnit *unit, u32 vramType, PrintQueue *queue, Font *font, u8 palette,
                                  u8 count, HeapID heapId) {
    int i;
    EasyChatDraw *draw = GFL_HeapAllocate(heapId, sizeof(EasyChatDraw), TRUE, "pms_draw.c", 130);

    MI_CpuFill8(draw, 0, sizeof(EasyChatDraw));
    draw->heapId = heapId;
    draw->queue = queue;
    draw->font = font;
    draw->count = count;
    draw->backColor = 15;
    draw->followScroll = FALSE;
    draw->slots = GFL_HeapAllocate(heapId, count * sizeof(EasyChatDrawSlot), TRUE, "pms_draw.c", 141);
    MI_CpuFill8(draw->slots, 0, count * sizeof(EasyChatDrawSlot));
    draw->res.unit = unit;
    draw->res.vramType = vramType;
    draw->color = PRINT_COLOR(1, 2, 0);
    EasyChatDrawResource_Load(&draw->res, palette, draw->heapId);
    for (i = 0; i < draw->count; i++) {
        EasyChatDrawSlot_Init(&draw->slots[i], &draw->res, draw->heapId);
    }
    return draw;
}

void EasyChatDraw_Main(EasyChatDraw *draw) {
    int i;

    draw->printEnd = TRUE;
    for (i = 0; i < draw->count; i++) {
        if (draw->slots[i].drawn && EasyChatDrawSlot_Main(&draw->slots[i], draw->queue, draw->followScroll)) {
            draw->printEnd = FALSE;
        }
    }
}

void EasyChatDraw_Delete(EasyChatDraw *draw) {
    int i;

    for (i = 0; i < draw->count; i++) {
        EasyChatDrawSlot_Delete(&draw->slots[i]);
    }
    GFL_HeapFree(draw->slots);
    EasyChatDrawResource_Free(&draw->res);
    GFL_HeapFree(draw);
}

void EasyChatDraw_Print(EasyChatDraw *draw, BmpWindow *window, const EasyChatData *sentence, u8 slot) {
    EasyChatDrawPosition offset = { 0, 0 };

    EasyChatDraw_PrintEx(draw, window, sentence, slot, &offset);
}

void EasyChatDraw_PrintEx(EasyChatDraw *draw, BmpWindow *window, const EasyChatData *sentence, u8 slot,
                          const EasyChatDrawPosition *pos) {
    EasyChatDrawSlot_Print(&draw->slots[slot], draw->queue, draw->font, window, sentence, pos, draw->color,
                           draw->backColor, draw->heapId);
    draw->printEnd = FALSE;
}

BOOL EasyChatDraw_IsPrintEnd(EasyChatDraw *draw) {
    return draw->printEnd;
}

void EasyChatDraw_Clear(EasyChatDraw *draw, u8 slot, BOOL clearScreen) {
    EasyChatDrawSlot_Clear(&draw->slots[slot], clearScreen);
}

void EasyChatDraw_SetVisible(EasyChatDraw *draw, u8 slot, BOOL visible) {
    EasyChatDrawSlot_SetVisible(&draw->slots[slot], visible);
}

BOOL EasyChatDraw_IsDrawn(EasyChatDraw *draw, u8 slot) {
    return draw->slots[slot].drawn;
}

void EasyChatDraw_SetIconVisible(EasyChatDraw *draw, u8 slot, BOOL visible) {
    if (EasyChatDraw_IsDrawn(draw, slot)) {
        draw->slots[slot].showIcons = visible;
    }
}

void EasyChatDraw_SetObjMode(EasyChatDraw *draw, u8 slot, u32 mode) {
    int i;

    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        CellActor_SetObjMode(draw->slots[slot].icons[i], mode);
    }
}

void EasyChatDraw_Copy(EasyChatDraw *draw, u8 src, u8 dest) {
    int i;
    CellActorPosition pos;
    EasyChatDrawSlot *srcSlot = &draw->slots[src];
    EasyChatDrawSlot *destSlot = &draw->slots[dest];
    int moveX = BmpWindow_GetPositionX(destSlot->window) - BmpWindow_GetPositionX(srcSlot->window);
    int moveY = BmpWindow_GetPositionY(destSlot->window) - BmpWindow_GetPositionY(srcSlot->window);

    GFL_BitmapCopy(BmpWindow_GetBitmap(srcSlot->window), BmpWindow_GetBitmap(destSlot->window));
    BmpWindow_Transfer(destSlot->window);
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        u32 surface = EasyChatDraw_GetSurface(BmpWindow_GetBGIndex(srcSlot->window));

        CellActor_GetSurfacePosition(srcSlot->icons[i], &pos, surface);
        pos.x += moveX * 8;
        pos.y += moveY * 8;
        CellActor_SetSurfacePosition(destSlot->icons[i], &pos, surface);
        CellActor_SetSequence(destSlot->icons[i], CellActor_GetSequence(srcSlot->icons[i]));
        CellActor_SetVisible(destSlot->icons[i], srcSlot->isIcon[i]);
    }
    destSlot->printing = srcSlot->printing;
    destSlot->drawn = srcSlot->drawn;
    destSlot->visible = srcSlot->visible;
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        destSlot->isIcon[i] = srcSlot->isIcon[i];
    }
}

void EasyChatDraw_SetBackColor(EasyChatDraw *draw, u8 color) {
    draw->backColor = color;
}

void EasyChatDraw_SetColor(EasyChatDraw *draw, u16 color) {
    draw->color = color;
}

void EasyChatDraw_SetFollowScroll(EasyChatDraw *draw, BOOL follow) {
    draw->followScroll = follow;
}

// Where an icon goes on the screen: after width pixels of text on line lines of the sentence
static void EasyChatDraw_GetIconPosition(BmpWindow *window, u32 width, u32 lines, const EasyChatDrawPosition *offset,
                                         EasyChatDrawPosition *pos) {
    pos->x = offset->x + (width + BmpWindow_GetPositionX(window) * 8);
    pos->y = offset->y + (lines * EASY_CHAT_DRAW_LINE_HEIGHT + BmpWindow_GetPositionY(window) * 8);
}

static u32 EasyChatDraw_GetIconCellFile(u32 vramType) {
    GXOBJVRamModeChar mode;

    if (vramType == CELL_ACTOR_VRAM_MAIN) {
        mode = GX_GetOBJVRamModeChar();
    } else {
        mode = GXS_GetOBJVRamModeChar();
    }
    switch (mode) {
    case GX_OBJVRAMMODE_CHAR_1D_32K:
        return EASY_CHAT_INPUT_ICON_CELL_FILE_1D_32K;
    case GX_OBJVRAMMODE_CHAR_1D_64K:
        return EASY_CHAT_INPUT_ICON_CELL_FILE_1D_64K;
    case GX_OBJVRAMMODE_CHAR_1D_128K:
        return EASY_CHAT_INPUT_ICON_CELL_FILE_1D_128K;
    default:
        return EASY_CHAT_INPUT_ICON_CELL_FILE_1D_128K;
    }
}

static u32 EasyChatDraw_GetIconAnimFile(u32 vramType) {
    GXOBJVRamModeChar mode;

    if (vramType == CELL_ACTOR_VRAM_MAIN) {
        mode = GX_GetOBJVRamModeChar();
    } else {
        mode = GXS_GetOBJVRamModeChar();
    }
    switch (mode) {
    case GX_OBJVRAMMODE_CHAR_1D_32K:
        return EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_32K;
    case GX_OBJVRAMMODE_CHAR_1D_64K:
        return EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_64K;
    case GX_OBJVRAMMODE_CHAR_1D_128K:
        return EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_128K;
    default:
        return EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_128K;
    }
}

static u32 EasyChatDraw_GetIconCharFile(u32 vramType) {
    GXOBJVRamModeChar mode;

    if (vramType == CELL_ACTOR_VRAM_MAIN) {
        mode = GX_GetOBJVRamModeChar();
    } else {
        mode = GXS_GetOBJVRamModeChar();
    }
    switch (mode) {
    case GX_OBJVRAMMODE_CHAR_1D_32K:
        return EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_32K;
    case GX_OBJVRAMMODE_CHAR_1D_64K:
        return EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_64K;
    case GX_OBJVRAMMODE_CHAR_1D_128K:
        return EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_128K;
    default:
        // BUG: The default is the 128K animation file, not the characters. No screen uses another OBJ mapping, so it
        // is never reached
#ifdef BUGFIX
        return EASY_CHAT_INPUT_ICON_CHAR_FILE_1D_128K;
#else
        return EASY_CHAT_INPUT_ICON_ANIM_FILE_1D_128K;
#endif
    }
}

static void EasyChatDrawResource_Load(EasyChatDrawResource *res, u8 palette, HeapID heapId) {
    u32 cellFile = EasyChatDraw_GetIconCellFile(res->vramType);
    u32 animFile = EasyChatDraw_GetIconAnimFile(res->vramType);
    u32 charFile = EasyChatDraw_GetIconCharFile(res->vramType);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, heapId);

    res->palette = CellActorSystem_LoadPlttRange(arc, EASY_CHAT_INPUT_PALETTE_FILE, res->vramType, palette * 0x20, 0,
                                                 EASY_CHAT_INPUT_ICON_PALETTE_COUNT, heapId);
    res->chars = CellActorSystem_LoadChars(arc, charFile, FALSE, res->vramType, heapId);
    res->cellAnims = CellActorSystem_LoadCellAnims(arc, cellFile, animFile, heapId);
    GFL_ArcToolFree(arc);
}

static void EasyChatDrawResource_Free(EasyChatDrawResource *res) {
    CellActorSystem_FreePltt(res->palette);
    CellActorSystem_FreeChars(res->chars);
    CellActorSystem_FreeCellAnims(res->cellAnims);
}

static CellActor *EasyChatDrawResource_CreateIcon(EasyChatDrawResource *res, HeapID heapId) {
    CellActorSetup setup = { 0 };
    CellActor *icon =
        CellActor_Create(res->unit, res->chars, res->palette, res->cellAnims, &setup, res->vramType, heapId);

    CellActor_SetVisible(icon, FALSE);
    CellActor_SetAutoAnim(icon, TRUE);
    if (GCTX_HIDGetUpdateRate() == 30) {
        CellActor_SetAutoAnimSpeed(icon, FX32_CONST(2));
    }
    return icon;
}

static void EasyChatDraw_SetIcon(CellActor *icon, BmpWindow *window, u32 width, u32 lines, u32 word,
                                 const EasyChatDrawPosition *offset) {
    EasyChatDrawPosition pos;
    CellActorPosition actorPosition;
    u8 bg;

    EasyChatDraw_GetIconPosition(window, width, lines, offset, &pos);
    actorPosition.x = pos.x;
    actorPosition.y = pos.y;
    bg = BmpWindow_GetBGIndex(window);
    CellActor_SetSurfacePosition(icon, &actorPosition, EasyChatDraw_GetSurface(bg));
    CellActor_SetBgPriority(icon, GFL_BGSystemGetBGPriority(bg));
    CellActor_SetSequence(icon, word - 1);
}

static void EasyChatDrawSlot_Init(EasyChatDrawSlot *slot, EasyChatDrawResource *res, HeapID heapId) {
    int i;

    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        slot->icons[i] = EasyChatDrawResource_CreateIcon(res, heapId);
    }
    slot->drawn = FALSE;
    slot->showIcons = TRUE;
}

static void EasyChatDrawSlot_Delete(EasyChatDrawSlot *slot) {
    int i;

    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        CellActor_Delete(slot->icons[i]);
    }
}

// Returns whether the text is still printing
static BOOL EasyChatDrawSlot_Main(EasyChatDrawSlot *slot, PrintQueue *queue, BOOL followScroll) {
    int i;
    BOOL printing;

    if (slot->printing && !PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(slot->window))) {
        BmpWindow_FlushChar(slot->window);
        slot->printing = FALSE;
    }
    printing = slot->printing ? TRUE : FALSE;
    if (!printing && slot->visible) {
        for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
            if (slot->isIcon[i] && slot->showIcons) {
                CellActor_SetVisible(slot->icons[i], TRUE);
            } else {
                CellActor_SetVisible(slot->icons[i], FALSE);
            }
        }
    }
    if (followScroll) {
        u32 bg = BmpWindow_GetBGIndex(slot->window);
        CellActorPosition move = { 0, 0 };
        CellActorPosition pos;
        int scrollX = GFL_BGSystemGetBGOffsetX2(bg);
        int scrollY = GFL_BGSystemGetBGOffsetY2(bg);

        if (scrollX != slot->scrollX) {
            move.x = slot->scrollX - scrollX;
            slot->scrollX = scrollX;
        }
        if (scrollY != slot->scrollY) {
            move.y = slot->scrollY - scrollY;
            slot->scrollY = scrollY;
        }
        if (move.x != 0 || move.y != 0) {
            for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
                CellActor_GetPosition(slot->icons[i], &pos);
                pos.x += move.x;
                pos.y += move.y;
                CellActor_SetPosition(slot->icons[i], &pos);
            }
        }
    }
    return printing;
}

static void EasyChatDrawSlot_Print(EasyChatDrawSlot *slot, PrintQueue *queue, Font *font, BmpWindow *window,
                                   const EasyChatData *sentence, const EasyChatDrawPosition *offset, u16 color,
                                   u8 backColor, HeapID heapId) {
    int wordCount;
    int i;
    StringBuf *format;
    StringBuf *str;
    BOOL isEmpty[EASY_CHAT_SENTENCE_WORD_MAX] = { FALSE, FALSE };
    EasyChatData data;

    // Draws a valid copy of the sentence, leaving the caller's as it is
    EasyChatData_Copy(&data, sentence);
    sentence = &data;
    EasyChatData_Validate(&data, TRUE, heapId);
    slot->window = window;
    slot->printing = FALSE;
    format = EasyChatData_GetSentenceString(sentence, heapId);
    wordCount = (u8)GFL_StringCommandGetWordSetCommandCount(format);
    for (i = 0; i < wordCount; i++) {
        if (EasyChatData_IsWordNumber(sentence, i)) {
            slot->isIcon[i] = TRUE;
        } else if (EasyChatData_GetWordIndex(sentence, i) == EASY_CHAT_WORD_NULL) {
            isEmpty[i] = TRUE;
        }
    }
    str = EasyChatData_ToStringWithWords(sentence, heapId, wordCount);
    GFL_BitmapFill(BmpWindow_GetBitmap(slot->window), backColor);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(slot->window), offset->x, offset->y, str, font, color);
    slot->printing = TRUE;
    GFL_StringBufFree(str);
    for (i = 0; i < wordCount; i++) {
        if (slot->isIcon[i] == TRUE) {
            u8 width = GFL_StringCommandGetStringWidthUntilWordSetIndex(format, i, font, 0);
            u8 lines = GFL_StringCommandCountLinesUntilWordSetIndex(format, i);

            EasyChatDraw_SetIcon(slot->icons[i], window, width, lines, EasyChatData_GetWordIndex(sentence, i), offset);
        } else if (isEmpty[i] == TRUE) {
            u8 width = GFL_StringCommandGetStringWidthUntilWordSetIndex(format, i, font, 0);
            u8 lines = GFL_StringCommandCountLinesUntilWordSetIndex(format, i);

            GFL_BitmapFillArea(BmpWindow_GetBitmap(window), width, lines * EASY_CHAT_DRAW_LINE_HEIGHT,
                               EASY_CHAT_DRAW_EMPTY_WORD_WIDTH, EASY_CHAT_DRAW_LINE_HEIGHT, backColor);
        }
    }
    GFL_StringBufFree(format);
    BmpWindow_FlushMap(slot->window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(slot->window));
    slot->drawn = TRUE;
    slot->visible = TRUE;
}

static void EasyChatDrawSlot_Clear(EasyChatDrawSlot *slot, BOOL clearScreen) {
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(slot->window), 0);
    if (clearScreen) {
        BmpWindow_FlushChar(slot->window);
        BmpWindow_ClearScreenNow(slot->window);
    }
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        CellActor_SetVisible(slot->icons[i], FALSE);
        slot->isIcon[i] = FALSE;
    }
    slot->drawn = FALSE;
    slot->scrollX = 0;
    slot->scrollY = 0;
    slot->visible = FALSE;
}

static void EasyChatDrawSlot_SetVisible(EasyChatDrawSlot *slot, BOOL visible) {
    int i;

    slot->visible = visible;
    if (visible) {
        BmpWindow_FlushMap(slot->window);
    } else {
        BmpWindow_ClearScreen(slot->window);
    }
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(slot->window));
    for (i = 0; i < EASY_CHAT_SENTENCE_WORD_MAX; i++) {
        if (slot->isIcon[i]) {
            CellActor_SetVisible(slot->icons[i], visible);
        }
    }
}

// The surface of the default renderer that a BG's screen is
static u32 EasyChatDraw_GetSurface(u32 bg) {
    return bg >= BGSYS_BG_SUB ? CELL_ACTOR_SURFACE_SUB : CELL_ACTOR_SURFACE_MAIN;
}
