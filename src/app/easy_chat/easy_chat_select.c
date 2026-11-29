#include "app/easy_chat/easy_chat_select.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input.h"
#include "app/easy_chat/easy_chat_select_graphic.h"
#include "app/ui/ui_scene.h"
#include "app/ui/ui_touch_bar.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/hw.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/easy_chat/easy_chat_data.h"
#include "system/easy_chat/easy_chat_draw.h"
#include "system/easy_chat/easy_chat_input_param.h"
#include "system/easy_chat/easy_chat_word.h"
#include "system/sound/sound_system.h"
#include "system/system_easy_chat.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_brightness.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "text/system/pms_input.h"

// The phrase select: a list of the saved phrases on plates, from which the trainer card picks its greeting, or opens
// the phrase input to edit one. Named descriptively, after its graphics' "pms_select_graphic.c". The names are ours

// The plates shown at once, and the phrases saved
#define PLATE_COUNT 4
#define SENTENCE_MAX 20

// No phrase under the cursor
#define POSITION_NONE 0xff

// The scroll bar's range of y
#define SCROLL_BAR_TOP 16
#define SCROLL_BAR_BOTTOM 152
#define SCROLL_BAR_RANGE 137

enum {
    SEQUENCE_START,
    SEQUENCE_TOUCHBAR_ON,
    SEQUENCE_FADE_IN,
    SEQUENCE_FADE_IN_WAIT,
    SEQUENCE_SELECT,
    SEQUENCE_FADE_OUT,
    SEQUENCE_FADE_OUT_WAIT,
    SEQUENCE_TOUCHBAR_OFF,
    SEQUENCE_MENU_OPEN,
    SEQUENCE_MENU,
    SEQUENCE_MENU_CLOSE,
    SEQUENCE_INPUT_FADE_OUT,
    SEQUENCE_INPUT_FADE_OUT_WAIT,
    SEQUENCE_INPUT_RELEASE,
    SEQUENCE_INPUT_CALL,
    SEQUENCE_INPUT_RETURN,
    SEQUENCE_END,
};

// The BGs: the plates the phrases are on, whose colors fade back and forth under the cursor, and the title window
typedef struct {
    u32 chars;
    void *screenFile;
    NNSG2dScreenData *screen;
    u16 fadeAngle;
    u16 fadeColors[3];
    u16 colors[4];
    // Set once a phrase is chosen, when the plate blinks
    BOOL decided;
    u8 blinkCount;
    BmpWindow *titleWindow;
    BOOL titleFlushPending;
} EasyChatSelectBG;

typedef struct {
    EasyChatSelectParam *param;
    HeapID heapId;
    CellActor *scrollBar;
    UIObjResource objResource;
    SaveControl *save;
    EasyChatWordSave *wordSave;
    EasyChatSelectBG bg;
    EasyChatSelectGraphic *graphic;
    TouchBar *touchBar;
    Font *font;
    PrintQueue *queue;
    MessageData *messageData;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    BmpWindow *windows[PLATE_COUNT];
    BOOL flushPending[PLATE_COUNT];
    EasyChatDraw *easyChatDraw;
    EasyChatInputParam *inputParam;
    u8 previousPosition;
    u8 pos;
    // The phrase on the first plate
    u8 top;
    u8 sentenceCount;
    // The plates of the list, with the empty one after the phrases when there is room
    u8 lineCount;
    u8 scrollTouch : 1;
    u32 subSequence;
    u32 nextSequence;
    BOOL listActive;
    BOOL touchMode;
    GameProcManager *procManager;
} EasyChatSelectWork;

// A color of a palette that fades from start to end and back
typedef struct {
    u16 palette;
    u16 color;
    GXRgb start;
    GXRgb end;
} EasyChatSelectColorFade;

static BOOL EasyChatSelect_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EasyChatSelect_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EasyChatSelect_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL EasyChatSelect_IsPrintEnd(EasyChatSelectWork *work);
static void EasyChatSelect_SetSequence(u32 *state, EasyChatSelectWork *work, u32 seq);
static void EasyChatSelect_SetupScreen(EasyChatSelectWork *work);
static void EasyChatSelect_ReleaseScreen(EasyChatSelectWork *work);
static void EasyChatSelect_BGLoad(EasyChatSelectBG *bg, HeapID heapId, Font *font, PrintQueue *queue,
                                  MessageData *messageData);
static void EasyChatSelect_BGUnload(EasyChatSelectBG *bg);
static void EasyChatSelect_BGDrawPlate(EasyChatSelectBG *bg, u8 line, u32 palette, BOOL active);
static void EasyChatSelect_FadeColors(u16 *angle, GXRgb *colors, const EasyChatSelectColorFade *fades, u8 count);
static void EasyChatSelect_BGUpdatePlateFade(EasyChatSelectBG *bg);
static void EasyChatSelect_BGResetPlateFade(EasyChatSelectBG *bg);
static void EasyChatSelect_BGDrawPlateEdge(EasyChatSelectBG *bg, u32 palette);
static TouchBar *EasyChatSelect_CreateTouchBar(EasyChatSelectWork *work, CellActorUnit *unit, HeapID heapId);
static void EasyChatSelect_DeleteTouchBar(EasyChatSelectWork *work);
static void EasyChatSelect_UpdateTouchBar(TouchBar *touchBar);
static AppTaskMenu *EasyChatSelect_CreateMenu(AppTaskMenuResource *res, MessageData *messageData, HeapID heapId);
static void EasyChatSelect_DeleteMenu(AppTaskMenu *menu);
static void EasyChatSelect_UpdateMenu(AppTaskMenu *menu);
static void EasyChatSelect_SetupList(EasyChatSelectWork *work);
static void EasyChatSelect_DeleteList(EasyChatSelectWork *work);
static void EasyChatSelect_UpdateList(EasyChatSelectWork *work);
static void EasyChatSelect_DrawList(EasyChatSelectWork *work);
static void EasyChatSelect_RedrawList(EasyChatSelectWork *work);
static void EasyChatSelect_DrawListEx(EasyChatSelectWork *work, BOOL waitPrint);
static void EasyChatSelect_UpdateScrollBar(EasyChatSelectWork *work, BOOL force);
static BOOL EasyChatSelect_CheckScrollBarTouch(EasyChatSelectWork *work);
static void EasyChatSelect_GetScrollPosition(u32 y, u8 lineCount, u16 *top, s16 *barY);
static BOOL EasyChatSelect_ScrollByTouch(EasyChatSelectWork *work);
static BOOL EasyChatSelect_ListInput(EasyChatSelectWork *work);
static void EasyChatSelect_FlushWindows(EasyChatSelectWork *work);
static BOOL EasyChatSelect_FlushWindow(PrintQueue *queue, BmpWindow *window, BOOL *flushPending);
static void EasyChatSelect_DrawNewPlate(EasyChatSelectWork *work, u8 line, u8 index, BOOL active);
static void EasyChatSelect_DrawSentencePlate(EasyChatSelectWork *work, u8 line, u8 index, BOOL active);
static int EasyChatSelect_GetTouchedPlate(void);
static BOOL EasyChatSelect_SequenceTouchBarOn(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceSelect(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceTouchBarOff(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceMenuOpen(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceMenu(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceMenuClose(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceCallInput(u32 *seq, EasyChatSelectWork *work);
static BOOL EasyChatSelect_SequenceInputReturn(u32 *seq, EasyChatSelectWork *work);

const GameProcFunctions EASY_CHAT_SELECT_PROC_FUNCTIONS = {
    EasyChatSelect_Init,
    EasyChatSelect_Main,
    EasyChatSelect_Exit,
};

// The colors of the plate under the cursor
static const EasyChatSelectColorFade sEasyChatSelectPlateFades[] = {
    { 7, 5, 0x7e80, 0x7fef },
    { 7, 9, 0x5164, 0x7f22 },
    { 7, 10, 0x69ea, 0x7fa5 },
};

// The menu of a phrase: choose it, edit it, or back
static u8 sEasyChatSelectMenuMessages[] = { 13, 16, 15 };

static BOOL EasyChatSelect_Init(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatSelectWork *work;
    EasyChatSelectParam *selectParam = param;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_SELECT, 0x1c000);
    work = GFL_ProcInitSubsystem(proc, sizeof(EasyChatSelectWork), HEAPID_EASY_CHAT_SELECT);
    MI_CpuFill8(work, 0, sizeof(EasyChatSelectWork));
    work->heapId = HEAPID_EASY_CHAT_SELECT;
    work->save = selectParam->save;
    work->wordSave = getDexBlkAddress(selectParam->save);
    work->param = selectParam;
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PMS_INPUT, work->heapId);
    work->queue = PrintQueue_CreateDefault(work->heapId);
    work->procManager = CreateGameProcManager(work->heapId);
    work->previousPosition = POSITION_NONE;
    work->pos = POSITION_NONE;
    EasyChatSelect_SetupScreen(work);
    return TRUE;
}

static BOOL EasyChatSelect_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatSelectWork *work = data;

    EasyChatSelect_ReleaseScreen(work);
    FreeGameProcManager(work->procManager);
    PrintQueue_Clear(work->queue);
    PrintQueue_Free(work->queue);
    GFL_MessageDataFree(work->messageData);
    GFL_FontFree(work->font);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_EASY_CHAT_SELECT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL EasyChatSelect_IsPrintEnd(EasyChatSelectWork *work) {
    if (PrintQueue_IsEmpty(work->queue) && EasyChatDraw_IsPrintEnd(work->easyChatDraw)) {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatSelect_SetSequence(u32 *state, EasyChatSelectWork *work, u32 seq) {
    *state = seq;
    work->subSequence = 0;
}

static BOOL EasyChatSelect_Main(GameProc *proc, u32 *state, void *param, void *data) {
    EasyChatSelectWork *work = data;
    BOOL running = GFL_ProcManagerUpdate(work->procManager);

    if (running == PROCMGR_RUNNING) {
        return FALSE;
    }

    switch (*state) {
    case SEQUENCE_START:
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(work->wordSave, 0), work->heapId) == FALSE) {
            work->pos = 0;
            EasyChatSelect_SetSequence(state, work, SEQUENCE_INPUT_RELEASE);
        } else {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_TOUCHBAR_ON);
        }
        break;
    case SEQUENCE_TOUCHBAR_ON:
        if (EasyChatSelect_SequenceTouchBarOn(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_FADE_IN);
        }
        break;
    case SEQUENCE_FADE_IN:
        GFL_FadeSet(3, 16, 0, 0);
        EasyChatSelect_SetSequence(state, work, SEQUENCE_FADE_IN_WAIT);
        break;
    case SEQUENCE_FADE_IN_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_SELECT);
        }
        break;
    case SEQUENCE_SELECT:
        if (EasyChatSelect_IsPrintEnd(work) && EasyChatSelect_SequenceSelect(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, work->nextSequence);
        }
        break;
    case SEQUENCE_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        EasyChatSelect_SetSequence(state, work, SEQUENCE_FADE_OUT_WAIT);
        break;
    case SEQUENCE_FADE_OUT_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_TOUCHBAR_OFF);
        }
        break;
    case SEQUENCE_TOUCHBAR_OFF:
        if (EasyChatSelect_SequenceTouchBarOff(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_END);
        }
        break;
    case SEQUENCE_MENU_OPEN:
        if (EasyChatSelect_SequenceMenuOpen(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_MENU);
        }
        break;
    case SEQUENCE_MENU:
        if (EasyChatSelect_SequenceMenu(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_MENU_CLOSE);
        }
        break;
    case SEQUENCE_MENU_CLOSE:
        if (EasyChatSelect_SequenceMenuClose(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, work->nextSequence);
        }
        break;
    case SEQUENCE_INPUT_FADE_OUT:
        if (EasyChatSelect_IsPrintEnd(work)) {
            GFL_FadeSet(3, 0, 16, 0);
            EasyChatSelect_SetSequence(state, work, SEQUENCE_INPUT_FADE_OUT_WAIT);
        }
        break;
    case SEQUENCE_INPUT_FADE_OUT_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_INPUT_RELEASE);
        }
        break;
    case SEQUENCE_INPUT_RELEASE:
        EasyChatSelect_ReleaseScreen(work);
        GFL_OvlUnload(OVERLAY_APP_UI);
        EasyChatSelect_SetSequence(state, work, SEQUENCE_INPUT_CALL);
        return FALSE;
    case SEQUENCE_INPUT_CALL:
        if (EasyChatSelect_SequenceCallInput(&work->subSequence, work)) {
            EasyChatSelect_SetSequence(state, work, SEQUENCE_INPUT_RETURN);
        }
        return FALSE;
    case SEQUENCE_INPUT_RETURN:
        if (running != PROCMGR_RUNNING && EasyChatSelect_SequenceInputReturn(&work->subSequence, work)) {
            GFL_OvlLoad(OVERLAY_APP_UI);
            EasyChatSelect_SetupScreen(work);
            EasyChatSelect_SetSequence(state, work, SEQUENCE_TOUCHBAR_ON);
        }
        return FALSE;
    case SEQUENCE_END:
        return TRUE;
    }

    PrintQueue_Main(work->queue);
    if (work->bg.titleFlushPending &&
        !PrintQueue_IsBitmapPending(work->queue, BmpWindow_GetBitmap(work->bg.titleWindow))) {
        BmpWindow_Transfer(work->bg.titleWindow);
        work->bg.titleFlushPending = FALSE;
    }
    EasyChatSelect_FlushWindows(work);
    EasyChatSelect_UpdateList(work);
    EasyChatSelectGraphic_Main(work->graphic);
    return FALSE;
}

static void EasyChatSelect_SetupScreen(EasyChatSelectWork *work) {
    CellActorUnit *unit;
    UIObjResourceSetup setup;

    work->scrollTouch = FALSE;
    work->listActive = TRUE;
    work->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
    work->previousPosition = work->pos;
    if (work->pos == POSITION_NONE) {
        if (work->touchMode) {
            work->top = 0;
        } else {
            work->pos = 0;
            work->top = 0;
        }
    } else if (work->touchMode) {
        work->pos = POSITION_NONE;
    }

    work->graphic = EasyChatSelectGraphic_Create(0, work->heapId);
    unit = EasyChatSelectGraphic_GetCellActorUnit(work->graphic);
    setup.arcId = ARCID_PMSI;
    setup.paletteFile = 7;
    setup.charFile = 13;
    setup.cellFile = 35;
    setup.animFile = 41;
    setup.vramType = CELL_ACTOR_VRAM_MAIN;
    setup.flags = 0;
    setup.paletteOffset = 0;
    setup.paletteStart = 0;
    setup.paletteCount = 5;
    UIObjResource_Load(&work->objResource, &setup, unit, work->heapId);
    work->scrollBar = UIObjResource_CreateActor(&work->objResource, unit, 240, SCROLL_BAR_TOP, 16, work->heapId);
    CellActor_SetBgPriority(work->scrollBar, 1);
    CellActor_SetAutoAnim(work->scrollBar, TRUE);
    EasyChatSelect_BGLoad(&work->bg, work->heapId, work->font, work->queue, work->messageData);
    EasyChatSelect_BGResetPlateFade(&work->bg);
    work->bg.blinkCount = 0;
    work->bg.decided = FALSE;
    work->touchBar =
        EasyChatSelect_CreateTouchBar(work, EasyChatSelectGraphic_GetCellActorUnit(work->graphic), work->heapId);
    work->menuResource = AppTaskMenuResource_Create(0, 12, work->font, work->queue, work->heapId);
    EasyChatSelect_SetupList(work);
    GFL_NetSetIconScreen(TRUE, work->heapId);
}

static void EasyChatSelect_ReleaseScreen(EasyChatSelectWork *work) {
    u8 i;

    PrintQueue_Clear(work->queue);
    for (i = 0; i < PLATE_COUNT; i++) {
        work->flushPending[i] = FALSE;
    }
    work->bg.titleFlushPending = FALSE;
    UIObjResource_Free(&work->objResource);
    EasyChatSelect_DeleteTouchBar(work);
    AppTaskMenuResource_Free(work->menuResource);
    EasyChatSelect_DeleteList(work);
    EasyChatSelect_BGUnload(&work->bg);
    EasyChatSelectGraphic_Delete(work->graphic);
    GCTX_HIDSetUsingTouch(work->touchMode ? TRUE : FALSE);
}

static void EasyChatSelect_BGLoad(EasyChatSelectBG *bg, HeapID heapId, Font *font, PrintQueue *queue,
                                  MessageData *messageData) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, heapId);
    StringBuf *stringBuffer;

    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 9 * 0x20, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0, 8 * 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 9 * 0x20, 0x20, heapId);
    bg->colors[0] = 0x7fff;
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 9 * 0x20 + 14 * sizeof(GXRgb), &bg->colors[0],
                                       sizeof(GXRgb));
    bg->colors[1] = 0x7fff;
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 9 * 0x20 + 13 * sizeof(GXRgb), &bg->colors[1],
                                       sizeof(GXRgb));
    GFL_BGSystemLoadArcNCGRStatic(arc, 10, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 21, 4, 0, 0, FALSE, heapId);
    bg->chars = GFL_BGSystemLoadArcNCGRDynamic(arc, 10, 3, 0, FALSE, heapId);
    GFL_G2DIOLoadNSCRSync(arc, 22, 3, 0, CHAR_POSITION(bg->chars), 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 11, 2, 0, 0, FALSE, heapId);
    bg->screenFile = GFL_G2DIOReadNSCRArc(arc, 23, FALSE, &bg->screen, heapId);
    GFL_G2DIOLoadArcNCLR(arc, 4, 4, 0x80, 8 * 0x20, 0x20, heapId);
    bg->colors[2] = 0x294b;
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 8 * 0x20 + 14 * sizeof(GXRgb), &bg->colors[2],
                                       sizeof(GXRgb));
    bg->colors[3] = 0x5694;
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 8 * 0x20 + 15 * sizeof(GXRgb), &bg->colors[3],
                                       sizeof(GXRgb));
    GFL_BGSystemLoadArcNCGRStatic(arc, 18, 5, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 24, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(5, 0, 0, 32, 32, 8);
    bg->titleWindow = BmpWindow_CreateDynamic(5, 3, 5, 26, 7, 8, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(bg->titleWindow), 7);
    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, 21);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(bg->titleWindow), 2, 4, stringBuffer, font,
                          PRINT_COLOR(14, 15, 7));
    bg->titleFlushPending = TRUE;
    GFL_StringBufFree(stringBuffer);
    GFL_ArcToolFree(arc);
}

static void EasyChatSelect_BGUnload(EasyChatSelectBG *bg) {
    BmpWindow_Free(bg->titleWindow);
    GFL_BGSystemFreeCharMemory(3, CHAR_POSITION(bg->chars), CHAR_SIZE(bg->chars));
    GFL_HeapFree(bg->screenFile);
}

static void EasyChatSelect_BGDrawPlate(EasyChatSelectBG *bg, u8 line, u32 palette, BOOL active) {
    int i;
    NNSG2dScreenData *screen = bg->screen;
    int width = screen->screenWidth / 8;
    int height = screen->screenHeight / 8;
    u16 *entries = (u16 *)screen->rawData;

    if (active) {
        palette = 5;
    }
    for (i = 0; i < width * height; i++) {
        entries[i] = (entries[i] & 0xfff) + (palette + 2) * 0x1000;
    }
    GFL_BGSystemLoadScriptArea(2, 0, line * 6 + 1, width, 6, bg->screen->rawData, 0, 0, width, height);
    GFL_BGSystemQueueScriptLoad(2);
}

static void EasyChatSelect_FadeColors(u16 *angle, GXRgb *colors, const EasyChatSelectColorFade *fades, u8 count) {
    u8 i;
    fx16 t;

    if (*angle + 0x400 >= 0x10000) {
        *angle = *angle - 0x10000 + 0x400;
    } else {
        *angle += 0x400;
    }
    t = (FX_CosIdx(*angle) + FX16_ONE) / 2;
    for (i = 0; i < count; i++) {
        u8 r1 = (fades[i].start & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 g1 = (fades[i].start & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 b1 = (fades[i].start & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 r2 = (fades[i].end & GX_RGB_R_MASK) >> GX_RGB_R_SHIFT;
        u8 g2 = (fades[i].end & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
        u8 b2 = (fades[i].end & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
        u8 r;
        u8 g;
        u8 b;

        r = r1 + ((r2 - r1) * t >> FX32_SHIFT);
        g = g1 + ((g2 - g1) * t >> FX32_SHIFT);
        b = b1 + ((b2 - b1) * t >> FX32_SHIFT);
        colors[i] = GX_RGB(r, g, b);
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN,
                                           fades[i].palette * 0x20 + fades[i].color * sizeof(GXRgb), &colors[i],
                                           sizeof(GXRgb));
    }
}

static void EasyChatSelect_BGUpdatePlateFade(EasyChatSelectBG *bg) {
    if (bg->decided) {
        BOOL on = TRUE;

        if (bg->blinkCount < 16) {
            on = (bg->blinkCount / 4) % 2;
            bg->blinkCount++;
        }
        bg->fadeAngle = (on ? 0x3f : 0x1f) << 10;
    }
    EasyChatSelect_FadeColors(&bg->fadeAngle, bg->fadeColors, sEasyChatSelectPlateFades,
                              NELEMS(sEasyChatSelectPlateFades));
}

static void EasyChatSelect_BGResetPlateFade(EasyChatSelectBG *bg) {
    bg->fadeAngle = 0;
}

static void EasyChatSelect_BGDrawPlateEdge(EasyChatSelectBG *bg, u32 palette) {
    int i;
    NNSG2dScreenData *screen = bg->screen;
    int width = screen->screenWidth / 8;
    int height = screen->screenHeight / 8;
    u16 *entries = (u16 *)screen->rawData;

    for (i = 0; i < width * height; i++) {
        entries[i] = (entries[i] & 0xfff) + (palette + 2) * 0x1000;
    }
    GFL_BGSystemLoadScriptArea(2, 0, 0, width, 1, bg->screen->rawData, 0, 5, width, height);
    GFL_BGSystemQueueScriptLoad(2);
}

static TouchBar *EasyChatSelect_CreateTouchBar(EasyChatSelectWork *work, CellActorUnit *unit, HeapID heapId) {
    TouchBarSetup setup = { 0 };
    TouchBarItem items[] = {
        { TOUCHBAR_ICON_RETURN, { 232, 168 } },
    };
    TouchBar *touchBar;

    setup.items = items;
    setup.count = NELEMS(items);
    setup.unit = unit;
    setup.bg = 1;
    setup.bgPalette = 14;
    setup.objPalette = 5;
    setup.vramType = CELL_ACTOR_VRAM_SUB;
    touchBar = TouchBar_Create(&setup, heapId);
    TouchBar_SetIconBgPriority(touchBar, TOUCHBAR_ICON_RETURN, TRUE);
    return touchBar;
}

static void EasyChatSelect_DeleteTouchBar(EasyChatSelectWork *work) {
    TouchBar_Free(work->touchBar);
}

static void EasyChatSelect_UpdateTouchBar(TouchBar *touchBar) {
    TouchBar_Main(touchBar);
}

enum {
    PMSSELECT_MENU_SELECT = 0,
    PMSSELECT_MENU_EDIT = 1,
    PMSSELECT_MENU_BACK = 2,
};

static AppTaskMenu *EasyChatSelect_CreateMenu(AppTaskMenuResource *res, MessageData *messageData, HeapID heapId) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[3];
    AppTaskMenu *menu;
    u32 i;

    for (i = 0; i < 3; i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(messageData, sEasyChatSelectMenuMessages[i]);
        items[i].color = PRINT_COLOR(14, 15, 3);
        items[i].type = 0;
    }
    items[PMSSELECT_MENU_BACK].type = APP_TASKMENU_ITEM_RETURN;
    init.heapId = heapId;
    init.itemCount = 3;
    init.items = items;
    init.positionType = APP_TASKMENU_POSITION_BOTTOM_RIGHT;
    init.x = 32;
    init.y = 24;
    init.width = 13;
    init.height = 3;
    menu = AppTaskMenu_Create(&init, res);
    for (i = 0; i < 3; i++) {
        GFL_StringBufFree(items[i].str);
    }
    return menu;
}

static void EasyChatSelect_DeleteMenu(AppTaskMenu *menu) {
    AppTaskMenu_Free(menu);
}

static void EasyChatSelect_UpdateMenu(AppTaskMenu *menu) {
    AppTaskMenu_Update(menu);
}

static void EasyChatSelect_SetupList(EasyChatSelectWork *work) {
    int i;

    work->easyChatDraw =
        EasyChatDraw_Create(EasyChatSelectGraphic_GetCellActorUnit(work->graphic), CELL_ACTOR_VRAM_MAIN, work->queue,
                            work->font, 8, PLATE_COUNT, work->heapId);
    work->sentenceCount = 0;
    for (i = 0; i < SENTENCE_MAX; i++) {
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(work->wordSave, i), work->heapId) == FALSE) {
            break;
        }
        work->sentenceCount++;
    }
    work->lineCount = work->sentenceCount;
    if (work->sentenceCount < SENTENCE_MAX) {
        work->lineCount++;
    }
    CellActor_SetVisible(work->scrollBar, work->lineCount > 3);
    for (i = 0; i < PLATE_COUNT; i++) {
        work->windows[i] = BmpWindow_CreateDynamic(2, 2, i * 6 + 2, 25, 4, 9, TRUE);
    }
    EasyChatSelect_DrawList(work);
    EasyChatSelect_UpdateScrollBar(work, TRUE);
}

static void EasyChatSelect_DeleteList(EasyChatSelectWork *work) {
    int i;

    EasyChatDraw_Delete(work->easyChatDraw);
    for (i = 0; i < PLATE_COUNT; i++) {
        BmpWindow_Free(work->windows[i]);
    }
}

static void EasyChatSelect_UpdateList(EasyChatSelectWork *work) {
    EasyChatDraw_Main(work->easyChatDraw);
}

static void EasyChatSelect_DrawList(EasyChatSelectWork *work) {
    EasyChatSelect_DrawListEx(work, FALSE);
}

static void EasyChatSelect_RedrawList(EasyChatSelectWork *work) {
    EasyChatSelect_DrawListEx(work, TRUE);
    EasyChatSelect_BGResetPlateFade(&work->bg);
}

static void EasyChatSelect_DrawListEx(EasyChatSelectWork *work, BOOL waitPrint) {
    int i;
    u8 index;

    if (waitPrint && !EasyChatDraw_IsPrintEnd(work->easyChatDraw)) {
        return;
    }
    GFL_BGSystemFillScriptAsync(2, 0);
    if (work->top != 0) {
        EasyChatSelect_BGDrawPlateEdge(
            &work->bg, EasyChatData_GetType(EasyChatWordSave_GetSentence(work->wordSave, (u8)(work->top - 1))));
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        if (EasyChatDraw_IsDrawn(work->easyChatDraw, i)) {
            EasyChatDraw_Clear(work->easyChatDraw, i, FALSE);
        }
    }
    for (i = 0; work->top + i < work->sentenceCount && i < PLATE_COUNT; i++) {
        index = work->top + i;
        EasyChatSelect_DrawSentencePlate(work, i, index, index == work->pos);
    }
    if (work->sentenceCount < SENTENCE_MAX && i < PLATE_COUNT) {
        index = work->top + i;
        EasyChatSelect_DrawNewPlate(work, i, 0, index == work->pos);
    }
}

static void EasyChatSelect_UpdateScrollBar(EasyChatSelectWork *work, BOOL force) {
    int max;
    int top;
    s16 y;

    if (!CellActor_IsVisible(work->scrollBar)) {
        return;
    }
    max = work->lineCount - 2;
    top = work->top;
    if (!force) {
        int barY = CellActor_GetPositionAxis(work->scrollBar, 1);
        int start = top * SCROLL_BAR_RANGE / max + SCROLL_BAR_TOP;
        int end = (top + 1) * SCROLL_BAR_RANGE / max + SCROLL_BAR_TOP;

        if (top == 0) {
            if (barY < end) {
                return;
            }
        } else if (top == max - 1) {
            if (barY >= start) {
                return;
            }
        } else if (start <= barY && barY < end) {
            return;
        }
    }
    if (top == 0) {
        y = SCROLL_BAR_TOP;
    } else if (top == max - 1) {
        y = SCROLL_BAR_BOTTOM;
    } else {
        y = work->top * SCROLL_BAR_RANGE / max + SCROLL_BAR_TOP + SCROLL_BAR_RANGE / (max * 2);
        if (y > SCROLL_BAR_BOTTOM) {
            y = SCROLL_BAR_BOTTOM;
        }
    }
    CellActor_SetPositionAxis(work->scrollBar, y, 1);
}

static BOOL EasyChatSelect_CheckScrollBarTouch(EasyChatSelectWork *work) {
    u32 x, y;

    if (!CellActor_IsVisible(work->scrollBar)) {
        return FALSE;
    }
    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return FALSE;
    }
    if (x >= 240 && x <= 247 && y <= 159 && y >= 8) {
        work->scrollTouch = TRUE;
        return TRUE;
    }
    return FALSE;
}

static void EasyChatSelect_GetScrollPosition(u32 y, u8 lineCount, u16 *top, s16 *barY) {
    int max = lineCount - 2;
    int i;

    for (i = 0; i < max; i++) {
        u32 start = i * SCROLL_BAR_RANGE / max + SCROLL_BAR_TOP;
        u32 end = (i * SCROLL_BAR_RANGE + SCROLL_BAR_RANGE) / max + SCROLL_BAR_TOP;

        if (i == 0) {
            if (y < end) {
                *top = i;
                break;
            }
        } else if (i == max - 1) {
            if (y >= start) {
                *top = i;
                break;
            }
        } else if (start <= y && y < end) {
            *top = i;
            break;
        }
    }
    if (y > SCROLL_BAR_BOTTOM) {
        y = SCROLL_BAR_BOTTOM;
    } else if (y < SCROLL_BAR_TOP) {
        y = SCROLL_BAR_TOP;
    }
    *barY = y;
}

static BOOL EasyChatSelect_ScrollByTouch(EasyChatSelectWork *work) {
    u32 x, y;
    u16 top;
    s16 barY;

    if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
        work->scrollTouch = FALSE;
        return FALSE;
    }
    EasyChatSelect_GetScrollPosition(y, work->lineCount, &top, &barY);
    CellActor_SetPositionAxis(work->scrollBar, barY, 1);
    if (top != work->top) {
        work->top = top;
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_ListInput(EasyChatSelectWork *work) {
    BOOL decided = FALSE;
    BOOL cont = TRUE;

    if (!work->scrollTouch) {
        BOOL key = FALSE;

        if (GCTX_HIDGetPressedKeys() & ~PAD_BUTTON_B) {
            key = TRUE;
        }
        if (key && work->pos == POSITION_NONE) {
            if (work->previousPosition == POSITION_NONE) {
                work->pos = work->top;
            } else if (work->top <= work->previousPosition && work->previousPosition < work->top + 3) {
                work->pos = work->previousPosition;
            } else {
                work->pos = work->top;
            }
            work->previousPosition = POSITION_NONE;
            cont = FALSE;
            work->touchMode = FALSE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            EasyChatSelect_RedrawList(work);
        }
    }

    if (cont && work->pos != POSITION_NONE && !work->scrollTouch) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            decided = TRUE;
            cont = FALSE;
            work->touchMode = FALSE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (work->pos != 0) {
                work->previousPosition = work->pos;
                work->pos--;
                if (work->pos + 1 == work->top) {
                    work->top--;
                }
                EasyChatSelect_UpdateScrollBar(work, FALSE);
                EasyChatSelect_RedrawList(work);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            cont = FALSE;
            work->touchMode = FALSE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (work->pos < work->lineCount - 1) {
                work->previousPosition = work->pos;
                work->pos++;
                if (work->pos == work->top + 3) {
                    work->top++;
                }
                EasyChatSelect_UpdateScrollBar(work, FALSE);
                EasyChatSelect_RedrawList(work);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            cont = FALSE;
            work->touchMode = FALSE;
        }
    }

    if (cont) {
        if (work->scrollTouch) {
            if (EasyChatSelect_ScrollByTouch(work)) {
                EasyChatSelect_RedrawList(work);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            work->touchMode = TRUE;
        } else {
            int plate = EasyChatSelect_GetTouchedPlate();

            if (plate != -1 && plate > work->lineCount - 1) {
                plate = -1;
            }
            if (plate != -1) {
                work->previousPosition = work->pos;
                work->pos = work->top + plate;
                EasyChatSelect_RedrawList(work);
                decided = TRUE;
                work->touchMode = TRUE;
            } else {
                if (!work->scrollTouch) {
                    EasyChatSelect_CheckScrollBarTouch(work);
                }
                if (work->scrollTouch == TRUE) {
                    if (EasyChatSelect_ScrollByTouch(work) || work->pos != POSITION_NONE) {
                        work->previousPosition = work->pos;
                        work->pos = POSITION_NONE;
                        EasyChatSelect_RedrawList(work);
                    }
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    work->touchMode = TRUE;
                }
            }
        }
    }
    return decided;
}

static void EasyChatSelect_FlushWindows(EasyChatSelectWork *work) {
    int i;

    for (i = 0; i < PLATE_COUNT; i++) {
        EasyChatSelect_FlushWindow(work->queue, work->windows[i], &work->flushPending[i]);
    }
}

static BOOL EasyChatSelect_FlushWindow(PrintQueue *queue, BmpWindow *window, BOOL *flushPending) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(window);

    if (*flushPending == TRUE && !PrintQueue_IsBitmapPending(queue, bitmap)) {
        BmpWindow_Transfer(window);
        *flushPending = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void EasyChatSelect_DrawNewPlate(EasyChatSelectWork *work, u8 line, u8 index, BOOL active) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData, PmsInput_Text_AddNewMessages);
    u16 color;

    EasyChatSelect_BGDrawPlate(&work->bg, line, 6, active);
    if (active) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[line]), 14);
        color = PRINT_COLOR(1, 2, 14);
    } else {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[line]), 13);
        color = PRINT_COLOR(1, 2, 13);
    }
    PrintQueue_PrintColor(work->queue, BmpWindow_GetBitmap(work->windows[line]), 0, 0, stringBuffer, work->font, color);
    GFL_StringBufFree(stringBuffer);
    BmpWindow_FlushMap(work->windows[line]);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(work->windows[line]));
    work->flushPending[line] = TRUE;
}

static void EasyChatSelect_DrawSentencePlate(EasyChatSelectWork *work, u8 line, u8 index, BOOL active) {
    EasyChatData *sentence = EasyChatWordSave_GetSentence(work->wordSave, index);

    EasyChatSelect_BGDrawPlate(&work->bg, line, EasyChatData_GetType(sentence), active);
    if (active) {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[line]), 14);
        EasyChatDraw_SetColor(work->easyChatDraw, PRINT_COLOR(1, 2, 14));
        EasyChatDraw_SetBackColor(work->easyChatDraw, 14);
    } else {
        GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[line]), 13);
        EasyChatDraw_SetColor(work->easyChatDraw, PRINT_COLOR(1, 2, 13));
        EasyChatDraw_SetBackColor(work->easyChatDraw, 13);
    }
    if (EasyChatData_IsComplete(sentence, work->heapId) == TRUE) {
        EasyChatDraw_Print(work->easyChatDraw, work->windows[line], sentence, line);
        work->flushPending[line] = TRUE;
    }
}

static int EasyChatSelect_GetTouchedPlate(void) {
    u32 x, y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && x < 232 && y >= 8) {
        u32 plate = (y / 8 - 1) / 6;

        if (plate < 3) {
            return plate;
        }
    }
    return -1;
}

static BOOL EasyChatSelect_SequenceTouchBarOn(u32 *seq, EasyChatSelectWork *work) {
    TouchBar_SetVisible(work->touchBar, TRUE);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceSelect(u32 *seq, EasyChatSelectWork *work) {
    BOOL end;
    int touch;

    touch = -1;
    end = FALSE;
    EasyChatSelect_BGUpdatePlateFade(&work->bg);
    if (work->bg.decided == FALSE) {
        BOOL decided = FALSE;

        if (!work->scrollTouch) {
            GCTX_HIDSetUsingTouch(work->touchMode ? TRUE : FALSE);
            EasyChatSelect_UpdateTouchBar(work->touchBar);
            if (TouchBar_GetTouched(work->touchBar) != TOUCHBAR_ICON_NONE) {
                work->listActive = FALSE;
            }
            touch = TouchBar_GetDecided(work->touchBar);
            if (touch != TOUCHBAR_ICON_NONE) {
                work->listActive = TRUE;
            }
            work->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
        }
        if (touch != TOUCHBAR_ICON_NONE) {
            switch (touch) {
            case TOUCHBAR_ICON_RETURN:
                work->param->cancel = TRUE;
                work->param->result = NULL;
                work->nextSequence = SEQUENCE_FADE_OUT;
                return TRUE;
            case TOUCHBAR_ICON_CUSTOM:
                break;
            }
        }
        if (work->listActive) {
            decided = EasyChatSelect_ListInput(work);
        }
        if (decided) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            work->bg.decided = TRUE;
        }
    } else if (work->bg.blinkCount == 16) {
        end = TRUE;
    }
    if (end) {
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(work->wordSave, work->pos), work->heapId)) {
            work->nextSequence = SEQUENCE_MENU_OPEN;
        } else {
            work->nextSequence = SEQUENCE_INPUT_FADE_OUT;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_SequenceTouchBarOff(u32 *seq, EasyChatSelectWork *work) {
    TouchBar_SetVisible(work->touchBar, FALSE);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceMenuOpen(u32 *seq, EasyChatSelectWork *work) {
    GCTX_HIDSetUsingTouch(work->touchMode ? TRUE : FALSE);
    work->menu = EasyChatSelect_CreateMenu(work->menuResource, work->messageData, work->heapId);
    BrightnessController_SetScreenBrightness(-8, 30, 1);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceMenu(u32 *seq, EasyChatSelectWork *work) {
    EasyChatSelect_UpdateMenu(work->menu);
    if (AppTaskMenu_IsFlashFinished(work->menu)) {
        switch (AppTaskMenu_GetCursorPosition(work->menu)) {
        case PMSSELECT_MENU_SELECT:
            work->nextSequence = SEQUENCE_FADE_OUT;
            work->param->result = EasyChatWordSave_GetSentence(work->wordSave, work->pos);
            work->param->cancel = FALSE;
            break;
        case PMSSELECT_MENU_EDIT:
            work->nextSequence = SEQUENCE_INPUT_FADE_OUT;
            break;
        case PMSSELECT_MENU_BACK:
            work->nextSequence = SEQUENCE_SELECT;
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_SequenceMenuClose(u32 *seq, EasyChatSelectWork *work) {
    EasyChatSelect_DeleteMenu(work->menu);
    work->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
    if (work->nextSequence == SEQUENCE_SELECT) {
        BrightnessController_SetScreenBrightness(0, 30, 1);
        EasyChatSelect_BGResetPlateFade(&work->bg);
        work->bg.blinkCount = 0;
        work->bg.decided = FALSE;
        if (work->touchMode) {
            work->previousPosition = work->pos;
            work->pos = POSITION_NONE;
            EasyChatSelect_RedrawList(work);
        }
    }
    return TRUE;
}

enum {
    PMSSELECT_CALL_STEP_WAIT_FRAME = 0,
    PMSSELECT_CALL_STEP_START_INPUT = 1,
};

static BOOL EasyChatSelect_SequenceCallInput(u32 *seq, EasyChatSelectWork *work) {
    EasyChatInputParam *param;

    switch (*seq) {
    case PMSSELECT_CALL_STEP_WAIT_FRAME:
        (*seq)++;
        break;
    case PMSSELECT_CALL_STEP_START_INPUT:
        param = EasyChatInputParam_Create(EASY_CHAT_INPUT_MODE_SENTENCE, 0, NULL, TRUE, work->save, work->heapId);
        EasyChatInputParam_SetSentence(param, EasyChatWordSave_GetSentence(work->wordSave, work->pos));
        QueueGameProc(work->procManager, OVERLAY_NONE, &EASY_CHAT_INPUT_PROC_FUNCTIONS, param);
        work->inputParam = param;
        return TRUE;
    }
    return FALSE;
}

enum {
    PMSSELECT_RETURN_STEP_STORE_RESULT = 0,
    PMSSELECT_RETURN_STEP_END = 1,
};

static BOOL EasyChatSelect_SequenceInputReturn(u32 *seq, EasyChatSelectWork *work) {
    EasyChatData sentence;

    switch (*seq) {
    case PMSSELECT_RETURN_STEP_STORE_RESULT:
        if (EasyChatInputParam_IsChanged(work->inputParam)) {
            EasyChatInputParam_GetSentence(work->inputParam, &sentence);
            EasyChatWordSave_SetSentence(work->wordSave, work->pos, &sentence);
        }
        EasyChatInputParam_Free(work->inputParam);
        (*seq)++;
        break;
    case PMSSELECT_RETURN_STEP_END:
        return TRUE;
    }
    return FALSE;
}
