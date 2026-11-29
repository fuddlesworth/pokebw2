#include "types.h"
#include "communication/irc/irc_app_bar.h"
#include "communication/irc/irc_compatibility_menu.h"
#include "communication/irc/irc_compatible.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_fade.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_log.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"
#include "text/system/ir_compat_menu.h"

// The first screen of the compatibility checker: its graphics, its windows, the two buttons, the hearts that float up
// the background and the steps of the screen, which also make the link with the other player. The ROM has no string for
// the file, so the name is a guess. Names are ours

#define BG_COUNT 8
#define CELL_ACTOR_COUNT 32
#define HEART_COUNT 30
#define BUTTON_COUNT_MAX 4

// The actor of the sprite behind the hearts
#define ACTOR_BACKGROUND (CELL_ACTOR_COUNT - 1)

// The frames that the title scrolls in for, and the frames the connection is shown for
#define SCROLL_FRAMES 120
#define SCROLL_DISTANCE 0x58
#define CONNECTED_FRAMES 60
#define FINISH_FRAMES 30

// The steps of the proc's main function
enum {
    MAIN_START,
    MAIN_FADE_IN,
    MAIN_WAIT_FADE_IN,
    MAIN_RUN,
    MAIN_FADE_OUT,
    MAIN_WAIT_FADE_OUT,
    MAIN_END,
};

// The buttons of the menu, and none chosen
enum {
    MENU_BUTTON_CHECK,
    MENU_BUTTON_RANKING,
    MENU_BUTTON_NONE,
};

// The steps of IrcCompatibilityMenu_StepMenu, _StepFinish, _StepReturn and _StepCancel
enum {
    MENU_INIT,
    MENU_WAIT_CHOICE,
    MENU_START_CONNECT,
};

enum {
    FINISH_WAIT,
    FINISH_DONE,
};

enum {
    RETURN_PRINT,
    RETURN_END_NET,
    RETURN_BACK_TO_MENU,
};

enum {
    CANCEL_INIT,
    CANCEL_END_NET,
    CANCEL_FINISH,
};

// What a button does while it is touched
enum {
    BUTTONS_IDLE,
    BUTTONS_FLASH,
};

// The steps of IrcCompatibilityMenu_StepConnect
enum {
    CONNECT_RESET,
    CONNECT_START_NET,
    CONNECT_START_NEGOTIATION,
    CONNECT_PRINT_CHECKING,
    CONNECT_SYNC,
    CONNECT_EXCHANGE_PROFILES,
    CONNECT_EXCHANGE_IDS,
    CONNECT_UNUSED,
    CONNECT_SEND_SELECTION,
    CONNECT_POLL_SELECTION,
    CONNECT_SEND_PING,
    CONNECT_POLL_PING,
    CONNECT_SEND_COUNT,
    CONNECT_EXCHANGE_IDS_LAST,
    CONNECT_WAIT_CONNECTED,
    CONNECT_WAIT_FINISH,
};

typedef struct {
    CellActorUnit *unit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    CellActor *actors[CELL_ACTOR_COUNT];
} IrcCompatibilityMenuCellActor;

typedef struct {
    IrcCompatibilityMenuCellActor cellActor;
    TCB *vblankTask;
} IrcCompatibilityMenuGraphic;

typedef struct {
    // The characters of the window frame
    u32 frameChars;
    TCB *vblankTask;
} IrcCompatibilityMenuBG;

typedef struct {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    WordSet *wordSet;
} IrcCompatibilityMenuText;

typedef struct {
    BmpWindow *window;
    PrintWindow printWindow;
    StringBuf *stringBuffer;
    u16 color;
} IrcCompatibilityMenuWindow;

// A button: the message on it, and its place in tiles
typedef struct {
    u16 messageId;
    u16 x;
    u16 y;
    u16 width;
    u16 height;
    u16 palette;
} IrcCompatibilityMenuButtonDef;

typedef struct {
    ButtonManager *manager;
    BmpWindow *windows[BUTTON_COUNT_MAX];
    TouchRect rects[BUTTON_COUNT_MAX + 1];
    const IrcCompatibilityMenuButtonDef *defs;
    u16 count;
    u16 bg;
    // The button that was touched
    u16 touched;
    // Whether the touched button has flashed
    u16 pressed;
    u16 state;
    u16 frame;
    BOOL enabled;
} IrcCompatibilityMenuButtons;

// A value that goes from one number to another in steps, in fixed point
typedef struct {
    int current;
    int start;
    int end;
    int step;
    int frame;
    int duration;
} IrcCompatibilityMenuEase;

// How the title scrolls in
typedef struct {
    IrcCompatibilityMenuEase ease;
    BOOL active;
} IrcCompatibilityMenuScroll;

// A heart sprite that floats up from below the screen and starts again once it is out of sight
typedef struct {
    int x;
    int y;
    int startX;
    int startY;
    u32 frame;
    u32 duration;
    CellActor *actor;
} IrcCompatibilityMenuHeart;

// A heart for each player the trainer has logged
typedef struct {
    IrcCompatibilityMenuHeart hearts[HEART_COUNT];
    u32 timer;
    u16 activeCount;
    u16 count;
} IrcCompatibilityMenuHearts;

typedef struct IrcCompatibilityMenuWork IrcCompatibilityMenuWork;
typedef void (*IrcCompatibilityMenuStepFunction)(IrcCompatibilityMenuWork *work, u16 *state);

struct IrcCompatibilityMenuWork {
    IrcCompatibilityMenuGraphic graphic;
    IrcCompatibilityMenuBG bg;
    IrcCompatibilityMenuText text;
    // The message of the step
    IrcCompatibilityMenuWindow messageWindow;
    IrcCompatibilityMenuButtons buttons;
    IrcCompatibilityMenuScroll scroll;
    IrcCompatibilityMenuHearts hearts;
    IrcAppBar *button;
    // The title
    IrcCompatibilityMenuWindow titleWindow;
    IrcCompatibilityMenuStepFunction step;
    u16 stepState;
    u16 timer;
    BOOL stepDone;
    IrcCompatibleParam0 *param;
    u32 startTime;
    // The button that was chosen
    int choice;
    // How long the choice took
    int choiceTime;
    u32 counter;
    BOOL choiceSent;
};

static BOOL IrcCompatibilityMenu_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatibilityMenu_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatibilityMenu_Main(GameProc *proc, u32 *state, void *param, void *work);
static void IrcCompatibilityMenuGraphic_Create(IrcCompatibilityMenuGraphic *graphic, HeapID heapId);
static void IrcCompatibilityMenuGraphic_Free(IrcCompatibilityMenuGraphic *graphic);
static void IrcCompatibilityMenuGraphic_Update(IrcCompatibilityMenuGraphic *graphic);
static CellActor *IrcCompatibilityMenuGraphic_GetActor(IrcCompatibilityMenuGraphic *graphic, int index);
static CellActorUnit *IrcCompatibilityMenuGraphic_GetUnit(IrcCompatibilityMenuGraphic *graphic);
static void IrcCompatibilityMenuGraphic_VBlank(TCB *tcb, void *data);
static void IrcCompatibilityMenuBG_Init(IrcCompatibilityMenuBG *bg, HeapID heapId);
static void IrcCompatibilityMenuBG_Free(IrcCompatibilityMenuBG *bg);
static void IrcCompatibilityMenuBG_VBlank(TCB *tcb, void *data);
static void IrcCompatibilityMenuCellActor_Init(IrcCompatibilityMenuCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void IrcCompatibilityMenuCellActor_Free(IrcCompatibilityMenuCellActor *cellActor);
static void IrcCompatibilityMenuCellActor_Update(IrcCompatibilityMenuCellActor *cellActor);
static void IrcCompatibilityMenuCellActor_VBlank(IrcCompatibilityMenuCellActor *cellActor);
static CellActor *IrcCompatibilityMenuCellActor_GetActor(IrcCompatibilityMenuCellActor *cellActor, int index);
static CellActorUnit *IrcCompatibilityMenuCellActor_GetUnit(IrcCompatibilityMenuCellActor *cellActor);
static void IrcCompatibilityMenuText_Init(IrcCompatibilityMenuText *text, HeapID heapId);
static void IrcCompatibilityMenuText_Free(IrcCompatibilityMenuText *text);
static BOOL IrcCompatibilityMenuText_Update(IrcCompatibilityMenuText *text);
static Font *IrcCompatibilityMenuText_GetFont(IrcCompatibilityMenuText *text);
static PrintQueue *IrcCompatibilityMenuText_GetQueue(IrcCompatibilityMenuText *text);
static MessageData *IrcCompatibilityMenuText_GetMessageData(IrcCompatibilityMenuText *text);
static void IrcCompatibilityMenuWindow_Init(IrcCompatibilityMenuWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                            u8 palette, HeapID heapId);
static void IrcCompatibilityMenuWindow_InitWithColor(IrcCompatibilityMenuWindow *win, u8 bg, u8 x, u8 y, u8 width,
                                                     u8 height, u8 palette, u16 color, u8 fromEnd, HeapID heapId);
static void IrcCompatibilityMenuWindow_Free(IrcCompatibilityMenuWindow *win);
static BOOL IrcCompatibilityMenuWindow_Flush(IrcCompatibilityMenuWindow *win, IrcCompatibilityMenuText *text);
static void IrcCompatibilityMenuWindow_PrintMessage(IrcCompatibilityMenuWindow *win, IrcCompatibilityMenuText *text,
                                                    u32 messageId, int x, s16 y);
static void IrcCompatibilityMenuWindow_PrintMessageCentered(IrcCompatibilityMenuWindow *win,
                                                            IrcCompatibilityMenuText *text, u32 messageId);
static void IrcCompatibilityMenu_SetStep(IrcCompatibilityMenuWork *work, IrcCompatibilityMenuStepFunction step);
static void IrcCompatibilityMenu_SetStepDone(IrcCompatibilityMenuWork *work);
static void IrcCompatibilityMenu_StepConnect(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_StepMenu(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_StepFinish(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_StepReturn(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_StepCancel(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_StepPeerStarted(IrcCompatibilityMenuWork *work, u16 *state);
static void IrcCompatibilityMenu_UpdateAll(IrcCompatibilityMenuWork *work);
static void IrcCompatibilityMenuButtons_Init(IrcCompatibilityMenuButtons *buttons, u8 bg,
                                             const IrcCompatibilityMenuButtonDef *defs, u16 count,
                                             IrcCompatibilityMenuText *text, HeapID heapId);
static void IrcCompatibilityMenuButtons_Free(IrcCompatibilityMenuButtons *buttons);
static void IrcCompatibilityMenuButtons_Update(IrcCompatibilityMenuButtons *buttons);
static void IrcCompatibilityMenuButtons_SetEnabled(IrcCompatibilityMenuButtons *buttons, BOOL enabled);
static BOOL IrcCompatibilityMenuButtons_IsTouched(IrcCompatibilityMenuButtons *buttons);
static BOOL IrcCompatibilityMenuButtons_GetResult(IrcCompatibilityMenuButtons *buttons, int *result);
static void IrcCompatibilityMenuButtons_Reset(IrcCompatibilityMenuButtons *buttons);
static void IrcCompatibilityMenuButtons_Callback(u32 button, u32 event, void *work);
static void IrcCompatibilityMenuScroll_Init(IrcCompatibilityMenuScroll *scroll, HeapID heapId);
static void IrcCompatibilityMenuScroll_Free(IrcCompatibilityMenuScroll *scroll);
static void IrcCompatibilityMenuScroll_Update(IrcCompatibilityMenuScroll *scroll);
static void IrcCompatibilityMenuScroll_Start(IrcCompatibilityMenuScroll *scroll);
static void IrcCompatibilityMenuHeart_Init(IrcCompatibilityMenuHeart *heart, CellActor *actor, BOOL isSpecial,
                                           HeapID heapId);
static void IrcCompatibilityMenuHeart_Free(IrcCompatibilityMenuHeart *heart);
static void IrcCompatibilityMenuHeart_Update(IrcCompatibilityMenuHeart *heart);
static void IrcCompatibilityMenuHeart_Reset(IrcCompatibilityMenuHeart *heart);
static void IrcCompatibilityMenuHearts_Init(IrcCompatibilityMenuHearts *hearts, IrcCompatibilityMenuGraphic *graphic,
                                            TrainerLogSave *log, HeapID heapId);
static void IrcCompatibilityMenuHearts_Free(IrcCompatibilityMenuHearts *hearts);
static void IrcCompatibilityMenuHearts_Update(IrcCompatibilityMenuHearts *hearts);
static void IrcCompatibilityMenuEase_Start(IrcCompatibilityMenuEase *ease, int from, int to, int frames);
static BOOL IrcCompatibilityMenuEase_Update(IrcCompatibilityMenuEase *ease);

const GameProcFunctions IRC_COMPATIBILITY_MENU_PROC_FUNCTIONS = {
    IrcCompatibilityMenu_Init,
    IrcCompatibilityMenu_Main,
    IrcCompatibilityMenu_Exit,
};

static const BGSystemLCDConfig sIrcCompatibilityMenuLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_1,
                                                                  GX_BG0_AS_2D };

static const IrcCompatibilityMenuButtonDef sIrcCompatibilityMenuButtonDefs[2] = {
    { IrCompatMenu_Text_BeginCheck, 3, 2, 26, 5, 11 },
    { IrCompatMenu_Text_Ranking, 3, 14, 26, 5, 4 },
};

static const u32 sIrcCompatibilityMenuBGModes[BG_COUNT] = { BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT,
                                                            BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT, BGMODE_AFFINE };

static const u32 sIrcCompatibilityMenuBGs[BG_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static const BGSystemVRAMConfig sIrcCompatibilityMenuVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSetup sIrcCompatibilityMenuBGSetups[BG_COUNT] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x08000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x1000, 0, BGRES_256x512, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x2000), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x1000, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x3000), GX_BG_CHARBASE(0x14000), 0x4000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
};

static BOOL IrcCompatibilityMenu_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityMenuWork *work;
    IrcCompatibleParam0 *menuParam = param;
    SaveControl *save;
    TrainerLogSave *log;
    CellActorUnit *unit;
    Font *font;
    PrintQueue *queue;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_COMPATIBILITY_MENU, 0x40000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcCompatibilityMenuWork), HEAPID_IRC_COMPATIBILITY_MENU);
    MI_CpuFill8(work, 0, sizeof(IrcCompatibilityMenuWork));
    work->param = menuParam;
    IrcCompatibilityMenuText_Init(&work->text, HEAPID_IRC_COMPATIBILITY_MENU);
    IrcCompatibilityMenuGraphic_Create(&work->graphic, HEAPID_IRC_COMPATIBILITY_MENU);
    IrcCompatibilityMenuBG_Init(&work->bg, HEAPID_IRC_COMPATIBILITY_MENU);
    if (work->param->gsys != NULL) {
        GSYS_GetGameCommSystem(work->param->gsys);
    }
    IrcCompatibilityMenuButtons_Init(&work->buttons, 2, sIrcCompatibilityMenuButtonDefs, 2, &work->text,
                                     HEAPID_IRC_COMPATIBILITY_MENU);
    IrcCompatibilityMenuWindow_Init(&work->messageWindow, 5, 1, 18, 30, 5, 8, HEAPID_IRC_COMPATIBILITY_MENU);
    BmpWindow_DrawFrame(work->messageWindow.window, 0, (u16)work->bg.frameChars, 6);
    IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text, IrCompatMenu_Text_TapMenuTouchScreen, 0,
                                            0);
    IrcCompatibilityMenuWindow_InitWithColor(&work->titleWindow, 7, 6, 3, 20, 5, 8, 1, TRUE,
                                             HEAPID_IRC_COMPATIBILITY_MENU);
    IrcCompatibilityMenuWindow_PrintMessageCentered(&work->titleWindow, &work->text, IrCompatMenu_Text_FeelingCheck);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_X, 0x1000);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_Y, 0x1000);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_X, 0x80);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_Y, 0x28);
    IrcCompatibilityMenuScroll_Init(&work->scroll, HEAPID_IRC_COMPATIBILITY_MENU);
    if (work->param->gsys != NULL) {
        save = GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys));
    } else {
        save = SaveControl_GetInstance();
    }
    log = TrainerLogSave_Get(save);
    IrcCompatibilityMenuHearts_Init(&work->hearts, &work->graphic, log, HEAPID_IRC_COMPATIBILITY_MENU);
    unit = IrcCompatibilityMenuGraphic_GetUnit(&work->graphic);
    font = IrcCompatibilityMenuText_GetFont(&work->text);
    queue = IrcCompatibilityMenuText_GetQueue(&work->text);
    work->button = IrcAppBar_Create(2, unit, 0, 14, 0, 2, font, queue, HEAPID_IRC_COMPATIBILITY_MENU);
    switch (work->param->visit) {
    case IRC_COMPATIBILITY_VISIT_FIRST:
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepMenu);
        break;
    case IRC_COMPATIBILITY_VISIT_AGAIN:
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepReturn);
        break;
    case IRC_COMPATIBILITY_VISIT_AFTER_RESULT:
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepMenu);
        break;
    }
    GFL_SoundBGMStopImmediate();
    CompatibleIrcSystem_SetCount(work->param->sys, 0);
    return TRUE;
}

static BOOL IrcCompatibilityMenu_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityMenuWork *work = data;

    IrcAppBar_Free(work->button);
    IrcCompatibilityMenuHearts_Free(&work->hearts);
    IrcCompatibilityMenuScroll_Free(&work->scroll);
    IrcCompatibilityMenuButtons_Free(&work->buttons);
    IrcCompatibilityMenuWindow_Free(&work->titleWindow);
    IrcCompatibilityMenuWindow_Free(&work->messageWindow);
    IrcCompatibilityMenuBG_Free(&work->bg);
    IrcCompatibilityMenuGraphic_Free(&work->graphic);
    IrcCompatibilityMenuText_Free(&work->text);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_COMPATIBILITY_MENU);
    return TRUE;
}

static BOOL IrcCompatibilityMenu_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityMenuWork *work = data;

    switch (*state) {
    case MAIN_START:
        *state = MAIN_FADE_IN;
        break;
    case MAIN_FADE_IN:
        GFL_FadeSet(3, 16, 0, 0);
        *state = MAIN_WAIT_FADE_IN;
        break;
    case MAIN_WAIT_FADE_IN:
        if (GFL_FadeIsRunning()) {
            break;
        }
        CellActor_SetAutoAnim(IrcCompatibilityMenuGraphic_GetActor(&work->graphic, ACTOR_BACKGROUND), TRUE);
        IrcCompatibilityMenuScroll_Start(&work->scroll);
        GFL_SoundBGMPlay(SEQ_ME_AISHOU_KIDOU, SND_CHANNEL_MASK_ALL);
        *state = MAIN_RUN;
        break;
    case MAIN_RUN:
        IrcCompatibilityMenuHearts_Update(&work->hearts);
        IrcCompatibilityMenuScroll_Update(&work->scroll);
        work->step(work, &work->stepState);
        if (work->stepDone) {
            *state = MAIN_FADE_OUT;
        }
        break;
    case MAIN_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        *state = MAIN_WAIT_FADE_OUT;
        break;
    case MAIN_WAIT_FADE_OUT:
        if (GFL_FadeIsRunning()) {
            break;
        }
        *state = MAIN_END;
        break;
    case MAIN_END:
        return TRUE;
    }
    IrcCompatibilityMenu_UpdateAll(work);
    return FALSE;
}

static void IrcCompatibilityMenuGraphic_Create(IrcCompatibilityMenuGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(graphic, 0, sizeof(IrcCompatibilityMenuGraphic));
    G2_BlendNone();
    G2S_BlendNone();
    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    GXS_SetVisibleWnd(GX_WNDMASK_NONE);
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemSetVRAMBanks(&sIrcCompatibilityMenuVRAMConfig);
    IrcCompatibilityMenuCellActor_Init(&graphic->cellActor, &sIrcCompatibilityMenuVRAMConfig, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(IrcCompatibilityMenuGraphic_VBlank, graphic, 0);
}

static void IrcCompatibilityMenuGraphic_Free(IrcCompatibilityMenuGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    IrcCompatibilityMenuCellActor_Free(&graphic->cellActor);
}

static void IrcCompatibilityMenuGraphic_Update(IrcCompatibilityMenuGraphic *graphic) {
    IrcCompatibilityMenuCellActor_Update(&graphic->cellActor);
}

static CellActor *IrcCompatibilityMenuGraphic_GetActor(IrcCompatibilityMenuGraphic *graphic, int index) {
    return IrcCompatibilityMenuCellActor_GetActor(&graphic->cellActor, index);
}

static CellActorUnit *IrcCompatibilityMenuGraphic_GetUnit(IrcCompatibilityMenuGraphic *graphic) {
    return IrcCompatibilityMenuCellActor_GetUnit(&graphic->cellActor);
}

static void IrcCompatibilityMenuGraphic_VBlank(TCB *tcb, void *data) {
    IrcCompatibilityMenuGraphic *graphic = data;

    IrcCompatibilityMenuCellActor_VBlank(&graphic->cellActor);
}

static void IrcCompatibilityMenuBG_Init(IrcCompatibilityMenuBG *bg, HeapID heapId) {
    ArcTool *arc;
    int i;

    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sIrcCompatibilityMenuLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sIrcCompatibilityMenuBGs[i], &sIrcCompatibilityMenuBGSetups[i],
                             sIrcCompatibilityMenuBGModes[i]);
        GFL_BGSystemClearBG(sIrcCompatibilityMenuBGs[i]);
        GFL_BGSystemSetBGEnabled(sIrcCompatibilityMenuBGs[i], TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 3, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 48, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 42, 2, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 44, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 43, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemFillChar(5, 0, 1, 0);
    bg->frameChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 49, 5, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    bg->vblankTask = GFL_VBlankTCBAdd(IrcCompatibilityMenuBG_VBlank, bg, 0);
}

static void IrcCompatibilityMenuBG_Free(IrcCompatibilityMenuBG *bg) {
    int i;

    GFL_TCBRemove(bg->vblankTask);
    GFL_BGSystemFreeCharMemory(5, (u16)bg->frameChars, (u16)(bg->frameChars >> 16));
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sIrcCompatibilityMenuBGs[i]);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void IrcCompatibilityMenuBG_VBlank(TCB *tcb, void *data) {
    GFL_BGSystemUpdate();
}

static void IrcCompatibilityMenuCellActor_Init(IrcCompatibilityMenuCellActor *cellActor,
                                               const BGSystemVRAMConfig *vramConfig, HeapID heapId) {
    ArcTool *arc;
    CellActorSetup setup;
    int i;

    MI_CpuFill8(cellActor, 0, sizeof(IrcCompatibilityMenuCellActor));
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    cellActor->palette = CellActorSystem_LoadPltt(arc, 12, CELL_ACTOR_VRAM_SUB, 0, heapId);
    cellActor->chars = CellActorSystem_LoadChars(arc, 11, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    cellActor->cellAnims = CellActorSystem_LoadCellAnims(arc, 10, 9, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < HEART_COUNT; i++) {
        cellActor->actors[i] = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette,
                                                cellActor->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, heapId);
        CellActor_SetVisible(cellActor->actors[i], FALSE);
        CellActor_SetBgPriority(cellActor->actors[i], 3);
        CellActor_SetAutoAnim(cellActor->actors[i], TRUE);
    }
    setup.x = 129;
    setup.y = 104;
    setup.sequence = 15;
    cellActor->actors[ACTOR_BACKGROUND] =
        CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette, cellActor->cellAnims, &setup,
                         CELL_ACTOR_SURFACE_SUB, heapId);
    CellActor_SetVisible(cellActor->actors[ACTOR_BACKGROUND], TRUE);
    CellActor_SetBgPriority(cellActor->actors[ACTOR_BACKGROUND], 2);
    CellActor_SetAutoAnim(cellActor->actors[ACTOR_BACKGROUND], FALSE);
}

static void IrcCompatibilityMenuCellActor_Free(IrcCompatibilityMenuCellActor *cellActor) {
    int i;

    for (i = 0; i < CELL_ACTOR_COUNT; i++) {
        if (cellActor->actors[i] != NULL) {
            CellActor_Delete(cellActor->actors[i]);
        }
    }
    CellActorSystem_FreePltt(cellActor->palette);
    CellActorSystem_FreeChars(cellActor->chars);
    CellActorSystem_FreeCellAnims(cellActor->cellAnims);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(IrcCompatibilityMenuCellActor));
}

static void IrcCompatibilityMenuCellActor_Update(IrcCompatibilityMenuCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void IrcCompatibilityMenuCellActor_VBlank(IrcCompatibilityMenuCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActor *IrcCompatibilityMenuCellActor_GetActor(IrcCompatibilityMenuCellActor *cellActor, int index) {
    return cellActor->actors[index];
}

static CellActorUnit *IrcCompatibilityMenuCellActor_GetUnit(IrcCompatibilityMenuCellActor *cellActor) {
    return cellActor->unit;
}

static void IrcCompatibilityMenuText_Init(IrcCompatibilityMenuText *text, HeapID heapId) {
    MI_CpuFill8(text, 0, sizeof(IrcCompatibilityMenuText));
    GFL_TextRndInitColorIndexLUT();
    text->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    text->queue = PrintQueue_CreateDefault(heapId);
    text->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_COMPAT_MENU, heapId);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0, 0x20, heapId);
}

static void IrcCompatibilityMenuText_Free(IrcCompatibilityMenuText *text) {
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
    PrintQueue_Free(text->queue);
    GFL_FontFree(text->font);
    MI_CpuFill8(text, 0, sizeof(IrcCompatibilityMenuText));
}

static BOOL IrcCompatibilityMenuText_Update(IrcCompatibilityMenuText *text) {
    return PrintQueue_Main(text->queue);
}

static Font *IrcCompatibilityMenuText_GetFont(IrcCompatibilityMenuText *text) {
    return text->font;
}

static PrintQueue *IrcCompatibilityMenuText_GetQueue(IrcCompatibilityMenuText *text) {
    return text->queue;
}

static MessageData *IrcCompatibilityMenuText_GetMessageData(IrcCompatibilityMenuText *text) {
    return text->messageData;
}

static void IrcCompatibilityMenuWindow_Init(IrcCompatibilityMenuWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                            u8 palette, HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityMenuWindow));
    win->color = 15;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcCompatibilityMenuWindow_InitWithColor(IrcCompatibilityMenuWindow *win, u8 bg, u8 x, u8 y, u8 width,
                                                     u8 height, u8 palette, u16 color, u8 fromEnd, HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityMenuWindow));
    win->color = color;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, fromEnd);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcCompatibilityMenuWindow_Free(IrcCompatibilityMenuWindow *win) {
    GFL_StringBufFree(win->stringBuffer);
    BmpWindow_Free(win->window);
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityMenuWindow));
}

static BOOL IrcCompatibilityMenuWindow_Flush(IrcCompatibilityMenuWindow *win, IrcCompatibilityMenuText *text) {
    PrintWindow_Flush(&win->printWindow, text->queue);
    return PrintWindow_IsPrinted(&win->printWindow);
}

static void IrcCompatibilityMenuWindow_PrintMessage(IrcCompatibilityMenuWindow *win, IrcCompatibilityMenuText *text,
                                                    u32 messageId, int x, s16 y) {
    MessageData *messageData = IrcCompatibilityMenuText_GetMessageData(text);
    PrintQueue *queue = IrcCompatibilityMenuText_GetQueue(text);
    Font *font = IrcCompatibilityMenuText_GetFont(text);

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

static void IrcCompatibilityMenuWindow_PrintMessageCentered(IrcCompatibilityMenuWindow *win,
                                                            IrcCompatibilityMenuText *text, u32 messageId) {
    MessageData *messageData = IrcCompatibilityMenuText_GetMessageData(text);
    PrintQueue *queue = IrcCompatibilityMenuText_GetQueue(text);
    Font *font = IrcCompatibilityMenuText_GetFont(text);
    u16 x;
    u16 y;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    x = BmpWindow_GetSizeX(win->window) * 4;
    y = BmpWindow_GetSizeY(win->window) * 4;
    x -= (u16)(GFL_FontGetBlockWidth(win->stringBuffer, font, 0) / 2);
    y -= (u16)(GFL_FontGetBlockHeight(win->stringBuffer, font) / 2);
    PrintQueue_Clear(queue);
    PrintWindow_Print(&win->printWindow, queue, x, y, win->stringBuffer, font, PRINT_COLOR(15, 14, 1));
}

static void IrcCompatibilityMenu_SetStep(IrcCompatibilityMenuWork *work, IrcCompatibilityMenuStepFunction step) {
    work->step = step;
    work->stepState = 0;
}

static void IrcCompatibilityMenu_SetStepDone(IrcCompatibilityMenuWork *work) {
    work->stepDone = TRUE;
}

// Makes the link with the other player, exchanges the trainers and the choice and shows that it is made
static void IrcCompatibilityMenu_StepConnect(IrcCompatibilityMenuWork *work, u16 *state) {
    RivalDataSave *rivalData;

    if (*state < CONNECT_WAIT_CONNECTED && IrcAppBar_GetResult(work->button) == 1) {
        CompatibleIrcSystem_ResetState(work->param->sys);
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepReturn);
        IrcAppBar_Reset(work->button);
        IrcAppBar_SetLabel(work->button, IRC_APPBAR_LABEL_CANCEL);
        GFL_BGSystemLoadScript(0);
        IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text, IrCompatMenu_Text_TapMenuTouchScreen,
                                                0, 0);
        IrcCompatibilityMenuButtons_Reset(&work->buttons);
        return;
    }
    switch (*state) {
    case CONNECT_RESET:
        CompatibleIrcSystem_ResetState(work->param->sys);
        *state = CONNECT_START_NET;
        break;
    case CONNECT_START_NET:
        if (!CompatibleIrcSystem_StartNet(work->param->sys)) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_21);
        IrcAppBar_SetActive(work->button, TRUE);
        *state = CONNECT_START_NEGOTIATION;
        break;
    case CONNECT_START_NEGOTIATION:
        if (!CompatibleIrcSystem_StartNegotiation(work->param->sys)) {
            break;
        }
        *state = CONNECT_PRINT_CHECKING;
        break;
    case CONNECT_PRINT_CHECKING:
        IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text,
                                                IrCompatMenu_Text_CheckingPleaseMaintainInfrared, 0, 0);
        *state = CONNECT_SYNC;
        break;
    case CONNECT_SYNC:
        if (!CompatibleIrcSystem_Sync(work->param->sys)) {
            break;
        }
        *state = CONNECT_EXCHANGE_PROFILES;
        break;
    case CONNECT_EXCHANGE_PROFILES:
        if (!CompatibleIrcSystem_ExchangeProfiles(work->param->sys, work->param->gsys)) {
            break;
        }
        CompatibleIrcSystem_GetPeerProfile(work->param->sys, work->param->profile);
        if (work->param->gsys != NULL) {
            rivalData = getHollow_RivalData(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys)));
            Misc_AddMetTrainer(rivalData, getIDAsUInt(&work->param->profile->trainer));
        }
        *state = CONNECT_EXCHANGE_IDS;
        break;
    case CONNECT_EXCHANGE_IDS:
        if (!CompatibleIrcSystem_ExchangeIds(work->param->sys, 0)) {
            break;
        }
        *state = CONNECT_SEND_SELECTION;
        break;
    case CONNECT_UNUSED:
        break;
    case CONNECT_SEND_SELECTION:
        work->choiceSent = TRUE;
        if (!CompatibleIrcSystem_SendSelection(work->param->sys, work->choiceTime, work->choice)) {
            break;
        }
        *state = CONNECT_POLL_SELECTION;
        break;
    case CONNECT_POLL_SELECTION:
        if (!CompatibleIrcSystem_PollSelection(work->param->sys)) {
            break;
        }
        *state = CONNECT_SEND_PING;
        break;
    case CONNECT_SEND_PING:
        if (!CompatibleIrcSystem_SendPing(work->param->sys)) {
            break;
        }
        *state = CONNECT_POLL_PING;
        break;
    case CONNECT_POLL_PING:
        if (!CompatibleIrcSystem_PollPing(work->param->sys)) {
            break;
        }
        *state = CONNECT_SEND_COUNT;
        break;
    case CONNECT_SEND_COUNT:
        CompatibleIrcSystem_SetCount(work->param->sys, 1);
        if (!CompatibleIrcSystem_SendCount(work->param->sys)) {
            break;
        }
        *state = CONNECT_EXCHANGE_IDS_LAST;
        break;
    case CONNECT_EXCHANGE_IDS_LAST:
        if (!CompatibleIrcSystem_ExchangeIds(work->param->sys, 1)) {
            break;
        }
        IrcAppBar_SetActive(work->button, FALSE);
        *state = CONNECT_WAIT_CONNECTED;
        break;
    case CONNECT_WAIT_CONNECTED:
        if (work->timer < CONNECTED_FRAMES) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_12);
        IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text,
                                                IrCompatMenu_Text_YouveCreatedInfraredConnection, 0, 0);
        *state = CONNECT_WAIT_FINISH;
        break;
    case CONNECT_WAIT_FINISH:
        if (work->counter++ < FINISH_FRAMES) {
            return;
        }
        work->param->result = IRC_COMPATIBILITY_MENU_RESULT_CHECK;
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepFinish);
        return;
    }
    if (*state >= CONNECT_PRINT_CHECKING && *state <= CONNECT_WAIT_CONNECTED && work->timer <= CONNECTED_FRAMES) {
        work->timer++;
    }
    if (*state < CONNECT_SEND_COUNT && CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepPeerStarted);
    }
}

// Lets the player choose a button, and waits for the other player's choice
static void IrcCompatibilityMenu_StepMenu(IrcCompatibilityMenuWork *work, u16 *state) {
    switch (*state) {
    case MENU_INIT:
        work->choice = MENU_BUTTON_NONE;
        work->choiceSent = FALSE;
        work->startTime = OS_TicksToMilliSeconds((u32)OS_GetTick());
        *state = MENU_WAIT_CHOICE;
        break;
    case MENU_WAIT_CHOICE:
        IrcCompatibilityMenuButtons_Update(&work->buttons);
        if (IrcCompatibilityMenuButtons_IsTouched(&work->buttons)) {
            IrcAppBar_SetActive(work->button, FALSE);
        }
        if (IrcCompatibilityMenuButtons_GetResult(&work->buttons, &work->choice)) {
            switch (work->choice) {
            case MENU_BUTTON_CHECK:
                *state = MENU_START_CONNECT;
                break;
            case MENU_BUTTON_RANKING:
                work->param->result = IRC_COMPATIBILITY_MENU_RESULT_RANKING;
                IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepFinish);
                break;
            }
        }
        work->choiceTime = OS_TicksToMilliSeconds((u32)OS_GetTick()) - work->startTime;
        if (IrcAppBar_IsPressed(work->button)) {
            IrcCompatibilityMenuButtons_SetEnabled(&work->buttons, FALSE);
        }
        if (IrcAppBar_GetResult(work->button) == 1) {
            CompatibleIrcSystem_ResetState(work->param->sys);
            IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepCancel);
            return;
        }
        break;
    case MENU_START_CONNECT:
        IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text,
                                                IrCompatMenu_Text_CreateInfraredConnectionStart, 0, 0);
        IrcAppBar_SetLabel(work->button, IRC_APPBAR_LABEL_BACK);
        IrcAppBar_SetActive(work->button, FALSE);
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepConnect);
        break;
    }
}

// Waits a moment, and then ends the screen
static void IrcCompatibilityMenu_StepFinish(IrcCompatibilityMenuWork *work, u16 *state) {
    switch (*state) {
    case FINISH_WAIT:
        if (work->param->result == IRC_COMPATIBILITY_MENU_RESULT_RANKING) {
            if (work->timer++ > 10) {
                work->timer = 0;
                *state = FINISH_DONE;
            }
        } else {
            *state = FINISH_DONE;
        }
        break;
    case FINISH_DONE:
        IrcCompatibilityMenu_SetStepDone(work);
        break;
    }
}

// Closes the link that the screen found open, and goes to the menu
static void IrcCompatibilityMenu_StepReturn(IrcCompatibilityMenuWork *work, u16 *state) {
    switch (*state) {
    case RETURN_PRINT:
        IrcCompatibilityMenuWindow_PrintMessage(&work->messageWindow, &work->text, IrCompatMenu_Text_TapMenuTouchScreen,
                                                0, 0);
        CompatibleIrcSystem_ResetCounts(work->param->sys);
        CompatibleIrcSystem_ResetState(work->param->sys);
        *state = RETURN_END_NET;
        break;
    case RETURN_END_NET:
        if (CompatibleIrcSystem_EndNet(work->param->sys)) {
            *state = RETURN_BACK_TO_MENU;
        }
        break;
    case RETURN_BACK_TO_MENU:
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepMenu);
        break;
    }
}

// Closes the link when the player cancelled, and ends the screen
static void IrcCompatibilityMenu_StepCancel(IrcCompatibilityMenuWork *work, u16 *state) {
    switch (*state) {
    case CANCEL_INIT:
        *state = CANCEL_END_NET;
        CompatibleIrcSystem_ResetCounts(work->param->sys);
        CompatibleIrcSystem_ResetState(work->param->sys);
        break;
    case CANCEL_END_NET:
        if (CompatibleIrcSystem_EndNet(work->param->sys)) {
            *state = CANCEL_FINISH;
        }
        break;
    case CANCEL_FINISH:
        work->param->result = IRC_COMPATIBILITY_MENU_RESULT_QUIT;
        IrcCompatibilityMenu_SetStepDone(work);
        break;
    }
}

// The other player started first: ends the screen if the link is made, and goes back to the menu if not
static void IrcCompatibilityMenu_StepPeerStarted(IrcCompatibilityMenuWork *work, u16 *state) {
    CompatibleIrcSystem_GetPendingCount(work->param->sys);
    if (CompatibleIrcSystem_IsConnected(work->param->sys)) {
        CompatibleIrcSystem_SetCount(work->param->sys, 1);
        work->param->result = IRC_COMPATIBILITY_MENU_RESULT_CHECK;
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepFinish);
    } else {
        IrcCompatibilityMenu_SetStep(work, IrcCompatibilityMenu_StepMenu);
    }
}

static void IrcCompatibilityMenu_UpdateAll(IrcCompatibilityMenuWork *work) {
    IrcCompatibilityMenuText_Update(&work->text);
    IrcCompatibilityMenuWindow_Flush(&work->messageWindow, &work->text);
    IrcCompatibilityMenuWindow_Flush(&work->titleWindow, &work->text);
    IrcAppBar_Update(work->button);
    IrcCompatibilityMenuGraphic_Update(&work->graphic);
}

static void IrcCompatibilityMenuButtons_Init(IrcCompatibilityMenuButtons *buttons, u8 bg,
                                             const IrcCompatibilityMenuButtonDef *defs, u16 count,
                                             IrcCompatibilityMenuText *text, HeapID heapId) {
    int i;

    MI_CpuFill8(buttons, 0, sizeof(IrcCompatibilityMenuButtons));
    buttons->count = count;
    buttons->defs = defs;
    buttons->bg = bg;
    buttons->enabled = TRUE;
    for (i = 0; i < buttons->count; i++) {
        const IrcCompatibilityMenuButtonDef *def = &defs[i];

        buttons->rects[i].top = def->y * 8 + 1;
        buttons->rects[i].bottom = (def->y + def->height) * 8 - 1;
        buttons->rects[i].left = def->x * 8 + 1;
        buttons->rects[i].right = (def->x + def->width) * 8 - 1;
    }
    buttons->rects[i].top = TOUCH_RECT_END;
    buttons->manager = GFL_BMN_Create(buttons->rects, IrcCompatibilityMenuButtons_Callback, buttons, heapId);
    for (i = 0; i < buttons->count; i++) {
        const IrcCompatibilityMenuButtonDef *def = &defs[i];
        StringBuf *label;
        u32 width;
        u32 height;
        GFLBitmap *bitmap;

        buttons->windows[i] =
            BmpWindow_CreateDynamic(bg, def->x + 4, def->y + 1, def->width - 8, def->height - 2, def->palette, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(buttons->windows[i]), 4);
        BmpWindow_TransferNow(buttons->windows[i]);
        label = GFL_MessageDataLoadStringBufferNew(IrcCompatibilityMenuText_GetMessageData(text), def->messageId);
        GFL_TextRndUpdateColorIndexLUT(15, 14, 4);
        width = GFL_FontGetBlockWidth(label, IrcCompatibilityMenuText_GetFont(text), 0);
        height = GFL_FontGetBlockHeight(label, IrcCompatibilityMenuText_GetFont(text));
        bitmap = BmpWindow_GetBitmap(buttons->windows[i]);
        GFL_TextRendererDrawToBitmap(bitmap, (def->width - 8) * 4 - width / 2, (def->height - 2) * 4 - height / 2,
                                     label, IrcCompatibilityMenuText_GetFont(text));
        GFL_StringBufFree(label);
        BmpWindow_FlushChar(buttons->windows[i]);
    }
    GFL_TextRndResetColorIndexLUT();
}

static void IrcCompatibilityMenuButtons_Free(IrcCompatibilityMenuButtons *buttons) {
    int i;

    for (i = 0; i < buttons->count; i++) {
        BmpWindow_Free(buttons->windows[i]);
    }
    GFL_BMN_Delete(buttons->manager);
    MI_CpuFill8(buttons, 0, sizeof(IrcCompatibilityMenuButtons));
}

static inline u8 IrcCompatibilityMenuButtons_GetBG(const IrcCompatibilityMenuButtons *buttons, u32 index) {
    return BmpWindow_GetBGIndex(buttons->windows[index]);
}

// Runs the buttons: a touched button flashes for a few frames, and then counts as pressed
static void IrcCompatibilityMenuButtons_Update(IrcCompatibilityMenuButtons *buttons) {
    switch (buttons->state) {
    case BUTTONS_IDLE:
        buttons->pressed = 0;
        if (GFL_BMN_Main(buttons->manager) && buttons->enabled) {
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
            buttons->frame = 0;
            buttons->state = BUTTONS_FLASH;
        }
        break;
    case BUTTONS_FLASH: {
        u8 flash = (buttons->frame / 4) % 2;
        u8 bg = IrcCompatibilityMenuButtons_GetBG(buttons, buttons->touched);
        u8 x = buttons->defs[buttons->touched].x;
        u8 y = buttons->defs[buttons->touched].y;
        u8 width = buttons->defs[buttons->touched].width;
        u8 height = buttons->defs[buttons->touched].height;
        u8 normalPalette;
        u8 flashPalette;

        switch (buttons->touched) {
        case MENU_BUTTON_CHECK:
            flashPalette = 12;
            normalPalette = 11;
            break;
        case MENU_BUTTON_RANKING:
            flashPalette = 9;
            normalPalette = 4;
            break;
        }
        if (flash == 0) {
            GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, normalPalette);
            GFL_BGSystemLoadScript(bg);
        } else {
            GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, flashPalette);
            GFL_BGSystemLoadScript(bg);
        }
        buttons->frame++;
        if (buttons->frame >= 16) {
            buttons->pressed = 1;
            buttons->state = BUTTONS_IDLE;
        }
        break;
    }
    }
}

static void IrcCompatibilityMenuButtons_SetEnabled(IrcCompatibilityMenuButtons *buttons, BOOL enabled) {
    buttons->enabled = enabled;
}

static BOOL IrcCompatibilityMenuButtons_IsTouched(IrcCompatibilityMenuButtons *buttons) {
    if (buttons->state != 0) {
        return TRUE;
    }
    return FALSE;
}

static BOOL IrcCompatibilityMenuButtons_GetResult(IrcCompatibilityMenuButtons *buttons, int *result) {
    if (buttons->pressed != 0) {
        if (result != NULL) {
            *result = buttons->touched;
        }
        return TRUE;
    }
    return FALSE;
}

static void IrcCompatibilityMenuButtons_Reset(IrcCompatibilityMenuButtons *buttons) {
    int i;

    buttons->state = 0;
    buttons->pressed = 0;
    for (i = 0; i < buttons->count; i++) {
        u8 bg = BmpWindow_GetBGIndex(buttons->windows[i]);
        const IrcCompatibilityMenuButtonDef *def = &buttons->defs[i];
        u8 x = def->x;
        u8 y = def->y;
        u8 width = def->width;
        u8 height = def->height;
        u8 palette;

        switch (i) {
        case MENU_BUTTON_CHECK:
            palette = 11;
            break;
        case MENU_BUTTON_RANKING:
            palette = 4;
            break;
        }
        GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, palette);
        GFL_BGSystemLoadScript(bg);
    }
}

static void IrcCompatibilityMenuButtons_Callback(u32 button, u32 event, void *data) {
    IrcCompatibilityMenuButtons *buttons = data;

    if (event == BMN_EVENT_TOUCH) {
        buttons->touched = button;
    }
}

static void IrcCompatibilityMenuScroll_Init(IrcCompatibilityMenuScroll *scroll, HeapID heapId) {
    MI_CpuFill8(scroll, 0, sizeof(IrcCompatibilityMenuScroll));
    GFL_BGSystemMoveBGRequest(4, BG_MOVE_SET_Y, SCROLL_DISTANCE);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, SCROLL_DISTANCE);
}

static void IrcCompatibilityMenuScroll_Free(IrcCompatibilityMenuScroll *scroll) {
    MI_CpuFill8(scroll, 0, sizeof(IrcCompatibilityMenuScroll));
}

static void IrcCompatibilityMenuScroll_Update(IrcCompatibilityMenuScroll *scroll) {
    if (scroll->active) {
        if (IrcCompatibilityMenuEase_Update(&scroll->ease)) {
            scroll->active = FALSE;
        }
        GFL_BGSystemMoveBGRequest(4, BG_MOVE_SET_Y, SCROLL_DISTANCE - scroll->ease.current);
        GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, SCROLL_DISTANCE - scroll->ease.current);
    }
}

static void IrcCompatibilityMenuScroll_Start(IrcCompatibilityMenuScroll *scroll) {
    scroll->active = TRUE;
    IrcCompatibilityMenuEase_Start(&scroll->ease, 0, SCROLL_DISTANCE, SCROLL_FRAMES);
}

static void IrcCompatibilityMenuHeart_Init(IrcCompatibilityMenuHeart *heart, CellActor *actor, BOOL isSpecial,
                                           HeapID heapId) {
    CellActorPosition pos;
    u16 sequence;

    MI_CpuFill8(heart, 0, sizeof(IrcCompatibilityMenuHeart));
    heart->actor = actor;
    if (isSpecial) {
        sequence = 13;
    } else {
        sequence = 12;
    }
    CellActor_SetSequence(heart->actor, sequence);
    IrcCompatibilityMenuHeart_Reset(heart);
    pos.x = heart->startX;
    pos.y = heart->startY;
    CellActor_SetSurfacePosition(heart->actor, &pos, TRUE);
    CellActor_SetVisible(heart->actor, TRUE);
    CellActor_SetAnimTime(heart->actor, GFL_RandomLCAlt(1 << 13));
}

static void IrcCompatibilityMenuHeart_Free(IrcCompatibilityMenuHeart *heart) {
    MI_CpuFill8(heart, 0, sizeof(IrcCompatibilityMenuHeart));
}

static void IrcCompatibilityMenuHeart_Update(IrcCompatibilityMenuHeart *heart) {
    CellActorPosition pos;
    int diff = heart->x - heart->startX;
    s8 sign = diff / (diff < 0 ? -diff : diff);

    diff = diff < 0 ? -diff : diff;
    pos.x = heart->startX + sign * (diff * heart->frame / heart->duration);
    diff = heart->y - heart->startY;
    sign = diff / (diff < 0 ? -diff : diff);
    diff = diff < 0 ? -diff : diff;
    pos.y = heart->startY + sign * (diff * heart->frame / heart->duration);
    CellActor_SetSurfacePosition(heart->actor, &pos, TRUE);
    if (heart->frame++ > heart->duration) {
        IrcCompatibilityMenuHeart_Reset(heart);
    }
}

static void IrcCompatibilityMenuHeart_Reset(IrcCompatibilityMenuHeart *heart) {
    heart->startX = GFL_RandomLCAlt(256);
    heart->startY = 208;
    heart->x = heart->startX + GFL_RandomLCAlt(184) - 92;
    heart->y = 184 - 200;
    heart->frame = 0;
    heart->duration = GFL_RandomLCAlt(184 + 176) + 240;
}

static void IrcCompatibilityMenuHearts_Init(IrcCompatibilityMenuHearts *hearts, IrcCompatibilityMenuGraphic *graphic,
                                            TrainerLogSave *log, HeapID heapId) {
    int i;

    MI_CpuFill8(hearts, 0, sizeof(IrcCompatibilityMenuHearts));
    if (log == NULL) {
        hearts->count = HEART_COUNT;
    } else {
        hearts->count = TrainerLogSave_CountEntries(log);
    }
    for (i = 0; i < hearts->count; i++) {
        CellActor *actor = IrcCompatibilityMenuGraphic_GetActor(graphic, i);
        BOOL isSpecial;

        if (log == NULL) {
            isSpecial = GFL_RandomLCAlt(2);
        } else {
            isSpecial = TrainerLogSave_IsEntryMale(log, i) == 1 ? TRUE : FALSE;
        }
        IrcCompatibilityMenuHeart_Init(&hearts->hearts[i], actor, isSpecial, heapId);
    }
}

static void IrcCompatibilityMenuHearts_Free(IrcCompatibilityMenuHearts *hearts) {
    int i;

    for (i = 0; i < hearts->count; i++) {
        IrcCompatibilityMenuHeart_Free(&hearts->hearts[i]);
    }
    MI_CpuFill8(hearts, 0, sizeof(IrcCompatibilityMenuHearts));
}

// Sets one more heart going every 30 frames
static void IrcCompatibilityMenuHearts_Update(IrcCompatibilityMenuHearts *hearts) {
    int i;

    for (i = 0; i < hearts->activeCount; i++) {
        IrcCompatibilityMenuHeart_Update(&hearts->hearts[i]);
    }
    if (hearts->timer++ > 30) {
        hearts->timer = 0;
        if (hearts->activeCount < hearts->count) {
            hearts->activeCount++;
        }
    }
}

static void IrcCompatibilityMenuEase_Start(IrcCompatibilityMenuEase *ease, int from, int to, int frames) {
    int diff;

    ease->current = from;
    ease->start = from;
    ease->end = to;
    ease->duration = frames;
    if (frames != 0) {
        diff = to - from;
        ease->step = FX32_CONST(diff) / frames;
        ease->frame = 0;
    } else {
        ease->frame = frames - 2;
    }
}

static BOOL IrcCompatibilityMenuEase_Update(IrcCompatibilityMenuEase *ease) {
    if (ease->frame < ease->duration - 1) {
        ease->frame++;
        ease->current = ease->start + FX_Whole(ease->step * ease->frame);
        return FALSE;
    }
    ease->current = ease->end;
    return TRUE;
}
