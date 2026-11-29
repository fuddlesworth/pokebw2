// The ROM names this file mictest.c.
#include "types.h"
#include "communication/xtransceiver/xtransceiver_microphone_test.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "demo/title/title.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_graphics.h"
#include "gfl/gfl_math_util.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/mic.h"
#include "nitro/os.h"
#include "nnsys/gfd.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "text/system/mic_test.h"

// The microphone test, which the title screen starts by holding Down, X and Y: the player speaks into the
// microphone, and the louder, the more the speaker on the screen shakes and the more notes it sends up. The Back
// button on the lower screen returns to the title screen

#define BG_COUNT 5
#define WINDOW_COUNT 3
#define ACTOR_COUNT 7
#define NOTE_COUNT 3
enum {
    ACTOR_CENTER = 2,
    ACTOR_BACK_BUTTON,
    // The first of the actors that are notes
    ACTOR_NOTE_FIRST,
};

// The frames between the notes that a sound sends up
#define NOTE_INTERVAL 10

// The first resource of each group of an actor's resources in MicrophoneTestWork.resources: its characters, its palette
// and its cell animations
#define RESOURCE_SPEAKER 0
#define RESOURCE_CENTER 3
#define RESOURCE_NOTE 6
#define RESOURCE_BACK_BUTTON 9

// The steps of MicrophoneTest_SequenceWipeIn
enum {
    WIPE_IN_STEP_START,
    WIPE_IN_STEP_WAIT,
    WIPE_IN_STEP_NEXT,
};

// The steps of MicrophoneTest_SequenceListen
enum {
    LISTEN_STEP_START_MICROPHONE,
    LISTEN_STEP_WAIT_EXIT,
    LISTEN_STEP_STOP_MICROPHONE,
    LISTEN_STEP_NEXT,
};

// The steps of MicrophoneTest_SequencePressBack
enum {
    PRESS_BACK_STEP_START,
    PRESS_BACK_STEP_WAIT,
    PRESS_BACK_STEP_NEXT,
};

// The steps of MicrophoneTest_SequenceWipeOut
enum {
    WIPE_OUT_STEP_START,
    WIPE_OUT_STEP_WAIT,
    WIPE_OUT_STEP_NEXT,
};

typedef struct MicrophoneTestSequence MicrophoneTestSequence;
typedef void (*MicrophoneTestSequenceFunction)(MicrophoneTestSequence *seq, u32 *state);

// Runs a function once a frame with its state, until it halts
struct MicrophoneTestSequence {
    void *work;
    MicrophoneTestSequenceFunction func;
    u32 state;
    BOOL halted;
};

typedef struct {
    BmpWindow *windows[WINDOW_COUNT];
    MessageData *messageData;
    Font *font;
} MicrophoneTestBG;

// A MICAutoParam with what the test keeps of the microphone's samples
typedef struct {
    MICAutoParam param;
    u8 *buffer;
    // The loudest sample that the speaker shows, which falls with time
    int peak;
    BOOL newPeak;
    BOOL sampling;
    // Whether to start again when the console wakes up
    BOOL resume;
    BOOL asleep;
    BOOL wasOpen;
} MicrophoneTestMicrophone;

// A note, which flies from the speaker, swaying
typedef struct {
    CellActor *actor;
    u32 delay;
    VecFx32 position;
    VecFx32 velocity;
    fx32 phase;
    fx32 phaseStep;
    int swayRadius;
    TCB *task;
} MicrophoneTestNote;

typedef struct {
    CellActor *actors[ACTOR_COUNT];
    CellActorUnit *unit;
    u32 resources[12];
    MicrophoneTestNote notes[NOTE_COUNT];
    u32 spawnTimer;
    MicrophoneTestBG bg;
    MicrophoneTestMicrophone mic;
    MicrophoneTestSequence seq;
    void *tcbMemory;
    TCBManager *tcbManager;
    TCB *vblankTask;
    u32 heapId;
} MicrophoneTestWork;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
    u16 charPosition;
    u8 textX;
    u8 unused[3];
} MicrophoneTestWindowSetup;

typedef struct {
    BGSetup setup;
    u8 bg;
    u8 mode;
} MicrophoneTestBGSetup;

typedef struct {
    u32 resource;
    u32 surface;
    u32 setup;
} MicrophoneTestActorSetup;

static BOOL MicrophoneTest_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MicrophoneTest_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MicrophoneTest_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MicrophoneTestSequence_Init(MicrophoneTestSequence *seq, void *work, MicrophoneTestSequenceFunction func);
static void MicrophoneTestSequence_Run(MicrophoneTestSequence *seq);
static void MicrophoneTestSequence_SetFunction(MicrophoneTestSequence *seq, MicrophoneTestSequenceFunction func);
static void *MicrophoneTestSequence_GetWork(MicrophoneTestSequence *seq);
static BOOL MicrophoneTestSequence_IsHalted(MicrophoneTestSequence *seq);
static void MicrophoneTestSequence_Halt(MicrophoneTestSequence *seq);
static void MicrophoneTest_SequenceWipeIn(MicrophoneTestSequence *seq, u32 *state);
static void MicrophoneTest_SequenceListen(MicrophoneTestSequence *seq, u32 *state);
static void MicrophoneTest_SequencePressBack(MicrophoneTestSequence *seq, u32 *state);
static void MicrophoneTest_SequenceWipeOut(MicrophoneTestSequence *seq, u32 *state);
static void MicrophoneTest_SequenceEnd(MicrophoneTestSequence *seq, u32 *state);
static void MicrophoneTest_InitDisplay(HeapID heapId);
static void MicrophoneTest_ExitDisplay(void);
static void MicrophoneTest_SetVRAM(void);
static void MicrophoneTest_VBlank(TCB *tcb, void *data);
static void MicrophoneTest_InitCellActor(MicrophoneTestWork *work, u32 heapId);
static void MicrophoneTest_FreeCellActor(MicrophoneTestWork *work);
static void MicrophoneTest_UpdateCellActor(MicrophoneTestWork *work);
static void MicrophoneTest_CreateActors(MicrophoneTestWork *work, HeapID heapId);
static void MicrophoneTest_FreeActors(MicrophoneTestWork *work);
static void MicrophoneTest_VBlankCellActor(MicrophoneTestWork *work);
static void MicrophoneTest_InitBG(MicrophoneTestBG *bg, u32 heapId);
static void MicrophoneTest_FreeBG(MicrophoneTestBG *bg);
static void MicrophoneTest_UpdateBG(MicrophoneTestBG *bg);
static void MicrophoneTest_LoadGraphics(MicrophoneTestBG *bg, u32 heapId);
static void MicrophoneTest_VBlankBG(MicrophoneTestBG *bg);
static void MicrophoneTest_CreateWindows(MicrophoneTestBG *bg, u32 heapId);
static void MicrophoneTest_FreeWindows(MicrophoneTestBG *bg);
static void MicrophoneTestMicrophone_Init(MicrophoneTestMicrophone *mic, u32 heapId, MICCallback callback, void *arg);
static void MicrophoneTestMicrophone_Free(MicrophoneTestMicrophone *mic);
static void MicrophoneTestMicrophone_Update(MicrophoneTestMicrophone *mic);
static void MicrophoneTestMicrophone_Start(MicrophoneTestMicrophone *mic);
static void MicrophoneTestMicrophone_Stop(MicrophoneTestMicrophone *mic);
static int MicrophoneTestMicrophone_GetPeak(MicrophoneTestMicrophone *mic);
static void MicrophoneTest_OnBufferFull(MICResult result, void *arg);
static u32 MicrophoneTest_GetLevel(u8 peak);
static BOOL MicrophoneTest_AreNotesFree(MicrophoneTestWork *work);
static BOOL MicrophoneTest_SpawnNote(MicrophoneTestWork *work, u32 heapId, s16 x, s16 y, TCBManager *tcbManager);
static void MicrophoneTestNote_Start(TCBManager *tcbManager, CellActor *actor, MicrophoneTestNote *note, s16 x, s16 y,
                                     fx32 speed, int angle, int swayRadius, u32 delay);
static void MicrophoneTestNote_Task(TCB *tcb, void *data);
static void MicrophoneTest_StopNotes(MicrophoneTestWork *work);
static s32 MicrophoneTest_GetTouchedRect(void);
static BOOL MicrophoneTest_IsExitPressed(void);

const GameProcFunctions MIC_TEST_PROC_FUNCTIONS = { MicrophoneTest_Init, MicrophoneTest_Main, MicrophoneTest_Exit };

static u32 sMicrophoneTestBufferFullCount;

static const u16 sMicrophoneTestWindowColors[WINDOW_COUNT] = { 0x044f, 0x044f, 0x3c40 };

// The Back button
static const TouchRect sMicrophoneTestExitRects[2] = {
    { 160, 192, 176, 0 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const BGSystemLCDConfig sMicrophoneTestLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0,
                                                            GX_BG0_AS_2D };

static const MicrophoneTestWindowSetup sMicrophoneTestWindowSetups[WINDOW_COUNT] = {
    { 0, 0, 1, 10, 3, 13, 1, 0, { 0 } },
    { 4, 5, 6, 22, 8, 13, 1, 0, { 0 } },
    { 4, 23, 21, 6, 2, 13, 177, 0, { 0 } },
};

static const CellActorSetup sMicrophoneTestActorSetups[5] = {
    { 64, 96, 0, 0, 0 }, { 192, 96, 0, 0, 0 }, { 128, 96, 0, 0, 0 }, { 216, 176, 0, 0, 1 }, { 0, 0, 0, 0, 0 },
};

static const BGSystemVRAMConfig sMicrophoneTestVRAMConfig = {
    GX_VRAM_BG_128_A,  GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_128_B, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_16_I,       GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_NONE,  GX_VRAM_TEXPLTT_NONE,    GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const MicrophoneTestActorSetup sMicrophoneTestActors[ACTOR_COUNT] = {
    { RESOURCE_SPEAKER, CELL_ACTOR_SURFACE_MAIN, 0 }, { RESOURCE_SPEAKER, CELL_ACTOR_SURFACE_MAIN, 1 },
    { RESOURCE_CENTER, CELL_ACTOR_SURFACE_MAIN, 2 },  { RESOURCE_BACK_BUTTON, CELL_ACTOR_SURFACE_SUB, 3 },
    { RESOURCE_NOTE, CELL_ACTOR_SURFACE_MAIN, 4 },    { RESOURCE_NOTE, CELL_ACTOR_SURFACE_MAIN, 4 },
    { RESOURCE_NOTE, CELL_ACTOR_SURFACE_MAIN, 4 },
};

static const MicrophoneTestBGSetup sMicrophoneTestBGSetups[BG_COUNT] = {
    { { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x0000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      0,
      BGMODE_TEXT },
    { { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      1,
      BGMODE_TEXT },
    { { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xe800), GX_BG_CHARBASE(0x8000), 0x4000,
        GX_BG_EXTPLTT_01, 2, GX_BG_AREAOVER_XLU, FALSE },
      2,
      BGMODE_TEXT },
    { { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf800), GX_BG_CHARBASE(0x0000), 0x4000,
        GX_BG_EXTPLTT_01, 0, GX_BG_AREAOVER_XLU, FALSE },
      4,
      BGMODE_TEXT },
    { { 0, 0, 0x800, 0, BGRES_256x256, GX_BG_COLORMODE_16, GX_BG_SCRBASE(0xf000), GX_BG_CHARBASE(0x4000), 0x4000,
        GX_BG_EXTPLTT_01, 1, GX_BG_AREAOVER_XLU, FALSE },
      5,
      BGMODE_TEXT },
};

static BOOL MicrophoneTest_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MicrophoneTestWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MICROPHONE_TEST, 0x70000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MicrophoneTestWork), HEAPID_MICROPHONE_TEST);
    MI_CpuFill8(work, 0, sizeof(MicrophoneTestWork));
    work->heapId = HEAPID_MICROPHONE_TEST;
    MicrophoneTest_InitDisplay(HEAPID_MICROPHONE_TEST);
    MicrophoneTest_SetVRAM();
    work->tcbMemory = GFL_HeapAllocate(work->heapId, GFL_TCBManagerCalculationAllocSize(5), FALSE, "mictest.c", 541);
    work->tcbManager = GFL_TCBManagerCreate(5, work->tcbMemory);
    work->vblankTask = GFL_VBlankTCBAdd(MicrophoneTest_VBlank, work, 1);
    MicrophoneTest_InitBG(&work->bg, work->heapId);
    MicrophoneTest_LoadGraphics(&work->bg, work->heapId);
    MicrophoneTest_CreateWindows(&work->bg, work->heapId);
    MicrophoneTest_InitCellActor(work, work->heapId);
    MicrophoneTest_CreateActors(work, work->heapId);
    MicrophoneTestMicrophone_Init(&work->mic, work->heapId, MicrophoneTest_OnBufferFull, work);
    MicrophoneTestSequence_Init(&work->seq, work, MicrophoneTest_SequenceWipeIn);
    GFL_SoundBGMFadeOut(10);
    return TRUE;
}

static BOOL MicrophoneTest_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MicrophoneTestWork *work = data;
    HeapID heapId;

    MicrophoneTestMicrophone_Free(&work->mic);
    GFL_TCBRemove(work->vblankTask);
    GFL_TCBManagerDelete(work->tcbManager);
    GFL_HeapFree(work->tcbMemory);
    MicrophoneTest_FreeActors(work);
    MicrophoneTest_FreeCellActor(work);
    MicrophoneTest_FreeWindows(&work->bg);
    MicrophoneTest_FreeBG(&work->bg);
    MicrophoneTest_ExitDisplay();
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_SoundBGMFadeIn(10);
    GCTX_ProcManagerReplaceProc(OVERLAY_ID(162), &TITLE_PROC_FUNCTIONS, NULL);
    return TRUE;
}

static BOOL MicrophoneTest_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MicrophoneTestWork *work = data;

    if (MicrophoneTestSequence_IsHalted(&work->seq)) {
        return TRUE;
    }
    MicrophoneTestSequence_Run(&work->seq);
    MicrophoneTest_UpdateCellActor(work);
    MicrophoneTest_UpdateBG(&work->bg);
    MicrophoneTestMicrophone_Update(&work->mic);
    GFL_TCBManagerUpdate(work->tcbManager);
    return FALSE;
}

static void MicrophoneTestSequence_Init(MicrophoneTestSequence *seq, void *data, MicrophoneTestSequenceFunction func) {
    seq->work = data;
    seq->halted = FALSE;
    MicrophoneTestSequence_SetFunction(seq, func);
}

static void MicrophoneTestSequence_Run(MicrophoneTestSequence *seq) {
    if (!MicrophoneTestSequence_IsHalted(seq)) {
        seq->func(seq, &seq->state);
    }
}

static void MicrophoneTestSequence_SetFunction(MicrophoneTestSequence *seq, MicrophoneTestSequenceFunction func) {
    seq->func = func;
    seq->state = 0;
}

static void *MicrophoneTestSequence_GetWork(MicrophoneTestSequence *seq) {
    return seq->work;
}

static BOOL MicrophoneTestSequence_IsHalted(MicrophoneTestSequence *seq) {
    return seq->halted;
}

static void MicrophoneTestSequence_Halt(MicrophoneTestSequence *seq) {
    seq->halted = TRUE;
}

static void MicrophoneTest_SequenceWipeIn(MicrophoneTestSequence *seq, u32 *state) {
    MicrophoneTestWork *work = MicrophoneTestSequence_GetWork(seq);

    switch (*state) {
    case WIPE_IN_STEP_START:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
        *state = WIPE_IN_STEP_WAIT;
        break;
    case WIPE_IN_STEP_WAIT:
        if (GFL_WipeIsFinished()) {
            *state = WIPE_IN_STEP_NEXT;
        }
        break;
    case WIPE_IN_STEP_NEXT:
        MicrophoneTestSequence_SetFunction(seq, MicrophoneTest_SequenceListen);
        break;
    }
}

static void MicrophoneTest_SequenceListen(MicrophoneTestSequence *seq, u32 *state) {
    MicrophoneTestWork *work = MicrophoneTestSequence_GetWork(seq);

    switch (*state) {
    case LISTEN_STEP_START_MICROPHONE:
        MicrophoneTestMicrophone_Start(&work->mic);
        *state = LISTEN_STEP_WAIT_EXIT;
        break;
    case LISTEN_STEP_WAIT_EXIT:
        if (MicrophoneTest_IsExitPressed()) {
            if (SoundMicrophone_IsOverLimit()) {
                GFL_SoundSEPlay(SEQ_SE_CANCEL1);
                *state = LISTEN_STEP_STOP_MICROPHONE;
            }
        }
        break;
    case LISTEN_STEP_STOP_MICROPHONE:
        MicrophoneTestMicrophone_Stop(&work->mic);
        *state = LISTEN_STEP_NEXT;
        break;
    case LISTEN_STEP_NEXT:
        MicrophoneTestSequence_SetFunction(seq, MicrophoneTest_SequencePressBack);
        break;
    }
}

static void MicrophoneTest_SequencePressBack(MicrophoneTestSequence *seq, u32 *state) {
    MicrophoneTestWork *work = MicrophoneTestSequence_GetWork(seq);

    switch (*state) {
    case PRESS_BACK_STEP_START:
        CellActor_SetSequence(work->actors[ACTOR_BACK_BUTTON], 1);
        *state = PRESS_BACK_STEP_WAIT;
        break;
    case PRESS_BACK_STEP_WAIT:
        if (!CellActor_IsAnimActive(work->actors[ACTOR_BACK_BUTTON])) {
            *state = PRESS_BACK_STEP_NEXT;
        }
        break;
    case PRESS_BACK_STEP_NEXT:
        MicrophoneTestSequence_SetFunction(seq, MicrophoneTest_SequenceWipeOut);
        break;
    }
}

static void MicrophoneTest_SequenceWipeOut(MicrophoneTestSequence *seq, u32 *state) {
    MicrophoneTestWork *work = MicrophoneTestSequence_GetWork(seq);

    switch (*state) {
    case WIPE_OUT_STEP_START:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        *state = WIPE_OUT_STEP_WAIT;
        break;
    case WIPE_OUT_STEP_WAIT:
        if (GFL_WipeIsFinished()) {
            *state = WIPE_OUT_STEP_NEXT;
        }
        break;
    case WIPE_OUT_STEP_NEXT:
        MicrophoneTestSequence_SetFunction(seq, MicrophoneTest_SequenceEnd);
        break;
    }
}

static void MicrophoneTest_SequenceEnd(MicrophoneTestSequence *seq, u32 *state) {
    MicrophoneTest_StopNotes(MicrophoneTestSequence_GetWork(seq));
    MicrophoneTestSequence_Halt(seq);
}

static void MicrophoneTest_InitDisplay(HeapID heapId) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    Wipe_HideWindows(0);
    Wipe_HideWindows(1);
}

static void MicrophoneTest_ExitDisplay(void) {
    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
}

static void MicrophoneTest_SetVRAM(void) {
    GFL_BGSystemSetVRAMBanks(&sMicrophoneTestVRAMConfig);
}

static void MicrophoneTest_VBlank(TCB *tcb, void *data) {
    MicrophoneTestWork *work = data;

    NNS_GfdDoVramTransfer();
    MicrophoneTest_VBlankCellActor(work);
    MicrophoneTest_VBlankBG(&work->bg);
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void MicrophoneTest_InitCellActor(MicrophoneTestWork *work, u32 heapId) {
    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sMicrophoneTestVRAMConfig, heapId);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void MicrophoneTest_FreeCellActor(MicrophoneTestWork *work) {
    CellActorSystem_Delete();
}

static void MicrophoneTest_UpdateCellActor(MicrophoneTestWork *work) {
    u16 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_SetAnimSpeed(work->actors[i], FX32_ONE);
    }
    CellActorSystem_Draw();
}

static void MicrophoneTest_CreateActors(MicrophoneTestWork *work, HeapID heapId) {
    u16 i;
    ArcTool *arc;
    ArcTool *commonArc;

    work->unit = CellActorUnit_Create(32, 0, heapId);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MIC_TEST, heapId);
    commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    work->resources[RESOURCE_SPEAKER + 1] = CellActorSystem_LoadPltt(arc, 6, 0, 0, heapId);
    work->resources[RESOURCE_SPEAKER] = CellActorSystem_LoadChars(arc, 7, 0, 0, heapId);
    work->resources[RESOURCE_SPEAKER + 2] = CellActorSystem_LoadCellAnims(arc, 8, 9, heapId);
    work->resources[RESOURCE_CENTER + 1] = CellActorSystem_LoadPltt(arc, 10, 0, 32, heapId);
    work->resources[RESOURCE_CENTER] = CellActorSystem_LoadChars(arc, 11, 0, 0, heapId);
    work->resources[RESOURCE_CENTER + 2] = CellActorSystem_LoadCellAnims(arc, 12, 13, heapId);
    work->resources[RESOURCE_NOTE + 1] = CellActorSystem_LoadPltt(arc, 14, 0, 64, heapId);
    work->resources[RESOURCE_NOTE] = CellActorSystem_LoadChars(arc, 15, 0, 0, heapId);
    work->resources[RESOURCE_NOTE + 2] = CellActorSystem_LoadCellAnims(arc, 16, 17, heapId);
    work->resources[RESOURCE_BACK_BUTTON + 1] = CellActorSystem_LoadPltt(commonArc, 31, 1, 0, heapId);
    work->resources[RESOURCE_BACK_BUTTON] = CellActorSystem_LoadChars(commonArc, 32, 0, 1, heapId);
    work->resources[RESOURCE_BACK_BUTTON + 2] = CellActorSystem_LoadCellAnims(arc, 18, 19, heapId);
    GFL_ArcToolFree(commonArc);
    GFL_ArcToolFree(arc);
    for (i = 0; i < ACTOR_COUNT; i++) {
        const MicrophoneTestActorSetup *actor = &sMicrophoneTestActors[i];

        work->actors[i] = CellActor_Create(work->unit, work->resources[actor->resource],
                                           work->resources[actor->resource + 1], work->resources[actor->resource + 2],
                                           &sMicrophoneTestActorSetups[actor->setup], (u16)actor->surface, heapId);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
    }
    for (i = 0; i < NOTE_COUNT; i++) {
        CellActor_SetVisible(work->actors[ACTOR_NOTE_FIRST + i], FALSE);
    }
    CellActor_SetAffineMode(work->actors[0], 0);
    CellActor_SetFlip(work->actors[0], 1, 1);
    work->spawnTimer = NOTE_INTERVAL;
}

static void MicrophoneTest_FreeActors(MicrophoneTestWork *work) {
    CellActorUnit_Delete(work->unit);
}

static void MicrophoneTest_VBlankCellActor(MicrophoneTestWork *work) {
    CellActorSystem_VBlank();
}

static void MicrophoneTest_InitBG(MicrophoneTestBG *bg, u32 heapId) {
    u32 i;

    GFL_BGSystemCreate(heapId);
    BmpWindow_InitAllocator(heapId);
    GFL_BGSystemSetLCDConfig(&sMicrophoneTestLCDConfig);
    bg->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, heapId);
    for (i = 0; i < BG_COUNT; i++) {
        u8 bgNumber = sMicrophoneTestBGSetups[i].bg;

        GFL_BGSystemCreateBG(bgNumber, &sMicrophoneTestBGSetups[i].setup, sMicrophoneTestBGSetups[i].mode);
        GFL_BGSystemClearScript(bgNumber);
        GFL_BGSystemClearCharCore(bgNumber, 0x20, 0, heapId);
        GFL_BGSystemSetBGEnabled(bgNumber, TRUE);
    }
}

static void MicrophoneTest_FreeBG(MicrophoneTestBG *bg) {
    u32 i;

    for (i = 0; i < BG_COUNT; i++) {
        GFL_BGSystemReleaseBG(sMicrophoneTestBGSetups[i].bg);
    }
    BmpWindow_FreeAllocator();
    GFL_BGSystemFree();
}

static void MicrophoneTest_UpdateBG(MicrophoneTestBG *bg) {
}

static void MicrophoneTest_LoadGraphics(MicrophoneTestBG *bg, u32 heapId) {
    GFL_BGSystemLoadNCLRDefault(ARCID_MIC_TEST, 0, 0, 0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_MIC_TEST, 1, 4, 0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1a0, 0x20, heapId);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1a0, 0x20, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_MIC_TEST, 4, 5, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_MIC_TEST, 5, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadNCGRStatic(ARCID_MIC_TEST, 2, 1, 0, 0, FALSE, heapId);
    loadBGScreenToVramByNarcNoReserveNegAlign(ARCID_MIC_TEST, 3, 1, 0, 0, FALSE, heapId);
}

static void MicrophoneTest_VBlankBG(MicrophoneTestBG *bg) {
    GFL_BGSystemUpdate();
}

static void MicrophoneTest_CreateWindows(MicrophoneTestBG *bg, u32 heapId) {
    int i;

    bg->messageData = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MIC_TEST, heapId);
    for (i = 0; i < WINDOW_COUNT; i++) {
        const MicrophoneTestWindowSetup *setup = &sMicrophoneTestWindowSetups[i];
        GFLBitmap *bitmap;
        StringBuf *str;
        BmpWindow *window;

        bg->windows[i] = BmpWindow_CreateStatic(setup->bg, setup->x, setup->y, setup->width, setup->height,
                                                setup->palette, setup->charPosition);
        bitmap = BmpWindow_GetBitmap(bg->windows[i]);
        GFL_BitmapFill(bitmap, 0);
        BmpWindow_ClearScreen(bg->windows[i]);
        str = GFL_MessageDataLoadStringBufferNew(bg->messageData, i);
        GFL_TextRendererDrawToBitmapEx(bitmap, setup->textX, 0, str, bg->font, sMicrophoneTestWindowColors[i]);
        GFL_StringBufFree(str);
        window = bg->windows[i];
        BmpWindow_FlushChar(window);
        BmpWindow_FlushMap(window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
    }
}

static void MicrophoneTest_FreeWindows(MicrophoneTestBG *bg) {
    int i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        GFL_BitmapFill(BmpWindow_GetBitmap(bg->windows[i]), 0);
        BmpWindow_ClearScreen(bg->windows[i]);
        BmpWindow_Free(bg->windows[i]);
    }
    GFL_MessageDataFree(bg->messageData);
    GFL_FontFree(bg->font);
}

static void MicrophoneTestMicrophone_Init(MicrophoneTestMicrophone *mic, u32 heapId, MICCallback callback, void *arg) {
    u8 *buffer;
    u32 bufferSize;

    setupMicrophone(heapId);
    GCTX_HIDBlockSleep(8);
    bufferSize = 0x120;
    buffer = GFL_HeapAllocate(heapId, bufferSize, FALSE, "mictest.c", 1539);
    MI_CpuFill8(buffer, 0, bufferSize);
    mic->buffer = buffer;
    mic->param.type = MIC_SAMPLING_TYPE_8BIT;
    mic->param.buffer = (void *)(((u32)buffer + 0x1f) & ~0x1f);
    mic->param.rate = MIC_SAMPLING_RATE_8180;
    mic->param.loop_enable = TRUE;
    // Less the 32 bytes that aligning the start may skip
    mic->param.size = bufferSize;
    mic->param.size -= 0x20;
    mic->param.full_callback = callback;
    mic->param.full_arg = arg;
    mic->wasOpen = SoundMicrophone_IsOverLimit();
}

static void MicrophoneTestMicrophone_Free(MicrophoneTestMicrophone *mic) {
    GFL_HeapFree(mic->buffer);
    ampOffFreeBlocks();
    GCTX_HIDUnblockSleep(8);
}

static void MicrophoneTestMicrophone_Update(MicrophoneTestMicrophone *mic) {
    BOOL open;

    SoundMicrophone_AddCount(1);
    open = SoundMicrophone_IsOverLimit();
    if (!open || !mic->wasOpen) {
        if (!mic->asleep) {
            if (mic->sampling) {
                MicrophoneTestMicrophone_Stop(mic);
                mic->resume = TRUE;
            }
            mic->asleep = TRUE;
        }
        if (open && !mic->wasOpen) {
            mic->asleep = FALSE;
            if (mic->resume) {
                MicrophoneTestMicrophone_Start(mic);
                mic->resume = FALSE;
            }
        }
    }
    mic->wasOpen = open;
}

static void MicrophoneTestMicrophone_Start(MicrophoneTestMicrophone *mic) {
    if (!mic->asleep) {
        MIC_StartLimitedSampling(&mic->param);
        mic->sampling = TRUE;
    } else {
        mic->resume = TRUE;
    }
}

static void MicrophoneTestMicrophone_Stop(MicrophoneTestMicrophone *mic) {
    MIC_StopLimitedSampling();
    mic->sampling = FALSE;
}

static int MicrophoneTestMicrophone_GetPeak(MicrophoneTestMicrophone *mic) {
    int i;
    int peak = 0;
    int last = mic->param.size - 1;
    u8 *samples = mic->param.buffer;

    for (i = 0; i < last; i++) {
        u8 sample = samples[i];

        if (sample < 0x80) {
            sample = 0xff - sample;
        }
        if (sample > peak) {
            peak = sample;
        }
    }
    return peak;
}

static void MicrophoneTest_OnBufferFull(MICResult result, void *arg) {
    MicrophoneTestWork *work = arg;
    MicrophoneTestMicrophone *mic;
    int peak;
    u32 level;

    if (result != MIC_RESULT_SUCCESS) {
        return;
    }
    mic = &work->mic;
    peak = MicrophoneTestMicrophone_GetPeak(mic);
    if (mic->peak < peak) {
        level = MicrophoneTest_GetLevel(peak);
        mic->peak = peak;
        mic->newPeak = TRUE;
    } else {
        level = MicrophoneTest_GetLevel(mic->peak);
        mic->peak -= 2;
    }
    if (level != 0) {
        if (mic->newPeak) {
            CellActor_SetSequence(work->actors[ACTOR_CENTER], 1);
            mic->newPeak = FALSE;
        }
        if (MicrophoneTest_AreNotesFree(work)) {
            MicrophoneTest_SpawnNote(work, work->heapId, 128, 64, work->tcbManager);
        } else {
            work->spawnTimer--;
            if (work->spawnTimer == 0) {
                MicrophoneTest_SpawnNote(work, work->heapId, 128, 64, work->tcbManager);
                work->spawnTimer = NOTE_INTERVAL;
            }
        }
        CellActor_SetSequence(work->actors[0], level);
        CellActor_SetSequence(work->actors[1], level);
    } else if (level == 0) {
        CellActor_SetSequence(work->actors[ACTOR_CENTER], 0);
        CellActor_SetSequence(work->actors[0], 0);
        CellActor_SetSequence(work->actors[1], 0);
    }
    sMicrophoneTestBufferFullCount++;
}

// The animation of the speaker for a sample as loud as peak
static u32 MicrophoneTest_GetLevel(u8 peak) {
    if (peak <= 150) {
        return 0;
    }
    if (peak >= 151 && peak <= 162) {
        return 1;
    }
    if (peak >= 163 && peak <= 176) {
        return 2;
    }
    if (peak >= 177 && peak <= 197) {
        return 3;
    }
    if (peak >= 198) {
        return 4;
    }
}

static BOOL MicrophoneTest_AreNotesFree(MicrophoneTestWork *work) {
    int i;

    for (i = 0; i < NOTE_COUNT; i++) {
        if (work->notes[i].task != NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

static BOOL MicrophoneTest_SpawnNote(MicrophoneTestWork *work, u32 heapId, s16 x, s16 y, TCBManager *tcbManager) {
    CellActor *actor = NULL;
    MicrophoneTestNote *note = NULL;
    int i;

    for (i = 0; i < NOTE_COUNT; i++) {
        if (work->notes[i].task == NULL) {
            note = &work->notes[i];
            actor = work->actors[ACTOR_NOTE_FIRST + i];
            break;
        }
    }
    if (note != NULL) {
        fx32 speed = GFL_RandomLC(0x1001) + 0x1333;
        int angle = GFL_RandomLC(61) + 60;
        int swayRadius = GFL_RandomLC(15) + 6;

        MicrophoneTestNote_Start(tcbManager, actor, note, x, y, speed, angle, swayRadius, 1);
        return TRUE;
    }
    return FALSE;
}

static void MicrophoneTestNote_Start(TCBManager *tcbManager, CellActor *actor, MicrophoneTestNote *note, s16 x, s16 y,
                                     fx32 speed, int angle, int swayRadius, u32 delay) {
    MicrophoneTestNote *data;

    note->task = GFL_TCBManagerAddTask(tcbManager, MicrophoneTestNote_Task, note, 0);
    data = GFL_TCBGetData(note->task);
    data->actor = actor;
    data->delay = delay;
    data->position.x = FX32_CONST(x);
    data->position.y = FX32_CONST(y);
    data->position.z = 0;
    data->velocity.x = FX_Mul(speed, GFL_MathSinDeg(angle + 90));
    data->velocity.y = -FX_Mul(speed, GFL_MathSinDeg(angle));
    data->velocity.z = 0;
    data->phase = 0;
    data->phaseStep = FX32_CONST(6);
    data->swayRadius = swayRadius;
    CellActor_SetPositionAxis(data->actor, x, 0);
    CellActor_SetPositionAxis(data->actor, y, 1);
}

static void MicrophoneTestNote_Task(TCB *tcb, void *data) {
    MicrophoneTestNote *note = data;
    s16 x;
    s16 y;
    s16 sway;

    if (note->delay != 0) {
        note->delay--;
        if (note->delay == 0) {
            CellActor_SetVisible(note->actor, TRUE);
        }
        return;
    }
    VEC_Add(&note->position, &note->velocity, &note->position);
    x = note->position.x >> FX32_SHIFT;
    y = note->position.y >> FX32_SHIFT;
    note->phase += note->phaseStep;
    while (note->phase > FX32_CONST(360)) {
        note->phase -= FX32_CONST(360);
    }
    sway = (GFL_MathSinDeg(note->phase >> FX32_SHIFT) * note->swayRadius) >> FX32_SHIFT;
    x += sway;
    CellActor_SetPositionAxis(note->actor, x, 0);
    CellActor_SetPositionAxis(note->actor, y, 1);
    if (y < -16) {
        CellActor_SetVisible(note->actor, FALSE);
        GFL_TCBRemove(tcb);
        note->task = NULL;
    }
}

static void MicrophoneTest_StopNotes(MicrophoneTestWork *work) {
    int i;

    for (i = 0; i < NOTE_COUNT; i++) {
        if (work->notes[i].task != NULL) {
            GFL_TCBRemove(work->notes[i].task);
            work->notes[i].task = NULL;
        }
    }
}

static s32 MicrophoneTest_GetTouchedRect(void) {
    return GFL_HIDGetTouchPressedRect(sMicrophoneTestExitRects);
}

static BOOL MicrophoneTest_IsExitPressed(void) {
    if (MicrophoneTest_GetTouchedRect() == 0 || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B)) {
        return TRUE;
    }
    return FALSE;
}
