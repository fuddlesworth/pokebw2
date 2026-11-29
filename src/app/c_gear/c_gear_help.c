// The ROM names this file cg_help.c.
#include "types.h"
#include "app/c_gear/c_gear_help.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "text/system/c_gear_help.h"

#define PAGE_COUNT 15
// The titles of the pages are the first messages of the bank and their texts the ones after
#define TITLE_MESSAGE(page) (CGearHelp_Text_AboutInfrared + (page))
#define TEXT_MESSAGE(page) (CGearHelp_Text_UsingInfraredCanBattle + (page))

// The sub screen's BGs, which show the help
enum {
    BG_TEXT = 4,
    BG_MESSAGE = 5,
    BG_FRAME = 6,
    BG_SCROLLING = 7,
};

enum {
    STATE_WIPE_IN,
    STATE_WAIT_WIPE_IN,
    STATE_CLOSE,
    STATE_WAIT_WIPE_OUT,
    STATE_PAGES,
};

// The touch screen's buttons
enum {
    BUTTON_PREVIOUS,
    BUTTON_NEXT,
    BUTTON_QUIT,
};

// The two cell actors, whose animations the pages show
#define ACTOR_COUNT 2

typedef struct {
    u16 heapId;
    CGearHelpParam *param;
    BOOL netError;
    BOOL redraw;
    u32 state;
    TCB *vblankTask;
    u8 page;
    // Whether the page's text is still being printed
    BOOL printing;
    BmpWindow *textWindow;
    BmpWindow *titleWindow;
    Font *font;
    MessageData *messageData;
    PrintQueue *printQueue;
    AppTaskMenuResource *taskMenuResource;
    AppTaskMenuWindow *previousButton;
    AppTaskMenuWindow *nextButton;
    AppTaskMenuWindow *quitButton;
    CellActorUnit *cellActorUnit;
    u32 palette;
    u32 chars[ACTOR_COUNT];
    u32 cellAnims[ACTOR_COUNT];
    CellActor *actors[ACTOR_COUNT];
} CGearHelp;

static BOOL CGearHelp_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CGearHelp_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL CGearHelp_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void CGearHelp_Setup(CGearHelp *help);
static void CGearHelp_Cleanup(CGearHelp *help);
static BOOL CGearHelp_Update(CGearHelp *help);
static void CGearHelp_VBlank(TCB *tcb, void *data);
static void CGearHelp_InitBGs(CGearHelp *help);
static void CGearHelp_FreeBGs(CGearHelp *help);
static void CGearHelp_CreateBG(const BGSetup *setup, u8 bg, u8 mode);
static void CGearHelp_LoadGraphics(CGearHelp *help);
static void CGearHelp_FreeGraphics(CGearHelp *help);
static void CGearHelp_InitText(CGearHelp *help);
static void CGearHelp_FreeText(CGearHelp *help);
static void CGearHelp_HandleInput(CGearHelp *help);
static void CGearHelp_DrawPage(CGearHelp *help, u8 page);
static void CGearHelp_ShowAnimation(CGearHelp *help, u8 page);

GameProcFunctions C_GEAR_HELP_PROC_FUNCTIONS = {
    CGearHelp_Init,
    CGearHelp_Main,
    CGearHelp_Exit,
};

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_2D };

// What a page shows: the animation of one of the two actors
typedef struct {
    u16 sequence : 8;
    u16 actor : 1;
    u16 : 7;
} PageAnimation;

static const PageAnimation sPageAnimations[8] = {
    { 0, 1 }, { 2, 1 }, { 1, 1 }, { 0x1f, 0 }, { 0xc, 0 }, { 0xa, 0 }, { 6, 0 }, { 0, 0 },
};

static const BGSetup sBGSetupMessage = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6800),
    GX_BG_CHARBASE(0x00000),
    0x6000,
    GX_BG_EXTPLTT_23,
    1,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupFrame = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7000),
    GX_BG_CHARBASE(0x10000),
    0x8000,
    GX_BG_EXTPLTT_23,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupScrolling = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x7800),
    GX_BG_CHARBASE(0x18000),
    0x8000,
    GX_BG_EXTPLTT_23,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupText = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x6000),
    GX_BG_CHARBASE(0x08000),
    0x8000,
    GX_BG_EXTPLTT_23,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

// The picture of each page, as an index of sPageAnimations
static const u32 sPageAnimationIndex[PAGE_COUNT] = { 0, 1, 1, 2, 2, 2, 2, 2, 3, 3, 4, 4, 5, 6, 6 };

static void CGearHelp_Setup(CGearHelp *help) {
    help->state = STATE_WIPE_IN;
    CGearHelp_InitBGs(help);
    CGearHelp_LoadGraphics(help);
    CGearHelp_InitText(help);
    help->vblankTask = GFL_VBlankTCBAdd(CGearHelp_VBlank, help, 8);
    help->page = 0;
    help->redraw = TRUE;
    CGearHelp_DrawPage(help, help->page);
    GFL_NetSetIconScreen(FALSE, help->heapId);
}

static void CGearHelp_Cleanup(CGearHelp *help) {
    GFL_TCBRemove(help->vblankTask);
    CGearHelp_FreeText(help);
    CGearHelp_FreeGraphics(help);
    CGearHelp_FreeBGs(help);
}

static BOOL CGearHelp_Update(CGearHelp *help) {
    switch (help->state) {
    case STATE_WIPE_IN:
        GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, help->heapId);
        help->state = STATE_WAIT_WIPE_IN;
        break;
    case STATE_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            help->state = STATE_PAGES;
        }
        break;
    case STATE_CLOSE:
        if (AppTaskMenuWindow_IsFlashFinished(help->quitButton) == TRUE) {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, help->heapId);
            help->state = STATE_WAIT_WIPE_OUT;
        }
        break;
    case STATE_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            return TRUE;
        }
        break;
    case STATE_PAGES:
        if (help->printing == FALSE) {
            CGearHelp_HandleInput(help);
        }
        break;
    }
    PrintQueue_Main(help->printQueue);
    CellActorSystem_Draw();
    if (help->nextButton != NULL) {
        AppTaskMenuWindow_Update(help->nextButton);
    }
    if (help->previousButton != NULL) {
        AppTaskMenuWindow_Update(help->previousButton);
    }
    AppTaskMenuWindow_Update(help->quitButton);
    if (help->printing == TRUE && PrintQueue_IsEmpty(help->printQueue) == TRUE) {
        if (AppTaskMenuWindow_IsFlashFinished(help->nextButton) == TRUE ||
            AppTaskMenuWindow_IsFlashFinished(help->previousButton) == TRUE || help->redraw == TRUE) {
            BmpWindow_FlushChar(help->textWindow);
            BmpWindow_FlushChar(help->titleWindow);
            help->printing = FALSE;
            help->redraw = FALSE;
            CGearHelp_ShowAnimation(help, help->page);
            if (help->page == PAGE_COUNT - 1) {
                AppTaskMenuWindow_ResetFlash(help->nextButton);
                AppTaskMenuWindow_ClearScreen(help->nextButton);
            } else {
                AppTaskMenuWindow_FlushMap(help->nextButton);
                AppTaskMenuWindow_ResetFlash(help->nextButton);
            }
            if (help->page == 0) {
                AppTaskMenuWindow_ResetFlash(help->previousButton);
                AppTaskMenuWindow_ClearScreen(help->previousButton);
            } else {
                AppTaskMenuWindow_FlushMap(help->previousButton);
                AppTaskMenuWindow_ResetFlash(help->previousButton);
            }
        }
    }
    GFL_BGSystemMoveBG(BG_SCROLLING, BG_MOVE_UP, 1);
    return FALSE;
}

static void CGearHelp_VBlank(TCB *tcb, void *data) {
    CellActorSystem_VBlank();
}

static void CGearHelp_InitBGs(CGearHelp *help) {
    CellActorSystemSetup cellActorSetup;

    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_SetScreenCovered(0, 0);
    Wipe_SetScreenCovered(1, 0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemCreate(help->heapId);
    BmpWindow_InitAllocator(help->heapId);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
    CGearHelp_CreateBG(&sBGSetupText, BG_TEXT, BGMODE_TEXT);
    CGearHelp_CreateBG(&sBGSetupMessage, BG_MESSAGE, BGMODE_TEXT);
    CGearHelp_CreateBG(&sBGSetupFrame, BG_FRAME, BGMODE_TEXT);
    CGearHelp_CreateBG(&sBGSetupScrolling, BG_SCROLLING, BGMODE_TEXT);
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, GX_BLEND_PLANEMASK_BG2, GX_BLEND_PLANEMASK_BG3, 15, 4);
    cellActorSetup = gCellActorSystemSetupSplitScreens;
    cellActorSetup.charCount = 0x40;
    CellActorSystem_Create(&cellActorSetup, &sVRAMConfig, help->heapId);
    help->cellActorUnit = CellActorUnit_Create(0x30, 0, help->heapId);
    CellActorUnit_UseSystemRenderer(help->cellActorUnit);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void CGearHelp_FreeBGs(CGearHelp *help) {
    CellActorUnit_Delete(help->cellActorUnit);
    CellActorSystem_Delete();
    GFL_BGSystemReleaseBG(BG_TEXT);
    GFL_BGSystemReleaseBG(BG_MESSAGE);
    GFL_BGSystemReleaseBG(BG_FRAME);
    GFL_BGSystemReleaseBG(BG_SCROLLING);
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void CGearHelp_CreateBG(const BGSetup *setup, u8 bg, u8 mode) {
    GFL_BGSystemCreateBG(bg, setup, mode);
    GFL_BGSystemSetBGEnabled(bg, TRUE);
    GFL_BGSystemClearBG(bg);
    GFL_BGSystemLoadScript(bg);
}

static void CGearHelp_LoadGraphics(CGearHelp *help) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_GSYNC_MENU, help->heapId);
    CellActorSetup actorSetup;
    u8 gender;
    int i;

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0, help->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, BG_FRAME, 0, 0, FALSE, help->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, BG_FRAME, 0, 0, FALSE, help->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, BG_SCROLLING, 0, 0, FALSE, help->heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 9, BG_SCROLLING, 0, 0, FALSE, help->heapId);
    GFL_ArcToolFree(arc);
    gender = getTrainerGender(help->param->playerInfo) & 1;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_C_GEAR, help->heapId);
    help->palette = CellActorSystem_LoadPlttRange(arc, 14 + gender, CELL_ACTOR_VRAM_SUB, 0, 0, 15, help->heapId);
    help->chars[0] = CellActorSystem_LoadChars(arc, 16, FALSE, CELL_ACTOR_VRAM_SUB, help->heapId);
    help->cellAnims[0] = CellActorSystem_LoadCellAnims(arc, 17, 18, help->heapId);
    help->chars[1] = CellActorSystem_LoadChars(arc, 19, FALSE, CELL_ACTOR_VRAM_SUB, help->heapId);
    help->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, 29, 30, help->heapId);
    GFL_ArcToolFree(arc);
    actorSetup.x = 32;
    actorSetup.y = 48;
    actorSetup.sequence = 0;
    actorSetup.bgPriority = 0;
    for (i = 0; i < ACTOR_COUNT; i++) {
        actorSetup.priority = i;
        help->actors[i] = CellActor_Create(help->cellActorUnit, help->chars[i], help->palette, help->cellAnims[i],
                                           &actorSetup, CELL_ACTOR_SURFACE_SUB, help->heapId);
        CellActor_SetVisible(help->actors[i], FALSE);
        CellActor_SetAutoAnim(help->actors[i], FALSE);
    }
}

static void CGearHelp_FreeGraphics(CGearHelp *help) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(help->actors[i]);
    }
    CellActorSystem_FreeCellAnims(help->cellAnims[1]);
    CellActorSystem_FreeChars(help->chars[1]);
    CellActorSystem_FreeCellAnims(help->cellAnims[0]);
    CellActorSystem_FreeChars(help->chars[0]);
    CellActorSystem_FreePltt(help->palette);
}

static void CGearHelp_InitText(CGearHelp *help) {
    AppTaskMenuItem item;

    help->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, help->heapId);
    GFL_TextRndUpdateColorIndexLUT(15, 2, 0);
    help->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_C_GEAR_HELP, help->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 15 * 32, 0x20, help->heapId);
    LoadSystemMessageBox(BG_MESSAGE, 1, 13, 0, help->heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_WINFRAME, GetSystemMessageBoxPaletteDataID(0), 4, 13 * 32, 0x40, help->heapId);
    GFL_TextRndResetColorIndexLUT();
    help->printQueue = PrintQueue_CreateDefault(help->heapId);
    help->taskMenuResource = AppTaskMenuResource_Create(BG_TEXT, 11, help->font, help->printQueue, help->heapId);
    help->titleWindow = BmpWindow_CreateDynamic(BG_MESSAGE, 2, 4, 28, 4, 15, 1);
    help->textWindow = BmpWindow_CreateDynamic(BG_MESSAGE, 2, 9, 28, 12, 15, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(help->titleWindow), 1);
    BmpWindow_FlushChar(help->titleWindow);
    BmpWindow_FlushMap(help->titleWindow);
    BmpWindow_DrawFrame(help->titleWindow, WINDOW_FRAME_TRANSFER_VBLANK, 1, 14);
    GFL_BitmapFill(BmpWindow_GetBitmap(help->textWindow), 0);
    BmpWindow_FlushChar(help->textWindow);
    BmpWindow_FlushMap(help->textWindow);
    GFL_BGSystemLoadScript(BG_MESSAGE);
    GFL_BGSystemLoadScript(BG_TEXT);
    help->printing = FALSE;
    item.str = GFL_MessageDataLoadStringBufferNew(help->messageData, CGearHelp_Text_Next);
    item.color = 0x39e3;
    item.type = 0;
    help->nextButton = AppTaskMenuWindow_Create(help->taskMenuResource, &item, 11, 21, 11, help->heapId);
    GFL_StringBufFree(item.str);
    item.str = GFL_MessageDataLoadStringBufferNew(help->messageData, CGearHelp_Text_Previous);
    help->previousButton = AppTaskMenuWindow_Create(help->taskMenuResource, &item, 0, 21, 11, help->heapId);
    GFL_StringBufFree(item.str);
    item.str = GFL_MessageDataLoadStringBufferNew(help->messageData, CGearHelp_Text_Quit);
    item.type = APP_TASKMENU_ITEM_RETURN;
    help->quitButton = AppTaskMenuWindow_Create(help->taskMenuResource, &item, 22, 21, 10, help->heapId);
    GFL_StringBufFree(item.str);
    AppTaskMenuWindow_ClearScreen(help->previousButton);
    *(vu16 *)0x050005e2 = 0;
}

static void CGearHelp_FreeText(CGearHelp *help) {
    if (help->nextButton != NULL) {
        AppTaskMenuWindow_Free(help->nextButton);
    }
    if (help->previousButton != NULL) {
        AppTaskMenuWindow_Free(help->previousButton);
    }
    AppTaskMenuWindow_Free(help->quitButton);
    AppTaskMenuResource_Free(help->taskMenuResource);
    PrintQueue_Free(help->printQueue);
    BmpWindow_Free(help->textWindow);
    BmpWindow_Free(help->titleWindow);
    GFL_MessageDataFree(help->messageData);
    GFL_FontFree(help->font);
    GFL_TextRndResetColorIndexLUT();
}

static void CGearHelp_HandleInput(CGearHelp *help) {
    TouchRect rects[4] = {
        { 168, 192, 0, 88 },
        { 168, 192, 88, 176 },
        { 168, 192, 176, 255 },
        { TOUCH_RECT_END, 0, 0, 0 },
    };

    switch (GFL_HIDGetTouchPressedRect(rects)) {
    case BUTTON_PREVIOUS:
        if (help->page != 0) {
            help->page--;
            CGearHelp_DrawPage(help, help->page);
            AppTaskMenuWindow_SetFlashing(help->previousButton, TRUE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case BUTTON_NEXT:
        if (help->page < PAGE_COUNT - 1) {
            help->page++;
            CGearHelp_DrawPage(help, help->page);
            AppTaskMenuWindow_SetFlashing(help->nextButton, TRUE);
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        }
        break;
    case BUTTON_QUIT:
        AppTaskMenuWindow_SetFlashing(help->quitButton, TRUE);
        help->state = STATE_CLOSE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        break;
    }
    if (GSYS_IsLowBatteryCGearOff(help->param->gsys) == TRUE) {
        AppTaskMenuWindow_SetFlashing(help->quitButton, TRUE);
        help->state = STATE_CLOSE;
    }
}

static void CGearHelp_DrawPage(CGearHelp *help, u8 page) {
    StringBuf *title;
    StringBuf *text;

    GFL_BitmapFill(BmpWindow_GetBitmap(help->titleWindow), 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(help->textWindow), 0);
    title = GFL_MessageDataLoadStringBufferNew(help->messageData, TITLE_MESSAGE(page));
    PrintQueue_PrintColor(help->printQueue, BmpWindow_GetBitmap(help->titleWindow), 40, 8, title, help->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(title);
    text = GFL_MessageDataLoadStringBufferNew(help->messageData, TEXT_MESSAGE(page));
    PrintQueue_PrintColor(help->printQueue, BmpWindow_GetBitmap(help->textWindow), 0, 0, text, help->font,
                          PRINT_COLOR(15, 2, 0));
    GFL_StringBufFree(text);
    help->printing = TRUE;
}

static void CGearHelp_ShowAnimation(CGearHelp *help, u8 page) {
    const PageAnimation *animation = &sPageAnimations[sPageAnimationIndex[page]];

    CellActor_SetSequence(help->actors[animation->actor], animation->sequence);
    CellActor_SetVisible(help->actors[animation->actor], TRUE);
    CellActor_SetVisible(help->actors[animation->actor ^ 1], FALSE);
}

static BOOL CGearHelp_Init(GameProc *proc, u32 *state, void *param, void *work) {
    CGearHelp *help;
    CGearHelpParam *helpParam = param;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_C_GEAR_HELP, 0x60000);
    help = GFL_ProcInitSubsystem(proc, sizeof(CGearHelp), HEAPID_C_GEAR_HELP);
    if (helpParam == NULL) {
        helpParam = GFL_HeapAllocate(HEAPID_C_GEAR_HELP, 8, TRUE, "cg_help.c", 801);
        helpParam->playerInfo = PlayerInfo_Create(HEAPID_C_GEAR_HELP);
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_R) {
            setTrainerGender(helpParam->playerInfo, 1);
        } else {
            setTrainerGender(helpParam->playerInfo, 0);
        }
    }
    help->param = helpParam;
    help->heapId = HEAPID_C_GEAR_HELP;
    CGearHelp_Setup(help);
    return TRUE;
}

static BOOL CGearHelp_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    CGearHelp *help = work;

    CGearHelp_Cleanup(help);
    if (param == NULL) {
        GFL_HeapFree(help->param->playerInfo);
        GFL_HeapFree(help->param);
    }
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_C_GEAR_HELP);
    return TRUE;
}

static BOOL CGearHelp_Main(GameProc *proc, u32 *state, void *param, void *work) {
    CGearHelp *help = work;
    BOOL done = CGearHelp_Update(help);

    if (GFL_NetErrorCheck() && !help->netError) {
        help->netError = TRUE;
        help->state = STATE_CLOSE;
    }
    if (done == TRUE) {
        return TRUE;
    }
    return FALSE;
}
