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
    BmpWin *titleWindow;
    BOOL titleFlushPending;
} EasyChatSelectBG;

typedef struct {
    EasyChatSelectParam *param;
    HeapID heapId;
    CellActor *scrollBar;
    UIObjResource objResource;
    SaveControl *save;
    PMSWordSave *wordSave;
    EasyChatSelectBG bg;
    EasyChatSelectGraphic *graphic;
    TouchBar *touchBar;
    Font *font;
    PrintQueue *queue;
    MsgData *msgData;
    AppTaskMenuRes *menuResource;
    AppTaskMenu *menu;
    BmpWin *windows[PLATE_COUNT];
    BOOL flushPending[PLATE_COUNT];
    PMSDraw *easyChatDraw;
    PMSIParam *inputParam;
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
    GameProcManager *procMgr;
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
static BOOL EasyChatSelect_IsPrintEnd(EasyChatSelectWork *wk);
static void EasyChatSelect_SetSequence(u32 *state, EasyChatSelectWork *wk, u32 seq);
static void EasyChatSelect_SetupScreen(EasyChatSelectWork *wk);
static void EasyChatSelect_ReleaseScreen(EasyChatSelectWork *wk);
static void EasyChatSelect_BGLoad(EasyChatSelectBG *bg, HeapID heapId, Font *font, PrintQueue *queue, MsgData *msgData);
static void EasyChatSelect_BGUnload(EasyChatSelectBG *bg);
static void EasyChatSelect_BGDrawPlate(EasyChatSelectBG *bg, u8 line, u32 palette, BOOL active);
static void EasyChatSelect_FadeColors(u16 *angle, GXRgb *colors, const EasyChatSelectColorFade *fades, u8 count);
static void EasyChatSelect_BGUpdatePlateFade(EasyChatSelectBG *bg);
static void EasyChatSelect_BGResetPlateFade(EasyChatSelectBG *bg);
static void EasyChatSelect_BGDrawPlateEdge(EasyChatSelectBG *bg, u32 palette);
static TouchBar *EasyChatSelect_CreateTouchBar(EasyChatSelectWork *wk, CellActorUnit *unit, HeapID heapId);
static void EasyChatSelect_DeleteTouchBar(EasyChatSelectWork *wk);
static void EasyChatSelect_UpdateTouchBar(TouchBar *touchBar);
static AppTaskMenu *EasyChatSelect_CreateMenu(AppTaskMenuRes *res, MsgData *msgData, HeapID heapId);
static void EasyChatSelect_DeleteMenu(AppTaskMenu *menu);
static void EasyChatSelect_UpdateMenu(AppTaskMenu *menu);
static void EasyChatSelect_SetupList(EasyChatSelectWork *wk);
static void EasyChatSelect_DeleteList(EasyChatSelectWork *wk);
static void EasyChatSelect_UpdateList(EasyChatSelectWork *wk);
static void EasyChatSelect_DrawList(EasyChatSelectWork *wk);
static void EasyChatSelect_RedrawList(EasyChatSelectWork *wk);
static void EasyChatSelect_DrawListEx(EasyChatSelectWork *wk, BOOL waitPrint);
static void EasyChatSelect_UpdateScrollBar(EasyChatSelectWork *wk, BOOL force);
static BOOL EasyChatSelect_CheckScrollBarTouch(EasyChatSelectWork *wk);
static void EasyChatSelect_GetScrollPosition(u32 y, u8 lineCount, u16 *top, s16 *barY);
static BOOL EasyChatSelect_ScrollByTouch(EasyChatSelectWork *wk);
static BOOL EasyChatSelect_ListInput(EasyChatSelectWork *wk);
static void EasyChatSelect_FlushWindows(EasyChatSelectWork *wk);
static BOOL EasyChatSelect_FlushWindow(PrintQueue *queue, BmpWin *window, BOOL *flushPending);
static void EasyChatSelect_DrawNewPlate(EasyChatSelectWork *wk, u8 line, u8 index, BOOL active);
static void EasyChatSelect_DrawSentencePlate(EasyChatSelectWork *wk, u8 line, u8 index, BOOL active);
static int EasyChatSelect_GetTouchedPlate(void);
static BOOL EasyChatSelect_SequenceTouchBarOn(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceSelect(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceTouchBarOff(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceMenuOpen(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceMenu(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceMenuClose(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceCallInput(u32 *seq, EasyChatSelectWork *wk);
static BOOL EasyChatSelect_SequenceInputReturn(u32 *seq, EasyChatSelectWork *wk);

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

static BOOL EasyChatSelect_Init(GameProc *proc, u32 *state, void *param, void *work) {
    EasyChatSelectWork *wk;
    EasyChatSelectParam *selectParam = param;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_EASY_CHAT_SELECT, 0x1c000);
    wk = GFL_ProcInitSubsystem(proc, sizeof(EasyChatSelectWork), HEAPID_EASY_CHAT_SELECT);
    MI_CpuFill8(wk, 0, sizeof(EasyChatSelectWork));
    wk->heapId = HEAPID_EASY_CHAT_SELECT;
    wk->save = selectParam->save;
    wk->wordSave = getDexBlkAddress(selectParam->save);
    wk->param = selectParam;
    wk->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, wk->heapId);
    wk->msgData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_PMS_INPUT, wk->heapId);
    wk->queue = PrintQueue_CreateDefault(wk->heapId);
    wk->procMgr = CreateGameProcManager(wk->heapId);
    wk->previousPosition = POSITION_NONE;
    wk->pos = POSITION_NONE;
    EasyChatSelect_SetupScreen(wk);
    return TRUE;
}

static BOOL EasyChatSelect_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    EasyChatSelectWork *wk = work;

    EasyChatSelect_ReleaseScreen(wk);
    FreeGameProcManager(wk->procMgr);
    PrintQueue_Clear(wk->queue);
    PrintQueue_Free(wk->queue);
    GFL_MessageDataFree(wk->msgData);
    GFL_FontFree(wk->font);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_EASY_CHAT_SELECT);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL EasyChatSelect_IsPrintEnd(EasyChatSelectWork *wk) {
    if (PrintQueue_IsEmpty(wk->queue) && EasyChatDraw_IsPrintEnd(wk->easyChatDraw)) {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatSelect_SetSequence(u32 *state, EasyChatSelectWork *wk, u32 seq) {
    *state = seq;
    wk->subSequence = 0;
}

static BOOL EasyChatSelect_Main(GameProc *proc, u32 *state, void *param, void *work) {
    EasyChatSelectWork *wk = work;
    BOOL running = GFL_ProcManagerUpdate(wk->procMgr);

    if (running == PROCMGR_RUNNING) {
        return FALSE;
    }

    switch (*state) {
    case SEQUENCE_START:
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(wk->wordSave, 0), wk->heapId) == FALSE) {
            wk->pos = 0;
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_INPUT_RELEASE);
        } else {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_TOUCHBAR_ON);
        }
        break;
    case SEQUENCE_TOUCHBAR_ON:
        if (EasyChatSelect_SequenceTouchBarOn(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_FADE_IN);
        }
        break;
    case SEQUENCE_FADE_IN:
        GFL_FadeSet(3, 16, 0, 0);
        EasyChatSelect_SetSequence(state, wk, SEQUENCE_FADE_IN_WAIT);
        break;
    case SEQUENCE_FADE_IN_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_SELECT);
        }
        break;
    case SEQUENCE_SELECT:
        if (EasyChatSelect_IsPrintEnd(wk) && EasyChatSelect_SequenceSelect(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, wk->nextSequence);
        }
        break;
    case SEQUENCE_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        EasyChatSelect_SetSequence(state, wk, SEQUENCE_FADE_OUT_WAIT);
        break;
    case SEQUENCE_FADE_OUT_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_TOUCHBAR_OFF);
        }
        break;
    case SEQUENCE_TOUCHBAR_OFF:
        if (EasyChatSelect_SequenceTouchBarOff(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_END);
        }
        break;
    case SEQUENCE_MENU_OPEN:
        if (EasyChatSelect_SequenceMenuOpen(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_MENU);
        }
        break;
    case SEQUENCE_MENU:
        if (EasyChatSelect_SequenceMenu(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_MENU_CLOSE);
        }
        break;
    case SEQUENCE_MENU_CLOSE:
        if (EasyChatSelect_SequenceMenuClose(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, wk->nextSequence);
        }
        break;
    case SEQUENCE_INPUT_FADE_OUT:
        if (EasyChatSelect_IsPrintEnd(wk)) {
            GFL_FadeSet(3, 0, 16, 0);
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_INPUT_FADE_OUT_WAIT);
        }
        break;
    case SEQUENCE_INPUT_FADE_OUT_WAIT:
        if (!GFL_FadeIsRunning()) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_INPUT_RELEASE);
        }
        break;
    case SEQUENCE_INPUT_RELEASE:
        EasyChatSelect_ReleaseScreen(wk);
        GFL_OvlUnload(OVERLAY_APP_UI);
        EasyChatSelect_SetSequence(state, wk, SEQUENCE_INPUT_CALL);
        return FALSE;
    case SEQUENCE_INPUT_CALL:
        if (EasyChatSelect_SequenceCallInput(&wk->subSequence, wk)) {
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_INPUT_RETURN);
        }
        return FALSE;
    case SEQUENCE_INPUT_RETURN:
        if (running != PROCMGR_RUNNING && EasyChatSelect_SequenceInputReturn(&wk->subSequence, wk)) {
            GFL_OvlLoad(OVERLAY_APP_UI);
            EasyChatSelect_SetupScreen(wk);
            EasyChatSelect_SetSequence(state, wk, SEQUENCE_TOUCHBAR_ON);
        }
        return FALSE;
    case SEQUENCE_END:
        return TRUE;
    }

    PrintQueue_Main(wk->queue);
    if (wk->bg.titleFlushPending && !PrintQueue_IsBitmapPending(wk->queue, BmpWindow_GetBitmap(wk->bg.titleWindow))) {
        BmpWindow_Transfer(wk->bg.titleWindow);
        wk->bg.titleFlushPending = FALSE;
    }
    EasyChatSelect_FlushWindows(wk);
    EasyChatSelect_UpdateList(wk);
    EasyChatSelectGraphic_Main(wk->graphic);
    return FALSE;
}

static void EasyChatSelect_SetupScreen(EasyChatSelectWork *wk) {
    CellActorUnit *unit;
    UIObjResourceSetup setup;

    wk->scrollTouch = FALSE;
    wk->listActive = TRUE;
    wk->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
    wk->previousPosition = wk->pos;
    if (wk->pos == POSITION_NONE) {
        if (wk->touchMode) {
            wk->top = 0;
        } else {
            wk->pos = 0;
            wk->top = 0;
        }
    } else if (wk->touchMode) {
        wk->pos = POSITION_NONE;
    }

    wk->graphic = EasyChatSelectGraphic_Create(0, wk->heapId);
    unit = EasyChatSelectGraphic_GetCellActorUnit(wk->graphic);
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
    UIObjResource_Load(&wk->objResource, &setup, unit, wk->heapId);
    wk->scrollBar = UIObjResource_CreateActor(&wk->objResource, unit, 240, SCROLL_BAR_TOP, 16, wk->heapId);
    CellActor_SetBgPriority(wk->scrollBar, 1);
    CellActor_SetAutoAnim(wk->scrollBar, TRUE);
    EasyChatSelect_BGLoad(&wk->bg, wk->heapId, wk->font, wk->queue, wk->msgData);
    EasyChatSelect_BGResetPlateFade(&wk->bg);
    wk->bg.blinkCount = 0;
    wk->bg.decided = FALSE;
    wk->touchBar = EasyChatSelect_CreateTouchBar(wk, EasyChatSelectGraphic_GetCellActorUnit(wk->graphic), wk->heapId);
    wk->menuResource = AppTaskMenuResource_Create(0, 12, wk->font, wk->queue, wk->heapId);
    EasyChatSelect_SetupList(wk);
    GFL_NetSetIconScreen(TRUE, wk->heapId);
}

static void EasyChatSelect_ReleaseScreen(EasyChatSelectWork *wk) {
    u8 i;

    PrintQueue_Clear(wk->queue);
    for (i = 0; i < PLATE_COUNT; i++) {
        wk->flushPending[i] = FALSE;
    }
    wk->bg.titleFlushPending = FALSE;
    UIObjResource_Free(&wk->objResource);
    EasyChatSelect_DeleteTouchBar(wk);
    AppTaskMenuResource_Free(wk->menuResource);
    EasyChatSelect_DeleteList(wk);
    EasyChatSelect_BGUnload(&wk->bg);
    EasyChatSelectGraphic_Delete(wk->graphic);
    GCTX_HIDSetUsingTouch(wk->touchMode ? TRUE : FALSE);
}

static void EasyChatSelect_BGLoad(EasyChatSelectBG *bg, HeapID heapId, Font *font, PrintQueue *queue,
                                  MsgData *msgData) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_PMSI, heapId);
    StrBuf *stringBuffer;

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
    stringBuffer = GFL_MessageDataLoadStringBufferNew(msgData, 21);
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

static TouchBar *EasyChatSelect_CreateTouchBar(EasyChatSelectWork *wk, CellActorUnit *unit, HeapID heapId) {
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

static void EasyChatSelect_DeleteTouchBar(EasyChatSelectWork *wk) {
    TouchBar_Free(wk->touchBar);
}

static void EasyChatSelect_UpdateTouchBar(TouchBar *touchBar) {
    TouchBar_Main(touchBar);
}

enum {
    PMSSELECT_MENU_SELECT = 0,
    PMSSELECT_MENU_EDIT = 1,
    PMSSELECT_MENU_BACK = 2,
};

static AppTaskMenu *EasyChatSelect_CreateMenu(AppTaskMenuRes *res, MsgData *msgData, HeapID heapId) {
    AppTaskMenuInit init;
    AppTaskMenuItem items[3];
    AppTaskMenu *menu;
    u32 i;

    for (i = 0; i < 3; i++) {
        items[i].str = GFL_MessageDataLoadStringBufferNew(msgData, sEasyChatSelectMenuMessages[i]);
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

static void EasyChatSelect_SetupList(EasyChatSelectWork *wk) {
    int i;

    wk->easyChatDraw = EasyChatDraw_Create(EasyChatSelectGraphic_GetCellActorUnit(wk->graphic), CELL_ACTOR_VRAM_MAIN,
                                           wk->queue, wk->font, 8, PLATE_COUNT, wk->heapId);
    wk->sentenceCount = 0;
    for (i = 0; i < SENTENCE_MAX; i++) {
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(wk->wordSave, i), wk->heapId) == FALSE) {
            break;
        }
        wk->sentenceCount++;
    }
    wk->lineCount = wk->sentenceCount;
    if (wk->sentenceCount < SENTENCE_MAX) {
        wk->lineCount++;
    }
    CellActor_SetVisible(wk->scrollBar, wk->lineCount > 3);
    for (i = 0; i < PLATE_COUNT; i++) {
        wk->windows[i] = BmpWindow_CreateDynamic(2, 2, i * 6 + 2, 25, 4, 9, TRUE);
    }
    EasyChatSelect_DrawList(wk);
    EasyChatSelect_UpdateScrollBar(wk, TRUE);
}

static void EasyChatSelect_DeleteList(EasyChatSelectWork *wk) {
    int i;

    EasyChatDraw_Delete(wk->easyChatDraw);
    for (i = 0; i < PLATE_COUNT; i++) {
        BmpWindow_Free(wk->windows[i]);
    }
}

static void EasyChatSelect_UpdateList(EasyChatSelectWork *wk) {
    EasyChatDraw_Main(wk->easyChatDraw);
}

static void EasyChatSelect_DrawList(EasyChatSelectWork *wk) {
    EasyChatSelect_DrawListEx(wk, FALSE);
}

static void EasyChatSelect_RedrawList(EasyChatSelectWork *wk) {
    EasyChatSelect_DrawListEx(wk, TRUE);
    EasyChatSelect_BGResetPlateFade(&wk->bg);
}

static void EasyChatSelect_DrawListEx(EasyChatSelectWork *wk, BOOL waitPrint) {
    int i;
    u8 index;

    if (waitPrint && !EasyChatDraw_IsPrintEnd(wk->easyChatDraw)) {
        return;
    }
    GFL_BGSystemFillScriptAsync(2, 0);
    if (wk->top != 0) {
        EasyChatSelect_BGDrawPlateEdge(
            &wk->bg, EasyChatData_GetType(EasyChatWordSave_GetSentence(wk->wordSave, (u8)(wk->top - 1))));
    }
    for (i = 0; i < PLATE_COUNT; i++) {
        if (EasyChatDraw_IsDrawn(wk->easyChatDraw, i)) {
            EasyChatDraw_Clear(wk->easyChatDraw, i, FALSE);
        }
    }
    for (i = 0; wk->top + i < wk->sentenceCount && i < PLATE_COUNT; i++) {
        index = wk->top + i;
        EasyChatSelect_DrawSentencePlate(wk, i, index, index == wk->pos);
    }
    if (wk->sentenceCount < SENTENCE_MAX && i < PLATE_COUNT) {
        index = wk->top + i;
        EasyChatSelect_DrawNewPlate(wk, i, 0, index == wk->pos);
    }
}

static void EasyChatSelect_UpdateScrollBar(EasyChatSelectWork *wk, BOOL force) {
    int max;
    int top;
    s16 y;

    if (!CellActor_IsVisible(wk->scrollBar)) {
        return;
    }
    max = wk->lineCount - 2;
    top = wk->top;
    if (!force) {
        int barY = CellActor_GetPositionAxis(wk->scrollBar, 1);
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
        y = wk->top * SCROLL_BAR_RANGE / max + SCROLL_BAR_TOP + SCROLL_BAR_RANGE / (max * 2);
        if (y > SCROLL_BAR_BOTTOM) {
            y = SCROLL_BAR_BOTTOM;
        }
    }
    CellActor_SetPositionAxis(wk->scrollBar, y, 1);
}

static BOOL EasyChatSelect_CheckScrollBarTouch(EasyChatSelectWork *wk) {
    u32 x, y;

    if (!CellActor_IsVisible(wk->scrollBar)) {
        return FALSE;
    }
    if (!GFL_HIDGetTouchPressedPoint(&x, &y)) {
        return FALSE;
    }
    if (x >= 240 && x <= 247 && y <= 159 && y >= 8) {
        wk->scrollTouch = TRUE;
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

static BOOL EasyChatSelect_ScrollByTouch(EasyChatSelectWork *wk) {
    u32 x, y;
    u16 top;
    s16 barY;

    if (!GFL_HIDGetTouchHeldPoint(&x, &y)) {
        wk->scrollTouch = FALSE;
        return FALSE;
    }
    EasyChatSelect_GetScrollPosition(y, wk->lineCount, &top, &barY);
    CellActor_SetPositionAxis(wk->scrollBar, barY, 1);
    if (top != wk->top) {
        wk->top = top;
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_ListInput(EasyChatSelectWork *wk) {
    BOOL decided = FALSE;
    BOOL cont = TRUE;

    if (!wk->scrollTouch) {
        BOOL key = FALSE;

        if (GCTX_HIDGetPressedKeys() & ~PAD_BUTTON_B) {
            key = TRUE;
        }
        if (key && wk->pos == POSITION_NONE) {
            if (wk->previousPosition == POSITION_NONE) {
                wk->pos = wk->top;
            } else if (wk->top <= wk->previousPosition && wk->previousPosition < wk->top + 3) {
                wk->pos = wk->previousPosition;
            } else {
                wk->pos = wk->top;
            }
            wk->previousPosition = POSITION_NONE;
            cont = FALSE;
            wk->touchMode = FALSE;
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            EasyChatSelect_RedrawList(wk);
        }
    }

    if (cont && wk->pos != POSITION_NONE && !wk->scrollTouch) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            decided = TRUE;
            cont = FALSE;
            wk->touchMode = FALSE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
            if (wk->pos != 0) {
                wk->previousPosition = wk->pos;
                wk->pos--;
                if (wk->pos + 1 == wk->top) {
                    wk->top--;
                }
                EasyChatSelect_UpdateScrollBar(wk, FALSE);
                EasyChatSelect_RedrawList(wk);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            cont = FALSE;
            wk->touchMode = FALSE;
        } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
            if (wk->pos < wk->lineCount - 1) {
                wk->previousPosition = wk->pos;
                wk->pos++;
                if (wk->pos == wk->top + 3) {
                    wk->top++;
                }
                EasyChatSelect_UpdateScrollBar(wk, FALSE);
                EasyChatSelect_RedrawList(wk);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            cont = FALSE;
            wk->touchMode = FALSE;
        }
    }

    if (cont) {
        if (wk->scrollTouch) {
            if (EasyChatSelect_ScrollByTouch(wk)) {
                EasyChatSelect_RedrawList(wk);
                GFL_SoundSEPlay(SEQ_SE_SELECT1);
            }
            wk->touchMode = TRUE;
        } else {
            int plate = EasyChatSelect_GetTouchedPlate();

            if (plate != -1 && plate > wk->lineCount - 1) {
                plate = -1;
            }
            if (plate != -1) {
                wk->previousPosition = wk->pos;
                wk->pos = wk->top + plate;
                EasyChatSelect_RedrawList(wk);
                decided = TRUE;
                wk->touchMode = TRUE;
            } else {
                if (!wk->scrollTouch) {
                    EasyChatSelect_CheckScrollBarTouch(wk);
                }
                if (wk->scrollTouch == TRUE) {
                    if (EasyChatSelect_ScrollByTouch(wk) || wk->pos != POSITION_NONE) {
                        wk->previousPosition = wk->pos;
                        wk->pos = POSITION_NONE;
                        EasyChatSelect_RedrawList(wk);
                    }
                    GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    wk->touchMode = TRUE;
                }
            }
        }
    }
    return decided;
}

static void EasyChatSelect_FlushWindows(EasyChatSelectWork *wk) {
    int i;

    for (i = 0; i < PLATE_COUNT; i++) {
        EasyChatSelect_FlushWindow(wk->queue, wk->windows[i], &wk->flushPending[i]);
    }
}

static BOOL EasyChatSelect_FlushWindow(PrintQueue *queue, BmpWin *window, BOOL *flushPending) {
    GFLBitmap *bitmap = BmpWindow_GetBitmap(window);

    if (*flushPending == TRUE && !PrintQueue_IsBitmapPending(queue, bitmap)) {
        BmpWindow_Transfer(window);
        *flushPending = FALSE;
        return TRUE;
    }
    return FALSE;
}

static void EasyChatSelect_DrawNewPlate(EasyChatSelectWork *wk, u8 line, u8 index, BOOL active) {
    StrBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(wk->msgData, PmsInput_Text_AddNewMessages);
    u16 color;

    EasyChatSelect_BGDrawPlate(&wk->bg, line, 6, active);
    if (active) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[line]), 14);
        color = PRINT_COLOR(1, 2, 14);
    } else {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[line]), 13);
        color = PRINT_COLOR(1, 2, 13);
    }
    PrintQueue_PrintColor(wk->queue, BmpWindow_GetBitmap(wk->windows[line]), 0, 0, stringBuffer, wk->font, color);
    GFL_StringBufFree(stringBuffer);
    BmpWindow_FlushMap(wk->windows[line]);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(wk->windows[line]));
    wk->flushPending[line] = TRUE;
}

static void EasyChatSelect_DrawSentencePlate(EasyChatSelectWork *wk, u8 line, u8 index, BOOL active) {
    PMSData *sentence = EasyChatWordSave_GetSentence(wk->wordSave, index);

    EasyChatSelect_BGDrawPlate(&wk->bg, line, EasyChatData_GetType(sentence), active);
    if (active) {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[line]), 14);
        EasyChatDraw_SetColor(wk->easyChatDraw, PRINT_COLOR(1, 2, 14));
        EasyChatDraw_SetBackColor(wk->easyChatDraw, 14);
    } else {
        GFL_BitmapFill(BmpWindow_GetBitmap(wk->windows[line]), 13);
        EasyChatDraw_SetColor(wk->easyChatDraw, PRINT_COLOR(1, 2, 13));
        EasyChatDraw_SetBackColor(wk->easyChatDraw, 13);
    }
    if (EasyChatData_IsComplete(sentence, wk->heapId) == TRUE) {
        EasyChatDraw_Print(wk->easyChatDraw, wk->windows[line], sentence, line);
        wk->flushPending[line] = TRUE;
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

static BOOL EasyChatSelect_SequenceTouchBarOn(u32 *seq, EasyChatSelectWork *wk) {
    TouchBar_SetVisible(wk->touchBar, TRUE);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceSelect(u32 *seq, EasyChatSelectWork *wk) {
    BOOL end;
    int touch;

    touch = -1;
    end = FALSE;
    EasyChatSelect_BGUpdatePlateFade(&wk->bg);
    if (wk->bg.decided == FALSE) {
        BOOL decided = FALSE;

        if (!wk->scrollTouch) {
            GCTX_HIDSetUsingTouch(wk->touchMode ? TRUE : FALSE);
            EasyChatSelect_UpdateTouchBar(wk->touchBar);
            if (TouchBar_GetTouched(wk->touchBar) != TOUCHBAR_ICON_NONE) {
                wk->listActive = FALSE;
            }
            touch = TouchBar_GetDecided(wk->touchBar);
            if (touch != TOUCHBAR_ICON_NONE) {
                wk->listActive = TRUE;
            }
            wk->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
        }
        if (touch != TOUCHBAR_ICON_NONE) {
            switch (touch) {
            case TOUCHBAR_ICON_RETURN:
                wk->param->cancel = TRUE;
                wk->param->result = NULL;
                wk->nextSequence = SEQUENCE_FADE_OUT;
                return TRUE;
            case TOUCHBAR_ICON_CUSTOM:
                break;
            }
        }
        if (wk->listActive) {
            decided = EasyChatSelect_ListInput(wk);
        }
        if (decided) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            wk->bg.decided = TRUE;
        }
    } else if (wk->bg.blinkCount == 16) {
        end = TRUE;
    }
    if (end) {
        if (EasyChatData_IsComplete(EasyChatWordSave_GetSentence(wk->wordSave, wk->pos), wk->heapId)) {
            wk->nextSequence = SEQUENCE_MENU_OPEN;
        } else {
            wk->nextSequence = SEQUENCE_INPUT_FADE_OUT;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_SequenceTouchBarOff(u32 *seq, EasyChatSelectWork *wk) {
    TouchBar_SetVisible(wk->touchBar, FALSE);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceMenuOpen(u32 *seq, EasyChatSelectWork *wk) {
    GCTX_HIDSetUsingTouch(wk->touchMode ? TRUE : FALSE);
    wk->menu = EasyChatSelect_CreateMenu(wk->menuResource, wk->msgData, wk->heapId);
    BrightnessController_SetScreenBrightness(-8, 30, 1);
    return TRUE;
}

static BOOL EasyChatSelect_SequenceMenu(u32 *seq, EasyChatSelectWork *wk) {
    EasyChatSelect_UpdateMenu(wk->menu);
    if (AppTaskMenu_IsFlashFinished(wk->menu)) {
        switch (AppTaskMenu_GetCursorPosition(wk->menu)) {
        case PMSSELECT_MENU_SELECT:
            wk->nextSequence = SEQUENCE_FADE_OUT;
            wk->param->result = EasyChatWordSave_GetSentence(wk->wordSave, wk->pos);
            wk->param->cancel = FALSE;
            break;
        case PMSSELECT_MENU_EDIT:
            wk->nextSequence = SEQUENCE_INPUT_FADE_OUT;
            break;
        case PMSSELECT_MENU_BACK:
            wk->nextSequence = SEQUENCE_SELECT;
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static BOOL EasyChatSelect_SequenceMenuClose(u32 *seq, EasyChatSelectWork *wk) {
    EasyChatSelect_DeleteMenu(wk->menu);
    wk->touchMode = GCTX_HIDIsUsingTouch() == TRUE;
    if (wk->nextSequence == SEQUENCE_SELECT) {
        BrightnessController_SetScreenBrightness(0, 30, 1);
        EasyChatSelect_BGResetPlateFade(&wk->bg);
        wk->bg.blinkCount = 0;
        wk->bg.decided = FALSE;
        if (wk->touchMode) {
            wk->previousPosition = wk->pos;
            wk->pos = POSITION_NONE;
            EasyChatSelect_RedrawList(wk);
        }
    }
    return TRUE;
}

enum {
    PMSSELECT_CALL_STEP_WAIT_FRAME = 0,
    PMSSELECT_CALL_STEP_START_INPUT = 1,
};

static BOOL EasyChatSelect_SequenceCallInput(u32 *seq, EasyChatSelectWork *wk) {
    PMSIParam *param;

    switch (*seq) {
    case PMSSELECT_CALL_STEP_WAIT_FRAME:
        (*seq)++;
        break;
    case PMSSELECT_CALL_STEP_START_INPUT:
        param = EasyChatInputParam_Create(EASY_CHAT_INPUT_MODE_SENTENCE, 0, NULL, TRUE, wk->save, wk->heapId);
        EasyChatInputParam_SetSentence(param, EasyChatWordSave_GetSentence(wk->wordSave, wk->pos));
        QueueGameProc(wk->procMgr, OVERLAY_NONE, &EASY_CHAT_INPUT_PROC_FUNCTIONS, param);
        wk->inputParam = param;
        return TRUE;
    }
    return FALSE;
}

enum {
    PMSSELECT_RETURN_STEP_STORE_RESULT = 0,
    PMSSELECT_RETURN_STEP_END = 1,
};

static BOOL EasyChatSelect_SequenceInputReturn(u32 *seq, EasyChatSelectWork *wk) {
    PMSData sentence;

    switch (*seq) {
    case PMSSELECT_RETURN_STEP_STORE_RESULT:
        if (EasyChatInputParam_IsChanged(wk->inputParam)) {
            EasyChatInputParam_GetSentence(wk->inputParam, &sentence);
            EasyChatWordSave_SetSentence(wk->wordSave, wk->pos, &sentence);
        }
        EasyChatInputParam_Free(wk->inputParam);
        (*seq)++;
        break;
    case PMSSELECT_RETURN_STEP_END:
        return TRUE;
    }
    return FALSE;
}
