// The ROM names this file union_subdisp.c.
#include "types.h"
#include "communication/union/union_comm.h"
#include "communication/union/union_main.h"
#include "communication/union/union_oneself.h"
#include "communication/union/union_sub_display.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_wm_icon.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/game/game_system.h"
#include "system/net/net_game_comm.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "text/system/union_room_sub_screen.h"

// The Union Room's touch screen, named after the ROM's "union_subdisp.c". Five icons at the bottom pick what the
// player wants to do, and the three lines above show the Union Room's chat of what the players around say, newest
// at the bottom, which a bar at the right scrolls. The names are ours

// The sub engine's BGs: the frame, the chat lines and the lines' background
#define BG_FRAME 5
#define BG_LINES 6
#define BG_TEXT 7

#define LINE_COUNT 3
#define ICON_COUNT 5
// The scroll bar's knob is the sixth actor
#define ACTOR_KNOB ICON_COUNT
#define ACTOR_COUNT 6

// What the lines show: a sentence drawn by PMSDraw, or a message printed in the window
enum {
    CONTENT_SENTENCE,
    CONTENT_MESSAGE,
};

// A line's palette bank: each gender's colours, the ordinary one and the lit one of a touched line
enum {
    LINE_PALETTE_MALE,
    LINE_PALETTE_MALE_LIT,
    LINE_PALETTE_FEMALE,
    LINE_PALETTE_FEMALE_LIT,
};

// A line is 7 tiles high, 56 pixels
#define LINE_TILES 7
#define LINE_HEIGHT 56
// The words of a line, which the line's background is a row of the screen of BG 6 for
#define SCREEN_ROW_SIZE 0x1c0
#define SCREEN_ROW_WORDS 0xe0

// The scroll bar's track: where the knob moves, and its width
#define KNOB_X 0xf4
#define TRACK_TOP 0x1c
#define TRACK_BOTTOM 0x9c
#define TRACK_LEFT 0xe9

// How many frames a touched line stays lit
#define FLASH_FRAMES 90

// The lines that the chat keeps, and how far the knob can go
#define CHAT_VISIBLE_MAX 0x1d

#define PRINT_COLOR_LINE 0x440

// A line that was touched, lit until the timer runs out
typedef struct {
    u16 timer;
    u8 line;
} UnionSubDisplayFlash;

struct UnionSubDisplay {
    GameSystem *gsys;
    u32 frameChars;
    u32 iconChars;
    u32 iconPalette;
    u32 iconCellAnims;
    CellActorUnit *unit;
    CellActor *actors[ACTOR_COUNT];
    // The icon that is selected, and whether the knob is held
    u8 selected;
    u8 holdingKnob;
    u16 unk32; // 0x32 never accessed
    UnionSubDisplayFlash flash[LINE_COUNT];
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    BmpWindow *windows[LINE_COUNT];
    u32 content[LINE_COUNT];
    PrintWindow print[LINE_COUNT];
    EasyChatDraw *easyChatDraw;
};

static void UnionSubDisplay_InitUnit(UnionSubDisplay *work);
static void UnionSubDisplay_FreeUnit(UnionSubDisplay *work);
static void UnionSubDisplay_InitBG(UnionSubDisplay *work, ArcTool *arc);
static void UnionSubDisplay_ExitBG(UnionSubDisplay *work);
static void UnionSubDisplay_InitFrame(UnionSubDisplay *work);
static void UnionSubDisplay_FreeFrame(UnionSubDisplay *work);
static void UnionSubDisplay_InitWindows(UnionSubDisplay *work);
static void UnionSubDisplay_FreeWindows(UnionSubDisplay *work);
static void UnionSubDisplay_InitIconResources(UnionSubDisplay *work, ArcTool *arc);
static void UnionSubDisplay_FreeIconResources(UnionSubDisplay *work);
static void UnionSubDisplay_InitIcons(UnionSubDisplay *work, ArcTool *arc);
static void UnionSubDisplay_FreeIcons(UnionSubDisplay *work);
static BOOL UnionSubDisplay_UpdateIcons(UnionSubDisplay *work, UnionSystem *sys);
static void UnionSubDisplay_SelectIcon(UnionSubDisplay *work, u32 icon);
static void UnionSubDisplay_UpdateChat(UnionSubDisplay *work, UnionVisitorList *list);
static void UnionSubDisplay_DrawLine(UnionSubDisplay *work, UnionVisitor *chat, u8 line);
static void UnionSubDisplay_DrawAllLines(UnionSubDisplay *work, UnionVisitorList *list);
static void UnionSubDisplay_MoveLine(UnionSubDisplay *work, u8 from, u8 to, UnionVisitorList *list, int index);
static void UnionSubDisplay_ScrollLines(UnionSubDisplay *work, UnionVisitorList *list, int offset);
static BOOL UnionSubDisplay_UpdateKnobTouch(UnionSubDisplay *work);
static void UnionSubDisplay_UpdateKnob(UnionSystem *sys, UnionSubDisplay *work);
static void UnionSubDisplay_DragKnob(UnionSubDisplay *work, UnionVisitorList *list);
static void UnionSubDisplay_PlaceKnob(UnionSubDisplay *work, UnionVisitorList *list);
static int UnionSubDisplay_GetScrollRange(UnionVisitorList *list);
static u32 UnionSubDisplay_GetScrollStep(UnionVisitorList *list, u32 range);
static BOOL UnionSubDisplay_UpdateTrackTouch(UnionSubDisplay *work);
static BOOL UnionSubDisplay_UpdateLineTouch(UnionSystem *sys, UnionSubDisplay *work, UnionVisitorList *list);
static UnionSubDisplayFlash *UnionSubDisplay_FindFlash(UnionSubDisplay *work, UnionVisitorList *list, int line);
static BOOL UnionSubDisplay_StartFlash(UnionSubDisplay *work, UnionVisitorList *list, int line);
static void UnionSubDisplay_UpdateFlash(UnionSubDisplay *work, UnionVisitorList *list);
static void UnionSubDisplay_CancelOtherFlashes(UnionSubDisplay *work, UnionVisitorList *list, int line);
static BOOL UnionSubDisplay_SetLinePalette(UnionSubDisplay *work, int line, BOOL touched);
static void UnionSubDisplay_UpdateKeyScroll(UnionSubDisplay *work, UnionSystem *sys);

// What each icon picks. The first picks nothing: it asks for the greeting instead
static const u8 sIconStates[ICON_COUNT] = { UNION_WANT_NONE, UNION_WANT_BATTLE, UNION_WANT_TRADE, UNION_WANT_DRAW,
                                            UNION_WANT_SPIN_TRADE };

// The frame, the lines' background and the chat lines. One array: three objects would share a section with
// sIconStates, ahead of the icons' and the messages' local initializers
static const BGSetup sBGSetups[] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x6800), GX_BG_CHARBASE(0x00000), 0x6800,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7000), GX_BG_CHARBASE(0x00000), 0x6800,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x7800), GX_BG_CHARBASE(0x00000), 0x6800,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
};

// Shows the selected icon as selected. The loop's test is a 0/1 value, as in UnionSubDisplay_SelectIcon: the original
// enters both loops with a jump to their test, which a plain comparison doesn't give
static inline void UnionSubDisplay_ShowSelected(const UnionSubDisplay *work) {
    u32 i;

    if (work->selected == UNION_WANT_NONE) {
        return;
    }
    for (i = 0; i < ICON_COUNT ? TRUE : FALSE; i++) {
        if (sIconStates[i] == work->selected) {
            CellActor_SetPalette(work->actors[i], 1, 1);
            return;
        }
    }
}

UnionSubDisplay *UnionSubDisplay_Create(GameSystem *gsys) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(gsys);
    UnionSystem *sys;
    ArcTool *arc;
    UnionSubDisplay *work = GFL_HeapAllocate(HEAPID_FIELD_MAP, sizeof(UnionSubDisplay), TRUE, "union_subdisp.c", 271);

    work->gsys = gsys;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_UNION_SUBDISP, HEAPID_FIELD_MAP);
    UnionSubDisplay_InitUnit(work);
    UnionSubDisplay_InitBG(work, arc);
    UnionSubDisplay_InitWindows(work);
    UnionSubDisplay_InitIconResources(work, arc);
    UnionSubDisplay_InitIcons(work, arc);
    UnionSubDisplay_InitFrame(work);
    GFL_ArcToolFree(arc);
    work->easyChatDraw =
        EasyChatDraw_Create(work->unit, CELL_ACTOR_VRAM_SUB, work->queue, work->font, 9, LINE_COUNT, HEAPID_FIELD_MAP);
    EasyChatDraw_SetBackColor(work->easyChatDraw, 0);
    sys = GameCommSystem_GetWork(comm);
    if (sys != NULL) {
        work->selected = UnionMain_GetWantedKind(sys);
        UnionSubDisplay_DrawAllLines(work, &sys->visitorList);
        UnionSubDisplay_ShowSelected(work);
    }
    GFL_NetSetIconScreen(FALSE, HEAPID_FIELD_MAP);
    WmIcon_Show();
    G2S_SetWndOBJInsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                                 GX_WND_PLANEMASK_OBJ,
                             FALSE);
    G2S_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                               GX_WND_PLANEMASK_OBJ,
                           TRUE);
    GXS_SetVisibleWnd(GX_WNDMASK_OW);
    return work;
}

void UnionSubDisplay_Free(UnionSubDisplay *work) {
    UnionSystem *sys = GameCommSystem_GetWork(GSYS_GetGameCommSystem(work->gsys));

    if (sys != NULL) {
        sys->greetingRequested = FALSE;
    }
    EasyChatDraw_Delete(work->easyChatDraw);
    UnionSubDisplay_FreeFrame(work);
    UnionSubDisplay_FreeIcons(work);
    UnionSubDisplay_FreeIconResources(work);
    UnionSubDisplay_FreeWindows(work);
    UnionSubDisplay_ExitBG(work);
    UnionSubDisplay_FreeUnit(work);
    GFL_HeapFree(work);
    G2S_BlendNone();
    WmIcon_Hide();
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

// PrintWindow_Flush that tells whether the window has nothing left to send. The result is a u32 and not a BOOL: as
// a BOOL the compiler folds it into the caller's test, and the original keeps it as a value
static inline u32 UnionSubDisplay_FlushPrint(PrintWindow *print, PrintQueue *queue) {
    if (print->flushPending != 0) {
        if (PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(print->window)) == 0) {
            BmpWindow_FlushChar(print->window);
            print->flushPending = 0;
        }
    }
    if (print->flushPending == 0) {
        return TRUE;
    }
    return FALSE;
}

void UnionSubDisplay_Update(UnionSubDisplay *work, BOOL active) {
    int i;

    GameCommSystem_GetWork(GSYS_GetGameCommSystem(work->gsys));
    WmIcon_Show();
    if (active == TRUE) {
        G2S_BlendNone();
    } else {
        G2x_SetBlendBrightness_(REG_DB_BLDCNT_ADDR, 0x3f, -8);
    }
    PrintQueue_Main(work->queue);
    EasyChatDraw_Main(work->easyChatDraw);
    for (i = 0; i < LINE_COUNT; i++) {
        if (work->content[i] == CONTENT_MESSAGE) {
            UnionSubDisplay_FlushPrint(&work->print[i], work->queue);
        }
    }
}

void UnionSubDisplay_UpdateAltFrame(UnionSubDisplay *work, BOOL active) {
    GameCommSystem *comm = GSYS_GetGameCommSystem(work->gsys);
    UnionSystem *sys = GameCommSystem_GetWork(comm);

    if (sys != NULL) {
        UnionSelf *self = &sys->situ;

        if (self->changed == 1) {
            UnionChat_AppendLine(sys, NULL, self->look, self->state);
            self->changed = 0;
        }
        UnionSubDisplay_UpdateChat(work, &sys->visitorList);
        if (sys->visitorList.count >= 3) {
            CellActor_SetVisible(work->actors[ACTOR_KNOB], TRUE);
        }
    }
    if (active == 1) {
        BOOL touched = UnionSubDisplay_UpdateIcons(work, sys);

        if (sys != NULL && touched == 1) {
            switch (work->selected) {
            case UNION_WANT_BATTLE:
                UnionComm_SetState(sys, UNION_CHAT_KIND_BATTLE);
                break;
            case UNION_WANT_TRADE:
                UnionComm_SetState(sys, UNION_CHAT_KIND_TRADE);
                break;
            case UNION_WANT_DRAW:
                UnionComm_SetState(sys, UNION_CHAT_KIND_DRAW);
                break;
            case UNION_WANT_SPIN_TRADE:
                UnionComm_SetState(sys, UNION_CHAT_KIND_SPIN_TRADE);
                break;
            }
        }
        work->holdingKnob = UnionSubDisplay_UpdateKnobTouch(work);
        if (work->holdingKnob == 0) {
            work->holdingKnob = UnionSubDisplay_UpdateTrackTouch(work);
        }
        if (work->holdingKnob == 0 && sys != NULL) {
            UnionSubDisplay_UpdateKeyScroll(work, sys);
        }
    }
    if (sys != NULL) {
        UnionSubDisplay_UpdateKnob(sys, work);
        if (active == 1) {
            UnionSubDisplay_UpdateLineTouch(sys, work, &sys->visitorList);
        }
        UnionSubDisplay_UpdateFlash(work, &sys->visitorList);
    }
    if (GameCommSystem_BootCheck(comm) == GAME_COMM_NO_UNION && sys != NULL) {
        UnionMain_SetWantedKind(sys, work->selected);
    }
}

static void UnionSubDisplay_InitUnit(UnionSubDisplay *work) {
    work->unit = CellActorUnit_Create(12, 5, HEAPID_FIELD_MAP);
    work->queue = PrintQueue_CreateDefault(HEAPID_FIELD_MAP);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_FIELD_MAP);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_UNION_ROOM_SUB_SCREEN, HEAPID_FIELD_MAP);
}

static void UnionSubDisplay_FreeUnit(UnionSubDisplay *work) {
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    PrintQueue_Clear(work->queue);
    PrintQueue_Free(work->queue);
    CellActorUnit_Delete(work->unit);
}

static void UnionSubDisplay_InitBG(UnionSubDisplay *work, ArcTool *arc) {
    NNSG2dScreenData *screen;
    void *screenBuffer;
    void *lines;
    int i = 0;

    GFL_BGSystemCreateBG(BG_FRAME, &sBGSetups[0], BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_LINES, &sBGSetups[1], BGMODE_TEXT);
    GFL_BGSystemCreateBG(BG_TEXT, &sBGSetups[2], BGMODE_TEXT);
    MIi_CpuClear32(0, (void *)HW_DB_BG_VRAM, 0x20000);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    G2S_BlendNone();
    GFL_BGSystemLoadArcNCGRStatic(arc, 0xf, BG_TEXT, 0, 0, FALSE, HEAPID_FIELD_MAP);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 0x11, BG_TEXT, 0, 0x800, FALSE, HEAPID_FIELD_MAP);
    lines = GFL_BGSystemIsScriptHeapExists(BG_LINES);
    screenBuffer = GFL_G2DIOReadNSCRArc(arc, 0x12, FALSE, &screen, HEAPID_FIELD_MAP);
    MI_CpuCopy8(screen->rawData, lines, SCREEN_ROW_SIZE);
    GFL_HeapFree(screenBuffer);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0x10, PALTYPE_SUB_BG, 0, 0xa0, HEAPID_FIELD_MAP);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 15 * 32, 0x20, HEAPID_FIELD_MAP);
    GFL_BGSystemSetBGEnabled(4, FALSE);
    GFL_BGSystemSetBGEnabled(BG_TEXT, TRUE);
    GFL_BGSystemSetBGEnabled(BG_LINES, TRUE);
    GFL_BGSystemSetBGEnabled(BG_FRAME, TRUE);
}

static void UnionSubDisplay_ExitBG(UnionSubDisplay *work) {
    GFL_BGSystemSetBGEnabled(BG_FRAME, FALSE);
    GFL_BGSystemSetBGEnabled(BG_LINES, FALSE);
    GFL_BGSystemSetBGEnabled(BG_TEXT, FALSE);
    GFL_BGSystemReleaseBG(BG_FRAME);
    GFL_BGSystemReleaseBG(BG_LINES);
    GFL_BGSystemReleaseBG(BG_TEXT);
}

// Loads the frame around the chat to BG 5
static void UnionSubDisplay_InitFrame(UnionSubDisplay *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_APP_MENU_COMMON, HEAPID_FIELD_MAP);
    NNSG2dScreenData *screen;
    u16 *screenBuffer;
    void *buffer;
    u32 chars;
    int i;

    chars = GFL_BGSystemAllocChar(BG_FRAME, 0x80, TRUE);
    work->frameChars = chars;
    GFL_BGSystemLoadArcNCGRStatic(arc, 0x1c, BG_FRAME, chars, 0x80, FALSE, HEAPID_FIELD_MAP);
    screenBuffer = GFL_BGSystemIsScriptHeapExists(BG_FRAME);
    buffer = GFL_G2DIOReadNSCRArc(arc, 0x1d, FALSE, &screen, HEAPID_FIELD_MAP);
    MI_CpuCopy8((u8 *)screen->rawData + 0x15 * 0x40, (u8 *)screenBuffer + 0x15 * 0x40, 0xc0);
    GFL_HeapFree(buffer);
    for (i = 0; i < 0x60; i++) {
        screenBuffer[0x2a0 + i] = (screenBuffer[0x2a0 + i] & 0xfff) + chars + 0xd000;
    }
    GFL_G2DIOLoadArcNCLRDefault(arc, 0x1b, PALTYPE_SUB_BG, 0x1a0, 0x20, HEAPID_FIELD_MAP);
    GFL_ArcToolFree(arc);
}

static void UnionSubDisplay_FreeFrame(UnionSubDisplay *work) {
    GFL_BGSystemFreeCharMemory(BG_FRAME, work->frameChars, 0x80);
}

static void UnionSubDisplay_InitWindows(UnionSubDisplay *work) {
    int i;

    for (i = 0; i < LINE_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(BG_FRAME, 1, (i * LINE_HEIGHT) / 8, 29, LINE_TILES, 15, TRUE);
        PrintWindow_Init(&work->print[i], work->windows[i]);
    }
}

static void UnionSubDisplay_FreeWindows(UnionSubDisplay *work) {
    int i;

    for (i = 0; i < LINE_COUNT; i++) {
        BmpWindow_Free(work->windows[i]);
    }
}

static void UnionSubDisplay_InitIconResources(UnionSubDisplay *work, ArcTool *arc) {
    work->iconPalette = CellActorSystem_LoadPlttRange(arc, 0x13, 1, 0, 0, 3, HEAPID_FIELD_MAP);
    work->iconChars = CellActorSystem_LoadChars(arc, 0xe, FALSE, TRUE, HEAPID_FIELD_MAP);
    work->iconCellAnims = CellActorSystem_LoadCellAnims(arc, 0xc, 0xd, HEAPID_FIELD_MAP);
}

static void UnionSubDisplay_FreeIconResources(UnionSubDisplay *work) {
    CellActorSystem_FreePltt(work->iconPalette);
    CellActorSystem_FreeChars(work->iconChars);
    CellActorSystem_FreeCellAnims(work->iconCellAnims);
}

static void UnionSubDisplay_InitIcons(UnionSubDisplay *work, ArcTool *arc) {
    CellActorSetup setup = { 0, 180, 0, 10, 0 };
    int i;

    for (i = 0; i <= ICON_COUNT - 1; i++) {
        setup.x = 0x30 * i + 0x20;
        setup.sequence = i;
        work->actors[i] = CellActor_Create(work->unit, work->iconChars, work->iconPalette, work->iconCellAnims, &setup,
                                           1, HEAPID_FIELD_MAP);
    }
    setup.sequence = 5;
    setup.x = KNOB_X;
    setup.y = TRACK_BOTTOM;
    work->actors[ACTOR_KNOB] = CellActor_Create(work->unit, work->iconChars, work->iconPalette, work->iconCellAnims,
                                                &setup, 1, HEAPID_FIELD_MAP);
    CellActor_SetVisible(work->actors[ACTOR_KNOB], FALSE);
}

static void UnionSubDisplay_FreeIcons(UnionSubDisplay *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
}

// Whether an icon that picks what to do was touched. The first one asks overlay 34 for the greeting instead
static BOOL UnionSubDisplay_UpdateIcons(UnionSubDisplay *work, UnionSystem *sys) {
    u32 x;
    u32 y;
    int i;

    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return FALSE;
    }
    for (i = 0; i <= ICON_COUNT - 1; i++) {
        CellActorPosition pos;
        s16 top;
        s16 bottom;
        s16 right;
        s16 left;

        CellActor_GetSurfacePosition(work->actors[i], &pos, 1);
        top = pos.y - 10;
        bottom = pos.y + 10;
        right = pos.x + 10;
        left = pos.x - 10;
        if (left < x && right > x && top < y && bottom > y) {
            if (i == 0 && sys != NULL) {
                sys->greetingRequested = TRUE;
                return FALSE;
            }
            UnionSubDisplay_SelectIcon(work, i);
            GFL_SoundSEPlay(SEQ_SE_SELECT4);
            return TRUE;
        }
    }
    return FALSE;
}

static void UnionSubDisplay_SelectIcon(UnionSubDisplay *work, u32 icon) {
    u8 state = sIconStates[icon];
    int i;

    if (state == work->selected) {
        work->selected = UNION_WANT_NONE;
    } else {
        work->selected = state;
    }
    for (i = 0; i <= ICON_COUNT - 1 ? TRUE : FALSE; i++) {
        if (i == icon && work->selected != UNION_WANT_NONE) {
            CellActor_SetPalette(work->actors[i], 1, 1);
        } else {
            CellActor_SetPalette(work->actors[i], 0, 1);
        }
    }
}

static void UnionSubDisplay_UpdateChat(UnionSubDisplay *work, UnionVisitorList *list) {
    BOOL redrawn = FALSE;
    int i;

    if (list->drawnEnd == list->viewEnd) {
        return;
    }
    if (!EasyChatDraw_IsPrintEnd(work->easyChatDraw)) {
        return;
    }
    for (i = 0; i < LINE_COUNT; i++) {
        if (work->content[i] == CONTENT_MESSAGE) {
            if (!UnionSubDisplay_FlushPrint(&work->print[i], work->queue)) {
                return;
            }
        }
    }
    if (list->count < 3) {
        int index;

        for (index = list->drawnEnd; index <= list->viewEnd; index++) {
            if (index > -1) {
                UnionVisitor *chat = UnionChat_GetLine(list, index);

                GFL_ASSERT(chat != NULL);
                UnionSubDisplay_DrawLine(work, chat, index);
            }
        }
    } else {
        int delta = list->viewEnd - list->drawnEnd;
        int size = delta < 0 ? -delta : delta;

        if (size >= 3 || list->drawnEnd < 2) {
            UnionSubDisplay_DrawAllLines(work, list);
        } else {
            UnionSubDisplay_ScrollLines(work, list, delta);
        }
        redrawn = TRUE;
    }
    if (redrawn == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    list->drawnEnd = list->viewEnd;
}

static void UnionSubDisplay_DrawLine(UnionSubDisplay *work, UnionVisitor *chat, u8 line) {
    u16 *screen = GFL_BGSystemIsScriptHeapExists(BG_LINES);
    u16 *row = screen + SCREEN_ROW_WORDS * line;
    int palette = chat->gender == GENDER_MALE ? LINE_PALETTE_MALE : LINE_PALETTE_FEMALE;
    BmpWindow **window;
    StringBuf *stringBuffer;
    StringBuf *name;

    MI_CpuCopy8(screen, row, SCREEN_ROW_SIZE);
    GFL_BGSystemSetScriptPaletteNumber(BG_LINES, 0, LINE_TILES * line, 32, LINE_TILES, palette);
    GFL_BGSystemQueueScriptLoad(BG_LINES);
    {
        EasyChatDrawPosition pos = { 0, 20 };
        u32 *content = work->content;

        if (content[line] == CONTENT_SENTENCE) {
            if (EasyChatDraw_IsDrawn(work->easyChatDraw, line) == TRUE) {
                EasyChatDraw_Clear(work->easyChatDraw, line, TRUE);
            }
        } else if (content[line] == CONTENT_MESSAGE) {
            BmpWindow **windows = work->windows;

            GFL_BitmapFill(BmpWindow_GetBitmap(windows[line]), 0);
            BmpWindow_FlushChar(windows[line]);
        }
        if (chat->kind == UNION_CHAT_KIND_SENTENCE) {
            window = &work->windows[line];
            EasyChatDraw_PrintEx(work->easyChatDraw, work->windows[line], &chat->sentence, line, &pos);
            content[line] = CONTENT_SENTENCE;
        } else {
            BmpWindow **windows;

            switch (chat->kind) {
            case UNION_CHAT_KIND_ENTERED:
                stringBuffer =
                    GFL_MessageDataLoadStringBufferNew(work->messageData, UnionRoomSubScreen_Text_IveEnteredUnionRoom);
                break;
            case UNION_CHAT_KIND_BATTLE:
                stringBuffer =
                    GFL_MessageDataLoadStringBufferNew(work->messageData, UnionRoomSubScreen_Text_TouchBattleIconIf);
                break;
            case UNION_CHAT_KIND_TRADE:
                stringBuffer =
                    GFL_MessageDataLoadStringBufferNew(work->messageData, UnionRoomSubScreen_Text_TouchTradeIconIf);
                break;
            case UNION_CHAT_KIND_DRAW:
                stringBuffer =
                    GFL_MessageDataLoadStringBufferNew(work->messageData, UnionRoomSubScreen_Text_TouchDrawIconIf);
                break;
            case UNION_CHAT_KIND_SPIN_TRADE:
                stringBuffer =
                    GFL_MessageDataLoadStringBufferNew(work->messageData, UnionRoomSubScreen_Text_TouchSpinTradeIcon);
                break;
            default:
                return;
            }
            windows = work->windows;
            window = &windows[line];
            BmpWindow_FlushMap(windows[line]);
            GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(windows[line]));
            PrintWindow_Print(&work->print[line], work->queue, 0, pos.y, stringBuffer, work->font, PRINT_COLOR_LINE);
            GFL_StringBufFree(stringBuffer);
            content[line] = CONTENT_MESSAGE;
        }
    }
    name = GFL_StringBufCreate(8, HEAPID_FIELD_MAP);
    GFL_StringBufLoadString(name, chat->name);
    PrintQueue_PrintColor(work->queue, BmpWindow_GetBitmap(*window), 0, 0, name, work->font, PRINT_COLOR_LINE);
    GFL_StringBufFree(name);
    if (chat->subKind != UNION_CHAT_RELATION_NONE) {
        u32 message = UnionRoomSubScreen_Text_Friend;

        if (chat->subKind != UNION_CHAT_RELATION_FRIEND) {
            message = UnionRoomSubScreen_Text_Player;
        }
        stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, message);
        PrintQueue_PrintColor(work->queue, BmpWindow_GetBitmap(*window), 0x74, 0, stringBuffer, work->font,
                              PRINT_COLOR_LINE);
        GFL_StringBufFree(stringBuffer);
    }
}

// Draws the three newest lines, the newest at the bottom
static void UnionSubDisplay_DrawAllLines(UnionSubDisplay *work, UnionVisitorList *list) {
    int view_number;
    int write_pos;
    int oldest;
    UnionVisitor *chat;

    oldest = list->viewEnd - 3;
    if (oldest < 0) {
        oldest = -1;
    }
    write_pos = list->viewEnd - oldest - 1;
    for (view_number = list->viewEnd; view_number > oldest; view_number--) {
        chat = UnionChat_GetLine(list, view_number);
        GFL_ASSERT(chat != NULL);
        GFL_ASSERT(write_pos > -1);
        UnionSubDisplay_DrawLine(work, chat, write_pos);
        write_pos--;
    }
}

// Moves a line to another place of the screen, with what it shows
static void UnionSubDisplay_MoveLine(UnionSubDisplay *work, u8 from, u8 to, UnionVisitorList *list, int index) {
    u16 *src = GFL_BGSystemIsScriptHeapExists(BG_LINES);
    u16 *dst = src;

    dst += SCREEN_ROW_WORDS * to;
    src += SCREEN_ROW_WORDS * from;
    MI_CpuCopy8(src, dst, SCREEN_ROW_SIZE);
    GFL_BGSystemQueueScriptLoad(BG_LINES);
    if (work->content[from] == CONTENT_SENTENCE && work->content[to] == CONTENT_SENTENCE) {
        EasyChatDraw_Copy(work->easyChatDraw, from, to);
        return;
    }
    if (work->content[from] == CONTENT_MESSAGE && work->content[to] == CONTENT_MESSAGE) {
        GFL_BitmapCopy(BmpWindow_GetBitmap(work->windows[from]), BmpWindow_GetBitmap(work->windows[to]));
        BmpWindow_FlushChar(work->windows[to]);
        return;
    }
    UnionSubDisplay_DrawLine(work, UnionChat_GetLine(list, index - 2 + from), to);
}

// Scrolls the lines by delta lines, drawing the ones that come in
static void UnionSubDisplay_ScrollLines(UnionSubDisplay *work, UnionVisitorList *list, int offset) {
    s32 from;
    int write_pos;
    UnionVisitor *chat;

    if (offset > 0) {
        from = offset;
        write_pos = 0;
        for (; from < LINE_COUNT; from++) {
            UnionSubDisplay_MoveLine(work, from, write_pos, list, list->viewEnd - offset);
            write_pos++;
        }
        for (write_pos = LINE_COUNT - offset; write_pos < LINE_COUNT; write_pos++) {
            chat = UnionChat_GetLine(list, list->viewEnd - 2 + write_pos);
            GFL_ASSERT(chat != NULL);
            UnionSubDisplay_DrawLine(work, chat, write_pos);
        }
    } else {
        write_pos = 2;
        for (from = offset + 2; from > -1; from--) {
            UnionSubDisplay_MoveLine(work, from, write_pos, list, list->viewEnd - offset);
            write_pos--;
        }
        for (write_pos = -1 - offset; write_pos > -1; write_pos--) {
            chat = UnionChat_GetLine(list, list->viewEnd - 2 + write_pos);
            GFL_ASSERT_MESSAGE(chat != NULL, "view_no=%d, write_pos=%d, offset=%d\n", list->viewEnd, write_pos, offset);
            UnionSubDisplay_DrawLine(work, chat, write_pos);
        }
    }
}

// Whether the knob is being held: when it is touched, and while the touch lasts
static BOOL UnionSubDisplay_UpdateKnobTouch(UnionSubDisplay *work) {
    CellActorPosition pos;
    u32 x;
    u32 y;
    BOOL held = TRUE;

    if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
        return FALSE;
    }
    CellActor_GetSurfacePosition(work->actors[ACTOR_KNOB], &pos, 1);
    if (work->holdingKnob == 0) {
        if (!GFL_HIDIsTouchPressed()) {
            return FALSE;
        }
        if (pos.x - 11 <= x && pos.x + 11 >= x && pos.y - 11 <= y && pos.y + 11 >= y) {
            return held;
        }
    } else {
        if (y < TRACK_TOP) {
            y = TRACK_TOP;
        } else if (y > TRACK_BOTTOM) {
            y = TRACK_BOTTOM;
        }
        pos.y = y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_KNOB], &pos, 1);
        return TRUE;
    }
    return FALSE;
}

static void UnionSubDisplay_UpdateKnob(UnionSystem *sys, UnionSubDisplay *work) {
    if (work->holdingKnob == 1) {
        UnionSubDisplay_DragKnob(work, &sys->visitorList);
    } else {
        UnionSubDisplay_PlaceKnob(work, &sys->visitorList);
    }
}

// Scrolls the lines to where the knob is
static void UnionSubDisplay_DragKnob(UnionSubDisplay *work, UnionVisitorList *list) {
    CellActorPosition pos;
    int range;
    int offset;
    int step;
    int i;
    int line;

    CellActor_GetSurfacePosition(work->actors[ACTOR_KNOB], &pos, 1);
    offset = (pos.y - TRACK_TOP) << 8;
    range = UnionSubDisplay_GetScrollRange(list);
    step = UnionSubDisplay_GetScrollStep(list, range);
    line = 0;
    offset += step >> 1;
    for (i = 0; i < range; i++) {
        if (offset <= step * (line + 1)) {
            break;
        }
        line++;
    }
    if (line >= range) {
        line = range;
    }
    list->viewEnd = list->count - range + line;
    if (list->viewEnd < 3) {
        if (list->count < 3) {
            list->viewEnd = list->count;
        } else {
            list->viewEnd = 2;
        }
    }
    if (list->viewEnd < 0 || list->viewEnd > list->count) {
        list->viewEnd = list->count;
    }
}

// Puts the knob where the lines are
static void UnionSubDisplay_PlaceKnob(UnionSubDisplay *work, UnionVisitorList *list) {
    CellActorPosition pos;
    int range = UnionSubDisplay_GetScrollRange(list);
    u32 step = UnionSubDisplay_GetScrollStep(list, range);

    if (list->count - list->viewEnd > CHAT_VISIBLE_MAX - 2) {
        list->viewEnd = list->count - (CHAT_VISIBLE_MAX - 2);
    }
    pos.y = TRACK_BOTTOM - (((list->count - list->viewEnd) * step) >> 8);
    pos.x = KNOB_X;
    CellActor_SetSurfacePosition(work->actors[ACTOR_KNOB], &pos, 1);
}

// How many lines the knob moves over
static int UnionSubDisplay_GetScrollRange(UnionVisitorList *list) {
    int count = list->count;

    if (count >= 0x1e) {
        count = CHAT_VISIBLE_MAX;
    }
    count -= 2;
    if (count < 0) {
        count = 0;
    }
    return count;
}

static u32 UnionSubDisplay_GetScrollStep(UnionVisitorList *list, u32 range) {
    return 0x8000 / range;
}

// Whether the track of the knob was touched, which puts the knob there
static BOOL UnionSubDisplay_UpdateTrackTouch(UnionSubDisplay *work) {
    CellActorPosition pos;
    u32 x;
    u32 y;

    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return FALSE;
    }
    if (x >= TRACK_LEFT && x <= 0xff && y >= TRACK_TOP && y <= TRACK_BOTTOM) {
        pos.x = KNOB_X;
        pos.y = y;
        CellActor_SetSurfacePosition(work->actors[ACTOR_KNOB], &pos, 1);
        return TRUE;
    }
    return FALSE;
}

// Whether a line was touched, which lights it and takes the player of it as the one to show the focus on
static BOOL UnionSubDisplay_UpdateLineTouch(UnionSystem *sys, UnionSubDisplay *work, UnionVisitorList *list) {
    u32 x;
    u32 y;
    int line;
    int index;
    UnionVisitor *visitor;

    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return FALSE;
    }
    if (x <= 0xe8) {
        for (line = 0; line < LINE_COUNT; line++) {
            if (y >= line * LINE_HEIGHT && y <= line * LINE_HEIGHT + LINE_HEIGHT) {
                break;
            }
        }
    }
    if (line >= LINE_COUNT || line > list->count) {
        return FALSE;
    }
    if (UnionSubDisplay_SetLinePalette(work, line, TRUE) == 1) {
        index = line;
        if (list->viewEnd >= 3) {
            index = list->viewEnd - 2 + line;
        }
        UnionSubDisplay_StartFlash(work, list, index);
        visitor = UnionChat_GetLine(list, index);
        if (visitor != NULL) {
            MI_CpuCopy8(visitor->mac, sys->situ.mac78, 6);
        }
        UnionSubDisplay_CancelOtherFlashes(work, list, index);
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        return TRUE;
    }
    return FALSE;
}

static UnionSubDisplayFlash *UnionSubDisplay_FindFlash(UnionSubDisplay *work, UnionVisitorList *list, int line) {
    int i;

    for (i = 0; i < LINE_COUNT; i++) {
        if (work->flash[i].timer != 0 && line == work->flash[i].line) {
            return &work->flash[i];
        }
    }
    for (i = 0; i < LINE_COUNT; i++) {
        if (work->flash[i].timer == 0) {
            return &work->flash[i];
        }
    }
    for (i = 0; i < LINE_COUNT; i++) {
        if (work->flash[i].line > list->viewEnd || work->flash[i].line <= list->viewEnd - 3) {
            return &work->flash[i];
        }
    }
    GFL_ASSERT(0);
    return NULL;
}

static BOOL UnionSubDisplay_StartFlash(UnionSubDisplay *work, UnionVisitorList *list, int line) {
    UnionSubDisplayFlash *flash = UnionSubDisplay_FindFlash(work, list, line);

    if (flash == NULL) {
        return FALSE;
    }
    flash->timer = FLASH_FRAMES;
    flash->line = line;
    return TRUE;
}

static void UnionSubDisplay_UpdateFlash(UnionSubDisplay *work, UnionVisitorList *list) {
    int i;

    for (i = 0; i < LINE_COUNT; i++) {
        if (work->flash[i].timer != 0) {
            work->flash[i].timer--;
            if (work->flash[i].timer == 0) {
                int line;

                if (list->viewEnd < 3) {
                    line = work->flash[i].line;
                } else {
                    line = work->flash[i].line + 2 - list->viewEnd;
                }
                if (line >= 0 && line < LINE_COUNT) {
                    UnionSubDisplay_SetLinePalette(work, line, FALSE);
                }
            }
        }
    }
}

static void UnionSubDisplay_CancelOtherFlashes(UnionSubDisplay *work, UnionVisitorList *list, int line) {
    int i;

    for (i = 0; i < LINE_COUNT; i++) {
        if (work->flash[i].timer != 0 && line != work->flash[i].line) {
            work->flash[i].timer = 1;
        }
    }
}

// Lights a line, or puts it back
static BOOL UnionSubDisplay_SetLinePalette(UnionSubDisplay *work, int line, BOOL touched) {
    u16 *screen = GFL_BGSystemIsScriptHeapExists(BG_LINES);
    u16 palette = screen[line * SCREEN_ROW_WORDS] >> 12;

    switch (palette) {
    case LINE_PALETTE_MALE:
    case LINE_PALETTE_MALE_LIT:
        if (touched == FALSE) {
            palette = LINE_PALETTE_MALE;
        } else {
            palette = LINE_PALETTE_MALE_LIT;
        }
        break;
    case LINE_PALETTE_FEMALE:
    case LINE_PALETTE_FEMALE_LIT:
        if (touched == FALSE) {
            palette = LINE_PALETTE_FEMALE;
        } else {
            palette = LINE_PALETTE_FEMALE_LIT;
        }
        break;
    default:
        return FALSE;
    }
    GFL_BGSystemSetScriptPaletteNumber(BG_LINES, 0, LINE_TILES * line, 32, LINE_TILES, palette);
    GFL_BGSystemQueueScriptLoad(BG_LINES);
    return TRUE;
}

// Scrolls the lines by three with the L and R buttons
static void UnionSubDisplay_UpdateKeyScroll(UnionSubDisplay *work, UnionSystem *sys) {
    if (sys != NULL && sys->visitorList.count >= 3) {
        int viewEnd = sys->visitorList.viewEnd;
        s32 count = sys->visitorList.count;
        int oldest = count - CHAT_VISIBLE_MAX;

        if (oldest < 2) {
            oldest = 2;
        }
        if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
            viewEnd -= 3;
            if (viewEnd < oldest) {
                viewEnd = oldest;
            }
        } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
            viewEnd += 3;
            if (viewEnd > count) {
                viewEnd = count;
            }
        }
        sys->visitorList.viewEnd = viewEnd;
    }
}
