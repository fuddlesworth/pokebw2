#include "types.h"
#include "communication/irc/irc_app_bar.h"
#include "communication/irc/irc_compatibility_result.h"
#include "communication/irc/irc_compatible.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "constants/arc.h"
#include "constants/items.h"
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
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "system/game/game_data.h"
#include "system/game/game_record.h"
#include "system/game/game_system.h"
#include "system/player/player_medal_box.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_bag.h"
#include "system/save_data/save_data_save_control.h"
#include "system/save_data/save_data_trainer_log.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_word_set.h"

// The compatibility result of the infrared link: its graphics, its windows, the three digits of the score, the flash of
// the background and the steps of the screen. The ROM has no string for the file, so the name is a guess. Names are
// ours, except the digits' animation fields, the flash's id and the reserved fields, which are aletheia's
// (github.com/Project-Holon/aletheia, src/game/ov105/irc_result.c)

#define BG_COUNT 8
#define DIGIT_COUNT 3
#define CELL_ACTOR_COUNT 38
#define FLASH_COLOR_COUNT 16
#define SWEET_HEART_MAX 999

// The actor of the sprite behind the digits that is not one of the three
#define ACTOR_BACKGROUND (CELL_ACTOR_COUNT - 1)

// The medal for a score of 80 and over
#define MEDAL_COMPATIBILITY 180

// The record that counts the checks
#define RECORD_COMPATIBILITY_CHECKS 0x71

// The steps of IrcCompatibilityResult_ShowStep
enum {
    STEP_WAIT_START,
    STEP_START_FLASH,
    STEP_WAIT_FLASH,
    STEP_WAIT_DIGITS,
    STEP_PRINT_SCORE,
    STEP_JINGLE,
    STEP_WAIT_JINGLE,
    STEP_REWARD,
    STEP_WAIT_BUTTON_DELAY,
    STEP_SHOW_BUTTON,
    STEP_WAIT_SAVE,
};

// What IrcCompatibilityResult_GiveReward did
enum {
    REWARD_GIVEN,
    // Not given: the player was logged today, or there is no link
    REWARD_NONE,
    // The bag is full
    REWARD_NO_ROOM,
};

typedef struct {
    CellActorUnit *unit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    CellActor *actors[CELL_ACTOR_COUNT];
} IrcCompatibilityCellActor;

typedef struct {
    // The characters of the window frame
    u32 frameChars;
    IrcCompatibilityCellActor cellActor;
    TCB *vblankTask;
} IrcCompatibilityGraphic;

typedef struct {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    WordSet *wordSet;
} IrcCompatibilityText;

typedef struct {
    BmpWindow *window;
    PrintWindow printWindow;
    StringBuf *stringBuffer;
    u16 color;
} IrcCompatibilityWindow;

// The score in three digit sprites, which appear one after the other
typedef struct {
    CellActor *actors[DIGIT_COUNT];
    // The frame, length and step of each digit's count-up animation, which the result no longer runs
    u16 animFrame[DIGIT_COUNT];
    u16 animLength[DIGIT_COUNT];
    int animStep[DIGIT_COUNT];
    u8 reserved[12];
    u8 digits[DIGIT_COUNT];
    u8 padding33;
    // Whether each digit has appeared
    int shown[DIGIT_COUNT];
} IrcCompatibilityDigits;

// The flash of colors of palette 8 of BG 3, a tier at a time, and how it fades back
typedef struct {
    // The BG layer the flash lights, which nothing reads
    u16 id;
    u8 reserved2[6];
    u16 target[FLASH_COLOR_COUNT];
    u16 colors[FLASH_COLOR_COUNT];
    u32 frame;
    BOOL done;
    BOOL active;
    u16 lastStep;
    u16 step;
    int phase;
    // Whether the score is close enough over its tier to flash one more
    BOOL carry;
} IrcCompatibilityFlash;

// The colors that flash at each step: the step's colors and how many
typedef struct {
    u8 colors[2];
    u8 count;
} IrcCompatibilityFlashStep;

typedef struct IrcCompatibilityResultWork IrcCompatibilityResultWork;
typedef void (*IrcCompatibilityStepFunction)(IrcCompatibilityResultWork *work, u16 *state);

struct IrcCompatibilityResultWork {
    IrcCompatibilityGraphic graphic;
    IrcCompatibilityText text;
    // The message of the players, then of the result
    IrcCompatibilityWindow windowA;
    // The title
    IrcCompatibilityWindow windowB;
    IrcCompatibilityDigits digits;
    IrcCompatibilityFlash flash;
    IrcAppBar *button;
    IrcCompatibilityStepFunction step;
    u16 stepState;
    BOOL stepDone;
    u32 counter;
    // Whether both players have logs
    BOOL bothLogs;
    // How many Sweet Hearts the score earns
    int reward;
    IrcCompatibleParam3 *param;
};

static BOOL IrcCompatibilityResult_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatibilityResult_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcCompatibilityResult_Main(GameProc *proc, u32 *state, void *param, void *work);
static void IrcCompatibilityGraphic_Create(IrcCompatibilityGraphic *graphic, HeapID heapId);
static void IrcCompatibilityGraphic_Free(IrcCompatibilityGraphic *graphic);
static void IrcCompatibilityGraphic_Update(IrcCompatibilityGraphic *graphic);
static CellActor *IrcCompatibilityGraphic_GetActor(IrcCompatibilityGraphic *graphic, int index);
static CellActorUnit *IrcCompatibilityGraphic_GetUnit(IrcCompatibilityGraphic *graphic);
static void IrcCompatibilityGraphic_VBlank(TCB *tcb, void *data);
static void IrcCompatibilityGraphic_InitBG(IrcCompatibilityGraphic *graphic, HeapID heapId);
static void IrcCompatibilityGraphic_FreeBG(IrcCompatibilityGraphic *graphic);
static void IrcCompatibilityGraphic_VBlankBG(IrcCompatibilityGraphic *graphic);
static void IrcCompatibilityCellActor_Init(IrcCompatibilityCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId);
static void IrcCompatibilityCellActor_Free(IrcCompatibilityCellActor *cellActor);
static void IrcCompatibilityCellActor_Update(IrcCompatibilityCellActor *cellActor);
static void IrcCompatibilityCellActor_VBlank(IrcCompatibilityCellActor *cellActor);
static CellActor *IrcCompatibilityCellActor_GetActor(IrcCompatibilityCellActor *cellActor, int index);
static CellActorUnit *IrcCompatibilityCellActor_GetUnit(IrcCompatibilityCellActor *cellActor);
static void IrcCompatibilityText_Init(IrcCompatibilityText *text, BOOL keepFont, HeapID heapId);
static void IrcCompatibilityText_Free(IrcCompatibilityText *text);
static BOOL IrcCompatibilityText_Update(IrcCompatibilityText *text);
static Font *IrcCompatibilityText_GetFont(IrcCompatibilityText *text);
static PrintQueue *IrcCompatibilityText_GetQueue(IrcCompatibilityText *text);
static MessageData *IrcCompatibilityText_GetMessageData(IrcCompatibilityText *text);
static WordSet *IrcCompatibilityText_GetWordSet(IrcCompatibilityText *text);
static void IrcCompatibilityWindow_Init(IrcCompatibilityWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                        HeapID heapId);
static void IrcCompatibilityWindow_InitWithColor(IrcCompatibilityWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                                 u8 palette, u16 color, u8 fromEnd, HeapID heapId);
static void IrcCompatibilityWindow_Free(IrcCompatibilityWindow *win);
static BOOL IrcCompatibilityWindow_Flush(IrcCompatibilityWindow *win, IrcCompatibilityText *text);
static void IrcCompatibilityWindow_PrintMessage(IrcCompatibilityWindow *win, IrcCompatibilityText *text, u32 messageId,
                                                int x, s16 y);
static void IrcCompatibilityWindow_PrintMessageCentered(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                        u32 messageId);
static void IrcCompatibilityWindow_PrintMessageNumber(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                      u8 messageId, u8 number, u16 index);
static void IrcCompatibilityWindow_PrintMessagePlayers(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                       u32 messageId, const CompatibleIrcProfile *own,
                                                       const CompatibleIrcProfile *other, HeapID heapId);
static void IrcCompatibilityWindow_PrintMessageReward(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                      const CompatibleIrcProfile *own, u32 count, u32 messageId);
static void IrcCompatibilityResult_SetStep(IrcCompatibilityResultWork *work, IrcCompatibilityStepFunction step);
static void IrcCompatibilityResult_SetStepDone(IrcCompatibilityResultWork *work);
static void IrcCompatibilityResult_StartStep(IrcCompatibilityResultWork *work, u16 *state);
static void IrcCompatibilityResult_ShowStep(IrcCompatibilityResultWork *work, u16 *state);
static void IrcCompatibilityResult_FinishStep(IrcCompatibilityResultWork *work, u16 *state);
static void IrcCompatibilityDigits_Init(IrcCompatibilityDigits *digits, IrcCompatibilityGraphic *graphic, int score);
static void IrcCompatibilityDigits_Show(IrcCompatibilityDigits *digits, int index);
static BOOL IrcCompatibilityDigits_Update(IrcCompatibilityDigits *digits);
static int IrcCompatibilityDigits_IsShown(IrcCompatibilityDigits *digits, int index);
static void IrcCompatibilityDigits_SetValue(IrcCompatibilityDigits *digits, u32 value);
static void IrcCompatibilityFlash_Init(IrcCompatibilityFlash *flash, u16 id, u8 score, HeapID heapId);
static void IrcCompatibilityFlash_Free(IrcCompatibilityFlash *flash);
static void IrcCompatibilityFlash_Update(IrcCompatibilityFlash *flash);
static void IrcCompatibilityFlash_Start(IrcCompatibilityFlash *flash);
static BOOL IrcCompatibilityFlash_IsDone(IrcCompatibilityFlash *flash);
static void IrcCompatibilityFlash_BlendColor(u16 *dest, u16 frame, u16 duration, u8 palette, u8 index, u16 from,
                                             u16 to);
static u32 IrcCompatibility_GetTier(u8 score, BOOL *carry);
static u32 IrcCompatibility_GetRewardCount(u32 score, BOOL bothLogs);
static u32 IrcCompatibilityResult_GiveReward(IrcCompatibilityResultWork *work);

const GameProcFunctions IRC_COMPATIBILITY_RESULT_PROC_FUNCTIONS = {
    IrcCompatibilityResult_Init,
    IrcCompatibilityResult_Main,
    IrcCompatibilityResult_Exit,
};

static const BGSystemLCDConfig sIrcCompatibilityLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_1,
                                                              GX_BG0_AS_2D };

// The divisors that cut a score into digits
static const u32 sIrcCompatibilityDigitDivisors[4] = { 1, 10, 100, 1000 };

static const u32 sIrcCompatibilityBGModes[BG_COUNT] = { BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT,
                                                        BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT, BGMODE_AFFINE };

static const u32 sIrcCompatibilityBGs[BG_COUNT] = { 0, 1, 2, 3, 4, 5, 6, 7 };

static const IrcCompatibilityFlashStep sIrcCompatibilityFlashSteps[6] = {
    { { 0, 0 }, 0 }, { { 12, 11 }, 2 }, { { 9, 10 }, 2 }, { { 8, 0 }, 1 }, { { 7, 6 }, 2 }, { { 3, 5 }, 2 },
};

static const BGSystemVRAMConfig sIrcCompatibilityVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

static const BGSetup sIrcCompatibilityBGSetups[BG_COUNT] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x14000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x14000), 0x4000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
};

static BOOL IrcCompatibilityResult_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityResultWork *work;
    CompatibleIrcProfile own;
    CompatibleIrcProfile profile;
    IrcCompatibleParam3 *resultParam = param;
    CellActorUnit *unit;
    Font *font;
    PrintQueue *queue;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_COMPATIBILITY, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcCompatibilityResultWork), HEAPID_IRC_COMPATIBILITY);
    MI_CpuFill8(work, 0, sizeof(IrcCompatibilityResultWork));
    work->param = resultParam;
    IrcCompatibilityGraphic_Create(&work->graphic, HEAPID_IRC_COMPATIBILITY);
    IrcCompatibilityText_Init(&work->text, FALSE, HEAPID_IRC_COMPATIBILITY);
    if (work->param->gsys != NULL) {
        GSYS_GetGameCommSystem(work->param->gsys);
    }
    IrcCompatibilityWindow_Init(&work->windowA, 5, 1, 18, 30, 5, 5, HEAPID_IRC_COMPATIBILITY);
    BmpWindow_DrawFrame(work->windowA.window, 0, (u16)work->graphic.frameChars, 6);
    IrcCompatibilityWindow_InitWithColor(&work->windowB, 7, 6, 3, 20, 5, 8, 1, TRUE, HEAPID_IRC_COMPATIBILITY);
    IrcCompatibilityWindow_PrintMessageCentered(&work->windowB, &work->text, 1);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_X, 0x1000);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_Y, 0x1000);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_X, 0x80);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_Y, 0x28);
    IrcCompatibilityDigits_Init(&work->digits, &work->graphic, work->param->result);
    if (work->param->gsys != NULL) {
        CompatibleIrcSystem_BuildProfile(work->param->gsys, &own);
        IrcCompatibilityWindow_PrintMessagePlayers(&work->windowA, &work->text, 0, &own, work->param->profile,
                                                   HEAPID_IRC_COMPATIBILITY);
    }
    unit = IrcCompatibilityGraphic_GetUnit(&work->graphic);
    font = IrcCompatibilityText_GetFont(&work->text);
    queue = IrcCompatibilityText_GetQueue(&work->text);
    work->button = IrcAppBar_Create(2, unit, 0, 13, 13, 2, font, queue, HEAPID_IRC_COMPATIBILITY);
    IrcAppBar_SetVisible(work->button, FALSE);
    IrcCompatibilityFlash_Init(&work->flash, 3, work->param->result, HEAPID_IRC_COMPATIBILITY);
    if (work->param->gsys != NULL) {
        CompatibleIrcSystem_BuildProfile(work->param->gsys, &profile);
        if (profile.isFourteenth != 0 && work->param->profile->isFourteenth != 0) {
            work->bothLogs = TRUE;
        } else {
            work->bothLogs = FALSE;
        }
        work->reward = IrcCompatibility_GetRewardCount(work->param->result, work->bothLogs);
    }
    IrcCompatibilityResult_SetStep(work, IrcCompatibilityResult_StartStep);
    return TRUE;
}

static BOOL IrcCompatibilityResult_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityResultWork *work = data;

    IrcCompatibilityFlash_Free(&work->flash);
    IrcCompatibilityWindow_Free(&work->windowB);
    IrcAppBar_Free(work->button);
    IrcCompatibilityWindow_Free(&work->windowA);
    IrcCompatibilityGraphic_Free(&work->graphic);
    IrcCompatibilityText_Free(&work->text);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_COMPATIBILITY);
    return TRUE;
}

static BOOL IrcCompatibilityResult_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcCompatibilityResultWork *work = data;

    switch (*state) {
    case 0:
        *state = 1;
        break;
    case 1:
        GFL_FadeSet(3, 16, 0, 0);
        *state = 2;
        break;
    case 2:
        if (GFL_FadeIsRunning()) {
            break;
        }
        *state = 3;
        break;
    case 3:
        work->step(work, &work->stepState);
        if (work->stepDone) {
            *state = 4;
        }
        break;
    case 4:
        GFL_FadeSet(3, 0, 16, 0);
        *state = 5;
        break;
    case 5:
        if (GFL_FadeIsRunning()) {
            break;
        }
        *state = 6;
        break;
    case 6:
        return TRUE;
    }
    if (IrcCompatibilityText_Update(&work->text)) {
        IrcCompatibilityWindow_Flush(&work->windowA, &work->text);
        IrcCompatibilityWindow_Flush(&work->windowB, &work->text);
    }
    IrcCompatibilityGraphic_Update(&work->graphic);
    IrcCompatibilityFlash_Update(&work->flash);
    IrcAppBar_Update(work->button);
    if (work->param->sys != NULL) {
        CompatibleIrcSystem_Update(work->param->sys);
    }
    return FALSE;
}

static void IrcCompatibilityGraphic_Create(IrcCompatibilityGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(graphic, 0, sizeof(IrcCompatibilityGraphic));
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sIrcCompatibilityVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    IrcCompatibilityCellActor_Init(&graphic->cellActor, &sIrcCompatibilityVRAMConfig, heapId);
    IrcCompatibilityGraphic_InitBG(graphic, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(IrcCompatibilityGraphic_VBlank, graphic, 0);
}

static void IrcCompatibilityGraphic_Free(IrcCompatibilityGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    IrcCompatibilityGraphic_FreeBG(graphic);
    IrcCompatibilityCellActor_Free(&graphic->cellActor);
}

static void IrcCompatibilityGraphic_Update(IrcCompatibilityGraphic *graphic) {
    IrcCompatibilityCellActor_Update(&graphic->cellActor);
}

static CellActor *IrcCompatibilityGraphic_GetActor(IrcCompatibilityGraphic *graphic, int index) {
    return IrcCompatibilityCellActor_GetActor(&graphic->cellActor, index);
}

static CellActorUnit *IrcCompatibilityGraphic_GetUnit(IrcCompatibilityGraphic *graphic) {
    return IrcCompatibilityCellActor_GetUnit(&graphic->cellActor);
}

static void IrcCompatibilityGraphic_VBlank(TCB *tcb, void *data) {
    IrcCompatibilityGraphic *graphic = data;

    IrcCompatibilityGraphic_VBlankBG(graphic);
    IrcCompatibilityCellActor_VBlank(&graphic->cellActor);
}

static void IrcCompatibilityGraphic_InitBG(IrcCompatibilityGraphic *graphic, HeapID heapId) {
    ArcTool *arc;
    int i;

    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sIrcCompatibilityLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sIrcCompatibilityBGs[i], &sIrcCompatibilityBGSetups[i], sIrcCompatibilityBGModes[i]);
        GFL_BGSystemClearBG(sIrcCompatibilityBGs[i]);
        GFL_BGSystemSetBGEnabled(sIrcCompatibilityBGs[i], TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 16, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 16, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 2, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 48, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 13, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 2, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 46, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 14, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemFillChar(5, 0, 1, 0);
    graphic->frameChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 49, 5, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

static void IrcCompatibilityGraphic_FreeBG(IrcCompatibilityGraphic *graphic) {
    int i;

    GFL_BGSystemFreeCharMemory(5, (u16)graphic->frameChars, (u16)(graphic->frameChars >> 16));
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sIrcCompatibilityBGs[i]);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void IrcCompatibilityGraphic_VBlankBG(IrcCompatibilityGraphic *graphic) {
    GFL_BGSystemUpdate();
}

static void IrcCompatibilityCellActor_Init(IrcCompatibilityCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                           HeapID heapId) {
    ArcTool *arc;
    CellActorSetup setup;
    CellActorSetup background;
    int i;

    MI_CpuFill8(cellActor, 0, sizeof(IrcCompatibilityCellActor));
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    cellActor->palette = CellActorSystem_LoadPltt(arc, 12, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    cellActor->chars = CellActorSystem_LoadChars(arc, 11, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    cellActor->cellAnims = CellActorSystem_LoadCellAnims(arc, 10, 9, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < 3; i++) {
        cellActor->actors[i] = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette,
                                                cellActor->cellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
    }
    MI_CpuFill8(&background, 0, sizeof(CellActorSetup));
    background.x = 128;
    background.y = 96;
    cellActor->actors[ACTOR_BACKGROUND] =
        CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette, cellActor->cellAnims, &background,
                         CELL_ACTOR_SURFACE_MAIN, heapId);
    CellActor_SetVisible(cellActor->actors[ACTOR_BACKGROUND], FALSE);
    CellActor_SetBgPriority(cellActor->actors[ACTOR_BACKGROUND], 0);
    CellActor_SetPriority(cellActor->actors[ACTOR_BACKGROUND], 0);
    CellActor_SetAutoAnim(cellActor->actors[ACTOR_BACKGROUND], TRUE);
    CellActor_SetSequence(cellActor->actors[ACTOR_BACKGROUND], 11);
    for (i = 0; i < 3; i++) {
        CellActor_SetVisible(cellActor->actors[i], FALSE);
        CellActor_SetBgPriority(cellActor->actors[i], 0);
        CellActor_SetPriority(cellActor->actors[i], 0);
    }
}

static void IrcCompatibilityCellActor_Free(IrcCompatibilityCellActor *cellActor) {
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
    MI_CpuFill8(cellActor, 0, sizeof(IrcCompatibilityCellActor));
}

static void IrcCompatibilityCellActor_Update(IrcCompatibilityCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void IrcCompatibilityCellActor_VBlank(IrcCompatibilityCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActor *IrcCompatibilityCellActor_GetActor(IrcCompatibilityCellActor *cellActor, int index) {
    return cellActor->actors[index];
}

static CellActorUnit *IrcCompatibilityCellActor_GetUnit(IrcCompatibilityCellActor *cellActor) {
    return cellActor->unit;
}

static void IrcCompatibilityText_Init(IrcCompatibilityText *text, BOOL keepFont, HeapID heapId) {
    MI_CpuFill8(text, 0, sizeof(IrcCompatibilityText));
    GFL_TextRndInitColorIndexLUT();
    if (!keepFont) {
        text->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    }
    text->queue = PrintQueue_CreateDefault(heapId);
    text->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_COMPAT_RESULT, heapId);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
}

static void IrcCompatibilityText_Free(IrcCompatibilityText *text) {
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
    PrintQueue_Free(text->queue);
    GFL_FontFree(text->font);
    MI_CpuFill8(text, 0, sizeof(IrcCompatibilityText));
}

static BOOL IrcCompatibilityText_Update(IrcCompatibilityText *text) {
    return PrintQueue_Main(text->queue);
}

static Font *IrcCompatibilityText_GetFont(IrcCompatibilityText *text) {
    return text->font;
}

static PrintQueue *IrcCompatibilityText_GetQueue(IrcCompatibilityText *text) {
    return text->queue;
}

static MessageData *IrcCompatibilityText_GetMessageData(IrcCompatibilityText *text) {
    return text->messageData;
}

static WordSet *IrcCompatibilityText_GetWordSet(IrcCompatibilityText *text) {
    return text->wordSet;
}

static void IrcCompatibilityWindow_Init(IrcCompatibilityWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                        HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityWindow));
    win->color = 15;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcCompatibilityWindow_InitWithColor(IrcCompatibilityWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                                 u8 palette, u16 color, u8 fromEnd, HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityWindow));
    win->color = color;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, fromEnd);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcCompatibilityWindow_Free(IrcCompatibilityWindow *win) {
    GFL_StringBufFree(win->stringBuffer);
    BmpWindow_Free(win->window);
    MI_CpuFill8(win, 0, sizeof(IrcCompatibilityWindow));
}

static BOOL IrcCompatibilityWindow_Flush(IrcCompatibilityWindow *win, IrcCompatibilityText *text) {
    PrintWindow_Flush(&win->printWindow, text->queue);
    return PrintWindow_IsPrinted(&win->printWindow);
}

static void IrcCompatibilityWindow_PrintMessage(IrcCompatibilityWindow *win, IrcCompatibilityText *text, u32 messageId,
                                                int x, s16 y) {
    MessageData *messageData = IrcCompatibilityText_GetMessageData(text);
    PrintQueue *queue = IrcCompatibilityText_GetQueue(text);
    Font *font = IrcCompatibilityText_GetFont(text);

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

static void IrcCompatibilityWindow_PrintMessageCentered(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                        u32 messageId) {
    MessageData *messageData = IrcCompatibilityText_GetMessageData(text);
    PrintQueue *queue = IrcCompatibilityText_GetQueue(text);
    Font *font = IrcCompatibilityText_GetFont(text);
    u16 x;
    u16 y;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    x = BmpWindow_GetSizeX(win->window) * 4;
    y = BmpWindow_GetSizeY(win->window) * 4;
    x -= (u16)(GFL_FontGetBlockWidth(win->stringBuffer, font, 0) / 2);
    y -= (u16)(GFL_FontGetBlockHeight(win->stringBuffer, font) / 2);
    PrintWindow_Print(&win->printWindow, queue, x, y, win->stringBuffer, font, PRINT_COLOR(15, 14, 4));
}

static void IrcCompatibilityWindow_PrintMessageNumber(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                      u8 messageId, u8 number, u16 index) {
    WordSet *wordSet;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    StringBuf *format;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    wordSet = IrcCompatibilityText_GetWordSet(text);
    messageData = IrcCompatibilityText_GetMessageData(text);
    WordSetNumber(wordSet, index, number, 3, 0, TRUE);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, win->stringBuffer, format);
    GFL_StringBufFree(format);
    queue = IrcCompatibilityText_GetQueue(text);
    font = IrcCompatibilityText_GetFont(text);
    PrintWindow_PrintNoColor(&win->printWindow, queue, 0, 0, win->stringBuffer, font);
}

static void IrcCompatibilityWindow_PrintMessagePlayers(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                       u32 messageId, const CompatibleIrcProfile *own,
                                                       const CompatibleIrcProfile *other, HeapID heapId) {
    WordSet *wordSet;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    StringBuf *format;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    wordSet = IrcCompatibilityText_GetWordSet(text);
    messageData = IrcCompatibilityText_GetMessageData(text);
    copyVarForText(wordSet, 0, (PlayerInfo *)&other->trainer);
    copyVarForText(wordSet, 1, (PlayerInfo *)&own->trainer);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, win->stringBuffer, format);
    GFL_StringBufFree(format);
    queue = IrcCompatibilityText_GetQueue(text);
    font = IrcCompatibilityText_GetFont(text);
    PrintWindow_PrintNoColor(&win->printWindow, queue, 0, 0, win->stringBuffer, font);
}

static void IrcCompatibilityWindow_PrintMessageReward(IrcCompatibilityWindow *win, IrcCompatibilityText *text,
                                                      const CompatibleIrcProfile *own, u32 count, u32 messageId) {
    WordSet *wordSet;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    StringBuf *format;
    BOOL plural;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    wordSet = IrcCompatibilityText_GetWordSet(text);
    messageData = IrcCompatibilityText_GetMessageData(text);
    copyVarForText(wordSet, 0, (PlayerInfo *)&own->trainer);
    plural = FALSE;
    if (count > 1) {
        plural = TRUE;
    }
    loadItemText(wordSet, 1, ITEM_SWEET_HEART, plural, FALSE);
    WordSetNumber(wordSet, 2, count, 1, 0, TRUE);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, win->stringBuffer, format);
    GFL_StringBufFree(format);
    queue = IrcCompatibilityText_GetQueue(text);
    font = IrcCompatibilityText_GetFont(text);
    PrintWindow_PrintNoColor(&win->printWindow, queue, 0, 0, win->stringBuffer, font);
}

static void IrcCompatibilityResult_SetStep(IrcCompatibilityResultWork *work, IrcCompatibilityStepFunction step) {
    work->step = step;
    work->stepState = 0;
}

static void IrcCompatibilityResult_SetStepDone(IrcCompatibilityResultWork *work) {
    work->stepDone = TRUE;
}

static void IrcCompatibilityResult_StartStep(IrcCompatibilityResultWork *work, u16 *state) {
    IrcCompatibilityResult_SetStep(work, IrcCompatibilityResult_ShowStep);
}

static void IrcCompatibilityResult_ShowStep(IrcCompatibilityResultWork *work, u16 *state) {
    CompatibleIrcProfile profile;
    u32 result;

    switch (*state) {
    case STEP_WAIT_START:
        if (work->counter++ > 30) {
            work->counter = 0;
            *state = STEP_START_FLASH;
        }
        break;
    case STEP_START_FLASH:
        IrcCompatibilityFlash_Start(&work->flash);
        *state = STEP_WAIT_FLASH;
        break;
    case STEP_WAIT_FLASH:
        if (!IrcCompatibilityFlash_IsDone(&work->flash)) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_20);
        IrcCompatibilityDigits_Show(&work->digits, 0);
        IrcCompatibilityDigits_Show(&work->digits, 1);
        IrcCompatibilityDigits_Show(&work->digits, 2);
        *state = STEP_WAIT_DIGITS;
        break;
    case STEP_WAIT_DIGITS:
        if (!IrcCompatibilityDigits_IsShown(&work->digits, 0)) {
            break;
        }
        if (!IrcCompatibilityDigits_IsShown(&work->digits, 1)) {
            break;
        }
        if (!IrcCompatibilityDigits_IsShown(&work->digits, 2)) {
            break;
        }
        *state = STEP_PRINT_SCORE;
        break;
    case STEP_PRINT_SCORE: {
        u8 score = work->param->result;
        u16 messageId = (u8)(score / 10 + 2);

        if (messageId > 12) {
            messageId = 12;
        } else if (messageId < 2) {
            messageId = 2;
        }
        IrcCompatibilityWindow_PrintMessageNumber(&work->windowA, &work->text, messageId, score, 2);
        *state = STEP_JINGLE;
        break;
    }
    case STEP_JINGLE:
        if (work->counter++ > 50) {
            MedalBox *medalBox = SaveControl_GetMedalBox(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys)));

            work->counter = 0;
            switch (IrcCompatibility_GetTier(work->param->result, NULL)) {
            case 5:
                GFL_SoundBGMPlay(SEQ_ME_AISHOU_H, SND_CHANNEL_MASK_ALL);
                MedalBox_GiveMedal(medalBox, MEDAL_COMPATIBILITY);
                break;
            case 4:
                MedalBox_GiveMedal(medalBox, MEDAL_COMPATIBILITY);
                GFL_SoundBGMPlay(SEQ_ME_AISHOU_M, SND_CHANNEL_MASK_ALL);
                break;
            case 1:
            case 2:
            case 3:
                GFL_SoundBGMPlay(SEQ_ME_AISHOU_L, SND_CHANNEL_MASK_ALL);
                break;
            case 0:
                GFL_SoundBGMPlay(SEQ_ME_AISHOU_L, SND_CHANNEL_MASK_ALL);
                break;
            }
            *state = STEP_WAIT_JINGLE;
        }
        break;
    case STEP_WAIT_JINGLE:
        if (GFL_SoundBGMIsPlaying()) {
            break;
        }
        if (work->counter++ > 30) {
            work->counter = 0;
            *state = STEP_REWARD;
        }
        break;
    case STEP_REWARD:
        if (!GFL_HIDIsTouchPressed()) {
            break;
        }
        if (work->param->gsys != NULL) {
            CompatibleIrcSystem_BuildProfile(work->param->gsys, &profile);
        }
        result = IrcCompatibilityResult_GiveReward(work);
        if (result == REWARD_GIVEN) {
            if (work->bothLogs == FALSE) {
                IrcCompatibilityWindow_PrintMessageReward(&work->windowA, &work->text, &profile, (u8)work->reward, 13);
            } else {
                IrcCompatibilityWindow_PrintMessageReward(&work->windowA, &work->text, &profile, (u8)work->reward, 14);
            }
            *state = STEP_WAIT_BUTTON_DELAY;
        } else if (result == REWARD_NO_ROOM) {
            IrcCompatibilityWindow_PrintMessage(&work->windowA, &work->text, 15, 0, 0);
            *state = STEP_WAIT_BUTTON_DELAY;
        } else {
            *state = STEP_SHOW_BUTTON;
        }
        break;
    case STEP_WAIT_BUTTON_DELAY:
        if (work->counter++ > 30) {
            IrcAppBar_SetVisible(work->button, TRUE);
            work->counter = 0;
            *state = STEP_SHOW_BUTTON;
        }
        break;
    case STEP_SHOW_BUTTON:
        IrcAppBar_SetVisible(work->button, TRUE);
        *state = STEP_WAIT_SAVE;
        break;
    case STEP_WAIT_SAVE:
        if (GFL_HIDIsTouchPressed()) {
            IrcCompatibilityResult_SetStep(work, IrcCompatibilityResult_FinishStep);
        }
        break;
    }
    if (IrcAppBar_GetResult(work->button) == 1) {
        IrcCompatibilityResult_SetStepDone(work);
    }
    IrcCompatibilityDigits_Update(&work->digits);
}

static void IrcCompatibilityResult_FinishStep(IrcCompatibilityResultWork *work, u16 *state) {
    IrcCompatibilityResult_SetStepDone(work);
}

static void IrcCompatibilityDigits_Init(IrcCompatibilityDigits *digits, IrcCompatibilityGraphic *graphic, int score) {
    int i;

    MI_CpuFill8(digits, 0, sizeof(IrcCompatibilityDigits));
    for (i = 0; i < DIGIT_COUNT; i++) {
        CellActorPosition pos;

        digits->actors[i] = IrcCompatibilityGraphic_GetActor(graphic, i);
        if (score < 100) {
            pos.x = 36 * i + 74;
        } else if (score >= 0 && score < 10) {
            pos.x = 36 * i + 56;
        } else {
            pos.x = 36 * i + 92;
        }
        pos.y = 84;
        CellActor_SetSurfacePosition(digits->actors[i], &pos, 0);
        CellActor_SetVisible(digits->actors[i], FALSE);
        digits->animFrame[i] = 0;
        digits->animLength[i] = 60;
        digits->animStep[i] = 0xfef / digits->animLength[i];
    }
    IrcCompatibilityDigits_SetValue(digits, score);
}

static void IrcCompatibilityDigits_Show(IrcCompatibilityDigits *digits, int index) {
    if (digits->shown[index] == 0) {
        if (index == 0 && digits->digits[2 - index] == 0) {
            digits->shown[index] = TRUE;
            return;
        }
        if (index == 0 && digits->digits[2 - index] == 0 && index == 1 && digits->digits[2 - index] == 0) {
            digits->shown[index] = TRUE;
            return;
        }
        digits->shown[index] = TRUE;
        CellActor_SetVisible(digits->actors[index], TRUE);
    }
}

static BOOL IrcCompatibilityDigits_Update(IrcCompatibilityDigits *digits) {
    return FALSE;
}

static int IrcCompatibilityDigits_IsShown(IrcCompatibilityDigits *digits, int index) {
    return digits->shown[index];
}

static void IrcCompatibilityDigits_SetValue(IrcCompatibilityDigits *digits, u32 value) {
    int i;
    u8 rest = value;

    // A count of the digits that nothing uses
    if (rest != 0) {
        for (;;) {
            if (rest == 0) {
                break;
            }
            rest = rest / 10;
        }
    }
    for (i = 0; i < DIGIT_COUNT; i++) {
        CellActor_SetSequence(digits->actors[i], 0);
    }
    for (i = 0; i < DIGIT_COUNT; i++) {
        digits->digits[i] = value % sIrcCompatibilityDigitDivisors[i + 1] / sIrcCompatibilityDigitDivisors[i];
        CellActor_SetSequence(digits->actors[2 - i], digits->digits[i] + 1);
    }
}

static void IrcCompatibilityFlash_Init(IrcCompatibilityFlash *flash, u16 id, u8 score, HeapID heapId) {
    ArcTool *arc;
    NNSG2dPaletteData *palette;
    void *file;
    u16 *src;
    int i;

    MI_CpuFill8(flash, 0, sizeof(IrcCompatibilityFlash));
    flash->id = id;
    flash->lastStep = IrcCompatibility_GetTier(score, &flash->carry);
    if (flash->carry) {
        flash->lastStep++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 15, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 17, 3, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    file = GFL_G2DIOReadNCLR(ARCID_IRC_COMPAT, 16, &palette, heapId);
    src = palette->pRawData;
    MI_CpuCopy8(src, flash->target, sizeof(flash->target));
    MI_CpuCopy8(src + 0x80, flash->target, sizeof(flash->target));
    GFL_HeapFree(file);
    MI_CpuCopy8(flash->target, flash->colors, sizeof(flash->colors));
    for (i = 0; i < 13; i++) {
        flash->colors[i] = GX_RGB(31, 31, 31);
    }
    for (i = 0; i < FLASH_COLOR_COUNT; i++) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, 8 * 0x20 + i * 2, &flash->colors[i], 2);
    }
}

static void IrcCompatibilityFlash_Free(IrcCompatibilityFlash *flash) {
    MI_CpuFill8(flash, 0, sizeof(IrcCompatibilityFlash));
}

static void IrcCompatibilityFlash_Update(IrcCompatibilityFlash *flash) {
    int k;

    if (!flash->active) {
        return;
    }
    switch (flash->phase) {
    case 0:
        if (flash->step > flash->lastStep) {
            if (flash->carry) {
                flash->phase = 1;
                return;
            }
            flash->done = TRUE;
            flash->active = FALSE;
            return;
        }
        if (flash->frame == 0) {
            GFL_SoundSEPlay(SEQ_SE_FLD_165 + flash->step);
        }
        for (k = 0; k < sIrcCompatibilityFlashSteps[flash->step].count; k++) {
            u8 color = sIrcCompatibilityFlashSteps[flash->step].colors[k];

            IrcCompatibilityFlash_BlendColor(&flash->colors[color], flash->frame, 40, 8, color, GX_RGB(31, 31, 31),
                                             flash->target[color]);
        }
        if (flash->frame++ >= 40) {
            flash->frame = 0;
            flash->step++;
        }
        break;
    case 1:
        if (flash->frame++ >= 60) {
            flash->frame = 0;
            flash->phase = 2;
        }
        break;
    case 2:
        if (flash->frame == 0) {
            GFL_SoundSEPlay(SEQ_SE_FLD_164 + flash->step);
        }
        for (k = 0; k < sIrcCompatibilityFlashSteps[flash->step - 1].count; k++) {
            u8 color = sIrcCompatibilityFlashSteps[flash->step - 1].colors[k];

            IrcCompatibilityFlash_BlendColor(&flash->colors[color], flash->frame, 40, 8, color, flash->target[color],
                                             GX_RGB(31, 31, 31));
        }
        if (flash->frame++ >= 40) {
            flash->frame = 0;
            flash->done = TRUE;
            flash->active = FALSE;
        }
        break;
    }
}

static void IrcCompatibilityFlash_Start(IrcCompatibilityFlash *flash) {
    flash->active = TRUE;
    flash->done = FALSE;
    flash->step = 1;
    flash->phase = 0;
    flash->frame = 0;
}

static BOOL IrcCompatibilityFlash_IsDone(IrcCompatibilityFlash *flash) {
    return flash->done;
}

static void IrcCompatibilityFlash_BlendColor(u16 *dest, u16 frame, u16 duration, u8 palette, u8 index, u16 from,
                                             u16 to) {
    u8 fromR = from & GX_RGB_R_MASK;
    u8 fromG = (from & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 fromB = (from & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 toR = to & GX_RGB_R_MASK;
    u8 toG = (to & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 toB = (to & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    int stepB = (toB - fromB) * frame / duration;
    int stepR = (toR - fromR) * frame / duration;
    int stepG = (toG - fromG) * frame / duration;

    *dest = GX_RGB((u8)(fromR + stepR), (u8)(fromG + stepG), (u8)(fromB + stepB));
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_MAIN, palette * 0x20 + index * 2, dest, 2);
}

static u32 IrcCompatibility_GetTier(u8 score, BOOL *carry) {
    int next;
    u32 tier;

    if (score == 100) {
        next = 0xffff;
        tier = 5;
    } else if (score >= 80) {
        next = 100;
        tier = 4;
    } else if (score >= 60) {
        next = 80;
        tier = 3;
    } else if (score >= 30) {
        next = 60;
        tier = 2;
    } else if (score != 0) {
        next = 30;
        tier = 1;
    } else if (score == 0) {
        next = 0;
        tier = 0;
    } else {
        next = 100;
        tier = 1;
    }
    if (carry != NULL) {
        *carry = score + 3 > next ? TRUE : FALSE;
    }
    return tier;
}

static u32 IrcCompatibility_GetRewardCount(u32 score, BOOL bothLogs) {
    u32 count = bothLogs ? 2 : 1;

    if (score == 100) {
        return count * 3;
    }
    if (score > 79) {
        count *= 2;
    }
    return count;
}

static u32 IrcCompatibilityResult_GiveReward(IrcCompatibilityResultWork *work) {
    u32 result = REWARD_NONE;
    TrainerLogSave *log = TrainerLogSave_Get(GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys)));
    CompatibleIrcProfile *other = work->param->profile;
    PlayerInfo *info = &other->trainer;

    if (!TrainerLogSave_WasMetToday(log, getIDAsUInt(info)) && work->param->gsys != NULL) {
        BagSave *bag = GameData_GetBag(GSYS_GetGameData(work->param->gsys));
        u32 owned = BagSave_GetItemCountByID(bag, ITEM_SWEET_HEART, HEAPID_IRC_COMPATIBILITY);

        if (owned == SWEET_HEART_MAX) {
            result = REWARD_NO_ROOM;
        } else {
            u32 count = work->reward;

            if (SWEET_HEART_MAX - owned < count) {
                count = SWEET_HEART_MAX - owned;
            }
            if (BagSave_AddItem(bag, ITEM_SWEET_HEART, count, HEAPID_IRC_COMPATIBILITY)) {
                result = REWARD_GIVEN;
            } else {
                result = REWARD_NO_ROOM;
            }
        }
    }
    if (work->param->profile != NULL) {
        u16 *name = GetPlayerName(info);
        u8 isMale = getTrainerGender(info) != 0 ? 0 : 1;

        TrainerLogSave_AddTrainer(log, name, work->param->result, isMale, other->birthMonth, other->birthDay,
                                  getIDAsUInt(info), other->species, other->form, other->sex, other->isEgg);
    }
    if (work->param->gsys != NULL) {
        RecordAddOne(GameData_GetRecords(GSYS_GetGameData(work->param->gsys)), RECORD_COMPATIBILITY_CHECKS);
    }
    return result;
}
