#include "types.h"
#include "communication/xtransceiver/xtransceiver_microphone_test.h"
#include "constants/arc.h"
#include "constants/species.h"
#include "constants/text_banks.h"
#include "demo/title/title.h"
#include "demo/title/title_delete_save.h"
#include "demo/title/title_start_menu.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "system/game/game_version.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "text/system/title.h"

// The title screen: a 3D scene under a camera that follows a curve, with 2D layers over it. The main engine draws to
// VRAM D through the display capture, blending each frame with the last for a motion blur, and shows VRAM D.
// A or Start goes on to the start menu, Up, Select and B to deleting the save, and Down, X and Y to the microphone
// test. If none of them is pressed, the title ends after TIMEOUT_FRAMES without starting anything

// The cry of the version's Kyurem, when A or Start is pressed
#ifdef BLACK2
#define KYUREM_FORM 2
#else
#define KYUREM_FORM 1
#endif

#define DELETE_SAVE_KEYS (PAD_KEY_UP | PAD_BUTTON_SELECT | PAD_BUTTON_B)
#define MIC_TEST_KEYS (PAD_KEY_DOWN | PAD_BUTTON_X | PAD_BUTTON_Y)

// After this many frames, the title flashes white, puts the 3D scene on the top screen and hides main BG 3 and the
// sub engine's BG 2 and OBJ. A, B or Start then puts them back
#define HIDE_LAYERS_FRAMES 1740
// The title ends after this many frames
#define TIMEOUT_FRAMES 6780

// Frames of the camera curve: where it goes when a button brings the layers back, and loops from its end after that,
// and where it goes when the title is left
#define CURVE_LOOP_FRAME 7300
#define CURVE_END_FRAME 7780
#define CURVE_LEAVE_FRAME 7001

enum {
    STATE_INIT_DISPLAY,
    STATE_INIT,
    STATE_WAIT_FADE_IN,
    STATE_RUN,
    STATE_WAIT_CRY,
    STATE_FADE_OUT,
    STATE_WAIT_FADE_OUT,
    STATE_FREE,
    STATE_END,
};

// What the title goes on to
enum {
    NEXT_START_MENU,
    NEXT_NONE,
    NEXT_DELETE_SAVE,
    NEXT_MICROPHONE_TEST,
};

enum {
    LAYERS_SHOWN,
    LAYERS_HIDDEN,
    LAYERS_BACK,
};

typedef struct {
    TCBExManager *tcbManager;
    TCB *vblankTask;
    // The display capture's blend factors, out of 16, for the new frame and the last
    s16 captureEva;
    s16 captureEvb;
} TitleSystem;

typedef struct {
    BmpWindow *window;
    GFLBitmap *bitmap;
    PrintWindow print;
    BOOL unk10;
    Font *font;
    PrintQueue *printQueue;
    u32 unk1C;
    MessageData *messageData;
    StringBuf *stringBuffer;
    // Scrolls sub BG 2, one way in Black 2 and the other in White 2
    s32 scroll;
} TitleBG;

typedef struct {
    G3DManager *manager;
    u16 scene;
    G3DLight *light;
    G3DCurve *curve;
    G3DCamera *camera;
} TitleG3D;

typedef struct {
    CellActorUnit *unit;
    CellActor *actor;
    u8 unk8[0x24];
    u32 palette;
    u32 chars;
    u32 cellAnims;
} TitleObj;

typedef struct {
    u16 state;
    u16 heapId;
    u32 next;
    TitleSystem sys;
    TitleBG bg;
    TitleG3D g3d;
    TitleObj obj;
    u32 frames;
    u32 cry;
    u32 layers;
    u32 vblankCount;
} TitleWork;

static BOOL Title_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Title_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL Title_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void Title_UpdateTimer(TitleWork *work);
static void Title_HandleInput(TitleWork *work);
static void Title_ResetDisplay(void);
static void Title_SetBanks(void);
static void Title_Update(TitleWork *work);
static void TitleSystem_VBlank(TCB *tcb, void *data);
static void TitleSystem_Init(TitleSystem *sys, HeapID heapId);
static void TitleSystem_Update(TitleSystem *sys, HeapID heapId);
static void TitleSystem_Free(TitleSystem *sys);
static void TitleSystem_SetCaptureBlend(TitleSystem *sys, s16 eva, s16 evb);
static void TitleBG_Init(TitleBG *bg, HeapID heapId);
static void TitleBG_Update(TitleBG *bg, HeapID heapId);
static void TitleBG_Free(TitleBG *bg);
static void TitleG3D_Init(TitleG3D *g3d, HeapID heapId);
static void TitleG3D_StepCurve(TitleG3D *g3d, HeapID heapId);
static void TitleG3D_Draw(TitleG3D *g3d, HeapID heapId);
static void TitleG3D_Free(TitleG3D *g3d);
static void TitleG3D_SetFrame(TitleG3D *g3d, u32 frame);
static void TitleObj_Init(TitleObj *obj, HeapID heapId);
static void TitleObj_Update(TitleObj *obj, HeapID heapId);
static void TitleObj_Free(TitleObj *obj);

// Declared in an order that gives the original layout of the data (tools/decomp/rodata_order.py)

#ifdef BLACK2
#define CURVE_FILE 453
#else
#define CURVE_FILE 461
#endif

static const G3DSceneAnimationSetup sAnimations0[] = { { 1, 0 } };

static const G3DSceneAnimationSetup sAnimations1[] = { { 3, 0 } };

static const G3DSceneAnimationSetup sAnimations2[] = { { 5, 0 }, { 6, 0 } };

static const G3DSceneActorSetup sActors[] = {
    { 0, 0, 0, 0, sAnimations0, NELEMS(sAnimations0) },
    { 2, 0, 2, 0, sAnimations1, NELEMS(sAnimations1) },
    { 4, 0, 4, 0, sAnimations2, NELEMS(sAnimations2) },
};

// The model and animations of the version's Kyurem and of the other actors
static const G3DSceneResourceSetup sResources[] = {
#ifdef BLACK2
    { ARCID_DEMO3D_RESOURCE, 447, 0 }, { ARCID_DEMO3D_RESOURCE, 446, 0 }, { ARCID_DEMO3D_RESOURCE, 449, 0 },
    { ARCID_DEMO3D_RESOURCE, 448, 0 }, { ARCID_DEMO3D_RESOURCE, 451, 0 }, { ARCID_DEMO3D_RESOURCE, 452, 0 },
    { ARCID_DEMO3D_RESOURCE, 450, 0 },
#else
    { ARCID_DEMO3D_RESOURCE, 455, 0 }, { ARCID_DEMO3D_RESOURCE, 454, 0 }, { ARCID_DEMO3D_RESOURCE, 457, 0 },
    { ARCID_DEMO3D_RESOURCE, 456, 0 }, { ARCID_DEMO3D_RESOURCE, 459, 0 }, { ARCID_DEMO3D_RESOURCE, 460, 0 },
    { ARCID_DEMO3D_RESOURCE, 458, 0 },
#endif
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

static const BGSetup sBGSetupSub3 = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_256,
    GX_BG_SCRBASE(0x0000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    2,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupSub2 = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_256,
    GX_BG_SCRBASE(0x1000),
    GX_BG_CHARBASE(0x04000),
    0x8000,
    GX_BG_EXTPLTT_01,
    3,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupMain3 = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0800),
    GX_BG_CHARBASE(0x04000),
    0x4000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const BGSetup sBGSetupSub1 = {
    0,
    0,
    0x800,
    0,
    BGRES_256x256,
    GX_BG_COLORMODE_16,
    GX_BG_SCRBASE(0x0800),
    GX_BG_CHARBASE(0x0c000),
    0x4000,
    GX_BG_EXTPLTT_01,
    0,
    GX_BG_AREAOVER_XLU,
    FALSE,
};

static const VecFx32 sCameraPosition = { 0, 0, 0 };

static const VecFx32 sCameraTarget = { 0, 0, 0 };

static const VecFx32 sCameraUpVector = { 0, FX32_ONE, 0 };

static const LightSetup sLightSetups[] = {
    { 0, { { FX16_ONE - 1, -(FX16_ONE - 1) / 2, -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 1, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 2, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
    { 3, { { -(FX16_ONE - 1), -(FX16_ONE - 1), -(FX16_ONE - 1) }, GX_RGB(31, 31, 31) } },
};

static const LightSetupList sLightSetupList = { sLightSetups, NELEMS(sLightSetups) };

// The animations of each actor
static const s32 sAnimationCounts[] = { 1, 1, 2 };

static const BGSystemLCDConfig sLCDConfig = { GX_DISPMODE_VRAM_D, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

static const SRTMatrix sTransform = {
    { 0, 0, 0 },
    { FX32_ONE, FX32_ONE, FX32_ONE },
    { { { FX32_ONE, 0, 0 }, { 0, FX32_ONE, 0 }, { 0, 0, FX32_ONE } } },
};

// clang-format off
static const BGSystemVRAMConfig sVRAMConfig = {
    GX_VRAM_BG_32_FG,
    GX_VRAM_BGEXTPLTT_NONE,
    GX_VRAM_SUB_BG_128_C,
    GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_NONE,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_16_I,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_01_AB,
    GX_VRAM_TEXPLTT_0123_E,
    GX_OBJVRAMMODE_CHAR_1D_64K,
    GX_OBJVRAMMODE_CHAR_1D_32K,
};

// clang-format on

const GameProcFunctions TITLE_PROC_FUNCTIONS = { Title_Init, Title_Main, Title_Exit };

static BOOL Title_Init(GameProc *proc, u32 *state, void *param, void *data) {
    TitleWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TITLE, 0x120000);
    work = GFL_ProcInitSubsystem(proc, sizeof(TitleWork), HEAPID_TITLE);
    MI_CpuFill8(work, 0, sizeof(TitleWork));
    work->heapId = HEAPID_TITLE;
    GFL_SoundStreamInit(HEAPID_TITLE);
    return TRUE;
}

static void Title_UpdateTimer(TitleWork *work) {
    if (work->frames == HIDE_LAYERS_FRAMES) {
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 0, 3);
        GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
        GFL_BGSystemSetBGEnabled(6, FALSE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
        GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG3, FALSE);
        work->layers = LAYERS_HIDDEN;
    }
    if (work->layers == LAYERS_BACK && GFL_G3DCurveGetNowFrame(work->g3d.curve) == CURVE_END_FRAME * FX32_ONE) {
        TitleG3D_SetFrame(&work->g3d, CURVE_LOOP_FRAME);
    }
    if (++work->frames > TIMEOUT_FRAMES) {
        work->next = NEXT_NONE;
        work->state = STATE_FADE_OUT;
    }
}

static void Title_HandleInput(TitleWork *work) {
    if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B | PAD_BUTTON_START)) &&
        work->layers == LAYERS_HIDDEN) {
        GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemSetBGEnabled(3, TRUE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
        TitleG3D_SetFrame(&work->g3d, CURVE_LOOP_FRAME);
        work->layers = LAYERS_BACK;
        return;
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_START)) {
        work->next = NEXT_START_MENU;
        work->state = STATE_WAIT_CRY;
        work->cry = PokemonVoice_Play(SPECIES_KYUREM, KYUREM_FORM, 64, 0, 0, 0, 0, 0);
        TitleG3D_SetFrame(&work->g3d, CURVE_LEAVE_FRAME);
        GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
        GFL_BGSystemSetBGEnabled(6, TRUE);
        GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, FALSE);
        GFL_FadeSet(FADE_ENGINE_A_WHITE | FADE_ENGINE_B_WHITE, 16, 0, 3);
        GFL_SoundStreamFadeStop(4);
        TitleSystem_SetCaptureBlend(&work->sys, 8, 8);
        return;
    }
    if (GCTX_HIDGetHeldKeys() == DELETE_SAVE_KEYS) {
        work->next = NEXT_DELETE_SAVE;
        work->state = STATE_FADE_OUT;
        return;
    }
    if (GCTX_HIDGetHeldKeys() == MIC_TEST_KEYS) {
        work->next = NEXT_MICROPHONE_TEST;
        work->state = STATE_FADE_OUT;
    }
}

static BOOL Title_Main(GameProc *proc, u32 *state, void *param, void *data) {
    TitleWork *work = data;

    GFL_SoundStreamUpdate();
    switch (work->state) {
    case STATE_INIT_DISPLAY:
        Title_ResetDisplay();
        Title_SetBanks();
        work->state = STATE_INIT;
        break;
    case STATE_INIT:
        TitleSystem_Init(&work->sys, work->heapId);
        TitleBG_Init(&work->bg, work->heapId);
        TitleG3D_Init(&work->g3d, work->heapId);
        TitleObj_Init(&work->obj, work->heapId);
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 16, 0, 2);
        work->frames = 0;
        work->state = STATE_WAIT_FADE_IN;
        GFL_SoundStreamPlay(0);
        work->vblankCount = OS_GetVBlankCount();
        break;
    case STATE_WAIT_FADE_IN:
        if (!GFL_FadeIsRunning()) {
            work->state = STATE_RUN;
        }
        Title_Update(work);
        break;
    case STATE_RUN:
        Title_Update(work);
        Title_HandleInput(work);
        Title_UpdateTimer(work);
        break;
    case STATE_WAIT_CRY:
        if (!PokemonVoice_IsPlaying(work->cry)) {
            work->state = STATE_FADE_OUT;
        }
        Title_Update(work);
        break;
    case STATE_FADE_OUT:
        GFL_FadeSet(FADE_ENGINE_A_BLACK | FADE_ENGINE_B_BLACK, 0, 16, 2);
        work->state = STATE_WAIT_FADE_OUT;
        Title_Update(work);
        GFL_SoundStreamFadeStop(16);
        break;
    case STATE_WAIT_FADE_OUT:
        if (!GFL_FadeIsRunning() && !GFL_SoundStreamIsPlaying()) {
            GFL_SoundStreamStop();
            work->state = STATE_FREE;
        }
        Title_Update(work);
        break;
    case STATE_FREE:
        TitleObj_Free(&work->obj);
        TitleG3D_Free(&work->g3d);
        TitleBG_Free(&work->bg);
        TitleSystem_Free(&work->sys);
        return TRUE;
    case STATE_END:
        return TRUE;
    }
    return FALSE;
}

static BOOL Title_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    TitleWork *work = data;
    u32 next = work->next;

    GFL_SoundStreamFree();
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_TITLE);
    if (next == NEXT_START_MENU) {
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &START_MENU_PROC_FUNCTIONS, NULL);
    } else if (next == NEXT_DELETE_SAVE) {
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &DELETE_SAVE_PROC_FUNCTIONS, NULL);
    } else if (next == NEXT_MICROPHONE_TEST) {
        GCTX_ProcManagerReplaceProc(OVERLAY_ID(253), &MIC_TEST_PROC_FUNCTIONS, NULL);
    }
    return TRUE;
}

static void Title_ResetDisplay(void) {
    GX_SetMasterBrightness(-16);
    GXS_SetMasterBrightness(-16);
    GFL_BGSystemSetEnabledBGsA(0);
    GFL_BGSystemSetEnabledBGsB(0);
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
}

static void Title_SetBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sVRAMConfig);
    GFL_BGSystemSetLCDConfig(&sLCDConfig);
}

// Steps the camera once for each VBlank since the last update, so that it keeps its speed when frames are dropped
static void Title_Update(TitleWork *work) {
    u32 vblankCount = OS_GetVBlankCount();
    s32 frames = vblankCount - work->vblankCount;

    work->vblankCount = vblankCount;
    TitleSystem_Update(&work->sys, work->heapId);
    TitleBG_Update(&work->bg, work->heapId);
    do {
        TitleG3D_StepCurve(&work->g3d, work->heapId);
    } while (--frames != 0);
    TitleG3D_Draw(&work->g3d, work->heapId);
    TitleObj_Update(&work->obj, work->heapId);
}

static void TitleSystem_VBlank(TCB *tcb, void *data) {
    TitleSystem *sys = data;

    CellActorSystem_VBlank();
    GX_SetCapture(GX_CAPTURE_SIZE_256x192, GX_CAPTURE_MODE_AB, GX_CAPTURE_SRCA_2D3D, GX_CAPTURE_SRCB_VRAM_0x00000,
                  GX_CAPTURE_DEST_VRAM_D_0x00000, sys->captureEva, sys->captureEvb);
}

static void TitleSystem_Init(TitleSystem *sys, HeapID heapId) {
    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_G3DSystemCreate(FALSE, 2, 0, 2, 0x1000, heapId, NULL);
    GFL_TextRndInitColorIndexLUT();
    sys->tcbManager = GFL_TCBExManagerCreate(heapId, heapId, 4, 32);
    sys->vblankTask = GFL_VBlankTCBAdd(TitleSystem_VBlank, sys, 5);
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_SUB_MAIN);
    GFL_BGSystemEnableEngines();
    sys->captureEva = 12;
    sys->captureEvb = 4;
}

static void TitleSystem_Update(TitleSystem *sys, HeapID heapId) {
    GFL_TCBExManagerUpdate(sys->tcbManager);
}

static void TitleSystem_Free(TitleSystem *sys) {
    GFL_BGSystemSetDisplayLayout(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemEnableEngines();
    GFL_TCBRemove(sys->vblankTask);
    GFL_TCBExManagerFree(sys->tcbManager);
    GFL_G3DSystemFree();
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void TitleSystem_SetCaptureBlend(TitleSystem *sys, s16 eva, s16 evb) {
    sys->captureEva = eva;
    sys->captureEvb = evb;
}

// The sub engine's BG 1 has a line of text, blank in this version, which TitleBG_Update hides
static void TitleBG_Init(TitleBG *bg, HeapID heapId) {
    s32 width;

    GFL_BGSystemCreateBG(3, &sBGSetupMain3, BGMODE_TEXT);
    GFL_BGSystemCreateBG(5, &sBGSetupSub1, BGMODE_TEXT);
    GFL_BGSystemCreateBG(7, &sBGSetupSub3, BGMODE_TEXT);
    GFL_BGSystemCreateBG(6, &sBGSetupSub2, BGMODE_TEXT);
    GFL_BGSystemLoadNCGRStatic(ARCID_TITLE, 9, 3, 0, 0, TRUE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TITLE, 10, 3, 0, 0, TRUE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_TITLE, 8, 0, 0, 0, heapId);
    GFL_BGSystemLoadScript(3);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemLoadNCGRStatic(ARCID_TITLE, 0, 7, 0, 0x8000, TRUE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TITLE, 1, 7, 0, 0, TRUE, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_TITLE, 2, 4, 0, 0, heapId);
    GFL_BGSystemLoadScript(7);
    GFL_BGSystemSetBGEnabled(7, TRUE);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_TITLE, 3, 6, 0, 0, TRUE, heapId);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemFillChar(5, 0, 1, 0);
    GFL_BGSystemFillScriptArea(5, 0, 0, 0, 32, 32, 17);
    bg->window = BmpWindow_CreateDynamic(5, 0, 19, 32, 2, 10, 0);
    bg->bitmap = BmpWindow_GetBitmap(bg->window);
    GFL_BitmapFill(bg->bitmap, 0);
    BmpWindow_FlushMap(bg->window);
    BmpWindow_FlushChar(bg->window);
    bg->print.window = bg->window;
    bg->print.flushPending = FALSE;
    GFL_BGSystemLoadScript(5);
    bg->font = GFL_FontCreate(ARCID_FONT, 0, 0, 0, heapId);
    bg->printQueue = PrintQueue_CreateDefault(heapId);
    bg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TITLE, heapId);
    bg->stringBuffer = GFL_StringBufCreate(64, heapId);
    GFL_MessageDataLoadStringBuffer(bg->messageData, Title_Text_Empty_2, bg->stringBuffer);
    width = GFL_FontGetBlockWidth(bg->stringBuffer, bg->font, 0);
    PrintQueue_PrintColor(bg->printQueue, bg->bitmap, 128 - width / 2, 0, bg->stringBuffer, bg->font,
                          PRINT_COLOR(1, 2, 0));
    bg->unk10 = TRUE;
}

static void TitleBG_Update(TitleBG *bg, HeapID heapId) {
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GFL_BGSystemMoveBGRequest(6, BG_MOVE_SET_X, bg->scroll / 2);
    if (getGameVersion() == VERSION_BLACK2) {
        bg->scroll++;
    } else {
        bg->scroll--;
    }
}

static void TitleBG_Free(TitleBG *bg) {
    GFL_StringBufFree(bg->stringBuffer);
    GFL_MessageDataFree(bg->messageData);
    PrintQueue_Free(bg->printQueue);
    GFL_FontFree(bg->font);
    BmpWindow_Free(bg->window);
}

// The camera's frustum, for a 60 degree field of view and a 4:3 aspect
#define CAMERA_NEAR FX32_CONST(0.1)
#define CAMERA_ASPECT FX32_CONST(4.0 / 3.0)

static void TitleG3D_Init(TitleG3D *g3d, HeapID heapId) {
    u16 firstActor;
    u16 i;
    s32 j;
    s32 count;
    fx32 sin;
    fx32 cos;
    fx32 top;
    fx32 bottom;
    fx32 left;
    fx32 right;

    g3d->manager = GFL_G3DManagerCreate(7, 3, heapId);
    g3d->scene = GFL_G3DManagerNewScene(g3d->manager, &sSceneSetup);
    firstActor = GFL_G3DManagerGetSceneFirstActorIdx(g3d->manager, g3d->scene);
    for (i = 0; i < 3; i++) {
        count = sAnimationCounts[i];
        for (j = 0; j < count; j++) {
            GFL_G3DActorBindAnim(GFL_G3DManagerGetActor(g3d->manager, firstActor + i), j);
        }
    }
    sin = FX_SinIdx(DEG_TO_IDX(30));
    cos = FX_CosIdx(DEG_TO_IDX(30));
    top = FX_Div(FX_Mul(sin, CAMERA_NEAR), cos);
    bottom = -FX_Div(FX_Mul(sin, CAMERA_NEAR), cos);
    // The original divides near * aspect by FX32_ONE at run time
    right = FX_Div(FX_Mul(FX_Div(FX_Mul(CAMERA_NEAR, CAMERA_ASPECT), FX32_ONE), sin), cos);
    left = -FX_Div(FX_Mul(FX_Div(FX_Mul(CAMERA_NEAR, CAMERA_ASPECT), FX32_ONE), sin), cos);
    g3d->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_FRUSTUM, top, bottom, left, right, CAMERA_NEAR, FX32_CONST(2048),
                            CAMERA_NEAR, &sCameraPosition, &sCameraUpVector, &sCameraTarget, heapId);
    g3d->curve = GFL_G3DCurveLoadFileAll(heapId, ARCID_DEMO3D_RESOURCE, CURVE_FILE);
    g3d->light = GFL_G3DLightCreate(&sLightSetupList, heapId);
    GFL_G3DLightFlush(g3d->light);
    GFL_BGSystemSet3DBGPriority(1);
    G3X_AntiAlias(TRUE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
}

static void TitleG3D_StepCurve(TitleG3D *g3d, HeapID heapId) {
    GFL_G3DCurveFrameStep(g3d->curve, FX32_ONE);
}

static void TitleG3D_Draw(TitleG3D *g3d, HeapID heapId) {
    u16 firstActor;
    u32 i;
    u32 k;
    s32 count;
    s32 j;
    G3DActor *actor;

    firstActor = GFL_G3DManagerGetSceneFirstActorIdx(g3d->manager, g3d->scene);
    GFL_G3DCurveApplyCamera(g3d->camera, g3d->curve);
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    for (i = 0; i < 3; i++) {
        GFL_G3DSystemDrawObj(GFL_G3DManagerGetActor(g3d->manager, firstActor + i), &sTransform);
    }
    GFL_G3DSystemRequestSwapBuffers();
    for (k = 0; k < 3; k++) {
        count = sAnimationCounts[k];
        actor = GFL_G3DManagerGetActor(g3d->manager, firstActor + k);
        for (j = 0; j < count; j++) {
            GFL_G3DActorStepAnimFrameLoop(actor, j, FX32_ONE);
        }
    }
}

static void TitleG3D_Free(TitleG3D *g3d) {
    GFL_G3DCurveFree(g3d->curve);
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DLightFree(g3d->light);
    GFL_G3DManagerDeleteScene(g3d->manager, g3d->scene);
    GFL_G3DManagerFree(g3d->manager);
}

// Moves the camera and every animation to a frame
static void TitleG3D_SetFrame(TitleG3D *g3d, u32 frame) {
    fx32 frameFx = frame * FX32_ONE;
    u16 firstActor;
    u32 i;
    s32 count;
    s32 j;
    G3DActor *actor;

    GFL_G3DCurveFrameSet(g3d->curve, frameFx);
    firstActor = GFL_G3DManagerGetSceneFirstActorIdx(g3d->manager, g3d->scene);
    for (i = 0; i < 3; i++) {
        count = sAnimationCounts[i];
        actor = GFL_G3DManagerGetActor(g3d->manager, firstActor + i);
        for (j = 0; j < count; j++) {
            GFL_G3DActorSetAnimFrame(actor, j, &frameFx);
        }
    }
}

static void TitleObj_Init(TitleObj *obj, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_TITLE, heapId);
    CellActorSetup setup;

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sVRAMConfig, heapId);
    obj->unit = CellActorUnit_Create(64, 0, heapId);
    CellActorUnit_UseSystemRenderer(obj->unit);
    obj->chars = CellActorSystem_LoadChars(arc, 5, 1, 1, heapId);
    obj->palette = CellActorSystem_LoadPltt(arc, 4, 1, 0, heapId);
    obj->cellAnims = CellActorSystem_LoadCellAnims(arc, 6, 7, heapId);
    setup.x = 128;
    setup.y = 96;
    setup.sequence = 0;
    setup.bgPriority = 0;
    setup.priority = 0;
    obj->actor = CellActor_Create(obj->unit, obj->chars, obj->palette, obj->cellAnims, &setup, 1, heapId);
    CellActor_SetAutoAnim(obj->actor, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    GFL_ArcToolFree(arc);
}

static void TitleObj_Update(TitleObj *obj, HeapID heapId) {
    CellActorSystem_Draw();
}

static void TitleObj_Free(TitleObj *obj) {
    CellActorSystem_FreeChars(obj->chars);
    CellActorSystem_FreePltt(obj->palette);
    CellActorSystem_FreeCellAnims(obj->cellAnims);
    CellActorUnit_Delete(obj->unit);
    CellActorSystem_Delete();
}
