// The ROM names this file b_choice_main.c.
#include "types.h"
#include "app/ui/ui_print_message.h"
#include "battle/select/select_choice_main.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The battle's choice screen: the choices' buttons on the lower screen, which the touch screen or the keys choose
// from, the chosen button flashing before the screen fades out

#define WINDOW_MAX 14
#define ACTOR_COUNT 4

// The files of the cursor's actors
#define FILE_CURSOR_PALETTE 0x1a5
#define FILE_CURSOR_CHARS 0x1a8
#define FILE_CURSOR_CELLS 0x1a9
#define FILE_CURSOR_ANIMS 0x1aa
// The file of the positions of the cursor and the buttons, in pairs of x and y
#define FILE_POSITIONS 7
#define POSITION_COUNT 0x48

// The BGs of the lower screen
#define BG_FRAME 4
#define BG_BUTTONS 5
#define BG_FLASH 6
#define BG_TEXT 7

// The choice that flashes or flashes not, and no palette change
#define PALETTE_FLASH 6
#define PALETTE_DEFAULT (-1)
#define PALETTE_KEEP (-2)

#define TEXT_X 0x70
#define TEXT_COLOR 0x440
// The states of the choice screen
enum {
    STEP_INIT = 0,
    STEP_WAIT_WIPE = 10,
    STEP_CHOOSE = 100,
    STEP_FLASH = 110,
    STEP_FADE_OUT = 200,
    STEP_END = 10000,
};

// BattleChoiceWork's flags
#define FLAG_REFRESH 0x1
// The keys are used, so the cursor shows
#define FLAG_KEYS 0x2
// The choice was made with the keys
#define FLAG_KEY_CHOICE 0x4
#define FLAG_FLASHING 0x8

// Ends the lists of graphics to load, of windows and of actors
#define LIST_END 0xff

// What BattleChoiceMain_ReadInput read. A touch shares a value with up; its own flag tells them apart
enum {
    INPUT_NONE,
    INPUT_UP,
    INPUT_DOWN,
    INPUT_CONFIRM,
    INPUT_TOUCH = INPUT_UP,
};

typedef struct {
    BmpWindow *window;
    u8 dirty;
} BattleChoiceWindow;

// The work of the choice screen, 0xc8 bytes
typedef struct {
    BattleChoiceParam *param;
    TCBExManager *tcbManager;
    PaletteFade *paletteFade;
    PrintQueue *printQueue;
    BattleChoiceWindow windows[WINDOW_MAX];
    u32 unk80;
    CellActorUnit *unit;
    CellActor *actors[ACTOR_COUNT];
    // The cursor's palette, characters and cells
    u32 resources[3];
    int step;
    u32 flags;
    // The number of choices less 2, which picks the layout
    int layout;
    // The choice made, or -1
    int choice;
    // The choice the cursor is on
    int cursor;
    int flashStep;
    s16 flashFrame[2];
    s16 *positions;
    u16 blend;
} BattleChoiceWork;

typedef struct {
    u8 type;
    u8 fileId;
    u8 offset;
    u8 count;
} BattleChoicePaletteLoad;

typedef struct {
    u8 bg;
    u8 fileId;
    u8 offset;
    u8 unused;
} BattleChoiceBGLoad;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} BattleChoiceWindowSetup;

typedef struct {
    s16 frame;
    s16 palette;
} BattleChoiceFlashStep;

typedef struct {
    s16 x;
    s16 y;
    s16 width;
    s16 height;
} BattleChoiceRect;

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unused4;
    u8 flags;
    u8 position;
    u8 unused7;
} BattleChoiceActorSetup;

static void BattleChoiceMain_Task(TCB *tcb, void *data);
static BOOL BattleChoiceMain_Finish(TCB *tcb, BattleChoiceWork *work);
static void BattleChoiceMain_Step(BattleChoiceWork *work);
static void BattleChoiceMain_Init(BattleChoiceWork *work);
static void BattleChoiceMain_StartWipe(BattleChoiceWork *work);
static BOOL BattleChoiceMain_IsWiping(void);
static void BattleChoiceMain_StartFadeOut(BattleChoiceWork *work);
static BOOL BattleChoiceMain_IsFading(BattleChoiceWork *work);
static void BattleChoiceMain_InitBG(BattleChoiceWork *work);
static void BattleChoiceMain_FreeBG(BattleChoiceWork *work);
static void BattleChoiceMain_InitPalettes(BattleChoiceWork *work);
static BOOL BattleChoiceMain_UpdateInput(BattleChoiceWork *work);
static BOOL BattleChoiceMain_ReadInput(BattleChoiceWork *work);
static void BattleChoiceMain_LoadGraphics(BattleChoiceWork *work, int layout);
static void BattleChoiceMain_CreateWindows(BattleChoiceWork *work, int layout);
static void BattleChoiceMain_FreeWindows(BattleChoiceWork *work);
static void BattleChoiceMain_PrintText(BattleChoiceWork *work, u32 window, int x, int y, StringBuf *str, u32 align,
                                       u16 color);
static u16 BattleChoiceMain_GetAlignOffset(StringBuf *str, Font *font, u32 align);
static void BattleChoiceMain_UpdatePrint(BattleChoiceWork *work);
static s32 BattleChoiceMain_GetTouched(BattleChoiceWork *work, int layout);
static void BattleChoiceMain_PrintChoices(BattleChoiceWork *work);
static void BattleChoiceMain_InitActors(BattleChoiceWork *work);
static void BattleChoiceMain_FreeActors(BattleChoiceWork *work);
static void BattleChoiceMain_LoadActorResources(BattleChoiceWork *work);
static void BattleChoiceMain_CreateActors(BattleChoiceWork *work, u32 surface, const BattleChoiceActorSetup *setups,
                                          const s16 *resources);
static s16 BattleChoiceMain_GetPosition(BattleChoiceWork *work, u32 index);
static void BattleChoiceMain_SetCursorVisible(BattleChoiceWork *work, u32 unused, int index, BOOL visible);
static void BattleChoiceMain_UpdateCursor(BattleChoiceWork *work, BOOL show, int layout, int choice);
static void BattleChoiceMain_SetChoicePalette(BattleChoiceWork *work, int layout, int choice, int palette);
static void BattleChoiceMain_StartFlash(BattleChoiceWork *work);
static void BattleChoiceMain_UpdateFlash(BattleChoiceWork *work);
static BOOL BattleChoiceMain_IsFlashing(BattleChoiceWork *work);

static const BattleChoiceRect sBattleChoiceChoiceRects2[2] = {
    { 0, 5, 32, 4 },
    { 0, 12, 32, 4 },
};

static const BattleChoiceRect sBattleChoiceChoiceRects3[3] = {
    { 0, 2, 32, 4 },
    { 0, 8, 32, 4 },
    { 0, 14, 32, 4 },
};

static const BattleChoiceRect sBattleChoiceChoiceRects4[4] = {
    { 0, 1, 32, 4 },
    { 0, 6, 32, 4 },
    { 0, 11, 32, 4 },
    { 0, 16, 32, 4 },
};

static const BattleChoiceRect *sBattleChoiceChoiceRectTables[3] = { sBattleChoiceChoiceRects2,
                                                                    sBattleChoiceChoiceRects3,
                                                                    sBattleChoiceChoiceRects4 };

static const s16 sBattleChoiceChoicePalettes[4] = { 0, 2, 3, 4 };

// The frames of the flash of the choice made, and its palette
static const BattleChoiceFlashStep sBattleChoiceFlashSteps[4] = {
    { 1, 5 },
    { 5, PALETTE_DEFAULT },
    { 20, PALETTE_KEEP },
    { -1, -1 },
};

static const TouchRect sBattleChoiceTouchRects2[3] = {
    { 40, 72, 8, 248 },
    { 96, 128, 8, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sBattleChoiceTouchRects3[4] = {
    { 16, 48, 8, 248 },
    { 64, 96, 8, 248 },
    { 112, 144, 8, 248 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect sBattleChoiceTouchRects4[5] = {
    { 8, 40, 8, 248 }, { 48, 80, 8, 248 }, { 88, 120, 8, 248 }, { 128, 160, 8, 248 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static const TouchRect *sBattleChoiceTouchRectTables[3] = { sBattleChoiceTouchRects2, sBattleChoiceTouchRects3,
                                                            sBattleChoiceTouchRects4 };

static const BattleChoiceBGLoad sBattleChoiceScreenLoads2[3] = {
    { 7, 3, 0, 0 },
    { 6, 4, 0, 0 },
    { LIST_END, 0, 0, 0 },
};

static const BattleChoiceBGLoad sBattleChoiceScreenLoads4[3] = {
    { 7, 3, 0, 0 },
    { 6, 6, 0, 0 },
    { LIST_END, 0, 0, 0 },
};

static const BattleChoiceBGLoad sBattleChoiceCharLoads[3] = {
    { 7, 2, 0, 0 },
    { 6, 2, 0, 0 },
    { LIST_END, 0, 0, 0 },
};

static const BattleChoiceBGLoad sBattleChoiceScreenLoads3[3] = {
    { 7, 3, 0, 0 },
    { 6, 5, 0, 0 },
    { LIST_END, 0, 0, 0 },
};

// The palettes of the choices' buttons without the flash, by choice
static const BattleChoicePaletteLoad sBattleChoicePaletteLoads[2] = {
    { 4, 0, 0, 7 },
    { LIST_END, 0, 0, 0 },
};

static const BattleChoiceBGLoad *sBattleChoiceScreenLoadTables[3] = { sBattleChoiceScreenLoads2,
                                                                      sBattleChoiceScreenLoads3,
                                                                      sBattleChoiceScreenLoads4 };

static const BattleChoiceWindowSetup sBattleChoiceWindowSetups3[4] = {
    { 5, 2, 3, 28, 2, 8 },
    { 5, 2, 9, 28, 2, 8 },
    { 5, 2, 15, 28, 2, 8 },
    { LIST_END, 0, 0, 0, 0, 0 },
};

static const BattleChoiceWindowSetup sBattleChoiceWindowSetups2[3] = {
    { 5, 2, 6, 28, 2, 8 },
    { 5, 2, 13, 28, 2, 8 },
    { LIST_END, 0, 0, 0, 0, 0 },
};

static const BattleChoiceWindowSetup sBattleChoiceWindowSetups4[5] = {
    { 5, 2, 2, 28, 2, 8 },  { 5, 2, 7, 28, 2, 8 },       { 5, 2, 12, 28, 2, 8 },
    { 5, 2, 17, 28, 2, 8 }, { LIST_END, 0, 0, 0, 0, 0 },
};

static const BattleChoiceWindowSetup *sBattleChoiceWindowSetupTables[3] = { sBattleChoiceWindowSetups2,
                                                                            sBattleChoiceWindowSetups3,
                                                                            sBattleChoiceWindowSetups4 };

static const BattleChoiceActorSetup sBattleChoiceActorSetups[5] = {
    { 0, 48, 1, 0, 0, 1, 0, 0 }, { 1, 48, 1, 0, 0, 1, 0, 0 },       { 2, 48, 1, 0, 0, 1, 0, 0 },
    { 3, 48, 1, 0, 0, 1, 0, 0 }, { LIST_END, 0, 0, 0, 0, 0, 0, 0 },
};

// The cursor's palette, characters and cells in BattleChoiceWork's resources, and the number of its actors
static const s16 sBattleChoiceActorResources[5] = { 0, 1, 2, 4, 0 };

static const s16 sBattleChoiceCursorPositions4[16] = { 20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35 };

static const s16 sBattleChoiceCursorPositions3[12] = { 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19 };

static const s16 sBattleChoiceCursorPositions2[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static const s16 *sBattleChoiceCursorPositionTables[3] = { sBattleChoiceCursorPositions2, sBattleChoiceCursorPositions3,
                                                           sBattleChoiceCursorPositions4 };

void BattleChoiceMain_Start(BattleChoiceParam *param) {
    BattleChoiceWork *work = GFL_HeapAllocate(param->heapId, sizeof(BattleChoiceWork), TRUE, "b_choice_main.c", 430);
    int i;

    GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleChoiceMain_Task, work, 100);
    work->param = param;
    work->paletteFade = BattleViewEffect_GetPaletteFade();
    work->unk80 = 0;
    work->step = STEP_INIT;
    work->flags = 0;
    work->layout = work->param->count - 2;
    work->choice = -1;
    work->cursor = 0;
    for (i = 0; i < 2; i++) {
        work->flashFrame[i] = 0;
    }
    for (i = 0; i < WINDOW_MAX; i++) {
        work->windows[i].window = NULL;
    }
    BattleChoiceMain_Step(work);
}

static void BattleChoiceMain_Task(TCB *tcb, void *data) {
    BattleChoiceWork *work = data;

    if (work->param->skip == 1) {
        work->choice = 0;
        work->step = STEP_END;
    }
    BattleChoiceMain_Step(work);
    if (work->step == STEP_END) {
        if (BattleChoiceMain_Finish(tcb, work) == TRUE) {
            return;
        }
    }
    GFL_TCBExManagerUpdate(work->tcbManager);
    BattleChoiceMain_UpdatePrint(work);
}

static BOOL BattleChoiceMain_Finish(TCB *tcb, BattleChoiceWork *work) {
    if (!PrintQueue_IsEmpty(work->printQueue)) {
        if (work->param->skip == 1) {
            PrintQueue_Clear(work->printQueue);
        } else {
            return FALSE;
        }
    }
    if (!GFL_WipeIsFinished()) {
        if (work->param->skip == 1) {
            GFL_WipeForceEnd();
        } else {
            return FALSE;
        }
    }
    BattleChoiceMain_FreeActors(work);
    BattleChoiceMain_FreeBG(work);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_HeapFree(work->positions);
    BattleChoiceMain_FreeWindows(work);
    PrintQueue_Free(work->printQueue);
    work->param->done = TRUE;
    GCTX_HIDSetUsingTouch(!(work->flags & FLAG_KEY_CHOICE));
    if (work->param->result != NULL) {
        *work->param->result = work->choice;
    }
    GFL_TCBRemove(tcb);
    GFL_HeapFree(work);
    return TRUE;
}

static void BattleChoiceMain_Step(BattleChoiceWork *work) {
    switch (work->step) {
    case STEP_INIT:
        BattleChoiceMain_Init(work);
        work->step = STEP_WAIT_WIPE;
        break;
    case STEP_WAIT_WIPE:
        if (!BattleChoiceMain_IsWiping()) {
            work->step = STEP_CHOOSE;
        }
        break;
    case STEP_CHOOSE:
        if (!BattleChoiceMain_UpdateInput(work)) {
            BattleChoiceMain_StartFlash(work);
            work->step = STEP_FLASH;
        }
        break;
    case STEP_FLASH:
        BattleChoiceMain_UpdateFlash(work);
        if (!BattleChoiceMain_IsFlashing(work)) {
            work->step = STEP_FADE_OUT;
            BattleChoiceMain_StartFadeOut(work);
        }
        break;
    case STEP_FADE_OUT:
        if (!BattleChoiceMain_IsFading(work)) {
            work->step = STEP_END;
            G2S_BlendNone();
            GXS_SetVisibleWnd(GX_WNDMASK_NONE);
        }
        break;
    case STEP_END:
        break;
    }
}

static void BattleChoiceMain_Init(BattleChoiceWork *work) {
    G2S_BlendNone();
    GXS_SetMasterBrightness(-16);
    work->tcbManager = GFL_TCBExManagerCreate(work->param->heapId, work->param->heapId, 1, 4);
    work->printQueue = PrintQueue_CreateDefault(work->param->heapId);
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_B_CHOICE, FILE_POSITIONS, work->param->heapId);
    BattleChoiceMain_InitBG(work);
    BattleChoiceMain_LoadGraphics(work, work->layout);
    BattleChoiceMain_CreateWindows(work, work->layout);
    BattleChoiceMain_PrintChoices(work);
    BattleChoiceMain_InitActors(work);
    BattleChoiceMain_StartWipe(work);
    BattleChoiceMain_InitPalettes(work);
    work->unk80 = 1;
    if (!GCTX_HIDIsUsingTouch()) {
        work->flags |= FLAG_KEYS;
        work->flags |= FLAG_REFRESH;
    }
}

static void BattleChoiceMain_StartWipe(BattleChoiceWork *work) {
    GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->param->heapId);
}

static BOOL BattleChoiceMain_IsWiping(void) {
    BOOL wiping = TRUE;

    if (GFL_WipeIsFinished() == TRUE) {
        wiping = FALSE;
    }
    return wiping;
}

static void BattleChoiceMain_StartFadeOut(BattleChoiceWork *work) {
    PaletteFade_StartFade(work->paletteFade, 10, 0xffff, 0, 0, 16, 0, BattleViewEffect_GetTCBManager());
}

static BOOL BattleChoiceMain_IsFading(BattleChoiceWork *work) {
    BOOL fading = TRUE;

    if (PaletteFade_GetActiveMask(work->paletteFade) == 0) {
        fading = FALSE;
    }
    return fading;
}

static void BattleChoiceMain_InitBG(BattleChoiceWork *work) {
    BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

    GFL_BGSystemSetLCDConfigForEngine(&lcdConfig, BGSYS_ENGINE_SUB);
    BGSetup bgText = { 0,
                       0,
                       0x800,
                       0,
                       BGRES_256x256,
                       GX_BG_COLORMODE_16,
                       GX_BG_SCRBASE(0xc800),
                       GX_BG_CHARBASE(0x0000),
                       0x8000,
                       GX_BG_EXTPLTT_23,
                       3,
                       GX_BG_AREAOVER_XLU,
                       FALSE };
    GFL_BGSystemCreateBG(BG_TEXT, &bgText, BGMODE_TEXT);
    BGSetup bgFlash = { 0,
                        0,
                        0x800,
                        0,
                        BGRES_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE(0xe800),
                        GX_BG_CHARBASE(0x18000),
                        0x8000,
                        GX_BG_EXTPLTT_23,
                        2,
                        GX_BG_AREAOVER_XLU,
                        FALSE };
    GFL_BGSystemCreateBG(BG_FLASH, &bgFlash, BGMODE_TEXT);
    BGSetup bgButtons = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x10000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          1,
                          GX_BG_AREAOVER_XLU,
                          FALSE };
    GFL_BGSystemCreateBG(BG_BUTTONS, &bgButtons, BGMODE_TEXT);
    GFL_BGSystemClearScript(BG_BUTTONS);
    BGSetup bgFrame = { 0,
                        0,
                        0x800,
                        0,
                        BGRES_256x256,
                        GX_BG_COLORMODE_16,
                        GX_BG_SCRBASE(0xf000),
                        GX_BG_CHARBASE(0x8000),
                        0x4000,
                        GX_BG_EXTPLTT_01,
                        0,
                        GX_BG_AREAOVER_XLU,
                        FALSE };
    GFL_BGSystemCreateBG(BG_FRAME, &bgFrame, BGMODE_TEXT);
    GFL_BGSystemClearScript(BG_FRAME);
    GFL_BGSystemClearCharCore(BG_BUTTONS, 0x20, 0, work->param->heapId);
    GFL_BGSystemClearCharCore(BG_FRAME, 0x20, 0, work->param->heapId);
    GFL_BGSystemQueueScriptLoad(BG_BUTTONS);
    GFL_BGSystemQueueScriptLoad(BG_FRAME);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_ALL, TRUE);
}

static void BattleChoiceMain_FreeBG(BattleChoiceWork *work) {
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_ALL, FALSE);
    GFL_BGSystemReleaseBG(BG_FRAME);
    GFL_BGSystemReleaseBG(BG_BUTTONS);
    GFL_BGSystemReleaseBG(BG_FLASH);
    GFL_BGSystemReleaseBG(BG_TEXT);
}

static void BattleChoiceMain_InitPalettes(BattleChoiceWork *work) {
    PaletteFade_LoadFromVRAM(work->paletteFade, 1, 0, 0xe0);
    PaletteFade_LoadNCLR(work->paletteFade, ARCID_FONT, 6, work->param->heapId, 1, 0x20, 0x80);
    GFL_NetSetIconScreen(FALSE, work->param->heapId);
    PaletteFade_LoadFromVRAM(work->paletteFade, 3, 0, 0x20);
    PaletteFade_LoadFromVRAM(work->paletteFade, 3, 0xe0, 0x20);
    PaletteFade_StartFade(work->paletteFade, 10, 0xffff, 0, 16, 0, 0, BattleViewEffect_GetTCBManager());
}

static BOOL BattleChoiceMain_UpdateInput(BattleChoiceWork *work) {
    return BattleChoiceMain_ReadInput(work);
}

// Returns whether the player is still choosing
static BOOL BattleChoiceMain_ReadInput(BattleChoiceWork *work) {
    s32 touchIndex = 0;
    BOOL touched = FALSE;
    BOOL choosing = TRUE;
    u32 input = INPUT_NONE;
    BOOL refresh = FALSE;

    if (work->flags & FLAG_REFRESH) {
        refresh = TRUE;
        work->flags &= ~FLAG_REFRESH;
    }
    if (!refresh) {
        touchIndex = BattleChoiceMain_GetTouched(work, work->layout);
        if (touchIndex >= 0 && touchIndex < work->layout + 2) {
            input = INPUT_TOUCH;
            touched = TRUE;
        }
        if (input == INPUT_NONE) {
            if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
                input = INPUT_UP;
            } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
                input = INPUT_DOWN;
            } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
                input = INPUT_CONFIRM;
            }
        }
    }
    if (input != INPUT_NONE) {
        if (!touched) {
            if (work->flags & FLAG_KEYS) {
                if (input == INPUT_UP) {
                    if (work->cursor != 0) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->cursor--;
                    if (work->cursor < 0) {
                        work->cursor = 0;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_DOWN) {
                    if (work->cursor != work->layout + 1) {
                        GFL_SoundSEPlay(SEQ_SE_SELECT1);
                    }
                    work->cursor++;
                    if (work->cursor > work->layout + 1) {
                        work->cursor = work->layout + 1;
                    }
                    refresh = TRUE;
                } else if (input == INPUT_CONFIRM) {
                    work->choice = work->cursor;
                    choosing = FALSE;
                    work->flags |= FLAG_KEY_CHOICE;
                    GFL_SoundSEPlay(SEQ_SE_DECIDE2);
                    refresh = TRUE;
                }
            } else {
                work->flags |= FLAG_KEYS;
                refresh = TRUE;
            }
        } else {
            choosing = FALSE;
            work->choice = touchIndex;
            GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            refresh = TRUE;
        }
    }
    if (refresh == TRUE) {
        BattleChoiceMain_UpdateCursor(work, choosing, work->layout, work->cursor);
    }
    return choosing;
}

static void BattleChoiceMain_LoadGraphics(BattleChoiceWork *work, int layout) {
    int i;
    const BattleChoicePaletteLoad *paletteLoad = sBattleChoicePaletteLoads;
    const BattleChoiceBGLoad *charLoad = sBattleChoiceCharLoads;
    const BattleChoiceBGLoad *screenLoad = sBattleChoiceScreenLoadTables[layout];
    u32 heapId = work->param->heapId;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_B_CHOICE, HEAPID_TAIL(heapId));

    for (i = 0; i < 8; i++) {
        if (paletteLoad->type == LIST_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, paletteLoad->fileId, paletteLoad->type, paletteLoad->offset,
                                    paletteLoad->count * 0x20, heapId);
        paletteLoad++;
    }
    for (i = 0; i < 8; i++) {
        if (charLoad->bg == LIST_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, charLoad->fileId, charLoad->bg, charLoad->offset, 0, FALSE, heapId);
        charLoad++;
    }
    for (i = 0; i < 8; i++) {
        if (screenLoad->bg == LIST_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screenLoad->fileId, screenLoad->bg, screenLoad->offset, 0, FALSE,
                                                  heapId);
        screenLoad++;
    }
    GFL_ArcToolFree(arc);
}

static void BattleChoiceMain_CreateWindows(BattleChoiceWork *work, int layout) {
    int i;
    const BattleChoiceWindowSetup *setup = sBattleChoiceWindowSetupTables[layout];

    for (i = 0; i < WINDOW_MAX; i++) {
        if (setup->bg == LIST_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
        setup++;
    }
}

static void BattleChoiceMain_FreeWindows(BattleChoiceWork *work) {
    int i;

    for (i = 0; i < WINDOW_MAX; i++) {
        if (work->windows[i].window != NULL) {
            BmpWindow_Free(work->windows[i].window);
            work->windows[i].window = NULL;
        }
    }
}

static void BattleChoiceMain_PrintText(BattleChoiceWork *work, u32 window, int x, int y, StringBuf *str, u32 align,
                                       u16 color) {
    u16 offset = BattleChoiceMain_GetAlignOffset(str, work->param->font, align);
    PrintQueue *printQueue = work->printQueue;

    PrintQueue_PrintColor(printQueue, BmpWindow_GetBitmap(work->windows[window].window), x - offset, y, str,
                          work->param->font, color);
    work->windows[window].dirty = TRUE;
}

static u16 BattleChoiceMain_GetAlignOffset(StringBuf *str, Font *font, u32 align) {
    if (align == PRINT_ALIGN_RIGHT) {
        return GFL_FontGetBlockWidth(str, font, 0);
    }
    if (align == PRINT_ALIGN_CENTER) {
        return GFL_FontGetBlockWidth(str, font, 0) >> 1;
    }
    return 0;
}

static void BattleChoiceMain_UpdatePrint(BattleChoiceWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WINDOW_MAX; i++) {
        PrintQueue *printQueue = work->printQueue;

        if (work->windows[i].dirty) {
            if (!PrintQueue_IsBitmapPending(printQueue, BmpWindow_GetBitmap(work->windows[i].window))) {
                BmpWindow_FlushChar(work->windows[i].window);
                work->windows[i].dirty = FALSE;
            }
        }
    }
}

static s32 BattleChoiceMain_GetTouched(BattleChoiceWork *work, int layout) {
    return GFL_HIDGetTouchPressedRect(sBattleChoiceTouchRectTables[layout]);
}

static void BattleChoiceMain_PrintChoices(BattleChoiceWork *work) {
    int i;

    for (i = 0; i < work->param->count; i++) {
        if (work->param->strs[i] != NULL) {
            BattleChoiceMain_PrintText(work, i, TEXT_X, 0, work->param->strs[i], PRINT_ALIGN_CENTER, TEXT_COLOR);
        }
    }
}

static void BattleChoiceMain_InitActors(BattleChoiceWork *work) {
    int i;

    work->unit = CellActorUnit_Create(ACTOR_COUNT, 0, HEAPID_TAIL(work->param->heapId));
    BattleChoiceMain_LoadActorResources(work);
    BattleChoiceMain_CreateActors(work, CELL_ACTOR_SURFACE_SUB, sBattleChoiceActorSetups, sBattleChoiceActorResources);
    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_SetPalette(work->actors[i], 0, TRUE);
    }
}

static void BattleChoiceMain_FreeActors(BattleChoiceWork *work) {
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(work->actors[i]);
    }
    CellActorSystem_FreePltt(work->resources[0]);
    CellActorSystem_FreeChars(work->resources[1]);
    CellActorSystem_FreeCellAnims(work->resources[2]);
    CellActorUnit_Delete(work->unit);
}

static void BattleChoiceMain_LoadActorResources(BattleChoiceWork *work) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->param->heapId));

    work->resources[0] = CellActorSystem_LoadPlttRange(arc, FILE_CURSOR_PALETTE, 1, 0, 4, 1, work->param->heapId);
    work->resources[2] = CellActorSystem_LoadCellAnims(arc, FILE_CURSOR_CELLS, FILE_CURSOR_ANIMS, work->param->heapId);
    work->resources[1] = CellActorSystem_LoadChars(arc, FILE_CURSOR_CHARS, FALSE, 1, work->param->heapId);
    GFL_ArcToolFree(arc);
}

static void BattleChoiceMain_CreateActors(BattleChoiceWork *work, u32 surface, const BattleChoiceActorSetup *setups,
                                          const s16 *resources) {
    int i;
    CellActorUnit *unit = work->unit;
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    CellActor **actors = work->actors;
    s16 palette = resources[0];
    s16 chars = resources[1];
    s16 cells = resources[2];
    s16 count = resources[3];
    for (i = 0; i < count; i++) {
        if (setups->sequence == LIST_END) {
            break;
        }
        u32 position = setups->position * 2;
        s16 x = BattleChoiceMain_GetPosition(work, position);
        s16 y = BattleChoiceMain_GetPosition(work, position + 1);
        BOOL visible;
        BOOL animated;

        setup.x = x;
        setup.y = y;
        setup.sequence = setups->sequence;
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        actors[i] = CellActor_Create(unit, work->resources[chars], work->resources[palette], work->resources[cells],
                                     &setup, surface, work->param->heapId);
        visible = FALSE;
        if (setups->visible == 1) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        animated = FALSE;
        if (setups->flags & 1) {
            animated = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], animated);
        if (setups->flags & 2) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (setups->flags & 4) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        setups++;
    }
}

static s16 BattleChoiceMain_GetPosition(BattleChoiceWork *work, u32 index) {
    if (index >= POSITION_COUNT) {
        return 0;
    }
    return work->positions[index];
}

static void BattleChoiceMain_SetCursorVisible(BattleChoiceWork *work, u32 unused, int index, BOOL visible) {
    if (index < ACTOR_COUNT) {
        CellActor_SetVisible(work->actors[index], visible);
    }
}

static void BattleChoiceMain_UpdateCursor(BattleChoiceWork *work, BOOL show, int layout, int choice) {
    const s16 *positions = sBattleChoiceCursorPositionTables[layout];
    CellActorPosition pos;
    int i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        BattleChoiceMain_SetCursorVisible(work, 0, i, show);
    }
    if (show == TRUE) {
        const s16 *indices = positions + choice * 4;

        for (i = 0; i < ACTOR_COUNT; i++) {
            s16 index = indices[i];

            pos.x = BattleChoiceMain_GetPosition(work, (u32)index * 2);
            pos.y = BattleChoiceMain_GetPosition(work, index * 2 + 1);
            CellActor_SetSurfacePosition(work->actors[i], &pos, CELL_ACTOR_SURFACE_SUB);
        }
    }
}

static void BattleChoiceMain_SetChoicePalette(BattleChoiceWork *work, int layout, int choice, int palette) {
    s16 choicePalette;
    const BattleChoiceRect *rects = sBattleChoiceChoiceRectTables[layout];
    s16 x = rects[choice].x;
    s16 y = rects[choice].y;
    s16 width = rects[choice].width;
    s16 height = rects[choice].height;

    choicePalette = palette;
    if (choicePalette == PALETTE_DEFAULT) {
        choicePalette = sBattleChoiceChoicePalettes[choice];
    }
    GFL_BGSystemSetScriptPaletteNumber(BG_FLASH, x, y, width, height, choicePalette);
    GFL_BGSystemLoadScript(BG_FLASH);
}

static void BattleChoiceMain_StartFlash(BattleChoiceWork *work) {
    int i = 0;

    work->flags |= FLAG_FLASHING;
    work->flashFrame[0] = 0;
    work->flashStep = 0;
    if (work->layout + 2 > 0) {
        do {
            if (i != work->choice) {
                BattleChoiceMain_SetChoicePalette(work, work->layout, i, PALETTE_FLASH);
            }
            i++;
        } while (i < work->layout + 2);
    }
    BattleChoiceMain_UpdateFlash(work);
}

static void BattleChoiceMain_UpdateFlash(BattleChoiceWork *work) {
    const TouchRect *rects;
    u16 blend;

    if (!(work->flags & FLAG_FLASHING)) {
        return;
    }
    work->flashFrame[0]++;
    if (work->flashFrame[0] == sBattleChoiceFlashSteps[work->flashStep].frame) {
        if (sBattleChoiceFlashSteps[work->flashStep].palette != PALETTE_KEEP) {
            BattleChoiceMain_SetChoicePalette(work, work->layout, work->choice,
                                              sBattleChoiceFlashSteps[work->flashStep].palette);
        }
        work->flashStep++;
        if (sBattleChoiceFlashSteps[work->flashStep].frame == -1) {
            work->flags &= ~FLAG_FLASHING;
            work->flashFrame[0] = 0;
        }
    }
    rects = sBattleChoiceTouchRectTables[work->layout];
    if (work->blend < 16) {
        work->blend++;
    }
    blend = work->blend;
    G2x_SetBlendAlpha_(REG_DB_BLDCNT_ADDR, 6, 0x39, 16 - blend, blend + 15);
    G2S_SetWnd0InsidePlane(0x1f, FALSE);
    if (work->blend > 10) {
        G2S_SetWndOutsidePlane(0x1d, TRUE);
    } else {
        G2S_SetWndOutsidePlane(0x1f, TRUE);
    }
    GXS_SetVisibleWnd(GX_WNDMASK_W0);
    G2S_SetWnd0Position(0, rects[work->choice].top, 255, rects[work->choice].bottom);
}

static BOOL BattleChoiceMain_IsFlashing(BattleChoiceWork *work) {
    BOOL flashing = FALSE;

    if (work->flags & FLAG_FLASHING) {
        flashing = TRUE;
    }
    return flashing;
}
