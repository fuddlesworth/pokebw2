#include "types.h"
#include "communication/irc/irc_app_bar.h"
#include "communication/irc/irc_compatible.h"
#include "communication/irc/irc_compatible_irc_system.h"
#include "communication/irc/irc_sync_check.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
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
#include "text/system/ir_sync_check.h"

// The Sync Check of the compatibility checker: its graphics, its windows, the two 3D thumbs that follow the stylus, the
// traces of the thumbs that the two players compare, the link that sends them and the steps of the screen. The ROM has
// no string for the file, so the name is a guess. Names are ours

#define BG_COUNT 7
#define CELL_ACTOR_COUNT 32
#define SPARKLE_COUNT 32
#define THUMB_COUNT 2
#define TRACE_POINT_COUNT 10

// The command that sends a player's traces to the other
#define NET_COMMAND_BASE 0xe00

// The frames that a thumb is traced for, and how often a point of the trace is taken
#define TRACE_FRAMES 150
#define TRACE_INTERVAL 16
#define CONNECTED_FRAMES 60
#define HINT_FRAMES 180
#define DONE_FRAMES 30

// Which of the two outlines IrcSyncCheck_ShowOutlines shows
#define OUTLINE_FIRST 1
#define OUTLINE_SECOND 2

// The steps of IrcSyncCheck_Main
enum {
    MAIN_STEP_START,
    MAIN_STEP_FADE_IN,
    MAIN_STEP_WAIT_FADE_IN,
    MAIN_STEP_RUN,
    MAIN_STEP_FADE_OUT,
    MAIN_STEP_WAIT_FADE_OUT,
    MAIN_STEP_END,
};

// The steps of the waits for a thumb on the first outline and of the traces
enum {
    WAIT_FIRST_STEP_PRINT,
    WAIT_FIRST_STEP_WAIT_PRESS,
};

enum {
    TRACE_A_STEP_FIRST,
    TRACE_A_STEP_WAIT_SECOND,
    TRACE_A_STEP_RETRY,
};

enum {
    TRACE_B_STEP_TRACE,
    TRACE_B_STEP_RETRY,
};

// The steps of IrcSyncCheck_StepInterrupted
enum {
    INTERRUPTED_STEP_CHECK,
    INTERRUPTED_STEP_SET_RESULT,
    INTERRUPTED_STEP_PRINT,
    INTERRUPTED_STEP_EXCHANGE_IDS,
    INTERRUPTED_STEP_END,
};

// The steps of IrcSyncNet_Send
enum {
    NET_STEP_STORE,
    NET_STEP_SEND,
    NET_STEP_WAIT_RECEIVED,
};

// The two thumbs
enum {
    THUMB_FIRST,
    THUMB_SECOND,
};

// The steps of IrcSyncCheck_StepResult
enum {
    RESULT_EXCHANGE_IDS_FIRST,
    RESULT_PRINT_CHECKING,
    RESULT_SEND_TRACES,
    RESULT_SEND_COUNT,
    RESULT_EXCHANGE_IDS_LAST,
    RESULT_WAIT_CONNECTED,
    RESULT_WAIT_SCORE,
    RESULT_FINISH,
};

typedef struct {
    int x;
    int y;
} IrcSyncPoint;

// The points that one thumb passes through
typedef struct {
    IrcSyncPoint points[TRACE_POINT_COUNT];
    u16 index;
    u32 frames;
    u32 phase;
    BOOL done;
} IrcSyncTrace;

// What a player sends the other
typedef struct {
    IrcSyncPoint first;
    IrcSyncPoint second;
    IrcSyncTrace traceA;
    IrcSyncTrace traceB;
    int retries;
    BOOL isNew;
} IrcSyncData;

typedef struct {
    int left;
    int top;
    int right;
    int bottom;
} IrcSyncRect;

typedef struct {
    CompatibleIrcSystem *sys;
    int state;
    IrcSyncData peer;
    IrcSyncData own;
    IrcSyncData send;
    BOOL received;
} IrcSyncNet;

typedef struct {
    CellActorUnit *unit;
    u32 palette;
    u32 chars;
    u32 cellAnims;
    CellActor *actors[CELL_ACTOR_COUNT + 1];
} IrcSyncCheckCellActor;

typedef struct {
    // The characters of the window frame
    u32 frameChars;
} IrcSyncCheckBG;

// A 3D model with two animations
typedef struct {
    G3DResource *resource;
    G3DResource *animationResources[2];
    G3DModel *model;
    G3DActor *actor;
    G3DAnimation *animations[2];
    SRTMatrix transform;
    int animation;
    BOOL animationDone;
} IrcSyncCheckModel;

typedef struct {
    G3DCamera *camera;
    IrcSyncCheckModel models[THUMB_COUNT];
} IrcSyncCheckG3d;

// The thumbs, which stay where the stylus was last put
typedef struct {
    IrcSyncCheckModel *models[THUMB_COUNT];
    int lastX;
    int lastY;
} IrcSyncCheckThumbs;

typedef struct {
    IrcSyncCheckBG bg;
    IrcSyncCheckG3d g3d;
    u32 unkC8;
    IrcSyncCheckCellActor cellActor;
    IrcSyncCheckThumbs thumbs;
    TCB *vblankTask;
} IrcSyncCheckGraphic;

typedef struct {
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    WordSet *wordSet;
} IrcSyncCheckText;

typedef struct {
    BmpWindow *window;
    PrintWindow printWindow;
    StringBuf *stringBuffer;
    u16 color;
} IrcSyncCheckWindow;

typedef struct {
    CellActor *actor;
    u32 value;
    u8 unk8[0x24];
} IrcSyncCheckSparkle;

typedef struct {
    IrcSyncCheckSparkle sparkles[SPARKLE_COUNT];
    int unk580;
    int palette;
    int timer;
    int interval;
} IrcSyncCheckSparkles;

typedef struct IrcSyncCheckWork IrcSyncCheckWork;
typedef void (*IrcSyncCheckStepFunction)(IrcSyncCheckWork *work, u16 *state);

struct IrcSyncCheckWork {
    IrcSyncCheckGraphic graphic;
    IrcSyncCheckText text;
    // The message
    IrcSyncCheckWindow messageWindow;
    IrcSyncCheckSparkles sparkles;
    IrcSyncCheckStepFunction step;
    u16 stepState;
    u16 timer;
    BOOL stepDone;
    int unk734;
    // How many times a thumb was lifted too early
    int retries;
    u32 counter;
    u32 hintTimer;
    BOOL hintToggle;
    // The title
    IrcSyncCheckWindow titleWindow;
    IrcSyncNet net;
    u32 unk9F0[18];
    IrcAppBar *button;
    IrcSyncPoint first;
    IrcSyncPoint second;
    IrcSyncTrace traceA;
    IrcSyncTrace traceB;
    IrcCompatibleParam1 *param;
};

static BOOL IrcSyncCheck_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcSyncCheck_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL IrcSyncCheck_Main(GameProc *proc, u32 *state, void *param, void *work);
static void IrcSyncCheckGraphic_Create(IrcSyncCheckGraphic *graphic, HeapID heapId);
static void IrcSyncCheckGraphic_Free(IrcSyncCheckGraphic *graphic);
static void IrcSyncCheckGraphic_Update(IrcSyncCheckGraphic *graphic);
static CellActor *IrcSyncCheckGraphic_GetActor(IrcSyncCheckGraphic *graphic, int index);
static CellActorUnit *IrcSyncCheckGraphic_GetUnit(IrcSyncCheckGraphic *graphic);
static IrcSyncCheckThumbs *IrcSyncCheckGraphic_GetThumbs(IrcSyncCheckGraphic *graphic);
static void IrcSyncCheckGraphic_VBlank(TCB *tcb, void *data);
static void IrcSyncCheckBG_Init(IrcSyncCheckBG *bg, HeapID heapId);
static void IrcSyncCheckBG_Free(IrcSyncCheckBG *bg);
static void IrcSyncCheckBG_VBlank(IrcSyncCheckBG *bg);
static void IrcSyncCheckCellActor_Init(IrcSyncCheckCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId);
static void IrcSyncCheckCellActor_Free(IrcSyncCheckCellActor *cellActor);
static void IrcSyncCheckCellActor_Update(IrcSyncCheckCellActor *cellActor);
static void IrcSyncCheckCellActor_VBlank(IrcSyncCheckCellActor *cellActor);
static CellActor *IrcSyncCheckCellActor_GetActor(IrcSyncCheckCellActor *cellActor, int index);
static CellActorUnit *IrcSyncCheckCellActor_GetUnit(IrcSyncCheckCellActor *cellActor);
static void IrcSyncCheckG3d_Init(IrcSyncCheckG3d *g3d, HeapID heapId);
static void IrcSyncCheckG3d_Free(IrcSyncCheckG3d *g3d);
static void IrcSyncCheckG3d_Begin(IrcSyncCheckG3d *g3d);
static void IrcSyncCheckG3d_End(IrcSyncCheckG3d *g3d);
static IrcSyncCheckModel *IrcSyncCheckG3d_GetModel(IrcSyncCheckG3d *g3d, u16 index);
static void IrcSyncCheck_G3DInit(void);
static void IrcSyncCheckModel_Init(IrcSyncCheckModel *model, ArcTool *arc, const u16 *fileIds, u32 polygonId,
                                   HeapID heapId);
static void IrcSyncCheckModel_Free(IrcSyncCheckModel *model);
static void IrcSyncCheckModel_Update(IrcSyncCheckModel *model);
static BOOL IrcSyncCheckModel_IsAnimationDone(IrcSyncCheckModel *model);
static void IrcSyncCheckModel_SetPosition(IrcSyncCheckModel *model, const VecFx32 *position);
static void IrcSyncCheckModel_SetAnimation(IrcSyncCheckModel *model, int animation);
static int IrcSyncCheckModel_GetAnimation(IrcSyncCheckModel *model);
static void IrcSyncCheckText_Init(IrcSyncCheckText *text, BOOL keepFont, HeapID heapId);
static void IrcSyncCheckText_Free(IrcSyncCheckText *text);
static BOOL IrcSyncCheckText_Update(IrcSyncCheckText *text);
static Font *IrcSyncCheckText_GetFont(IrcSyncCheckText *text);
static PrintQueue *IrcSyncCheckText_GetQueue(IrcSyncCheckText *text);
static MessageData *IrcSyncCheckText_GetMessageData(IrcSyncCheckText *text);
static WordSet *IrcSyncCheckText_GetWordSet(IrcSyncCheckText *text);
static void IrcSyncCheckWindow_Init(IrcSyncCheckWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                    HeapID heapId);
static void IrcSyncCheckWindow_InitWithColor(IrcSyncCheckWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                             u8 palette, u16 color, u8 fromEnd, HeapID heapId);
static void IrcSyncCheckWindow_Free(IrcSyncCheckWindow *win);
static BOOL IrcSyncCheckWindow_Flush(IrcSyncCheckWindow *win, IrcSyncCheckText *text);
static void IrcSyncCheckWindow_PrintMessage(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId, int x,
                                            s16 y);
static void IrcSyncCheckWindow_PrintMessageCentered(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId);
static void IrcSyncCheckWindow_PrintMessagePlayer(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId,
                                                  CompatibleIrcProfile *other, s16 x, s16 y, HeapID heapId);
static void IrcSyncCheckWindow_Clear(IrcSyncCheckWindow *win);
static void IrcSyncCheck_PrintMessageNamed(IrcSyncCheckWindow *win, IrcSyncCheckWork *work, u32 messageId);
static void IrcSyncCheck_SetStep(IrcSyncCheckWork *work, IrcSyncCheckStepFunction step);
static void IrcSyncCheck_SetStepAt(IrcSyncCheckWork *work, IrcSyncCheckStepFunction step, u16 state);
static void IrcSyncCheck_SetStepDone(IrcSyncCheckWork *work);
static void IrcSyncCheck_StepWaitFirst(IrcSyncCheckWork *work, u16 *state);
static void IrcSyncCheck_StepTraceA(IrcSyncCheckWork *work, u16 *state);
static void IrcSyncCheck_StepTraceB(IrcSyncCheckWork *work, u16 *state);
static void IrcSyncCheck_StepResult(IrcSyncCheckWork *work, u16 *state);
static void IrcSyncCheck_StepInterrupted(IrcSyncCheckWork *work, u16 *state);
static void IrcSyncNet_Init(IrcSyncNet *net, CompatibleIrcSystem *sys);
static void IrcSyncNet_Free(IrcSyncNet *net);
static BOOL IrcSyncNet_Send(IrcSyncNet *net, const IrcSyncData *data);
static void IrcSyncNet_GetReceived(IrcSyncNet *net, IrcSyncData *dest);
static void IrcSyncNet_OnReceive(int netId, int size, const void *data, void *work, NetHandle *handle);
static void *IrcSyncNet_GetBuffer(int netId, void *work, int size);
static void IrcSyncCheckThumbs_Init(IrcSyncCheckThumbs *thumbs, IrcSyncCheckG3d *g3d, HeapID heapId);
static void IrcSyncCheckThumbs_Free(IrcSyncCheckThumbs *thumbs);
static void IrcSyncCheckThumbs_Update(IrcSyncCheckThumbs *thumbs);
static void IrcSyncCheckThumbs_SetAnimation(IrcSyncCheckThumbs *thumbs, int index, int animation);
static void IrcSyncCheckThumbs_Place(IrcSyncCheckThumbs *thumbs, int index, int x, int y);
static BOOL IrcSyncRect_IsPressed(const IrcSyncRect *rect, IrcSyncPoint *point);
static BOOL IrcSyncRect_IsHeld(const IrcSyncRect *rect, IrcSyncPoint *point);
static u8 IrcSyncCheck_ComputeScore(IrcSyncCheckWork *work);
static u8 IrcSyncCheck_CompareTraces(const IrcSyncPoint *ownStart, const IrcSyncPoint *own,
                                     const IrcSyncPoint *peerStart, const IrcSyncPoint *peer);
static void IrcSyncCheck_LoadScreenArea(ArcTool *arc, u32 fileId, u32 bg, u32 tileOffset, u8 srcX, u8 srcY, u8 srcWidth,
                                        u8 srcHeight, u8 x, u8 y, u8 width, u8 height, u8 palette, BOOL compressed,
                                        HeapID heapId);
static void IrcSyncCheck_ShowOutlines(u32 outlines, HeapID heapId);
static void IrcSyncCheckSparkles_Init(IrcSyncCheckSparkles *sparkles, IrcSyncCheckGraphic *graphic, int unk580,
                                      u32 palette, int firstActor, u32 value);
static void IrcSyncCheckSparkles_Free(IrcSyncCheckSparkles *sparkles);
static void IrcSyncCheckSparkle_Init(IrcSyncCheckSparkle *sparkle, CellActor *actor, u32 palette, u32 value);
static void IrcSyncTrace_Clear(IrcSyncTrace *trace);
static BOOL IrcSyncTrace_Update(IrcSyncTrace *trace, const IrcSyncRect *rect);
static BOOL IrcSyncTrace_IsDone(const IrcSyncTrace *trace);

const GameProcFunctions IRC_SYNC_CHECK_PROC_FUNCTIONS = {
    IrcSyncCheck_Init,
    IrcSyncCheck_Main,
    IrcSyncCheck_Exit,
};

static const u16 sIrcSyncCheckModelFileIds[3] = { 52, 50, 51 };

static const NetCommand sIrcSyncCheckCommands[1] = {
    { IrcSyncNet_OnReceive, IrcSyncNet_GetBuffer },
};

static const VecFx32 sIrcSyncCheckCameraTarget = { 0, 0, 0 };
static const VecFx32 sIrcSyncCheckCameraUpVector = { 0, FX32_ONE, 0 };

// Where the player puts a thumb: the first outline and the second
static const IrcSyncRect sIrcSyncCheckRectFirst = { 0, 16, 88, 160 };
static const IrcSyncRect sIrcSyncCheckRectSecond = { 89, 16, 176, 160 };

static const BGSystemLCDConfig sIrcSyncCheckLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_1,
                                                          GX_BG0_AS_3D };

static const VecFx32 sIrcSyncCheckCameraPosition = { 0, 0, FX32_CONST(70) };

static const u32 sIrcSyncCheckBGs[BG_COUNT] = { 1, 2, 3, 4, 5, 6, 7 };

static const u32 sIrcSyncCheckBGModes[BG_COUNT] = { BGMODE_TEXT, BGMODE_TEXT, BGMODE_TEXT,  BGMODE_TEXT,
                                                    BGMODE_TEXT, BGMODE_TEXT, BGMODE_AFFINE };

static const Light sIrcSyncCheckLights[4] = {
    { { 0, -4096, 0 }, GX_RGB(16, 16, 16) },
    { { 0, 4096, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -4096, 0 }, GX_RGB(16, 16, 16) },
    { { 0, -4096, 0 }, GX_RGB(16, 16, 16) },
};

// clang-format off
static const BGSystemVRAMConfig sIrcSyncCheckVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,        GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,  GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_128K, GX_OBJVRAMMODE_CHAR_1D_128K,
};

// clang-format on

static const BGSetup sIrcSyncCheckBGSetups[BG_COUNT] = {
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x08000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0000), GX_BG_CHARBASE(0x04000), 0x8000,
      GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x0800), GX_BG_CHARBASE(0x08000), 0x8000,
      GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0x1000), GX_BG_CHARBASE(0x10000), 0x8000,
      GX_BG_EXTPLTT_01, 3, GX_BG_AREAOVER_XLU, FALSE },
    { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_256, GX_BG_SCRBASE(0x1800), GX_BG_CHARBASE(0x14000), 0x4000,
      GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
};

static BOOL IrcSyncCheck_Init(GameProc *proc, u32 *state, void *param, void *data) {
    IrcSyncCheckWork *work;
    IrcCompatibleParam1 *syncParam = param;
    CellActorUnit *unit;
    Font *font;
    PrintQueue *queue;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_IRC_SYNC_CHECK, 0x25000);
    work = GFL_ProcInitSubsystem(proc, sizeof(IrcSyncCheckWork), HEAPID_IRC_SYNC_CHECK);
    MI_CpuFill8(work, 0, sizeof(IrcSyncCheckWork));
    work->param = syncParam;
    work->param->retries = 0;
    IrcSyncNet_Init(&work->net, work->param->sys);
    IrcSyncCheckGraphic_Create(&work->graphic, HEAPID_IRC_SYNC_CHECK);
    IrcSyncCheckText_Init(&work->text, FALSE, HEAPID_IRC_SYNC_CHECK);
    if (work->param->gsys != NULL) {
        GSYS_GetGameCommSystem(work->param->gsys);
    }
    IrcSyncCheckWindow_Init(&work->messageWindow, 5, 1, 18, 30, 5, 8, HEAPID_IRC_SYNC_CHECK);
    BmpWindow_DrawFrame(work->messageWindow.window, 0, (u16)work->graphic.bg.frameChars, 6);
    IrcSyncCheckWindow_InitWithColor(&work->titleWindow, 7, 6, 3, 20, 5, 8, 1, TRUE, HEAPID_IRC_SYNC_CHECK);
    IrcSyncCheckWindow_PrintMessageCentered(&work->titleWindow, &work->text, IrSyncCheck_Text_SyncCheck);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_X, 0x1000);
    GFL_BGSystemScaleBGRequest(7, BG_SCALE_SET_Y, 0x1000);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_X, 0x80);
    GFL_BGSystemAdjustBGOriginRequest(7, BG_CENTER_SET_Y, 0x28);
    IrcSyncTrace_Clear(&work->traceA);
    IrcSyncTrace_Clear(&work->traceB);
    IrcSyncCheckSparkles_Init(&work->sparkles, &work->graphic, 0, 1, 0, 1);
    unit = IrcSyncCheckGraphic_GetUnit(&work->graphic);
    font = IrcSyncCheckText_GetFont(&work->text);
    queue = IrcSyncCheckText_GetQueue(&work->text);
    work->button = IrcAppBar_Create(2, unit, 1, 13, 13, 2, font, queue, HEAPID_IRC_SYNC_CHECK);
    CompatibleIrcSystem_SetCount(work->param->sys, 2);
    IrcSyncCheck_SetStep(work, IrcSyncCheck_StepWaitFirst);
    GX_SetVisibleWnd(GX_WNDMASK_W0 | GX_WNDMASK_W1);
    G2_SetWnd0InsidePlane(GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWnd1InsidePlane(GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 | GX_WND_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWndOutsidePlane(GX_WND_PLANEMASK_BG0 | GX_WND_PLANEMASK_BG1 | GX_WND_PLANEMASK_BG2 | GX_WND_PLANEMASK_BG3 |
                              GX_WND_PLANEMASK_OBJ,
                          FALSE);
    G2_SetWnd0Position(255, 168, 44, 192);
    G2_SetWnd1Position(0, 168, 255, 192);
    return TRUE;
}

static BOOL IrcSyncCheck_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    IrcSyncCheckWork *work = data;

    GX_SetVisibleWnd(GX_WNDMASK_NONE);
    IrcAppBar_Free(work->button);
    IrcSyncCheckSparkles_Free(&work->sparkles);
    IrcSyncCheckWindow_Free(&work->titleWindow);
    IrcSyncCheckWindow_Free(&work->messageWindow);
    IrcSyncCheckGraphic_Free(&work->graphic);
    IrcSyncCheckText_Free(&work->text);
    IrcSyncNet_Free(&work->net);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_IRC_SYNC_CHECK);
    return TRUE;
}

static BOOL IrcSyncCheck_Main(GameProc *proc, u32 *state, void *param, void *data) {
    IrcSyncCheckWork *work = data;

    switch (*state) {
    case MAIN_STEP_START:
        *state = MAIN_STEP_FADE_IN;
        break;
    case MAIN_STEP_FADE_IN:
        GFL_FadeSet(3, 16, 0, 0);
        *state = MAIN_STEP_WAIT_FADE_IN;
        break;
    case MAIN_STEP_WAIT_FADE_IN:
        if (GFL_FadeIsRunning()) {
            break;
        }
        *state = MAIN_STEP_RUN;
        break;
    case MAIN_STEP_RUN:
        work->step(work, &work->stepState);
        if (work->stepDone) {
            *state = MAIN_STEP_FADE_OUT;
        }
        break;
    case MAIN_STEP_FADE_OUT:
        GFL_FadeSet(3, 0, 16, 0);
        *state = MAIN_STEP_WAIT_FADE_OUT;
        break;
    case MAIN_STEP_WAIT_FADE_OUT:
        if (GFL_FadeIsRunning()) {
            break;
        }
        *state = MAIN_STEP_END;
        break;
    case MAIN_STEP_END:
        return TRUE;
    }
    if (IrcSyncCheckText_Update(&work->text)) {
        IrcSyncCheckWindow_Flush(&work->messageWindow, &work->text);
        IrcSyncCheckWindow_Flush(&work->titleWindow, &work->text);
    }
    IrcSyncCheckGraphic_Update(&work->graphic);
    CompatibleIrcSystem_Update(work->param->sys);
    IrcAppBar_Update(work->button);
    return FALSE;
}

static void IrcSyncCheckGraphic_Create(IrcSyncCheckGraphic *graphic, HeapID heapId) {
    MI_CpuFill8(graphic, 0, sizeof(IrcSyncCheckGraphic));
    GFL_BGSystemInitVRAM(GX_VRAM_NONE);
    GFL_BGSystemSetVRAMBanks(&sIrcSyncCheckVRAMConfig);
    GFL_BGSystemSetDisplayLayout(0);
    GFL_BGSystemEnableEngines();
    GFL_BGSystemDisableAllA();
    IrcSyncCheckCellActor_Init(&graphic->cellActor, &sIrcSyncCheckVRAMConfig, heapId);
    IrcSyncCheckBG_Init(&graphic->bg, heapId);
    IrcSyncCheckG3d_Init(&graphic->g3d, heapId);
    IrcSyncCheckThumbs_Init(&graphic->thumbs, &graphic->g3d, heapId);
    graphic->vblankTask = GFL_VBlankTCBAdd(IrcSyncCheckGraphic_VBlank, graphic, 0);
}

static void IrcSyncCheckGraphic_Free(IrcSyncCheckGraphic *graphic) {
    GFL_TCBRemove(graphic->vblankTask);
    IrcSyncCheckThumbs_Free(&graphic->thumbs);
    IrcSyncCheckG3d_Free(&graphic->g3d);
    IrcSyncCheckBG_Free(&graphic->bg);
    IrcSyncCheckCellActor_Free(&graphic->cellActor);
}

static void IrcSyncCheckGraphic_Update(IrcSyncCheckGraphic *graphic) {
    IrcSyncCheckCellActor_Update(&graphic->cellActor);
    IrcSyncCheckG3d_Begin(&graphic->g3d);
    IrcSyncCheckThumbs_Update(&graphic->thumbs);
    IrcSyncCheckG3d_End(&graphic->g3d);
}

static CellActor *IrcSyncCheckGraphic_GetActor(IrcSyncCheckGraphic *graphic, int index) {
    return IrcSyncCheckCellActor_GetActor(&graphic->cellActor, index);
}

static CellActorUnit *IrcSyncCheckGraphic_GetUnit(IrcSyncCheckGraphic *graphic) {
    return IrcSyncCheckCellActor_GetUnit(&graphic->cellActor);
}

static IrcSyncCheckThumbs *IrcSyncCheckGraphic_GetThumbs(IrcSyncCheckGraphic *graphic) {
    return &graphic->thumbs;
}

static void IrcSyncCheckGraphic_VBlank(TCB *tcb, void *data) {
    IrcSyncCheckGraphic *graphic = data;

    IrcSyncCheckBG_VBlank(&graphic->bg);
    IrcSyncCheckCellActor_VBlank(&graphic->cellActor);
}

static void IrcSyncCheckBG_Init(IrcSyncCheckBG *bg, HeapID heapId) {
    ArcTool *arc;
    int i;

    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sIrcSyncCheckLCDConfig);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemCreateBG(sIrcSyncCheckBGs[i], &sIrcSyncCheckBGSetups[i], sIrcSyncCheckBGModes[i]);
        GFL_BGSystemClearBG(sIrcSyncCheckBGs[i]);
        GFL_BGSystemSetBGEnabled(sIrcSyncCheckBGs[i], TRUE);
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_SUB_BG, 0, 0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_MAIN_BG, 0x120, 0, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 2, 3, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 0, 6, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 48, 4, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 5, 2, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 3, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 45, 4, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 2, 0, 0, FALSE, heapId);
    IrcSyncCheck_ShowOutlines(OUTLINE_FIRST, heapId);
    GFL_BGSystemFillChar(5, 0, 1, 0);
    bg->frameChars = GFL_BGSystemLoadArcNCGRDynamic(arc, 49, 5, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, 5, 12, 13, 8);
}

static void IrcSyncCheckBG_Free(IrcSyncCheckBG *bg) {
    int i;

    G2_BlendNone();
    GFL_BGSystemFreeCharMemory(5, (u16)bg->frameChars, (u16)(bg->frameChars >> 16));
    GFL_BGSystemFreeFilledChar(5, 1, 0);
    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sIrcSyncCheckBGs[i]);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void IrcSyncCheckBG_VBlank(IrcSyncCheckBG *bg) {
    GFL_BGSystemUpdate();
}

static void IrcSyncCheckCellActor_Init(IrcSyncCheckCellActor *cellActor, const BGSystemVRAMConfig *vramConfig,
                                       HeapID heapId) {
    ArcTool *arc;
    CellActorSetup setup;
    int i;

    MI_CpuFill8(cellActor, 0, sizeof(IrcSyncCheckCellActor));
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
    for (i = 0; i < CELL_ACTOR_COUNT; i++) {
        cellActor->actors[i] = CellActor_Create(cellActor->unit, cellActor->chars, cellActor->palette,
                                                cellActor->cellAnims, &setup, CELL_ACTOR_SURFACE_SUB, heapId);
        CellActor_SetVisible(cellActor->actors[i], FALSE);
        CellActor_SetBgPriority(cellActor->actors[i], 3);
        CellActor_SetAutoAnim(cellActor->actors[i], TRUE);
        CellActor_SetSequence(cellActor->actors[i], 0);
    }
}

static void IrcSyncCheckCellActor_Free(IrcSyncCheckCellActor *cellActor) {
    int i;

    for (i = 0; i < CELL_ACTOR_COUNT + 1; i++) {
        if (cellActor->actors[i] != NULL) {
            CellActor_Delete(cellActor->actors[i]);
        }
    }
    CellActorSystem_FreePltt(cellActor->palette);
    CellActorSystem_FreeChars(cellActor->chars);
    CellActorSystem_FreeCellAnims(cellActor->cellAnims);
    CellActorUnit_Delete(cellActor->unit);
    CellActorSystem_Delete();
    MI_CpuFill8(cellActor, 0, sizeof(IrcSyncCheckCellActor));
}

static void IrcSyncCheckCellActor_Update(IrcSyncCheckCellActor *cellActor) {
    CellActorSystem_Draw();
}

static void IrcSyncCheckCellActor_VBlank(IrcSyncCheckCellActor *cellActor) {
    CellActorSystem_VBlank();
}

static CellActor *IrcSyncCheckCellActor_GetActor(IrcSyncCheckCellActor *cellActor, int index) {
    return cellActor->actors[index];
}

static CellActorUnit *IrcSyncCheckCellActor_GetUnit(IrcSyncCheckCellActor *cellActor) {
    return cellActor->unit;
}

static void IrcSyncCheckG3d_Init(IrcSyncCheckG3d *g3d, HeapID heapId) {
    ArcTool *arc;

    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0, heapId, IrcSyncCheck_G3DInit);
    g3d->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_ORTHO, FX32_CONST(24), FX32_CONST(-24), FX32_CONST(-32),
                                      FX32_CONST(32), FX32_ONE, FX32_CONST(1000), 0, &sIrcSyncCheckCameraPosition,
                                      &sIrcSyncCheckCameraUpVector, &sIrcSyncCheckCameraTarget, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);
    IrcSyncCheckModel_Init(&g3d->models[0], arc, sIrcSyncCheckModelFileIds, 1, heapId);
    IrcSyncCheckModel_Init(&g3d->models[1], arc, sIrcSyncCheckModelFileIds, 2, heapId);
    GFL_ArcToolFree(arc);
}

static void IrcSyncCheckG3d_Free(IrcSyncCheckG3d *g3d) {
    int i;

    for (i = 0; i < THUMB_COUNT; i++) {
        IrcSyncCheckModel_Free(&g3d->models[i]);
    }
    GFL_G3DCameraFree(g3d->camera);
    GFL_G3DSystemFree();
}

static void IrcSyncCheckG3d_Begin(IrcSyncCheckG3d *g3d) {
    GFL_G3DSystemReset();
    GFL_G3DCameraFlush(g3d->camera);
    GFL_G3DSystemMtxViewFlush();
}

static void IrcSyncCheckG3d_End(IrcSyncCheckG3d *g3d) {
    GFL_G3DSystemRequestSwapBuffers();
}

static IrcSyncCheckModel *IrcSyncCheckG3d_GetModel(IrcSyncCheckG3d *g3d, u16 index) {
    return &g3d->models[index];
}

// The 3D system calls this once it is set up
static void IrcSyncCheck_G3DInit(void) {
    u32 i;

    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_BG0, TRUE);
    G2_SetBG0Priority(0);
    G3X_SetShading(GX_SHADING_HIGHLIGHT);
    G3X_AntiAlias(FALSE);
    G3X_AlphaTest(FALSE, 0);
    G3X_AlphaBlend(TRUE);
    G3X_EdgeMarking(FALSE);
    G3X_SetFog(FALSE, GX_FOGBLEND_COLOR_ALPHA, GX_FOGSLOPE_0x8000, 0);
    G3X_SetClearColor(GX_RGB(0, 0, 0), 0, 0x7fff, 63, FALSE);
    G3_ViewPort(0, 0, 255, 191);
    for (i = 0; i < NELEMS(sIrcSyncCheckLights); i++) {
        GFL_G3DSystemLightSet(i, &sIrcSyncCheckLights[i]);
    }
    GFL_G3DSystemSetSwapBufferParams(GX_SORTMODE_MANUAL, GX_BUFFERMODE_Z);
}

static void IrcSyncCheckModel_Init(IrcSyncCheckModel *model, ArcTool *arc, const u16 *fileIds, u32 polygonId,
                                   HeapID heapId) {
    G3DResource *texture;
    NNSG3dRenderObj *renderObj;
    int i;

    MI_CpuFill8(model, 0, sizeof(IrcSyncCheckModel));
    texture = NULL;
    model->resource = GFL_G3DSystemReadArcToolResource(arc, fileIds[0]);
    if (GFL_G3DResourceCheckType(model->resource, G3D_RESOURCE_CHECK_TEX)) {
        texture = model->resource;
        GFL_G3DResourceUploadTexData(model->resource);
    }
    if (GFL_G3DResourceCheckType(model->resource, G3D_RESOURCE_CHECK_MDL)) {
        model->model = GFL_G3DMdlCreate(model->resource, 0, texture);
        renderObj = GFL_G3DMdlGetEngineModel(model->model);
        for (i = 0; i < 2; i++) {
            model->animationResources[i] = GFL_G3DSystemReadArcToolResource(arc, fileIds[1 + i]);
            model->animations[i] = GFL_G3DAnimCreate(model->model, model->animationResources[i], 0);
        }
        model->actor = GFL_G3DActorCreate(model->model, model->animations, 2);
        for (i = 0; i < 2; i++) {
            GFL_G3DActorBindAnim(model->actor, i);
        }
        NNS_G3dMdlSetMdlPolygonIDAll(renderObj->resMdl, polygonId);
    }
    MTX_Identity33_(&model->transform.rotation);
    model->transform.scale.x = FX32_ONE;
    model->transform.scale.y = FX32_ONE;
    model->transform.scale.z = FX32_ONE;
}

static void IrcSyncCheckModel_Free(IrcSyncCheckModel *model) {
    int i;

    GFL_G3DActorFree(model->actor);
    for (i = 0; i < 2; i++) {
        if (model->animations[i] != NULL) {
            GFL_G3DAnimFree(model->animations[i]);
        }
    }
    GFL_G3DMdlFree(model->model);
    for (i = 0; i < 2; i++) {
        GFL_G3DResourceFree(model->animationResources[i]);
    }
    GFL_G3DResourceFree(model->resource);
    MI_CpuFill8(model, 0, sizeof(IrcSyncCheckModel));
}

static void IrcSyncCheckModel_Update(IrcSyncCheckModel *model) {
    int i;
    fx32 frame;
    BOOL done;

    if (model->animation != 0) {
        for (i = 0; i < 2; i++) {
            GFL_G3DActorStepAnimFrameLoop(model->actor, i, FX32_ONE);
        }
        GFL_G3DActorGetAnimFrame(model->actor, 0, &frame);
        done = FALSE;
        if (frame == 0) {
            done = TRUE;
        }
        model->animationDone = done;
        GFL_G3DSystemDrawObj(model->actor, &model->transform);
    }
}

static BOOL IrcSyncCheckModel_IsAnimationDone(IrcSyncCheckModel *model) {
    return model->animationDone;
}

static void IrcSyncCheckModel_SetPosition(IrcSyncCheckModel *model, const VecFx32 *position) {
    model->transform.translation = *position;
}

static void IrcSyncCheckModel_SetAnimation(IrcSyncCheckModel *model, int animation) {
    if (model->animation != animation) {
        GFL_G3DActorResetAnimFrame(model->actor, 0);
        model->animation = animation;
    }
}

static int IrcSyncCheckModel_GetAnimation(IrcSyncCheckModel *model) {
    return model->animation;
}

static void IrcSyncCheckText_Init(IrcSyncCheckText *text, BOOL keepFont, HeapID heapId) {
    MI_CpuFill8(text, 0, sizeof(IrcSyncCheckText));
    GFL_TextRndInitColorIndexLUT();
    if (!keepFont) {
        text->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    }
    text->queue = PrintQueue_CreateDefault(heapId);
    text->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_IR_SYNC_CHECK, heapId);
    text->wordSet = GFL_WordSetSystemCreateDefault(heapId);
}

static void IrcSyncCheckText_Free(IrcSyncCheckText *text) {
    GFL_WordSetSystemFree(text->wordSet);
    GFL_MessageDataFree(text->messageData);
    PrintQueue_Free(text->queue);
    GFL_FontFree(text->font);
    MI_CpuFill8(text, 0, sizeof(IrcSyncCheckText));
}

static BOOL IrcSyncCheckText_Update(IrcSyncCheckText *text) {
    return PrintQueue_Main(text->queue);
}

static Font *IrcSyncCheckText_GetFont(IrcSyncCheckText *text) {
    return text->font;
}

static PrintQueue *IrcSyncCheckText_GetQueue(IrcSyncCheckText *text) {
    return text->queue;
}

static MessageData *IrcSyncCheckText_GetMessageData(IrcSyncCheckText *text) {
    return text->messageData;
}

static WordSet *IrcSyncCheckText_GetWordSet(IrcSyncCheckText *text) {
    return text->wordSet;
}

static void IrcSyncCheckWindow_Init(IrcSyncCheckWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height, u8 palette,
                                    HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcSyncCheckWindow));
    win->color = 15;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, TRUE);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    IrcSyncCheckWindow_Clear(win);
    BmpWindow_TransferNow(win->window);
}

static void IrcSyncCheckWindow_InitWithColor(IrcSyncCheckWindow *win, u8 bg, u8 x, u8 y, u8 width, u8 height,
                                             u8 palette, u16 color, u8 fromEnd, HeapID heapId) {
    MI_CpuFill8(win, 0, sizeof(IrcSyncCheckWindow));
    win->color = color;
    win->window = BmpWindow_CreateDynamic(bg, x, y, width, height, palette, fromEnd);
    win->stringBuffer = GFL_StringBufCreate(255, heapId);
    PrintWindow_Init(&win->printWindow, win->window);
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_TransferNow(win->window);
}

static void IrcSyncCheckWindow_Free(IrcSyncCheckWindow *win) {
    GFL_StringBufFree(win->stringBuffer);
    BmpWindow_Free(win->window);
    MI_CpuFill8(win, 0, sizeof(IrcSyncCheckWindow));
}

static BOOL IrcSyncCheckWindow_Flush(IrcSyncCheckWindow *win, IrcSyncCheckText *text) {
    PrintWindow_Flush(&win->printWindow, text->queue);
    return PrintWindow_IsPrinted(&win->printWindow);
}

static void IrcSyncCheckWindow_PrintMessage(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId, int x,
                                            s16 y) {
    MessageData *messageData = IrcSyncCheckText_GetMessageData(text);
    PrintQueue *queue = IrcSyncCheckText_GetQueue(text);
    Font *font = IrcSyncCheckText_GetFont(text);

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    PrintQueue_Clear(queue);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

static void IrcSyncCheckWindow_PrintMessageCentered(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId) {
    MessageData *messageData = IrcSyncCheckText_GetMessageData(text);
    PrintQueue *queue = IrcSyncCheckText_GetQueue(text);
    Font *font = IrcSyncCheckText_GetFont(text);
    u16 x;
    u16 y;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    GFL_MessageDataLoadStringBuffer(messageData, messageId, win->stringBuffer);
    x = BmpWindow_GetSizeX(win->window) * 4;
    y = BmpWindow_GetSizeY(win->window) * 4;
    x -= (u16)(GFL_FontGetBlockWidth(win->stringBuffer, font, 0) / 2);
    y -= (u16)(GFL_FontGetBlockHeight(win->stringBuffer, font) / 2);
    PrintQueue_Clear(queue);
    PrintWindow_Print(&win->printWindow, queue, x, y, win->stringBuffer, font, PRINT_COLOR(15, 14, 4));
}

static void IrcSyncCheckWindow_PrintMessagePlayer(IrcSyncCheckWindow *win, IrcSyncCheckText *text, u32 messageId,
                                                  CompatibleIrcProfile *other, s16 x, s16 y, HeapID heapId) {
    WordSet *wordSet;
    PrintQueue *queue;
    Font *font;
    MessageData *messageData;
    StringBuf *format;

    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    wordSet = IrcSyncCheckText_GetWordSet(text);
    messageData = IrcSyncCheckText_GetMessageData(text);
    copyVarForText(wordSet, 0, &other->trainer);
    format = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, win->stringBuffer, format);
    GFL_StringBufFree(format);
    queue = IrcSyncCheckText_GetQueue(text);
    font = IrcSyncCheckText_GetFont(text);
    PrintQueue_Clear(queue);
    PrintWindow_PrintNoColor(&win->printWindow, queue, x, y, win->stringBuffer, font);
}

// Prints a message with the other player's name in it, if there is a link
static void IrcSyncCheck_PrintMessageNamed(IrcSyncCheckWindow *win, IrcSyncCheckWork *work, u32 messageId) {
    if (work->param->gsys != NULL) {
        IrcSyncCheckWindow_PrintMessagePlayer(win, &work->text, messageId, work->param->profile, 0, 0,
                                              HEAPID_IRC_SYNC_CHECK);
    } else {
        IrcSyncCheckWindow_PrintMessage(win, &work->text, messageId, 0, 0);
    }
}

static void IrcSyncCheckWindow_Clear(IrcSyncCheckWindow *win) {
    GFL_BitmapFill(BmpWindow_GetBitmap(win->window), win->color);
    BmpWindow_FlushChar(win->window);
}

static void IrcSyncCheck_SetStep(IrcSyncCheckWork *work, IrcSyncCheckStepFunction step) {
    work->step = step;
    work->stepState = 0;
}

static void IrcSyncCheck_SetStepAt(IrcSyncCheckWork *work, IrcSyncCheckStepFunction step, u16 state) {
    work->step = step;
    work->stepState = state;
}

static void IrcSyncCheck_SetStepDone(IrcSyncCheckWork *work) {
    work->stepDone = TRUE;
}

// Waits for a thumb on the first outline
static void IrcSyncCheck_StepWaitFirst(IrcSyncCheckWork *work, u16 *state) {
    IrcSyncCheckThumbs *thumbs;
    IrcSyncPoint *first = &work->first;
    int i;

    if (IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_SYNC_CHECK_RESULT_CANCELLED;
        IrcSyncCheck_SetStepDone(work);
    } else if (!IrcAppBar_IsPressedOrDone(work->button)) {
        switch (*state) {
        case WAIT_FIRST_STEP_PRINT:
            if (IrcSyncTrace_IsDone(&work->traceA)) {
                IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                IrSyncCheck_Text_PleaseRemoveBothThumbs, 0, 0);
            } else {
                if (work->param->gsys != NULL) {
                    IrcSyncCheckWindow_PrintMessagePlayer(&work->messageWindow, &work->text,
                                                          IrSyncCheck_Text_PlaceLeftThumbOutline, work->param->profile,
                                                          0, 0, HEAPID_IRC_SYNC_CHECK);
                } else {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_PlaceLeftThumbOutline, 0, 0);
                }
            }
            thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
            for (i = 0; i < THUMB_COUNT; i++) {
                IrcSyncCheckThumbs_SetAnimation(thumbs, i, 0);
            }
            GFL_SoundStop();
            IrcSyncCheck_ShowOutlines(OUTLINE_FIRST, HEAPID_IRC_SYNC_CHECK);
            work->hintTimer = 0;
            *state = WAIT_FIRST_STEP_WAIT_PRESS;
            break;
        case WAIT_FIRST_STEP_WAIT_PRESS:
            if (IrcSyncRect_IsPressed(&sIrcSyncCheckRectFirst, first)) {
                IrcSyncCheck_ShowOutlines(0, HEAPID_IRC_SYNC_CHECK);
                work->hintTimer = 0;
                work->hintToggle = FALSE;
                thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
                IrcSyncCheckThumbs_SetAnimation(thumbs, 0, 1);
                IrcSyncCheckThumbs_Place(thumbs, 0, first->x, first->y);
                GFL_SoundSEPlay(SEQ_SE_SYS_18);
                if (IrcSyncTrace_IsDone(&work->traceA)) {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_KeepLeftThumbSteady, 0, 0);
                    IrcSyncCheck_ShowOutlines(OUTLINE_FIRST | OUTLINE_SECOND, HEAPID_IRC_SYNC_CHECK);
                    IrcSyncCheck_SetStepAt(work, IrcSyncCheck_StepTraceA, TRACE_A_STEP_WAIT_SECOND);
                } else {
                    if (work->param->gsys != NULL) {
                        IrcSyncCheckWindow_PrintMessagePlayer(&work->messageWindow, &work->text,
                                                              IrSyncCheck_Text_CheckingHowSynchronized,
                                                              work->param->profile, 0, 0, HEAPID_IRC_SYNC_CHECK);
                    } else {
                        IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                        IrSyncCheck_Text_CheckingHowSynchronized, 0, 0);
                    }
                    IrcSyncCheck_SetStep(work, IrcSyncCheck_StepTraceA);
                }
            } else if (!IrcSyncTrace_IsDone(&work->traceA)) {
                if (work->hintTimer++ >= HINT_FRAMES) {
                    work->hintTimer = 0;
                    work->hintToggle ^= 1;
                    if (work->hintToggle) {
                        IrcSyncCheck_PrintMessageNamed(&work->messageWindow, work,
                                                       IrSyncCheck_Text_IfNothingHappensPlace);
                    } else {
                        IrcSyncCheck_PrintMessageNamed(&work->messageWindow, work,
                                                       IrSyncCheck_Text_PlaceLeftThumbOutline);
                    }
                }
            }
            break;
        }
    }
    if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcSyncCheck_SetStep(work, IrcSyncCheck_StepInterrupted);
    }
}

// Traces the first thumb while it is held
static void IrcSyncCheck_StepTraceA(IrcSyncCheckWork *work, u16 *state) {
    IrcSyncPoint point;
    IrcSyncCheckThumbs *thumbs;
    IrcSyncPoint *second = &work->second;
    IrcSyncTrace *trace = &work->traceA;

    if (IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_SYNC_CHECK_RESULT_CANCELLED;
        IrcSyncCheck_SetStepDone(work);
    } else if (!IrcAppBar_IsPressedOrDone(work->button)) {
        switch (*state) {
        case TRACE_A_STEP_FIRST:
            if (IrcSyncRect_IsHeld(&sIrcSyncCheckRectFirst, &point)) {
                if (IrcSyncTrace_Update(trace, &sIrcSyncCheckRectFirst)) {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_KeepLeftThumbSteady, 0, 0);
                    IrcSyncCheck_ShowOutlines(OUTLINE_FIRST | OUTLINE_SECOND, HEAPID_IRC_SYNC_CHECK);
                    *state = TRACE_A_STEP_WAIT_SECOND;
                }
                thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
                IrcSyncCheckThumbs_SetAnimation(thumbs, 0, 1);
                IrcSyncCheckThumbs_Place(thumbs, 0, point.x, point.y);
            } else {
                if (IrcSyncTrace_IsDone(trace)) {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_KeepLeftThumbSteady, 0, 0);
                    IrcSyncCheck_ShowOutlines(OUTLINE_FIRST | OUTLINE_SECOND, HEAPID_IRC_SYNC_CHECK);
                    *state = TRACE_A_STEP_WAIT_SECOND;
                } else {
                    IrcSyncTrace_Clear(trace);
                }
                *state = TRACE_A_STEP_RETRY;
            }
            break;
        case TRACE_A_STEP_WAIT_SECOND:
            if (IrcSyncRect_IsHeld(&sIrcSyncCheckRectSecond, second)) {
                IrcSyncCheck_ShowOutlines(0, HEAPID_IRC_SYNC_CHECK);
                if (work->param->gsys != NULL) {
                    IrcSyncCheckWindow_PrintMessagePlayer(&work->messageWindow, &work->text,
                                                          IrSyncCheck_Text_CheckingHowSynchronized,
                                                          work->param->profile, 0, 0, HEAPID_IRC_SYNC_CHECK);
                } else {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_CheckingHowSynchronized, 0, 0);
                }
                IrcSyncCheck_SetStep(work, IrcSyncCheck_StepTraceB);
                thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
                IrcSyncCheckThumbs_SetAnimation(thumbs, 1, 1);
                IrcSyncCheckThumbs_Place(thumbs, 1, second->x, second->y);
                GFL_SoundSEPlay(SEQ_SE_SYS_23);
            } else if (!IrcSyncRect_IsHeld(&sIrcSyncCheckRectFirst, &point)) {
                *state = TRACE_A_STEP_RETRY;
            }
            break;
        case TRACE_A_STEP_RETRY:
            work->retries++;
            IrcSyncCheck_SetStep(work, IrcSyncCheck_StepWaitFirst);
            break;
        }
    }
    if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcSyncCheck_SetStep(work, IrcSyncCheck_StepInterrupted);
    }
}

// Traces the second thumb while it is held
static void IrcSyncCheck_StepTraceB(IrcSyncCheckWork *work, u16 *state) {
    IrcSyncPoint point;
    IrcSyncCheckThumbs *thumbs;
    IrcSyncTrace *trace = &work->traceB;

    if (IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_SYNC_CHECK_RESULT_CANCELLED;
        IrcSyncCheck_SetStepDone(work);
    } else if (!IrcAppBar_IsPressedOrDone(work->button)) {
        switch (*state) {
        case TRACE_B_STEP_TRACE:
            if (IrcSyncRect_IsHeld(&sIrcSyncCheckRectSecond, &point)) {
                if (IrcSyncTrace_Update(trace, &sIrcSyncCheckRectSecond)) {
                    IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                                    IrSyncCheck_Text_CheckCompleteCreateInfrared, 0, 0);
                    GFL_SoundSEPlay(SEQ_SE_SYS_21);
                    IrcSyncCheck_SetStep(work, IrcSyncCheck_StepResult);
                }
                thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
                IrcSyncCheckThumbs_SetAnimation(thumbs, 1, 1);
                IrcSyncCheckThumbs_Place(thumbs, 1, point.x, point.y);
            } else {
                thumbs = IrcSyncCheckGraphic_GetThumbs(&work->graphic);
                IrcSyncCheckThumbs_SetAnimation(thumbs, 1, 0);
                IrcSyncTrace_Clear(trace);
                *state = TRACE_B_STEP_RETRY;
            }
            break;
        case TRACE_B_STEP_RETRY:
            work->retries++;
            IrcSyncCheck_SetStep(work, IrcSyncCheck_StepWaitFirst);
            break;
        }
    }
    if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
        IrcSyncCheck_SetStep(work, IrcSyncCheck_StepInterrupted);
    }
}

// Sends the traces to the other player, and scores the two
static void IrcSyncCheck_StepResult(IrcSyncCheckWork *work, u16 *state) {
    IrcSyncData data;
    IrcSyncData received;
    SaveControl *save;
    TrainerLogSave *log;

    if (*state < RESULT_WAIT_CONNECTED && IrcAppBar_GetResult(work->button) == 1) {
        work->param->result = IRC_SYNC_CHECK_RESULT_CANCELLED;
        IrcSyncCheck_SetStepDone(work);
        return;
    }
    switch (*state) {
    case RESULT_EXCHANGE_IDS_FIRST:
        if (!CompatibleIrcSystem_ExchangeIds(work->param->sys, 4)) {
            break;
        }
        *state = RESULT_PRINT_CHECKING;
        break;
    case RESULT_PRINT_CHECKING:
        IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                        IrSyncCheck_Text_CheckingPleaseMaintainInfrared, 0, 0);
        *state = RESULT_SEND_TRACES;
        break;
    case RESULT_SEND_TRACES:
        data.first = work->first;
        data.second = work->second;
        data.traceA = work->traceA;
        data.traceB = work->traceB;
        data.retries = work->retries;
        if (work->param->gsys != NULL) {
            save = GameData_GetSaveControl(GSYS_GetGameData(work->param->gsys));
            log = TrainerLogSave_Get(save);
            data.isNew = TrainerLogSave_HasId(log, getIDAsUInt(&work->param->profile->trainer)) ? FALSE : TRUE;
        }
        if (!IrcSyncNet_Send(&work->net, &data)) {
            break;
        }
        *state = RESULT_SEND_COUNT;
        break;
    case RESULT_SEND_COUNT:
        CompatibleIrcSystem_SetCount(work->param->sys, 3);
        if (!CompatibleIrcSystem_SendCount(work->param->sys)) {
            break;
        }
        *state = RESULT_EXCHANGE_IDS_LAST;
        break;
    case RESULT_EXCHANGE_IDS_LAST:
        if (!CompatibleIrcSystem_ExchangeIds(work->param->sys, 5)) {
            break;
        }
        IrcAppBar_SetActive(work->button, FALSE);
        *state = RESULT_WAIT_CONNECTED;
        break;
    case RESULT_WAIT_CONNECTED:
        if (work->timer < CONNECTED_FRAMES) {
            break;
        }
        GFL_SoundSEPlay(SEQ_SE_SYS_12);
        IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                        IrSyncCheck_Text_YouveCreatedInfraredConnection, 0, 0);
        work->counter = 0;
        *state = RESULT_WAIT_SCORE;
        break;
    case RESULT_WAIT_SCORE:
        if (work->counter++ < DONE_FRAMES) {
            return;
        }
        work->param->score = IrcSyncCheck_ComputeScore(work);
        IrcSyncNet_GetReceived(&work->net, &received);
        work->param->retries = work->retries + received.retries;
        work->param->isNew = received.isNew;
        work->param->result = IRC_SYNC_CHECK_RESULT_DONE;
        *state = RESULT_FINISH;
        return;
    case RESULT_FINISH:
        IrcSyncCheck_SetStepDone(work);
        return;
    }
    if (*state < RESULT_SEND_COUNT) {
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) != 0) {
            IrcSyncCheck_SetStep(work, IrcSyncCheck_StepInterrupted);
        }
    }
    if (*state >= RESULT_PRINT_CHECKING && *state <= RESULT_WAIT_CONNECTED && work->timer <= CONNECTED_FRAMES) {
        work->timer++;
    }
}

// The link broke: ends the screen
static void IrcSyncCheck_StepInterrupted(IrcSyncCheckWork *work, u16 *state) {
    switch (*state) {
    case INTERRUPTED_STEP_CHECK:
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) > 0) {
            *state = INTERRUPTED_STEP_SET_RESULT;
            return;
        }
        if (CompatibleIrcSystem_GetPendingCount(work->param->sys) < 0) {
            work->param->score = 0;
            work->param->result = IRC_SYNC_CHECK_RESULT_INTERRUPTED;
            IrcSyncCheck_SetStepDone(work);
            return;
        }
        break;
    case INTERRUPTED_STEP_SET_RESULT:
        work->param->score = 0;
        work->param->result = IRC_SYNC_CHECK_RESULT_INTERRUPTED;
        *state = INTERRUPTED_STEP_PRINT;
        break;
    case INTERRUPTED_STEP_PRINT:
        IrcSyncCheckWindow_PrintMessage(&work->messageWindow, &work->text,
                                        IrSyncCheck_Text_ConnectionInterruptedPleaseCreate, 0, 0);
        *state = INTERRUPTED_STEP_EXCHANGE_IDS;
        break;
    case INTERRUPTED_STEP_EXCHANGE_IDS:
        if (CompatibleIrcSystem_ExchangeIds(work->param->sys, 6)) {
            *state = INTERRUPTED_STEP_END;
        }
        break;
    case INTERRUPTED_STEP_END:
        IrcSyncCheck_SetStepDone(work);
        break;
    }
}

static void IrcSyncNet_Init(IrcSyncNet *net, CompatibleIrcSystem *sys) {
    MI_CpuFill8(net, 0, sizeof(IrcSyncNet));
    net->sys = sys;
    CompatibleIrcSystem_AddCommands(sys, NET_COMMAND_BASE, sIrcSyncCheckCommands, NELEMS(sIrcSyncCheckCommands), net);
}

static void IrcSyncNet_Free(IrcSyncNet *net) {
    CompatibleIrcSystem_RemoveCommands(net->sys, NET_COMMAND_BASE);
    MI_CpuFill8(net, 0, sizeof(IrcSyncNet));
}

// Sends the data, and returns TRUE once the other player's has also arrived
static BOOL IrcSyncNet_Send(IrcSyncNet *net, const IrcSyncData *data) {
    switch (net->state) {
    case NET_STEP_STORE:
        net->send = *data;
        net->state = NET_STEP_SEND;
        break;
    case NET_STEP_SEND:
        if (CompatibleIrcSystem_SendEx(net->sys, NET_COMMAND_BASE, sizeof(IrcSyncData), &net->send,
                                       !GFL_NetGetHandleNetId(NetHandle_GetOwn()), 0, FALSE, TRUE)) {
            net->state = NET_STEP_WAIT_RECEIVED;
        }
        break;
    case NET_STEP_WAIT_RECEIVED:
        if (net->received) {
            net->received = FALSE;
            net->state = NET_STEP_STORE;
            return TRUE;
        }
        break;
    }
    return FALSE;
}

static void IrcSyncNet_GetReceived(IrcSyncNet *net, IrcSyncData *dest) {
    *dest = net->peer;
}

static void IrcSyncNet_OnReceive(int netId, int size, const void *data, void *arg, NetHandle *handle) {
    IrcSyncNet *net = arg;

    if (handle == NetHandle_GetOwn()) {
        if (netId != NetSystem_GetNetId()) {
            net->received = TRUE;
        }
    }
}

static void *IrcSyncNet_GetBuffer(int netId, void *data, int size) {
    IrcSyncNet *net = data;

    if (netId == NetSystem_GetNetId()) {
        return &net->own;
    }
    return &net->peer;
}

static void IrcSyncCheckThumbs_Init(IrcSyncCheckThumbs *thumbs, IrcSyncCheckG3d *g3d, HeapID heapId) {
    int i;

    MI_CpuFill8(thumbs, 0, sizeof(IrcSyncCheckThumbs));
    for (i = 0; i < THUMB_COUNT; i++) {
        thumbs->models[i] = IrcSyncCheckG3d_GetModel(g3d, i);
        IrcSyncCheckModel_SetAnimation(thumbs->models[i], 0);
    }
}

static void IrcSyncCheckThumbs_Free(IrcSyncCheckThumbs *thumbs) {
    MI_CpuFill8(thumbs, 0, sizeof(IrcSyncCheckThumbs));
}

// Draws the thumbs, with a sound when one has finished its animation
static void IrcSyncCheckThumbs_Update(IrcSyncCheckThumbs *thumbs) {
    int i;

    for (i = 0; i < THUMB_COUNT; i++) {
        IrcSyncCheckModel_Update(thumbs->models[i]);
    }
    if (IrcSyncCheckModel_GetAnimation(thumbs->models[0]) != 0) {
        if (IrcSyncCheckModel_IsAnimationDone(thumbs->models[0])) {
            GFL_SoundSEPlay(SEQ_SE_SYS_18);
        }
    }
    if (IrcSyncCheckModel_GetAnimation(thumbs->models[1]) != 0) {
        if (IrcSyncCheckModel_IsAnimationDone(thumbs->models[1])) {
            GFL_SoundSEPlay(SEQ_SE_SYS_23);
        }
    }
}

static void IrcSyncCheckThumbs_SetAnimation(IrcSyncCheckThumbs *thumbs, int index, int animation) {
    IrcSyncCheckModel_SetAnimation(thumbs->models[index], animation);
}

// Puts a thumb where the stylus is. The second thumb is further from the first's last place than the stylus is
static void IrcSyncCheckThumbs_Place(IrcSyncCheckThumbs *thumbs, int index, int x, int y) {
    VecFx32 nearPos;
    VecFx32 farPos;
    VecFx32 direction;

    switch (index) {
    case THUMB_FIRST:
        NNS_G3dScrPosToWorldLine(x, y, &nearPos, &farPos);
        VEC_Subtract(&farPos, &nearPos, &direction);
        VEC_Normalize(&direction, &direction);
        VEC_MultAdd(FX32_CONST(64), &direction, &nearPos, &nearPos);
        IrcSyncCheckModel_SetPosition(thumbs->models[index], &nearPos);
        thumbs->lastX = x;
        thumbs->lastY = y;
        break;
    case THUMB_SECOND:
        NNS_G3dScrPosToWorldLine(thumbs->lastX + (x - thumbs->lastX) * 2, thumbs->lastY + (y - thumbs->lastY) * 2,
                                 &nearPos, &farPos);
        VEC_Subtract(&farPos, &nearPos, &direction);
        VEC_Normalize(&direction, &direction);
        VEC_MultAdd(FX32_CONST(64), &direction, &nearPos, &nearPos);
        IrcSyncCheckModel_SetPosition(thumbs->models[index], &nearPos);
        break;
    }
}

// Whether the stylus was put down inside a rectangle this frame, and where
static BOOL IrcSyncRect_IsPressed(const IrcSyncRect *rect, IrcSyncPoint *point) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchPressedPoint(&x, &y) && x - rect->left < rect->right - rect->left &&
        y - rect->top < rect->bottom - rect->top) {
        if (point != NULL) {
            point->x = x;
            point->y = y;
        }
        return TRUE;
    }
    return FALSE;
}

// Whether the stylus is on the screen inside a rectangle, and where
static BOOL IrcSyncRect_IsHeld(const IrcSyncRect *rect, IrcSyncPoint *point) {
    u32 x;
    u32 y;

    if (GFL_HIDGetTouchHeldPoint(&x, &y) && x - rect->left < rect->right - rect->left &&
        y - rect->top < rect->bottom - rect->top) {
        if (point != NULL) {
            point->x = x;
            point->y = y;
        }
        return TRUE;
    }
    return FALSE;
}

// The score of a Sync Check: how close the first points are, and how alike the traces are
static u8 IrcSyncCheck_ComputeScore(IrcSyncCheckWork *work) {
    IrcSyncData own;
    IrcSyncData peer;
    u32 distance;
    u32 pointScore;
    u32 traceScoreA;
    u32 traceScoreB;
    IrcSyncPoint ownFirst;
    IrcSyncPoint peerFirst;
    int dx;
    int dy;

    own.first = work->first;
    own.second = work->second;
    own.traceA = work->traceA;
    own.traceB = work->traceB;
    IrcSyncNet_GetReceived(&work->net, &peer);
    ownFirst = own.first;
    peerFirst = peer.first;
    dy = ownFirst.y - peerFirst.y;
    dx = ownFirst.x - peerFirst.x;
    distance = dx * dx + dy * dy;
    if (distance != 0 && distance <= 64) {
        pointScore = 100;
    } else if (distance > 64 && distance <= 256) {
        pointScore = 80;
    } else if (distance > 256 && distance <= 576) {
        pointScore = 50;
    } else if (distance > 576 && distance <= 1024) {
        pointScore = 30;
    } else if (distance > 1024 && distance <= 1600) {
        pointScore = 10;
    } else {
        pointScore = 0;
    }
    traceScoreA =
        IrcSyncCheck_CompareTraces(own.traceA.points, own.traceA.points, peer.traceA.points, peer.traceA.points);
    traceScoreB =
        IrcSyncCheck_CompareTraces(own.traceB.points, own.traceB.points, peer.traceB.points, peer.traceB.points);
    return traceScoreB * 20 / 100 + (pointScore * 40 / 100 + traceScoreA * 40 / 100);
}

// How alike two traces are, by how far each of their points is from the first
static u8 IrcSyncCheck_CompareTraces(const IrcSyncPoint *ownStart, const IrcSyncPoint *own,
                                     const IrcSyncPoint *peerStart, const IrcSyncPoint *peer) {
    int i;
    u32 total = 0;

    for (i = 1; i < TRACE_POINT_COUNT; i++) {
        int ownDx = own[i].x - ownStart->x;
        int ownDy = own[i].y - ownStart->y;
        int peerDx = peer[i].x - peerStart->x;
        int peerDy = peer[i].y - peerStart->y;
        u32 ownDistance;
        u32 peerDistance;
        u16 difference;

        ownDistance = (ownDx < 0 ? -ownDx : ownDx) + (ownDy < 0 ? -ownDy : ownDy);
        peerDistance = (peerDx < 0 ? -peerDx : peerDx) + (peerDy < 0 ? -peerDy : peerDy);
        if (ownDistance > peerDistance) {
            difference = ownDistance - peerDistance;
        } else {
            difference = peerDistance - ownDistance;
        }
        if (difference == 0) {
            total += 100;
        } else if (difference == 1) {
            total += 80;
        } else if (difference == 2) {
            total += 50;
        } else if (difference >= 3 && difference <= 5) {
            total += 30;
        }
    }
    return total / 9;
}

static void IrcSyncCheck_LoadScreenArea(ArcTool *arc, u32 fileId, u32 bg, u32 tileOffset, u8 srcX, u8 srcY, u8 srcWidth,
                                        u8 srcHeight, u8 x, u8 y, u8 width, u8 height, u8 palette, BOOL compressed,
                                        HeapID heapId) {
    NNSG2dScreenData *screen;
    void *data;
    int i;

    data = GFL_ArcToolReadHeapNewLZ(arc, fileId, compressed, HEAPID_TAIL(heapId));
    NNS_G2dGetUnpackedScreenData(data, &screen);
    if (tileOffset != 0 && GFL_BGSystemGetBGColorPaletteMode(bg) == 0) {
        u16 *tiles = (u16 *)screen->rawData;

        for (i = 0; i < srcWidth * srcHeight; i++) {
            tiles[i] += tileOffset;
        }
    }
    if (GFL_BGSystemIsScriptHeapExists(bg)) {
        GFL_BGSystemLoadScriptArea(bg, x, y, width, height, screen->rawData, srcX, srcY, srcWidth, srcHeight);
        GFL_BGSystemSetScriptPaletteNumber(bg, x, y, width, height, palette);
        GFL_BGSystemLoadScript(bg);
    }
    GFL_HeapFree(data);
}

// Shows the outlines that a mask has: the first and the second
static void IrcSyncCheck_ShowOutlines(u32 outlines, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_IRC_COMPAT, heapId);

    if (outlines & OUTLINE_FIRST) {
        IrcSyncCheck_LoadScreenArea(arc, 7, 2, 0, 0, 0, 16, 24, 0, 0, 16, 24, 9, FALSE, heapId);
    } else {
        GFL_BGSystemFillScriptArea(2, 0, 0, 0, 16, 24, 9);
    }
    if (outlines & OUTLINE_SECOND) {
        IrcSyncCheck_LoadScreenArea(arc, 8, 2, 0, 0, 0, 16, 24, 16, 0, 16, 24, 9, FALSE, heapId);
    } else {
        GFL_BGSystemFillScriptArea(2, 0, 16, 0, 16, 24, 9);
    }
    GFL_BGSystemQueueScriptLoad(2);
    GFL_ArcToolFree(arc);
}

static void IrcSyncCheckSparkles_Init(IrcSyncCheckSparkles *sparkles, IrcSyncCheckGraphic *graphic, int unk580,
                                      u32 palette, int firstActor, u32 value) {
    int i;

    MI_CpuFill8(sparkles, 0, sizeof(IrcSyncCheckSparkles));
    sparkles->unk580 = unk580;
    sparkles->palette = palette;
    sparkles->timer = 0;
    sparkles->interval = 10;
    for (i = 0; i < SPARKLE_COUNT; i++) {
        IrcSyncCheckSparkle_Init(&sparkles->sparkles[i], IrcSyncCheckGraphic_GetActor(graphic, firstActor + i), palette,
                                 value);
    }
}

static void IrcSyncCheckSparkles_Free(IrcSyncCheckSparkles *sparkles) {
    MI_CpuFill8(sparkles, 0, sizeof(IrcSyncCheckSparkles));
}

static void IrcSyncCheckSparkle_Init(IrcSyncCheckSparkle *sparkle, CellActor *actor, u32 palette, u32 value) {
    MI_CpuFill8(sparkle, 0, sizeof(IrcSyncCheckSparkle));
    sparkle->actor = actor;
    sparkle->value = value;
    CellActor_SetPalette(actor, (u8)palette, TRUE);
}

static void IrcSyncTrace_Clear(IrcSyncTrace *trace) {
    MI_CpuFill8(trace, 0, sizeof(IrcSyncTrace));
}

// Takes a point of the trace every few frames while a thumb is held, and returns TRUE once it is done
static BOOL IrcSyncTrace_Update(IrcSyncTrace *trace, const IrcSyncRect *rect) {
    if (trace->done) {
        return TRUE;
    }
    if (trace->frames++ > TRACE_FRAMES) {
        IrcSyncRect_IsHeld(rect, &trace->points[TRACE_POINT_COUNT - 1]);
        trace->done = TRUE;
        return TRUE;
    }
    if (trace->phase == 0) {
        IrcSyncRect_IsHeld(rect, &trace->points[trace->index++]);
    }
    if (trace->phase++ > TRACE_INTERVAL - 1) {
        trace->phase = 0;
    }
    return FALSE;
}

static BOOL IrcSyncTrace_IsDone(const IrcSyncTrace *trace) {
    return trace->done;
}
