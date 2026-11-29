#include "types.h"
#include "communication/irc/irc_app_bar.h"
#include "communication/irc/irc_compatible.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "communication/irc/irc_rhythm_check.h"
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
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_command.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/net/net_system.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/math.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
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
#include "text/system/ir_rhythm_check.h"

// The Rhythm Check of the compatibility checker: its graphics, its windows, the countdown, the sparkles of the taps,
// the flash of the background, the taps that the two players compare, the link that sends them and the steps of the
// screen. The ROM has no string for the file, so the name is a guess. Names are ours

#define BG_COUNT 7
#define CELL_ACTOR_COUNT 35
#define PARTICLE_COUNT 30
#define COUNTDOWN_ACTOR 31

// The command that sends a player's taps to the other
#define NET_COMMAND_BASE 0xf00

// The taps of a player: ten are kept, and the taps after them are only counted
#define TAP_CAPACITY 15
#define TAP_COUNT 10
#define EXTRA_TAP_MAX 99

// The area of the touch screen that counts as a tap
#define TOUCH_MAX_X 256
#define TOUCH_MAX_Y 168

#define COUNTDOWN_FRAME_COUNT 60
#define COUNTDOWN_COUNT 3
#define CONNECTED_FRAMES 60
#define SCORE_FRAMES 30

// How well a tap kept the rhythm of the two before it, which picks the color of its sparkles
enum {
    TAP_GRADE_EARLY_FAR,
    TAP_GRADE_EARLY,
    TAP_GRADE_UNUSED,
    TAP_GRADE_ON_BEAT,
    TAP_GRADE_UNUSED_4,
    TAP_GRADE_LATE,
    TAP_GRADE_LATE_FAR,
};

// What the sparkles of the system do by themselves
enum {
    PARTICLES_RISE,
    PARTICLES_TAPS_ONLY,
    PARTICLES_CONVERGE,
};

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

// The steps of IrcRhythmCheck_StepInterrupted
enum {
    INTERRUPTED_CHECK,
    INTERRUPTED_SET_RESULT,
    INTERRUPTED_PRINT,
    INTERRUPTED_EXCHANGE_IDS,
    INTERRUPTED_FINISH,
};

// The steps of IrcRhythmNet_Send
enum {
    NET_SEND_COPY,
    NET_SEND_SEND,
    NET_SEND_WAIT_RECEIVE,
};

// The steps of IrcRhythmCheck_StepStart
enum {
    START_BEGIN,
    START_HIDE_BG,
    START_UNUSED,
    START_COUNTDOWN,
};

// The steps of IrcRhythmCheck_StepResult
enum {
    RESULT_EXCHANGE_IDS_FIRST,
    RESULT_PRINT_CHECKING,
    RESULT_SEND_TAPS,
    RESULT_SEND_COUNT,
    RESULT_EXCHANGE_IDS_LAST,
    RESULT_WAIT_CONNECTED,
    RESULT_WAIT_SCORE,
    RESULT_FINISH,
};

typedef struct {
    int x;
    int y;
} IrcRhythmPoint;

static inline void IrcRhythmPoint_Set(IrcRhythmPoint *point, int x, int y) {
    point->x = x;
    point->y = y;
}

// A tap: when it was, and how long after the one before
typedef struct {
    int time;
    int interval;
} IrcRhythmTap;

// What a player sends the other
typedef struct {
    IrcRhythmTap taps[TAP_CAPACITY];
    u16 count;
    u16 extraTaps;
    u64 start;
} IrcRhythmData;

typedef struct {
    CompatibleIrcSystem *sys;
    int state;
    IrcRhythmData peer;
    IrcRhythmData own;
    IrcRhythmData send;
    BOOL received;
} IrcRhythmNet;

typedef struct {
    CellActorUnit *unit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    u32 subPalette;
    u32 subChars;
    u32 subCellAnims;
    u32 countdownPalette;
    u32 countdownChars;
    u32 countdownCellAnims;
    CellActor *actors[CELL_ACTOR_COUNT];
} IrcRhythmCellActor;

typedef struct {
    // The characters of the window frame
    u32 frameChars;
} IrcRhythmBG;

typedef struct {
    IrcRhythmBG bg;
    IrcRhythmCellActor cellActor;
    TCB *vblankTask;
} IrcRhythmGraphic;

typedef struct {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    WordSet *wordSet;
} IrcRhythmText;

typedef struct {
    BmpWindow *window;
    PrintWindow printWindow;
    StringBuf *stringBuffer;
    u16 color;
} IrcRhythmWindow;

// A sparkle that flies from a point to another
typedef struct {
    CellActor *actor;
    u32 surface;
    BOOL active;
    VecFx32 start;
    VecFx32 end;
    u32 frame;
    u32 duration;
} IrcRhythmParticle;

typedef struct {
    IrcRhythmParticle particles[PARTICLE_COUNT];
    int mode;
    u32 timer;
    u32 interval;
} IrcRhythmParticles;

// The 3, 2, 1 before the taps
typedef struct {
    CellActor *actor;
    u32 unk4;
    u32 unk8;
    u32 frame;
    u32 count;
    BOOL active;
    BOOL done;
} IrcRhythmCountdown;

// The color of palette 5 of BG 0 that swings between two colors while the taps last
typedef struct {
    u16 color;
    u16 angle;
    BOOL enabled;
    u32 unk8;
    BOOL active;
} IrcRhythmFlash;

typedef struct IrcRhythmCheckWork IrcRhythmCheckWork;
typedef void (*IrcRhythmStepFunction)(IrcRhythmCheckWork *work, u16 *state);

struct IrcRhythmCheckWork {
    IrcRhythmGraphic graphic;
    IrcRhythmText text;
    // The message
    IrcRhythmWindow messageWindow;
    IrcRhythmNet net;
    IrcRhythmParticles particles;
    IrcAppBar *button;
    IrcRhythmCountdown countdown;
    IrcRhythmFlash flash;
    // The title
    IrcRhythmWindow titleWindow;
    IrcRhythmWindow hintWindow;
    IrcRhythmStepFunction step;
    u16 stepState;
    u16 timer;
    BOOL stepDone;
    u32 unk810;
    IrcRhythmData data;
    u32 unk898;
    // Whether the taps are done and are being scored
    BOOL scoring;
    u16 resultState;
    u16 resultTimer;
    TCB *vblankTask;
    BOOL clearBlend;
    // Whether a tap was made this frame
    BOOL tapped;
    IrcCompatibleParam2 *param;
};

static BOOL IrcRhythmCheck_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcRhythmCheck_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcRhythmCheck_Main(GameProc *proc, u32 *state, void *param, void *work);
static void IrcRhythmGraphic_Create(IrcRhythmGraphic *graphic, HeapID heapId);
static void IrcRhythmGraphic_Free(IrcRhythmGraphic *graphic);
static void IrcRhythmGraphic_Update(IrcRhythmGraphic *graphic);
static CellActor *IrcRhythmGraphic_GetActor(IrcRhythmGraphic *graphic, int index);
static CellActorUnit *IrcRhythmGraphic_GetUnit(IrcRhythmGraphic *graphic);
static void IrcRhythmGraphic_VBlank(TCB *tcb, void *data);
static void IrcRhythmBG_Init(IrcRhythmBG *bg, HeapID heapId);
static void IrcRhythmBG_Free(IrcRhythmBG *bg);
static void IrcRhythmBG_VBlank(IrcRhythmBG *bg);
static void IrcRhythmCellActor_Init(IrcRhythmCellActor *cellActor, const BGSystemVRAMConfig *vramConfig, HeapID heapId);
static void IrcRhythmCellActor_Free(IrcRhythmCellActor *cellActor);
static void IrcRhythmCellActor_Update(IrcRhythmCellActor *cellActor);
static void IrcRhythmCellActor_VBlank(IrcRhythmCellActor *cellActor);
static CellActor *IrcRhythmCellActor_GetActor(IrcRhythmCellActor *cellActor, int index);
static CellActorUnit *IrcRhythmCellActor_GetUnit(IrcRhythmCellActor *cellActor);
static void IrcRhythmText_Init(IrcRhythmText *text, int fontType, HeapID heapId);
static void IrcRhythmText_Free(IrcRhythmText *text);
static BOOL IrcRhythmText_Update(IrcRhythmText *text);
static Font *IrcRhythmText_GetFont(IrcRhythmText *text);
static PrintQueue *IrcRhythmText_GetQueue(IrcRhythmText *text);
static MessageData *IrcRhythmText_GetMessageData(IrcRhythmText *text);
static WordSet *IrcRhythmText_GetWordSet(IrcRhythmText *text);
static void IrcRhythmWindow_Init(IrcRhythmWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                 HeapID heapId);
static void IrcRhythmWindow_InitWithColor(IrcRhythmWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                          u16 color, u8 fromEnd, HeapID heapId);
static void IrcRhythmWindow_Free(IrcRhythmWindow *win);
static BOOL IrcRhythmWindow_Flush(IrcRhythmWindow *win, IrcRhythmText *text);
static void IrcRhythmWindow_PrintMessage(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId, int x, s16 y);
static void IrcRhythmWindow_PrintMessageCentered(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId);
static void IrcRhythmWindow_PrintMessageCenteredColor(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId,
                                                      u16 color);
static void IrcRhythmWindow_PrintMessagePlayer(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId,
                                               CompatibleIrcProfile *other, s16 x, s16 y, HeapID heapId);
static void IrcRhythmWindow_Clear(IrcRhythmWindow *win);
static void IrcRhythmCountdown_Init(IrcRhythmCountdown *countdown, IrcRhythmGraphic *graphic, HeapID heapId);
static void IrcRhythmCountdown_Free(IrcRhythmCountdown *countdown);
static void IrcRhythmCountdown_Update(IrcRhythmCountdown *countdown);
static void IrcRhythmCountdown_Start(IrcRhythmCountdown *countdown);
static BOOL IrcRhythmCountdown_IsDone(IrcRhythmCountdown *countdown);
static void IrcRhythmCheck_SetStep(IrcRhythmCheckWork *work, IrcRhythmStepFunction step);
static void IrcRhythmCheck_SetStepDone(IrcRhythmCheckWork *work);
static void IrcRhythmCheck_StepStart(IrcRhythmCheckWork *work, u16 *state);
static void IrcRhythmCheck_StepCountdown(IrcRhythmCheckWork *work, u16 *state);
static void IrcRhythmCheck_StepTap(IrcRhythmCheckWork *work, u16 *state);
static void IrcRhythmCheck_StepResult(IrcRhythmCheckWork *work, u16 *state);
static void IrcRhythmCheck_StepInterrupted(IrcRhythmCheckWork *work, u16 *state);
static void IrcRhythmData_Clear(IrcRhythmData *data);
static void IrcRhythmData_Start(IrcRhythmData *data);
static BOOL IrcRhythmData_IsFull(IrcRhythmData *data);
static void IrcRhythmData_AddTap(IrcRhythmData *data);
static int IrcRhythmData_GetTapGrade(IrcRhythmData *data);
static void IrcRhythmNet_Init(IrcRhythmNet *net, CompatibleIrcSystem *sys);
static void IrcRhythmNet_Free(IrcRhythmNet *net);
static BOOL IrcRhythmNet_Send(IrcRhythmNet *net, const IrcRhythmData *data);
static void IrcRhythmNet_GetReceived(IrcRhythmNet *net, IrcRhythmData *dest);
static void IrcRhythmNet_OnReceive(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *IrcRhythmNet_GetBuffer(int netId, void *work, int size);
static BOOL IrcRhythm_GetTouch(IrcRhythmPoint *point);
static u8 IrcRhythmCheck_ComputeScore(IrcRhythmCheckWork *work);
static void IrcRhythm_BlendColor(NNS_GFD_DST_TYPE type, u16 *dest, int angle, u32 palette, u8 index, u16 from, u16 to);
static void IrcRhythmParticles_Init(IrcRhythmParticles *particles, IrcRhythmGraphic *graphic, int mode, int firstActor,
                                    u32 surface);
static void IrcRhythmParticles_Free(IrcRhythmParticles *particles);
static void IrcRhythmParticles_Update(IrcRhythmParticles *particles);
static void IrcRhythmParticles_Burst(IrcRhythmParticles *particles, const IrcRhythmPoint *origin, int palette);
static void IrcRhythmParticle_Init(IrcRhythmParticle *particle, CellActor *actor, u32 surface);
static void IrcRhythmParticle_Update(IrcRhythmParticle *particle);
static void IrcRhythmParticle_Start(IrcRhythmParticle *particle, const IrcRhythmPoint *from, const IrcRhythmPoint *to,
                                    int palette, u32 duration);
static BOOL IrcRhythmParticle_IsActive(IrcRhythmParticle *particle);
static void IrcRhythmFlash_Init(IrcRhythmFlash *flash, HeapID heapId);
static void IrcRhythmFlash_Free(IrcRhythmFlash *flash);
static void IrcRhythmFlash_Update(IrcRhythmFlash *flash);
static void IrcRhythmFlash_Start(IrcRhythmFlash *flash);
static void IrcRhythmCheck_VBlank(TCB *tcb, void *data);

// Nothing in the overlay or in another refers to it, and it is the first of the overlay's read-only data
const u32 IRC_RHYTHM_CHECK_UNUSED_400 = 0x400;

static const NetCommand sIrcRhythmCommands[1] = {
    { IrcRhythmNet_OnReceive, IrcRhythmNet_GetBuffer },
};

static const BGSystemLCDConfig sIrcRhythmLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_1, GX_BG0_AS_2D };

static const u32 sIrcRhythmBGModes[BG_COUNT] = { BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT,  BGMODE_TEXT,
                                                 BGMODE_TEXT, BGMODE_TEXT, BGMODE_AFFINE };

static const u32 sIrcRhythmBGs[BG_COUNT] = { 0, 1, 2, 4, 5, 6, 7 };

static const BGSystemVRAMConfig sIrcRhythmVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,        GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

const GameProcFunctions IRC_RHYTHM_CHECK_PROC_FUNCTIONS = {
    IrcRhythmCheck_Init,
    IrcRhythmCheck_Main,
    IrcRhythmCheck_Exit,
};

static const BGSetup sIrcRhythmBGSetups[BG_COUNT] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x18000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x0c000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x14000), 0x4000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
};

static BOOL IrcRhythmCheck_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcRhythmCheckWork *work;
    IrcCompatibleParam2 *rhythmParam = param;
    CellActorUnit *unit;
    Font *font;
    PrintQueue *queue;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_RHYTHM_CHECK, 0x20000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcRhythmCheckWork), HEAPID_IRC_RHYTHM_CHECK);
    MI_CpuFill8(work, 0, sizeof(IrcRhythmCheckWork));
    work->param = rhythmParam;
    IrcRhythmGraphic_Create(&work->graphic, HEAPID_IRC_RHYTHM_CHECK);
    IrcRhythmText_Init(&work->text, 0, HEAPID_IRC_RHYTHM_CHECK);
    if (work->param->gsys != NULL) {
        GSYS_GetGameCommSystem(work->param->gsys);
    }
    IrcRhythmWindow_Init(&work->messageWindow, 5, 1, 18, 30, 5, 8, HEAPID_IRC_RHYTHM_CHECK);
    BmpWindow_DrawFrame(work->messageWindow.window, 0, (u16)work->graphic.bg.frameChars, 6);
    IrcRhythmFlash_Init(&work->flash, HEAPID_IRC_RHYTHM_CHECK);
    if (work->param->gsys != NULL) {
        IrcRhythmWindow_PrintMessagePlayer(&work->messageWindow, &work->text, IrRhythmCheck_Text_TapTouchScreen10,
                                           work->param->profile, 0, 0, HEAPID_IRC_RHYTHM_CHECK);
    } else {
        IrcRhythmWindow_PrintMessage(&work->messageWindow, &work->text, IrRhythmCheck_Text_TapTouchScreen10, 0, 0);
    }
    IrcRhythmCountdown_Init(&work->countdown, &work->graphic, HEAPID_IRC_RHYTHM_CHECK);
    IrcRhythmWindow_InitWithColor(&work->titleWindow, 7, 6, 3, 20, 5, 8, 1, TRUE, HEAPID_IRC_RHYTHM_CHECK);
    IrcRhythmWindow_PrintMessageCentered(&work->titleWindow, &work->text, IrRhythmCheck_Text_RhythmCheck);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_X, 0x1000);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_Y, 0x1000);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_X, 0x80);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_Y, 0x28);
    IrcRhythmWindow_InitWithColor(&work->hintWindow, 2, 8, 10, 16, 2, 13, 0, FALSE, HEAPID_IRC_RHYTHM_CHECK);
    IrcRhythmNet_Init(&work->net, work->param->sys);
    IrcRhythmData_Clear(&work->data);
    IrcRhythmParticles_Init(&work->particles, &work->graphic, PARTICLES_TAPS_ONLY, 0, 0);
    unit = IrcRhythmGraphic_GetUnit(&work->graphic);
    font = IrcRhythmText_GetFont(&work->text);
    queue = IrcRhythmText_GetQueue(&work->text);
    work->button = IrcAppBar_Create(2, unit, 0, 14, 13, 2, font, queue, HEAPID_IRC_RHYTHM_CHECK);
    CompatibleIrcSystem_SetCount(work->param->sys, 1);
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, 0x22, -8);
    work->vblankTask = GFL_VBlankTCBAdd(IrcRhythmCheck_VBlank, work, 0);
    IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepStart);
    return TRUE;
}

static BOOL IrcRhythmCheck_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IrcRhythmCheckWork *work = data;

    GFL_TCBRemove(work->vblankTask);
    IrcRhythmParticles_Free(&work->particles);
    G2_BlendNone();
    IrcAppBar_Free(work->button);
    IrcRhythmNet_Free(&work->net);
    IrcRhythmCountdown_Free(&work->countdown);
    IrcRhythmFlash_Free(&work->flash);
    IrcRhythmWindow_Free(&work->hintWindow);
    IrcRhythmWindow_Free(&work->titleWindow);
    IrcRhythmWindow_Free(&work->messageWindow);
    IrcRhythmGraphic_Free(&work->graphic);
    IrcRhythmText_Free(&work->text);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_RHYTHM_CHECK);
    return TRUE;
}

static BOOL IrcRhythmCheck_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcRhythmCheckWork *work = data;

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
        *state = MAIN_RUN;
        break;
    case MAIN_RUN:
        work->step(work, &work->stepState);
        if (work->stepDone) {
            *state = MAIN_FADE_OUT;
        }
        IrcRhythmFlash_Update(&work->flash);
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
    if (IrcRhythmText_Update(&work->text)) {
        IrcRhythmWindow_Flush(&work->messageWindow, &work->text);
        IrcRhythmWindow_Flush(&work->titleWindow, &work->text);
        IrcRhythmWindow_Flush(&work->hintWindow, &work->text);
    }
    IrcRhythmGraphic_Update(&work->graphic);
    IrcRhythmParticles_Update(&work->particles);
    if (!work->tapped) {
        IrcAppBar_Update(work->button);
    }
    CompatibleIrcSystem_Update(work->param->sys);
    return FALSE;
}

static void IrcRhythmGraphic_Create(IrcRhythmGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(graphic, 0, sizeof(IrcRhythmGraphic));
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sIrcRhythmVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    IrcRhythmCellActor_Init(&graphic->cellActor, &sIrcRhythmVRAMConfig, heapId);
    IrcRhythmBG_Init(&graphic->bg, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(IrcRhythmGraphic_VBlank, graphic, 0);
}

static void IrcRhythmGraphic_Free(IrcRhythmGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    IrcRhythmBG_Free(&graphic->bg);
    IrcRhythmCellActor_Free(&graphic->cellActor);
}

static void IrcRhythmGraphic_Update(IrcRhythmGraphic *graphic) {
    IrcRhythmCellActor_Update(&graphic->cellActor);
}

static CellActor *IrcRhythmGraphic_GetActor(IrcRhythmGraphic *graphic, int index) {
    return IrcRhythmCellActor_GetActor(&graphic->cellActor, index);
}

static CellActorUnit *IrcRhythmGraphic_GetUnit(IrcRhythmGraphic *graphic) {
    return IrcRhythmCellActor_GetUnit(&graphic->cellActor);
}

static void IrcRhythmGraphic_VBlank(TCB *tcb, void *data) {
    IrcRhythmGraphic *graphic = data;

    IrcRhythmBG_VBlank(&graphic->bg);
    IrcRhythmCellActor_VBlank(&graphic->cellActor);
}

static void IrcRhythmBG_Init(IrcRhythmBG *bg, HeapID heapId) {
    ArcTool *arc;
    int i;

    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sIrcRhythmLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sIrcRhythmBGs[i], &sIrcRhythmBGSetups[i], sIrcRhythmBGModes[i]);
        GFL_BGSystemClearBG(sIrcRhythmBGs[i]);
        GFL_BGSystemSetBGEnabled(sIrcRhythmBGs[i], TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 36, 1, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 48, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 37, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 47, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemFillChar(5, 0, 1, 0);
    bg->frameChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 49, 5, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x1a0, 0x20, heapId);
    GFL_BGSystemFillChar(2, 0, 1, 0);
}

static void IrcRhythmBG_Free(IrcRhythmBG *bg) {
    int i;

    GFL_BGSystemFreeFilledChar(2, 1, 0);
    GFL_BGSystemFreeCharMemory(5, (u16)bg->frameChars, (u16)(bg->frameChars >> 16));
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sIrcRhythmBGs[i]);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void IrcRhythmBG_VBlank(IrcRhythmBG *bg) {
    GFL_BGSystemUpdate();
}

static void IrcRhythmCellActor_Init(IrcRhythmCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                    HeapID heapId) {
    ArcTool *arc;
    CellActorSetup setup;
    int i;

    MI_CpuFill8(cellActor, 0, sizeof(IrcRhythmCellActor));
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, vramConfig, heapId);
    cellActor->unit = CellActorUnit_Create(128, 0, heapId);
    CellActorUnit_UseSystemRenderer(cellActor->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    cellActor->palette = CellActorSystem_LoadPltt(arc, 35, CELL_ACTOR_VRAM_MAIN, 0, heapId);
    cellActor->chars = CellActorSystem_LoadChars(arc, 34, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    cellActor->cellAnims = CellActorSystem_LoadCellAnims(arc, 33, 32, heapId);
    cellActor->countdownPalette = CellActorSystem_LoadPlttRange(arc, 12, CELL_ACTOR_VRAM_MAIN, 0xe0, 12, 1, heapId);
    cellActor->countdownChars = CellActorSystem_LoadChars(arc, 11, FALSE, CELL_ACTOR_VRAM_MAIN, heapId);
    cellActor->countdownCellAnims = CellActorSystem_LoadCellAnims(arc, 10, 9, heapId);
    cellActor->subPalette = CellActorSystem_LoadPltt(arc, 35, CELL_ACTOR_VRAM_SUB, 0, heapId);
    cellActor->subChars = CellActorSystem_LoadChars(arc, 34, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    cellActor->subCellAnims = CellActorSystem_LoadCellAnims(arc, 33, 32, heapId);
    GFL_ArcToolFree(arc);
    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < PARTICLE_COUNT; i++) {
        cellActor->actors[i] = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette,
                                                cellActor->cellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(cellActor->actors[i], FALSE);
        CellActor_SetBgPriority(cellActor->actors[i], 3);
        CellActor_SetAutoAnim(cellActor->actors[i], TRUE);
        CellActor_SetSequence(cellActor->actors[i], 0);
    }
    setup.x = 128;
    setup.y = 96;
    for (i = COUNTDOWN_ACTOR; i < COUNTDOWN_ACTOR + 3; i++) {
        setup.sequence = i - 30;
        cellActor->actors[i] = CellActor_Create(cellActor->unit, cellActor->countdownChars, cellActor->countdownPalette,
                                                cellActor->countdownCellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, heapId);
        CellActor_SetVisible(cellActor->actors[i], FALSE);
        CellActor_SetPalette(cellActor->actors[i], 0, TRUE);
    }
}

static void IrcRhythmCellActor_Free(IrcRhythmCellActor *cellActor) {
    int i;

    for (i = 0; i < CELL_ACTOR_COUNT; i++) {
        if (cellActor->actors[i] != NULL) {
            CellActor_Delete(cellActor->actors[i]);
        }
    }
    CellActorSystem_FreePltt(cellActor->palette);
    CellActorSystem_FreeChars(cellActor->chars);
    CellActorSystem_FreeCellAnims(cellActor->cellAnims);
    CellActorSystem_FreePltt(cellActor->subPalette);
    CellActorSystem_FreeChars(cellActor->subChars);
    CellActorSystem_FreeCellAnims(cellActor->subCellAnims);
    CellActorSystem_FreePltt(cellActor->countdownPalette);
    CellActorSystem_FreeChars(cellActor->countdownChars);
    CellActorSystem_FreeCellAnims(cellActor->countdownCellAnims);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(IrcRhythmCellActor));
}

static void IrcRhythmCellActor_Update(IrcRhythmCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void IrcRhythmCellActor_VBlank(IrcRhythmCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActor *IrcRhythmCellActor_GetActor(IrcRhythmCellActor *cellActor, int index) {
    return cellActor->actors[index];
}

static CellActorUnit *IrcRhythmCellActor_GetUnit(IrcRhythmCellActor *cellActor) {
    return cellActor->unit;
}

static void IrcRhythmText_Init(IrcRhythmText *text, int fontType, HeapID heapId) {
    MI_CpuFill8(text, 0, sizeof(IrcRhythmText));
    GFL_TextRndInitColorIndexLUT();
    switch (fontType) {
    case 0:
        text->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
        break;
    case 1:
        text->font = GFL_FontCreate(ARCID_FONT, 1, 0, FALSE, heapId);
        break;
    }
    text->queue = PrintQueue_CreateDefault(heapId);
    text->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_RHYTHM_CHECK, heapId);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_SUB_BG, 0x1c0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, PALTYPE_MAIN_BG, 0x1c0, 0x20, heapId);
}

static void IrcRhythmText_Free(IrcRhythmText *text) {
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
    PrintQueue_Free(text->queue);
    GFL_FontFree(text->font);
    MI_CpuFill8(text, 0, sizeof(IrcRhythmText));
}

static BOOL IrcRhythmText_Update(IrcRhythmText *text) {
    return PrintQueue_Main(text->queue);
}

static Font *IrcRhythmText_GetFont(IrcRhythmText *text) {
    return text->font;
}

static PrintQueue *IrcRhythmText_GetQueue(IrcRhythmText *text) {
    return text->queue;
}

static MessageData *IrcRhythmText_GetMessageData(IrcRhythmText *text) {
    return text->messageData;
}

static WordSet *IrcRhythmText_GetWordSet(IrcRhythmText *text) {
    return text->wordSet;
}

static void IrcRhythmWindow_Init(IrcRhythmWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                 HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcRhythmWindow));
    win->color = 15;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    IrcRhythmWindow_Clear(win);
    BmpWindow_TransferNow(win->window);
}

static void IrcRhythmWindow_InitWithColor(IrcRhythmWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                          u16 color, u8 fromEnd, HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcRhythmWindow));
    win->color = color;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, fromEnd);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcRhythmWindow_Free(IrcRhythmWindow *win) {
    GFL_StringBufFree(win->stringBuffer);
    BmpWindow_Free(win->window);
    MI_CpuFill8(win, 0, sizeof(IrcRhythmWindow));
}

static BOOL IrcRhythmWindow_Flush(IrcRhythmWindow *win, IrcRhythmText *text) {
    PrintWindow_Flush(&win->printWindow, text->queue);
    return PrintWindow_IsPrinted(&win->printWindow);
}

static void IrcRhythmWindow_PrintMessage(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId, int x, s16 y) {
    MessageData *messageData = IrcRhythmText_GetMessageData(text);
    PrintQueue *queue = IrcRhythmText_GetQueue(text);
    Font *font = IrcRhythmText_GetFont(text);

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

static void IrcRhythmWindow_PrintMessageCentered(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId) {
    IrcRhythmWindow_PrintMessageCenteredColor(win, text, messageId, PRINT_COLOR(15, 14, 4));
}

static void IrcRhythmWindow_PrintMessageCenteredColor(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId,
                                                      u16 color) {
    MessageData *messageData = IrcRhythmText_GetMessageData(text);
    PrintQueue *queue = IrcRhythmText_GetQueue(text);
    Font *font = IrcRhythmText_GetFont(text);
    u16 x;
    u16 y;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    x = BmpWindow_GetSizeX(win->window) * 4;
    y = BmpWindow_GetSizeY(win->window) * 4;
    x -= (u16)(GFL_FontGetBlockWidth(win->stringBuffer, font, 0) / 2);
    y -= (u16)(GFL_FontGetBlockHeight(win->stringBuffer, font) / 2);
    PrintWindow_Print(&win->printWindow, queue, x, y, win->stringBuffer, font, color);
}

static void IrcRhythmWindow_PrintMessagePlayer(IrcRhythmWindow *win, IrcRhythmText *text, u32 messageId,
                                               CompatibleIrcProfile *other, s16 x, s16 y, HeapID heapId) {
    WordSet *wordSet;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    StringBuf *format;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    wordSet = IrcRhythmText_GetWordSet(text);
    messageData = IrcRhythmText_GetMessageData(text);
    copyVarForText(wordSet, 0, &other->trainer);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, win->stringBuffer, format);
    GFL_StringBufFree(format);
    queue = IrcRhythmText_GetQueue(text);
    font = IrcRhythmText_GetFont(text);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

static void IrcRhythmWindow_Clear(IrcRhythmWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_FlushChar(win->window);
}

static void IrcRhythmCountdown_Init(IrcRhythmCountdown *countdown, IrcRhythmGraphic *graphic, HeapID heapId) {
    int i;

    MI_CpuFill8(countdown, 0, sizeof(IrcRhythmCountdown));
    for (i = 0; i < COUNTDOWN_COUNT; i++) {
        countdown->actor = IrcRhythmGraphic_GetActor(graphic, COUNTDOWN_ACTOR + i);
    }
}

static void IrcRhythmCountdown_Free(IrcRhythmCountdown *countdown) {
    MI_CpuFill8(countdown, 0, sizeof(IrcRhythmCountdown));
}

static void IrcRhythmCountdown_Update(IrcRhythmCountdown *countdown) {
    if (countdown->active) {
        if (countdown->frame == 0) {
            GFL_SoundSEPlay(SEQ_SE_SYS_43);
            CellActor_SetVisible(countdown->actor, TRUE);
            CellActor_SetSequence(countdown->actor, 4 - countdown->count);
        }
        if (countdown->frame++ >= COUNTDOWN_FRAME_COUNT) {
            countdown->frame = 0;
            countdown->count++;
        }
        if (countdown->count == COUNTDOWN_COUNT) {
            GFL_SoundSEPlay(SEQ_SE_SYS_44);
            countdown->done = TRUE;
            countdown->active = FALSE;
            CellActor_SetVisible(countdown->actor, FALSE);
        }
    }
}

static void IrcRhythmCountdown_Start(IrcRhythmCountdown *countdown) {
    countdown->frame = 0;
    countdown->count = 0;
    countdown->active = TRUE;
}

static BOOL IrcRhythmCountdown_IsDone(IrcRhythmCountdown *countdown) {
    return countdown->done;
}

static void IrcRhythmCheck_SetStep(IrcRhythmCheckWork *work, IrcRhythmStepFunction step) {
    work->step = step;
    work->stepState = 0;
}

static void IrcRhythmCheck_SetStepDone(IrcRhythmCheckWork *work) {
    work->stepDone = TRUE;
}

// Waits for the screen to appear, and starts the countdown
static void IrcRhythmCheck_StepStart(IrcRhythmCheckWork *work, u16 *state) {
    switch (*state) {
    case START_BEGIN:
        work->timer = 0;
        *state = START_HIDE_BG;
        break;
    case START_HIDE_BG:
        GFL_BGSystemSetBGEnabled(2, FALSE);
        *state = START_COUNTDOWN;
        break;
    case START_COUNTDOWN:
        IrcRhythmCountdown_Start(&work->countdown);
        IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepCountdown);
        break;
    }
    if (IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_RHYTHM_CHECK_RESULT_CANCELLED;
        IrcRhythmCheck_SetStepDone(work);
    }
    if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepInterrupted);
    }
}

static void IrcRhythmCheck_StepCountdown(IrcRhythmCheckWork *work, u16 *state) {
    IrcRhythmCountdown_Update(&work->countdown);
    if (IrcRhythmCountdown_IsDone(&work->countdown)) {
        work->clearBlend = TRUE;
        IrcRhythmData_Start(&work->data);
        IrcRhythmFlash_Start(&work->flash);
        IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepTap);
    }
    if (IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_RHYTHM_CHECK_RESULT_CANCELLED;
        IrcRhythmCheck_SetStepDone(work);
    }
    if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepInterrupted);
    }
}

// Takes the taps, and scores them once there are ten
static void IrcRhythmCheck_StepTap(IrcRhythmCheckWork *work, u16 *state) {
    IrcRhythmPoint touch;
    IrcRhythmData *data = &work->data;

    work->tapped = FALSE;
    if (!IrcAppBar_IsPressedOrDone(work->button)) {
        if (IrcRhythm_GetTouch(&touch)) {
            int grade = IrcRhythmData_GetTapGrade(data);

            IrcRhythmParticles_Burst(&work->particles, &touch, grade);
            if (work->resultState == 0) {
                IrcRhythmData_AddTap(data);
            }
            work->tapped = TRUE;
        }
    }
    if (IrcRhythmData_IsFull(data)) {
        if (!work->scoring) {
            IrcRhythmWindow_PrintMessage(&work->messageWindow, &work->text,
                                         IrRhythmCheck_Text_CheckCompleteCreateInfrared, 0, 0);
            GFL_SoundSEPlay(SEQ_SE_SYS_21);
            work->scoring = TRUE;
        }
        if (work->scoring) {
            IrcRhythmCheck_StepResult(work, &work->resultState);
        }
    }
    if (!work->scoring) {
        if (IrcAppBar_GetResult(work->button) == 1) {
            work->param->result = IRC_RHYTHM_CHECK_RESULT_CANCELLED;
            IrcRhythmCheck_SetStepDone(work);
        }
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
            IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepInterrupted);
        }
    }
}

// Sends the taps to the other player, and scores the two
static void IrcRhythmCheck_StepResult(IrcRhythmCheckWork *work, u16 *state) {
    IrcRhythmData received;
    int diff;

    if (*state < RESULT_WAIT_CONNECTED) {
        if (IrcAppBar_GetResult(work->button) == 1) {
            CompatibleIrcSystem_ResetState(work->param->sys);
            work->param->result = IRC_RHYTHM_CHECK_RESULT_CANCELLED;
            IrcRhythmCheck_SetStepDone(work);
            return;
        }
    }
    switch (*state) {
    case RESULT_EXCHANGE_IDS_FIRST:
        if (CompatibleIrcSystem_ExchangeIds(work->param->sys, 2)) {
            *state = RESULT_PRINT_CHECKING;
        }
        break;
    case RESULT_PRINT_CHECKING:
        IrcRhythmWindow_PrintMessage(&work->messageWindow, &work->text,
                                     IrRhythmCheck_Text_CheckingPleaseMaintainInfrared, 0, 0);
        *state = RESULT_SEND_TAPS;
        break;
    case RESULT_SEND_TAPS:
        if (IrcRhythmNet_Send(&work->net, &work->data)) {
            *state = RESULT_SEND_COUNT;
        }
        break;
    case RESULT_SEND_COUNT:
        CompatibleIrcSystem_SetCount(work->param->sys, 2);
        if (CompatibleIrcSystem_SendCount(work->param->sys)) {
            *state = RESULT_EXCHANGE_IDS_LAST;
        }
        break;
    case RESULT_EXCHANGE_IDS_LAST:
        if (CompatibleIrcSystem_ExchangeIds(work->param->sys, 3)) {
            IrcAppBar_SetActive(work->button, FALSE);
            *state = RESULT_WAIT_CONNECTED;
        }
        break;
    case RESULT_WAIT_CONNECTED:
        if (work->timer < CONNECTED_FRAMES) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_12);
        IrcRhythmWindow_PrintMessage(&work->messageWindow, &work->text,
                                     IrRhythmCheck_Text_YouveCreatedInfraredConnection, 0, 0);
        *state = RESULT_WAIT_SCORE;
        break;
    case RESULT_WAIT_SCORE:
        if (work->resultTimer++ < SCORE_FRAMES) {
            return;
        }
        work->param->score = IrcRhythmCheck_ComputeScore(work);
        IrcRhythmNet_GetReceived(&work->net, &received);
        diff = work->data.extraTaps - received.extraTaps;
        if (diff < 0) {
            diff = -diff;
        }
        work->param->extraTapDiff = diff;
        work->param->result = IRC_RHYTHM_CHECK_RESULT_DONE;
        *state = RESULT_FINISH;
        return;
    case RESULT_FINISH:
        IrcRhythmCheck_SetStepDone(work);
        return;
    }
    if (*state >= RESULT_PRINT_CHECKING && *state <= RESULT_WAIT_CONNECTED && work->timer <= CONNECTED_FRAMES) {
        work->timer++;
    }
    if (*state < RESULT_SEND_COUNT) {
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
            IrcRhythmCheck_SetStep(work, IrcRhythmCheck_StepInterrupted);
        }
    }
}

// The link broke: ends the screen
static void IrcRhythmCheck_StepInterrupted(IrcRhythmCheckWork *work, u16 *state) {
    switch (*state) {
    case INTERRUPTED_CHECK:
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) > 0) {
            work->param->score = 0;
            work->param->result = IRC_RHYTHM_CHECK_RESULT_CANCELLED;
            IrcRhythmCheck_SetStepDone(work);
            return;
        }
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) < 0) {
            *state = INTERRUPTED_SET_RESULT;
            return;
        }
        break;
    case INTERRUPTED_SET_RESULT:
        work->param->score = 0;
        work->param->result = IRC_RHYTHM_CHECK_RESULT_INTERRUPTED;
        *state = INTERRUPTED_PRINT;
        break;
    case INTERRUPTED_PRINT:
        IrcRhythmWindow_PrintMessage(&work->messageWindow, &work->text,
                                     IrRhythmCheck_Text_ConnectionInterruptedPleaseRealign, 0, 0);
        *state = INTERRUPTED_EXCHANGE_IDS;
        break;
    case INTERRUPTED_EXCHANGE_IDS:
        if (CompatibleIrcSystem_ExchangeIds(work->param->sys, 6)) {
            *state = INTERRUPTED_FINISH;
        }
        break;
    case INTERRUPTED_FINISH:
        IrcRhythmCheck_SetStepDone(work);
        break;
    }
}

static void IrcRhythmData_Clear(IrcRhythmData *data) {
    MI_CpuFill8(data, 0, sizeof(IrcRhythmData));
}

// Starts the clock that the taps are timed from
static void IrcRhythmData_Start(IrcRhythmData *data) {
    // BUG: the clock is only started if it already was
#ifdef BUGFIX
    if (!OS_IsTickAvailable()) {
#else
    if (OS_IsTickAvailable()) {
#endif
        OS_InitTick();
    }
    data->start = OS_TicksToMilliSeconds(OS_GetTick());
}

static BOOL IrcRhythmData_IsFull(IrcRhythmData *data) {
    if (data->count >= TAP_COUNT) {
        return TRUE;
    }
    return FALSE;
}

static void IrcRhythmData_AddTap(IrcRhythmData *data) {
    if (data->count < TAP_COUNT) {
        data->taps[data->count].time = OS_TicksToMilliSeconds(OS_GetTick()) - data->start;
        if (data->count == 0) {
            data->taps[data->count].interval = 0;
        } else {
            data->taps[data->count].interval = data->taps[data->count].time - data->taps[data->count - 1].time;
        }
        data->count++;
    } else if (data->extraTaps < EXTRA_TAP_MAX) {
        data->extraTaps++;
    }
}

// Compares the last two intervals, plays a sound for how they differ and returns the tap's grade
static int IrcRhythmData_GetTapGrade(IrcRhythmData *data) {
    u32 sound;
    int grade;
    int diff;

    if (data->count < 2) {
        sound = SEQ_SE_SYS_13;
        grade = TAP_GRADE_ON_BEAT;
    } else {
        diff = data->taps[data->count - 1].interval - data->taps[data->count - 2].interval;
        if (MATH_ABS(diff) >= 0 && MATH_ABS(diff) < 50) {
            sound = SEQ_SE_SYS_13;
            grade = TAP_GRADE_ON_BEAT;
        } else if (diff < 0) {
            if (MATH_ABS(diff) < 200) {
                sound = SEQ_SE_SYS_16;
                grade = TAP_GRADE_EARLY;
            } else {
                sound = SEQ_SE_SYS_17;
                grade = TAP_GRADE_EARLY_FAR;
            }
        } else {
            if (MATH_ABS(diff) < 200) {
                sound = SEQ_SE_SYS_14;
                grade = TAP_GRADE_LATE;
            } else {
                sound = SEQ_SE_SYS_15;
                grade = TAP_GRADE_LATE_FAR;
            }
        }
    }
    GFL_SoundSEPlay(sound);
    return grade;
}

static void IrcRhythmNet_Init(IrcRhythmNet *net, CompatibleIrcSystem *sys) {
    MI_CpuFill8(net, 0, sizeof(IrcRhythmNet));
    net->sys = sys;
    CompatibleIrcSystem_AddCommands(sys, NET_COMMAND_BASE, sIrcRhythmCommands, 1, net);
}

static void IrcRhythmNet_Free(IrcRhythmNet *net) {
    CompatibleIrcSystem_RemoveCommands(net->sys, NET_COMMAND_BASE);
    MI_CpuFill8(net, 0, sizeof(IrcRhythmNet));
}

// Sends the data, and returns TRUE once the other player's has also arrived
static BOOL IrcRhythmNet_Send(IrcRhythmNet *net, const IrcRhythmData *data) {
    switch (net->state) {
    case NET_SEND_COPY:
        net->send = *data;
        net->state = NET_SEND_SEND;
        break;
    case NET_SEND_SEND:
        if (CompatibleIrcSystem_SendEx(net->sys, NET_COMMAND_BASE, sizeof(IrcRhythmData), &net->send,
                                       !GFL_NetGetHandleNetId(NetHandle_GetOwn()), 0, FALSE, TRUE)) {
            net->state = NET_SEND_WAIT_RECEIVE;
        }
        break;
    case NET_SEND_WAIT_RECEIVE:
        if (net->received) {
            net->received = FALSE;
            net->state = NET_SEND_COPY;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void IrcRhythmNet_GetReceived(IrcRhythmNet *net, IrcRhythmData *dest) {
    *dest = net->peer;
}

static void IrcRhythmNet_OnReceive(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    IrcRhythmNet *net = arg;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            net->received = TRUE;
        }
    }
}

static void *IrcRhythmNet_GetBuffer(int netId, void *arg, int size) {
    IrcRhythmNet *net = arg;

    if (netId == NetSystem_GetNetId()) {
        return &net->own;
    }
    return &net->peer;
}

// Reads a touch inside the area of the screen that counts
static BOOL IrcRhythm_GetTouch(IrcRhythmPoint *point) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && x <= TOUCH_MAX_X && y <= TOUCH_MAX_Y) {
        point->x = x;
        point->y = y;
        return TRUE;
    }
    return FALSE;
}

// Scores how close the two players' rhythms were, from how long all the taps took and how each interval differed
static u8 IrcRhythmCheck_ComputeScore(IrcRhythmCheckWork *work) {
    IrcRhythmData own = work->data;
    IrcRhythmData peer;
    // BUG: nothing sets this if the two durations differ by 30000 ms or more
#ifdef BUGFIX
    u32 base = 0;
#else
    u32 base;
#endif
    u32 sum;
    u32 diff;
    int i;

    IrcRhythmNet_GetReceived(&work->net, &peer);
    diff = (own.taps[own.count - 1].time - own.taps[0].time) - (peer.taps[peer.count - 1].time - peer.taps[0].time);
    if ((int)diff < 0) {
        diff = -diff;
    }
    if (diff == 0) {
        base = 100;
    } else if (diff < 500) {
        base = 90;
    } else if (diff < 1000) {
        base = 80;
    } else if (diff < 3000) {
        base = 70;
    } else if (diff < 5000) {
        base = 60;
    } else if (diff < 10000) {
        base = 50;
    } else if (diff < 15000) {
        base = 40;
    } else if (diff < 20000) {
        base = 30;
    } else if (diff < 25000) {
        base = 20;
    } else if (diff < 30000) {
        base = 10;
    }
    sum = 0;
    for (i = 1; i < TAP_COUNT; i++) {
        diff = own.taps[i].interval - peer.taps[i].interval;
        if ((int)diff < 0) {
            diff = -diff;
        }
        if (diff == 0) {
            sum += 100;
        } else if (diff < 50) {
            sum += 90;
        } else if (diff < 100) {
            sum += 80;
        } else if (diff < 200) {
            sum += 70;
        } else if (diff < 300) {
            sum += 60;
        } else if (diff < 400) {
            sum += 50;
        } else if (diff < 500) {
            sum += 40;
        } else if (diff < 600) {
            sum += 30;
        } else if (diff < 1000) {
            sum += 20;
        } else if (diff < 15000) {
            sum += 10;
        }
    }
    return (base + sum / 9) / 2;
}

// Sets a color of a palette to a blend of two colors, by how far the angle has gone around a circle
static void IrcRhythm_BlendColor(NNS_GFD_DST_TYPE type, u16 *dest, int angle, u32 palette, u8 index, u16 from, u16 to) {
    u8 fromR = from & GX_RGB_R_MASK;
    u8 fromG = (from & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 fromB = (from & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    u8 toR = to & GX_RGB_R_MASK;
    u8 toG = (to & GX_RGB_G_MASK) >> GX_RGB_G_SHIFT;
    u8 toB = (to & GX_RGB_B_MASK) >> GX_RGB_B_SHIFT;
    s16 weight = (FX_CosIdx(angle) + FX32_ONE) / 2;
    int stepB = (toB - fromB) * weight >> FX32_SHIFT;
    int stepR = (toR - fromR) * weight >> FX32_SHIFT;
    int stepG = (toG - fromG) * weight >> FX32_SHIFT;

    *dest = GX_RGB((u8)(fromR + stepR), (u8)(fromG + stepG), (u8)(fromB + stepB));
    NNS_GfdRegisterNewVramTransferTask(type, palette * 0x20 + index * 2, dest, 2);
}

static void IrcRhythmParticles_Init(IrcRhythmParticles *particles, IrcRhythmGraphic *graphic, int mode, int firstActor,
                                    u32 surface) {
    int i;

    MI_CpuFill8(particles, 0, sizeof(IrcRhythmParticles));
    particles->mode = mode;
    particles->timer = 0;
    particles->interval = 10;
    for (i = 0; i < PARTICLE_COUNT; i++) {
        IrcRhythmParticle_Init(&particles->particles[i], IrcRhythmGraphic_GetActor(graphic, firstActor + i), surface);
    }
}

static void IrcRhythmParticles_Free(IrcRhythmParticles *particles) {
    MI_CpuFill8(particles, 0, sizeof(IrcRhythmParticles));
}

static void IrcRhythmParticles_Update(IrcRhythmParticles *particles) {
    IrcRhythmPoint b;
    IrcRhythmPoint a;
    u32 duration;
    u8 side;
    int palette;
    u16 angle;
    int i;
    int x;

    switch (particles->mode) {
    case PARTICLES_RISE:
        if (particles->timer++ > particles->interval) {
            particles->timer = 0;
            for (i = 0; i < PARTICLE_COUNT; i++) {
                if (!IrcRhythmParticle_IsActive(&particles->particles[i])) {
                    side = GFL_RandomLC(2);
                    x = GFL_RandomLC(256);
                    IrcRhythmPoint_Set(&b, x, -36);
                    IrcRhythmPoint_Set(&a, x, 228);
                    duration = GFL_RandomLC(50) + 110;
                    palette = 2;
                    if (GFL_RandomLC(2)) {
                        palette = 5;
                    }
                    if (side) {
                        IrcRhythmParticle_Start(&particles->particles[i], &a, &b, palette, duration);
                    } else {
                        IrcRhythmParticle_Start(&particles->particles[i], &b, &a, palette, duration);
                    }
                    break;
                }
            }
        }
        break;
    case PARTICLES_TAPS_ONLY:
        break;
    case PARTICLES_CONVERGE:
        if (particles->timer++ > particles->interval) {
            particles->timer = 0;
            for (i = 0; i < PARTICLE_COUNT; i++) {
                if (!IrcRhythmParticle_IsActive(&particles->particles[i])) {
                    angle = GFL_RandomLC(0xffff);
                    IrcRhythmPoint_Set(&b, FX_Whole(FX_SinIdx(angle) << 8), FX_Whole(FX_CosIdx(angle) << 8));
                    IrcRhythmPoint_Set(&a, 128, 96);
                    duration = GFL_RandomLC(50) + 110;
                    palette = 2;
                    if (GFL_RandomLC(2)) {
                        palette = 5;
                    }
                    IrcRhythmParticle_Start(&particles->particles[i], &b, &a, palette, duration);
                    break;
                }
            }
        }
        break;
    }
    for (i = 0; i < PARTICLE_COUNT; i++) {
        IrcRhythmParticle_Update(&particles->particles[i]);
    }
}

// Sends sparkles out from a tap, in the color of its grade
static void IrcRhythmParticles_Burst(IrcRhythmParticles *particles, const IrcRhythmPoint *origin, int palette) {
    VecFx32 center;
    VecFx32 ring;
    VecFx32 dir;
    IrcRhythmPoint target;
    u16 angle;
    int burst;
    int i;

    center.x = origin->x << FX32_SHIFT;
    center.y = origin->y << FX32_SHIFT;
    center.z = 0;
    for (burst = 0; burst < 12; burst++) {
        for (i = 0; i < PARTICLE_COUNT; i++) {
            if (!IrcRhythmParticle_IsActive(&particles->particles[i])) {
                angle = GFL_RandomLC(0xffff);
                target.x = FX_Whole(FX_SinIdx(angle) << 8);
                target.y = FX_Whole(FX_CosIdx(angle) << 8);
                ring.x = target.x << FX32_SHIFT;
                ring.y = target.y << FX32_SHIFT;
                ring.z = 0;
                VEC_Subtract(&ring, &center, &dir);
                VEC_Normalize(&dir, &dir);
                target.x = FX_Whole(dir.x << 8);
                target.y = FX_Whole(dir.y << 8);
                target.x += origin->x;
                target.y += origin->y;
                IrcRhythmParticle_Start(&particles->particles[i], origin, &target, palette, GFL_RandomLC(5) + 40);
                break;
            }
        }
    }
}

static void IrcRhythmParticle_Init(IrcRhythmParticle *particle, CellActor *actor, u32 surface) {
    MI_CpuFill8(particle, 0, sizeof(IrcRhythmParticle));
    particle->actor = actor;
    particle->surface = surface;
}

static void IrcRhythmParticle_Update(IrcRhythmParticle *particle) {
    VecFx32 dir;
    VecFx32 current;
    CellActorPosition pos;
    fx32 length;

    if (particle->active) {
        VEC_Subtract(&particle->end, &particle->start, &dir);
        length = VEC_Mag(&dir);
        VEC_Normalize(&dir, &dir);
        VEC_MultAdd(length * particle->frame / particle->duration, &dir, &particle->start, &current);
        pos.x = current.x >> FX32_SHIFT;
        pos.y = current.y >> FX32_SHIFT;
        if (particle->frame++ > particle->duration) {
            // BUG: the end is in fixed point, and the position is not
#ifdef BUGFIX
            pos.x = particle->end.x >> FX32_SHIFT;
            pos.y = particle->end.y >> FX32_SHIFT;
#else
            pos.x = particle->end.x;
            pos.y = particle->end.y;
#endif
            CellActor_SetVisible(particle->actor, FALSE);
            particle->active = FALSE;
        }
        CellActor_SetSurfacePosition(particle->actor, &pos, particle->surface);
    }
}

static void IrcRhythmParticle_Start(IrcRhythmParticle *particle, const IrcRhythmPoint *from, const IrcRhythmPoint *to,
                                    int palette, u32 duration) {
    particle->active = TRUE;
    VEC_Set(&particle->start, FX32_CONST(from->x), FX32_CONST(from->y), 0);
    VEC_Set(&particle->end, FX32_CONST(to->x), FX32_CONST(to->y), 0);
    particle->frame = 0;
    particle->duration = duration;
    CellActor_SetVisible(particle->actor, TRUE);
    CellActor_SetPalette(particle->actor, (u8)palette, TRUE);
}

static BOOL IrcRhythmParticle_IsActive(IrcRhythmParticle *particle) {
    return particle->active;
}

static void IrcRhythmFlash_Init(IrcRhythmFlash *flash, HeapID heapId) {
    MI_CpuFill8(flash, 0, sizeof(IrcRhythmFlash));
    flash->enabled = TRUE;
}

static void IrcRhythmFlash_Free(IrcRhythmFlash *flash) {
    MI_CpuFill8(flash, 0, sizeof(IrcRhythmFlash));
}

static void IrcRhythmFlash_Update(IrcRhythmFlash *flash) {
    if (flash->active && flash->enabled) {
        u16 angle = flash->angle;

        if (angle + 0x400 >= 0x10000) {
            flash->angle = angle - 0xfc00;
        } else {
            flash->angle = angle + 0x400;
        }
        IrcRhythm_BlendColor(NNS_GFD_DST_2D_BG_PLTT_MAIN, &flash->color, flash->angle, 5, 3, 0x6adf, 0x55fe);
    }
}

static void IrcRhythmFlash_Start(IrcRhythmFlash *flash) {
    flash->active = TRUE;
}

// Puts the blend back to none once the countdown is done
static void IrcRhythmCheck_VBlank(TCB *tcb, void *data) {
    IrcRhythmCheckWork *work = data;

    if (work->clearBlend) {
        work->clearBlend = FALSE;
        G2_BlendNone();
    }
}
