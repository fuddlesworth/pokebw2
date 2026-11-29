// The ROM names this file badge_view.c.
#include "types.h"
#include "app/trainer_card/trainer_card.h"
#include "app/trainer_card/trainer_card_badge_view.h"
#include "app/trainer_card/trainer_card_system.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "constants/trainer_classes.h"
#include "field/event/event_one_time_gifts.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_rtc_cache.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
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
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/rtc.h"
#include "nnsys/g2d.h"
#include "nnsys/gfd.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/game/game_data.h"
#include "system/save_data/save_data_time_signature.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"

// The Gym Badge case of the trainer card (badge_view.c, from the ROM's string)

#define BADGE_COUNT 8

// The actors
enum {
    BADGE_ACTOR_CARD,
    BADGE_ACTOR_RETURN,
    BADGE_ACTOR_EXIT,
    BADGE_ACTOR_SHORTCUT,
    BADGE_ACTOR_BADGE,
    BADGE_ACTOR_SPARKLE = BADGE_ACTOR_BADGE + BADGE_COUNT,
    BADGE_ACTOR_LEADER = BADGE_ACTOR_SPARKLE + BADGE_COUNT * 3,
    BADGE_ACTOR_COUNT = BADGE_ACTOR_LEADER + BADGE_COUNT,
};

enum {
    BADGE_MESSAGE_BADGE = 0,
    BADGE_MESSAGE_LEADER = 1,
};

enum {
    BADGE_SLIDE_BADGE_IN = 0,
    BADGE_SLIDE_LEADER_IN = 1,
    BADGE_SLIDE_BADGE_OUT = 2,
    BADGE_SLIDE_LEADER_OUT = 3,
};

enum {
    BADGE_BUTTON_CARD = 0,
    BADGE_BUTTON_RETURN = 1,
    BADGE_BUTTON_EXIT = 2,
    BADGE_BUTTON_SHORTCUT = 3,
};

enum {
    BADGE_VALUE_WINDOW_Y = 0,
    BADGE_VALUE_LEADER_X = 1,
    BADGE_VALUE_MODEL_X = 2,
};

enum {
    BADGE_VALUE_FLAG_INITIALIZED = 1,
    BADGE_VALUE_FLAG_FINISHED = 2,
};

// The actors' resources: the case's own and the touch bar's. The actor table's indices go on into the Gym Leaders'
enum {
    BADGE_RESOURCE_PALETTE,
    BADGE_RESOURCE_CHARS,
    BADGE_RESOURCE_CELLS,
    BADGE_RESOURCE_BAR_PALETTE,
    BADGE_RESOURCE_BAR_CHARS,
    BADGE_RESOURCE_BAR_CELLS,
    BADGE_RESOURCE_COUNT,
};

// What is touched: the badges, the Gym Leaders above them and the buttons
enum {
    BADGE_HIT_BADGE,
    BADGE_HIT_LEADER = BADGE_HIT_BADGE + BADGE_COUNT,
    BADGE_HIT_CARD = BADGE_HIT_LEADER + BADGE_COUNT,
    BADGE_HIT_SHORTCUT,
    BADGE_HIT_EXIT,
    BADGE_HIT_RETURN,
};

// The proc's states
enum {
    BADGE_SEQUENCE_FADE_IN,
    BADGE_SEQUENCE_MAIN,
    BADGE_SEQUENCE_BUTTON,
    BADGE_SEQUENCE_FADE_OUT_START,
    BADGE_SEQUENCE_FADE_OUT,
};

// What the message window shows
enum {
    BADGE_MODE_NONE,
    BADGE_MODE_BADGE,
    BADGE_MODE_LEADER,
};

// The steps of the message window's slide: in from 100, out from 200
enum {
    BADGE_MOVE_NONE = 0,
    BADGE_MOVE_IN_START = 100,
    BADGE_MOVE_IN = 110,
    BADGE_MOVE_IN_END = 120,
    BADGE_MOVE_OUT_START = 200,
    BADGE_MOVE_OUT = 210,
    BADGE_MOVE_OUT_END = 220,
    BADGE_MOVE_DONE = 10000,
};

#define BADGE_FLAG_MOVING 0x1
#define BADGE_FLAG_MOVE_END 0x2
#define BADGE_FLAG_MODEL 0x4
#define BADGE_FLAG_PALETTE_ANIM 0x8
// From bit 4, the buttons that are off
#define BADGE_FLAG_BUTTON_OFF_SHIFT 4

#define BADGE_PRINT_COLOR 0x3c40

typedef struct {
    u32 palette;
    u32 chars;
    u32 cellAnims;
} BadgeViewLeaderResource;

// A value that moves from one end to the other in a number of frames, in hundredths
typedef struct {
    s16 from;
    s16 to;
    s16 flags;
    int step;
    int value;
} BadgeViewValue;

typedef struct {
    ArcTool *arc;
    Font *font;
    BmpWindow *win;
    PrintWindow printWindow;
    PrintQueue *queue;
    u8 padding18[8];
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *expandBuf;
    StringBuf *strs[7];
    CellActorUnit *unit;
    CellActor *actors[BADGE_ACTOR_COUNT];
    u32 res[BADGE_RESOURCE_COUNT];
    BadgeViewLeaderResource leaderResource[BADGE_COUNT];
    TCB *vblankTask;
    G3DManager *g3dManager;
    u8 padding17C[4];
    G3DLight *lights;
    G3DCamera *camera;
    TrainerCardParam *param;
    int seq;
    // The button that ends the screen, BADGE_HIT_*
    int result;
    u16 page;
    u16 pageMax;
    int badgeCount;
    int frame;
    u8 padding1A0[0x24];
    int snap;
    u8 padding1C8[4];
    u32 mode;
    int moveSequence;
    u32 flags;
    // The badge whose message shows, and whether it is the badge's (0) or the Gym Leader's (1)
    int selected;
    int kind;
    s16 scrollY;
    s16 unk1E2;
    // Which of the Gym Leader's two messages shows
    s16 messagePage;
    int timers[2];
    BadgeViewValue values[4];
    void *paletteResource;
    NNSG2dPaletteData *paletteData;
    void *buffer;
    SRTMatrix srt;
    int angle;
    int spin;
    int snapAngle;
    u16 scenes[BADGE_COUNT];
    int paletteAngle;
    u16 palette[2][16];
    u16 paletteOut[16];
    u8 hasBadge[BADGE_COUNT];
    TimeSigSave *timeSig;
    int polish[BADGE_COUNT];
    u8 padding324[8];
    u8 lastPaletteIndex[BADGE_COUNT];
    u8 padding334[0x10];
} BadgeViewWork;

// An actor: its position, its animation, its resources as indices into the work's, and its surface
typedef struct {
    int x;
    int y;
    int sequence;
    int charResource;
    int paletteResource;
    int cellResource;
    int bgPriority;
    int surface;
} BadgeViewActorDef;

// Where one of the message window's slides starts and ends, the step of BadgeView_UpdateMove that starts it, and
// how many frames it takes
typedef struct {
    s16 from;
    s16 to;
    s16 moveSequence;
    s16 frames;
} BadgeViewMove;

typedef struct {
    u32 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u32 palette;
} BadgeViewWindowDef;

typedef BOOL (*BadgeViewSequenceFunction)(BadgeViewWork *work);

static BOOL BadgeView_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BadgeView_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL BadgeView_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void BadgeView_VBlank(TCB *tcb, void *data);
static void BadgeView_InitWork(BadgeViewWork *work, TrainerCardParam *param);
static void BadgeView_FreeWork(BadgeViewWork *work);
static void BadgeView_InitVRAM(void);
static void BadgeView_InitBG(BadgeViewWork *work);
static void BadgeView_ExitBG(BadgeViewWork *work);
static void BadgeView_LoadBG(BadgeViewWork *work);
static void BadgeView_FreePalette(BadgeViewWork *work);
static void BadgeView_InitObj(BadgeViewWork *work);
static void BadgeView_AddActors(BadgeViewWork *work);
static void BadgeView_ExitObj(BadgeViewWork *work);
static void BadgeView_Init3D(BadgeViewWork *work);
static void BadgeView_Exit3D(BadgeViewWork *work);
static void BadgeView_InitScenes(BadgeViewWork *work);
static void BadgeView_ExitScenes(BadgeViewWork *work);
static void BadgeView_Draw3D(BadgeViewWork *work);
static void BadgeView_InitBmp(BadgeViewWork *work);
static void BadgeView_ExitBmp(BadgeViewWork *work);
static void BadgeView_SetMessageVisible(BadgeViewWork *work, int visible);
static void BadgeView_FlushWindow(BadgeViewWork *work);
static void BadgeView_InitPrint(BadgeViewWork *work);
static void BadgeView_ExitPrint(BadgeViewWork *work);
static void BadgeView_UpdatePrint(BadgeViewWork *work);
static BOOL BadgeView_RunSequence(BadgeViewWork *work);
static BOOL BadgeView_SequenceFadeIn(BadgeViewWork *work);
static BOOL BadgeView_SequenceMain(BadgeViewWork *work);
static BOOL BadgeView_SequenceButton(BadgeViewWork *work);
static BOOL BadgeView_SequenceFadeOutStart(BadgeViewWork *work);
static BOOL BadgeView_SequenceFadeOut(BadgeViewWork *work);
static void BadgeView_PrintLeaderLine(BadgeViewWork *work, int message, int line, int badge, StringBuf *stringBuffer);
static void BadgeView_DrawMessage(BadgeViewWork *work, int kind, int badge, int page);
static int BadgeView_Input(BadgeViewWork *work);
static void BadgeView_HandleHit(BadgeViewWork *work, int hit, BOOL key);
static void BadgeView_ToggleShortcut(BadgeViewWork *work);
static void BadgeView_InitPages(BadgeViewWork *work);
static void BadgeView_SetSparklesVisible(BadgeViewWork *work, int badge, BOOL visible);
static void BadgeView_InitBadges(BadgeViewWork *work, int page, int pageMax);
static void BadgeView_SetPage(BadgeViewWork *work, int page);
static void BadgeView_SavePolish(BadgeViewWork *work);
static void BadgeView_LoadPolish(BadgeViewWork *work);
static void BadgeView_StartValue(BadgeViewWork *work, int index, s16 from, s16 to, s16 frames);
static int BadgeView_UpdateValue(BadgeViewWork *work, int index);
static BOOL BadgeView_IsValueMoving(BadgeViewWork *work, int index);
static void BadgeView_Update(BadgeViewWork *work);
static void BadgeView_StartMove(BadgeViewWork *work, int move);
static void BadgeView_UpdateMove(BadgeViewWork *work);
static BOOL BadgeView_IsMoving(BadgeViewWork *work);
static void BadgeView_SetActorVisible(BadgeViewWork *work, int actor, BOOL visible);
static void BadgeView_SetButtonActive(BadgeViewWork *work, int button, BOOL active);
static void BadgeView_SetTimer(BadgeViewWork *work, int index, int frames);
static int BadgeView_TickTimer(BadgeViewWork *work, int index);
static void BadgeView_UpdateLeader(BadgeViewWork *work);
static void BadgeView_UpdateBadge(BadgeViewWork *work);
static void BadgeView_PlayBadgeSE(BadgeViewWork *work, int badge);
static void BadgeView_LoadBadgePalette(BadgeViewWork *work, int badge);
static void BadgeView_LoadBadgePalettes(BadgeViewWork *work);
static void BadgeView_Stub(BadgeViewWork *work, int badge);
static void BadgeView_SelectLeader(BadgeViewWork *work, int show, int badge);
static void BadgeView_UpdateRotation(BadgeViewWork *work);
static void BadgeView_SetModelVisible(BadgeViewWork *work, int visible);
static void BadgeView_StartPaletteAnim(BadgeViewWork *work);
static void BadgeView_AnimatePalette(BadgeViewWork *work);
static void BadgeView_SetPaletteAnim(BadgeViewWork *work, int on);
static BOOL BadgeView_IsPaletteAnim(BadgeViewWork *work);
static void BadgeView_LoadLeaders(BadgeViewWork *work, u32 vramType);
static void BadgeView_FreeLeaders(BadgeViewWork *work);
static void BadgeView_SetActorX(BadgeViewWork *work, int actor, int x);
static void BadgeView_SetLeadersX(BadgeViewWork *work, int x);

// The file's tables are declared where they are, here and between the functions below, for the order of its
// .rodata: MWCC's sort of them by size depends on where each one is declared

static const u32 sBadgeViewBGs[] = { 1, 2, 3, 4, 5, 6, 7 };

// The models of the badges, sBadgeViewModel0 to sBadgeViewModel7
static const G3DSceneResourceSetup sBadgeViewModel0 = { ARCID_TRAINER_CARD_GRA, 56, 0, G3D_SCENE_RESOURCE_ARCSYS };

// Where the Gym Leaders' pictures come from and go to as the message window slides in and out, an unused value, and
// in how many frames
static const s16 sBadgeViewLeaderMoves[2 * 4] = {
    256, 192, 0, 16, // in
    192, 256, 0, 16, // out
};

static const BGSystemVRAMConfig sBadgeViewVRAMConfig = {
    GX_VRAM_BG_128_B, GX_VRAM_BGEXTPLTT_NONE,  GX_VRAM_SUB_BG_128_C,       GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E, GX_VRAM_OBJEXTPLTT_NONE, GX_VRAM_SUB_OBJ_128_D,      GX_VRAM_I,
    GX_VRAM_TEX_0_A,  GX_VRAM_TEXPLTT_01_FG,   GX_OBJVRAMMODE_CHAR_1D_32K, GX_OBJVRAMMODE_CHAR_1D_32K,
};

static const BadgeViewActorDef sBadgeViewActorDefs[BADGE_ACTOR_COUNT] = {
    { 4, 168, 11, 1, 0, 2, 0, 1 },    { 224, 168, 1, 4, 4, 4, 0, 1 },   { 192, 168, 0, 4, 4, 4, 0, 1 },
    { 160, 172, 7, 4, 4, 4, 0, 1 },   { 16, 128, 0, 1, 0, 2, 3, 1 },    { 48, 128, 1, 1, 0, 2, 3, 1 },
    { 80, 128, 2, 1, 0, 2, 3, 1 },    { 112, 128, 3, 1, 0, 2, 3, 1 },   { 144, 128, 4, 1, 0, 2, 3, 1 },
    { 176, 128, 5, 1, 0, 2, 3, 1 },   { 208, 128, 6, 1, 0, 2, 3, 1 },   { 240, 128, 7, 1, 0, 2, 3, 1 },
    { 16, 112, 9, 1, 0, 2, 2, 1 },    { 32, 136, 10, 1, 0, 2, 2, 1 },   { 24, 152, 8, 1, 0, 2, 2, 1 },
    { 48, 112, 9, 1, 0, 2, 2, 1 },    { 64, 136, 10, 1, 0, 2, 2, 1 },   { 56, 152, 8, 1, 0, 2, 2, 1 },
    { 80, 112, 9, 1, 0, 2, 2, 1 },    { 96, 136, 10, 1, 0, 2, 2, 1 },   { 88, 152, 8, 1, 0, 2, 2, 1 },
    { 112, 112, 9, 1, 0, 2, 2, 1 },   { 128, 136, 10, 1, 0, 2, 2, 1 },  { 120, 152, 8, 1, 0, 2, 2, 1 },
    { 144, 112, 9, 1, 0, 2, 2, 1 },   { 160, 136, 10, 1, 0, 2, 2, 1 },  { 152, 152, 8, 1, 0, 2, 2, 1 },
    { 176, 112, 9, 1, 0, 2, 2, 1 },   { 192, 136, 10, 1, 0, 2, 2, 1 },  { 184, 152, 8, 1, 0, 2, 2, 1 },
    { 208, 112, 9, 1, 0, 2, 2, 1 },   { 224, 136, 10, 1, 0, 2, 2, 1 },  { 216, 152, 8, 1, 0, 2, 2, 1 },
    { 240, 112, 9, 1, 0, 2, 2, 1 },   { 256, 136, 10, 1, 0, 2, 2, 1 },  { 248, 152, 8, 1, 0, 2, 2, 1 },
    { 192, 96, 0, 7, 6, 8, 1, 0 },    { 192, 96, 0, 10, 9, 11, 1, 0 },  { 192, 96, 0, 13, 12, 14, 1, 0 },
    { 192, 96, 0, 16, 15, 17, 1, 0 }, { 192, 96, 0, 19, 18, 20, 1, 0 }, { 192, 96, 0, 22, 21, 23, 1, 0 },
    { 192, 96, 0, 25, 24, 26, 1, 0 }, { 192, 96, 0, 28, 27, 29, 1, 0 },
};

static BOOL BadgeView_Init(GameProc *proc, u32 *state, void *param, void *data) {
    BadgeViewWork *work;

    GFL_OvlLoad(OVERLAY_ID(147));
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_TRAINER_CARD_SCREEN, 0x28000);
    work = GFL_ProcInitSubsystem(proc, sizeof(BadgeViewWork), HEAPID_TRAINER_CARD_SCREEN);
    MIi_CpuClearFast(0, work, sizeof(BadgeViewWork));
    BadgeView_InitWork(work, param);
    BadgeView_InitVRAM();
    BadgeView_InitBG(work);
    BadgeView_LoadBG(work);
    BadgeView_InitObj(work);
    BadgeView_AddActors(work);
    BadgeView_Init3D(work);
    BadgeView_InitScenes(work);
    BadgeView_InitBmp(work);
    BadgeView_InitPrint(work);
    BadgeView_SetPage(work, work->page);
    GFL_NetSetIconScreen(TRUE, HEAPID_TRAINER_CARD_SCREEN);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, HEAPID_TRAINER_CARD_SCREEN);
    return TRUE;
}

static BOOL BadgeView_Main(GameProc *proc, u32 *state, void *param, void *data) {
    BadgeViewWork *work = data;

    if (!BadgeView_RunSequence(work)) {
        return TRUE;
    }
    BadgeView_Draw3D(work);
    BadgeView_UpdatePrint(work);
    CellActorSystem_Draw();
    work->frame++;
    if (work->frame >= 0x100) {
        work->frame = 0;
    }
    return FALSE;
}

static BOOL BadgeView_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    BadgeViewWork *work = data;

    BadgeView_ExitPrint(work);
    BadgeView_ExitBmp(work);
    BadgeView_ExitScenes(work);
    BadgeView_Exit3D(work);
    BadgeView_ExitObj(work);
    BadgeView_FreePalette(work);
    BadgeView_ExitBG(work);
    BadgeView_FreeWork(work);
    BadgeView_SavePolish(work);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapStatusValidate(HEAPID_TRAINER_CARD_SCREEN);
    GFL_HeapDelete(HEAPID_TRAINER_CARD_SCREEN);
    GFL_OvlUnload(OVERLAY_ID(147));
    return TRUE;
}

static void BadgeView_VBlank(TCB *tcb, void *data) {
    BadgeViewWork *work = data;
    int y = -(work->frame / 2);

    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, y);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, y);
    if (work->flags & BADGE_FLAG_MOVING) {
        GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, work->scrollY);
        GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scrollY);
        if (work->flags & BADGE_FLAG_MOVE_END) {
            work->flags &= ~BADGE_FLAG_MOVING;
            work->flags &= ~BADGE_FLAG_MOVE_END;
        }
    }
    CellActorSystem_VBlank();
    GFL_BGSystemUpdate();
}

static void BadgeView_InitWork(BadgeViewWork *work, TrainerCardParam *param) {
    int i;

    work->param = param;
    work->result = 0;
    work->arc = GFL_ArcSystemCreateFileHandle(ARCID_TRAINER_CARD_GRA, HEAPID_TRAINER_CARD_SCREEN);
    work->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_TRAINER_CARD, HEAPID_TRAINER_CARD_SCREEN);
    for (i = 0; i < 7; i++) {
        work->strs[i] = GFL_MessageDataLoadStringBufferNew(work->messageData, i);
        GFL_StringBufGetStringPtr(work->strs[i]);
    }
    work->expandBuf = GFL_StringBufCreate(104, HEAPID_TRAINER_CARD_SCREEN);
    work->wordSet = GFL_WordSetSystemCreate(8, 64, HEAPID_TRAINER_CARD_SCREEN);
    work->buffer = GFL_HeapAllocate(HEAPID_TRAINER_CARD_SCREEN, 0x600, FALSE, "badge_view.c", 770);
    MI_CpuFill8(work->buffer, 0, 0x600);
    work->vblankTask = GFL_VBlankTCBAdd(BadgeView_VBlank, work, 0);
    work->badgeCount = BADGE_COUNT;
    work->snap = -1;
    BadgeView_InitPages(work);
    work->timeSig = getTimeSigSaveBlock(work->param->gameData);
    BadgeView_LoadPolish(work);
    work->mode = BADGE_MODE_NONE;
    work->moveSequence = BADGE_MOVE_NONE;
    work->flags = 0;
    work->selected = 0;
    work->kind = BADGE_MESSAGE_BADGE;
    work->scrollY = 0;
    work->unk1E2 = 0;
    work->messagePage = 0;
    work->paletteResource = NULL;
    work->paletteData = NULL;
    work->paletteAngle = 0;
    for (i = 0; i < 2; i++) {
        work->timers[i] = 0;
    }
    for (i = 0; i < 4; i++) {
        work->values[i].flags = 0;
    }
    work->angle = 0;
    work->spin = 0;
    work->snapAngle = 0;
    work->srt.translation.x = -FX32_ONE;
    work->srt.translation.y = 0;
    work->srt.translation.z = 0;
    work->srt.scale.x = FX32_ONE;
    work->srt.scale.y = FX32_ONE;
    work->srt.scale.z = FX32_ONE;
    MTX_Identity33_(&work->srt.rotation);
}

static void BadgeView_FreeWork(BadgeViewWork *work) {
    int i;

    for (i = 0; i < 7; i++) {
        GFL_StringBufFree(work->strs[i]);
    }
    GFL_StringBufFree(work->expandBuf);
    GFL_WordSetSystemFree(work->wordSet);
    GFL_MessageDataFree(work->messageData);
    GFL_TCBRemove(work->vblankTask);
    GFL_ArcToolFree(work->arc);
    GFL_HeapFree(work->buffer);
}

static void BadgeView_InitVRAM(void) {
    GFL_BGSystemInitVRAM(0);
    GFL_BGSystemSetVRAMBanks(&sBadgeViewVRAMConfig);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
}

static void BadgeView_InitBG(BadgeViewWork *work) {
    u32 i;

    GFL_BGSystemCreate(HEAPID_TRAINER_CARD_SCREEN);
    {
        BGSystemLCDConfig lcdConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, TRUE };

        GFL_BGSystemSetLCDConfig(&lcdConfig);
    }
    {
        BGSetup setups[] = {
            { 0, 0, 0x800, 0, 3, 0, 30, 0, 0x8000, 0, 0, 0, 0 }, { 0, 0, 0x800, 0, 1, 0, 29, 2, 0x4000, 0, 2, 0, 0 },
            { 0, 0, 0x800, 0, 1, 0, 28, 4, 0x4000, 0, 3, 0, 0 }, { 0, 0, 0x800, 0, 2, 0, 30, 0, 0x4000, 0, 1, 0, 0 },
            { 0, 0, 0x800, 0, 1, 0, 26, 4, 0x4000, 0, 0, 0, 0 }, { 0, 0, 0x800, 0, 1, 0, 27, 2, 0x4000, 0, 3, 0, 0 },
            { 0, 0, 0x800, 0, 2, 0, 28, 6, 0x4000, 0, 2, 0, 0 },
        };

        for (i = 0; i < NELEMS(sBadgeViewBGs); i++) {
            u32 bg = sBadgeViewBGs[i];

            GFL_BGSystemCreateBG(bg, &setups[i], BGMODE_TEXT);
            GFL_BGSystemClearScript(bg);
            GFL_BGSystemClearCharCore(bg, 0x20, 0, HEAPID_TRAINER_CARD_SCREEN);
            GFL_BGSystemSetBGEnabled(bg, TRUE);
        }
    }
    G2S_BlendNone();
    G2_BlendNone();
}

static void BadgeView_ExitBG(BadgeViewWork *work) {
    u32 i;

    for (i = 0; i < NELEMS(sBadgeViewBGs); i++) {
        GFL_BGSystemReleaseBG(sBadgeViewBGs[i]);
    }
    GFL_BGSystemFree();
    G2_BlendNone();
    G2S_BlendNone();
}

static void BadgeView_LoadBG(BadgeViewWork *work) {
    ArcTool *arc = work->arc;
    ArcTool *barArc;
    NNSG2dPaletteData *palette;
    void *file;
    u16 *colors;

    GFL_BGSystemLoadArcNCGRStatic(arc, 29, 3, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 40, 3, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    GFL_G2DIOLoadArcNCLRDefault(arc, 3, 0, 0, 0, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemLoadArcNCGRStatic(arc, 30, 2, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 41, 2, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemLoadArcNCGRStatic(arc, 28, 6, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 38, 6, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    GFL_G2DIOLoadArcNCLR(arc, 0, 4, 0x100, 0x100, 0x20, HEAPID_TRAINER_CARD_SCREEN);
    GFL_G2DIOLoadArcNCLRDefault(arc, 1, 4, 0, 0x100, HEAPID_TRAINER_CARD_SCREEN);
    barArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemLoadArcNCGRStatic(barArc, AppMenuCommon_GetBarBgCharFile(), 5, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    loadBGScreenToVramByFileNoReserveNegAlign(barArc, AppMenuCommon_GetBarScreenFile(), 5, 0, 0, FALSE,
                                              HEAPID_TRAINER_CARD_SCREEN);
    GFL_G2DIOLoadArcNCLR(barArc, AppMenuCommon_GetBarBgPaletteFile(), 4, 0, 0x180, 0x20, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemSetScriptPaletteNumber(5, 0, 21, 32, 3, 12);
    GFL_BGSystemLoadScript(5);
    GFL_ArcToolFree(barArc);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 0x1e0, 0x20, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 0x1e0, 0x20, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemLoadArcNCGRStatic(arc, 32, 7, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 42, 7, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    GFL_G2DIOLoadArcNCLRDefault(arc, 7, 4, 0x1a0, 0x40, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemSetScriptPaletteNumber(7, 0, 0, 32, 12, 13);
    GFL_BGSystemLoadScript(7);
    work->paletteResource = GFL_G2DIOReadNCLRArc(arc, 0, &work->paletteData, HEAPID_TRAINER_CARD_SCREEN);
    file = GFL_G2DIOReadNCLR(ARCID_TRAINER_CARD_GRA, 7, &palette, HEAPID_TRAINER_CARD_SCREEN);
    colors = palette->pRawData;
    MI_CpuCopy8(colors, work->palette[0], 0x20);
    MI_CpuCopy8(colors + 16, work->palette[1], 0x20);
    GFL_HeapFree(file);
}

static void BadgeView_FreePalette(BadgeViewWork *work) {
    GFL_HeapFree(work->paletteResource);
}

static void BadgeView_InitObj(BadgeViewWork *work) {
    ArcTool *barArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_TRAINER_CARD_SCREEN);

    CellActorSystem_Create(&gCellActorSystemSetupSplitScreens, &sBadgeViewVRAMConfig, HEAPID_TRAINER_CARD_SCREEN);
    work->unit = CellActorUnit_Create(BADGE_ACTOR_COUNT, 1, HEAPID_TRAINER_CARD_SCREEN);
    GFL_BGSystemSetBGEnabledA(0x10, TRUE);
    GFL_BGSystemSetBGEnabledB(0x10, TRUE);
    work->res[BADGE_RESOURCE_CHARS] =
        CellActorSystem_LoadChars(work->arc, 31, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_TRAINER_CARD_SCREEN);
    work->res[BADGE_RESOURCE_PALETTE] =
        CellActorSystem_LoadPltt(work->arc, 4, CELL_ACTOR_VRAM_SUB, 0, HEAPID_TRAINER_CARD_SCREEN);
    work->res[BADGE_RESOURCE_CELLS] = CellActorSystem_LoadCellAnims(work->arc, 52, 54, HEAPID_TRAINER_CARD_SCREEN);
    work->res[BADGE_RESOURCE_BAR_CHARS] = CellActorSystem_LoadChars(barArc, AppMenuCommon_GetTouchBarCharFile(), FALSE,
                                                                    CELL_ACTOR_VRAM_SUB, HEAPID_TRAINER_CARD_SCREEN);
    work->res[BADGE_RESOURCE_BAR_PALETTE] = CellActorSystem_LoadPlttRange(
        barArc, AppMenuCommon_GetTouchBarPaletteFile(), CELL_ACTOR_VRAM_SUB, 0x160, 0, 3, HEAPID_TRAINER_CARD_SCREEN);
    work->res[BADGE_RESOURCE_BAR_CELLS] = CellActorSystem_LoadCellAnims(
        barArc, AppMenuCommon_GetTouchBarCellFile(0), AppMenuCommon_GetTouchBarAnimFile(0), HEAPID_TRAINER_CARD_SCREEN);
    GFL_ArcToolFree(barArc);
    BadgeView_LoadLeaders(work, CELL_ACTOR_VRAM_MAIN);
}

static void BadgeView_AddActors(BadgeViewWork *work) {
    int i;
    CellActorSetup setup;

    for (i = 0; i < BADGE_ACTOR_COUNT; i++) {
        const BadgeViewActorDef *def = &sBadgeViewActorDefs[i];

        setup.x = def->x;
        setup.y = def->y;
        setup.sequence = def->sequence;
        setup.bgPriority = def->bgPriority;
        setup.priority = BADGE_ACTOR_COUNT - i;
        work->actors[i] =
            CellActor_Create(work->unit, work->res[def->charResource], work->res[def->paletteResource],
                             work->res[def->cellResource], &setup, def->surface, HEAPID_TRAINER_CARD_SCREEN);
        CellActor_SetAutoAnim(work->actors[i], TRUE);
    }
}

static void BadgeView_ExitObj(BadgeViewWork *work) {
    CellActorSystem_FreeChars(work->res[BADGE_RESOURCE_BAR_CHARS]);
    CellActorSystem_FreePltt(work->res[BADGE_RESOURCE_BAR_PALETTE]);
    CellActorSystem_FreeCellAnims(work->res[BADGE_RESOURCE_BAR_CELLS]);
    CellActorSystem_FreeChars(work->res[BADGE_RESOURCE_CHARS]);
    CellActorSystem_FreePltt(work->res[BADGE_RESOURCE_PALETTE]);
    CellActorSystem_FreeCellAnims(work->res[BADGE_RESOURCE_CELLS]);
    BadgeView_FreeLeaders(work);
    CellActorUnit_Delete(work->unit);
    CellActorSystem_Delete();
}

static const LightSetup sBadgeViewLights[] = {
    { 0, { { -0xfff, -0xfff, -0xfff }, GX_RGB(31, 31, 31) } },
    { 1, { { 0xfff, -0xfff, -0xfff }, GX_RGB(31, 31, 31) } },
    { 2, { { -0xfff, -0xfff, -0xfff }, GX_RGB(31, 31, 31) } },
    { 3, { { -0xfff, -0xfff, -0xfff }, GX_RGB(31, 31, 31) } },
};

static const G3DSceneResourceSetup sBadgeViewModel1 = { ARCID_TRAINER_CARD_GRA, 57, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const G3DSceneResourceSetup sBadgeViewModel2 = { ARCID_TRAINER_CARD_GRA, 58, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const LightSetupList sBadgeViewLightList = { sBadgeViewLights, NELEMS(sBadgeViewLights) };

static const G3DSceneResourceSetup sBadgeViewModel3 = { ARCID_TRAINER_CARD_GRA, 59, 0, G3D_SCENE_RESOURCE_ARCSYS };

static void BadgeView_Init3D(BadgeViewWork *work) {
    GFL_G3DSystemCreate(FALSE, 1, FALSE, 1, 0x1000, HEAPID_TRAINER_CARD_SCREEN, NULL);
    work->lights = GFL_G3DLightCreate(&sBadgeViewLightList, HEAPID_TRAINER_CARD_SCREEN);
    GFL_G3DLightFlush(work->lights);
    {
        G3DCameraProjection projection = {
            G3DCAM_PROJECTION_PERSPECTIVE,
            FX_SinIdx(DEG_TO_IDX(16)),
            FX_CosIdx(DEG_TO_IDX(16)),
            FX32_ONE * 4 / 3,
            0,
            FX32_ONE,
            1024 * FX32_ONE,
            0,
        };

        GFL_G3DSystemMtxSetProjection(&projection);
    }
    GFL_BGSystemSetBGEnabled(0, TRUE);
    G2_SetBG0Priority(1);
    G3X_AlphaBlend(TRUE);
}

static void BadgeView_Exit3D(BadgeViewWork *work) {
    GFL_G3DLightFree(work->lights);
    GFL_G3DSystemFree();
}

static const G3DSceneResourceSetup sBadgeViewModel4 = { ARCID_TRAINER_CARD_GRA, 60, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const G3DSceneResourceSetup sBadgeViewModel5 = { ARCID_TRAINER_CARD_GRA, 61, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const G3DSceneResourceSetup sBadgeViewModel6 = { ARCID_TRAINER_CARD_GRA, 62, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const G3DSceneResourceSetup sBadgeViewModel7 = { ARCID_TRAINER_CARD_GRA, 63, 0, G3D_SCENE_RESOURCE_ARCSYS };

static const G3DSceneActorSetup sBadgeViewModelActor = { 0, 0, 0, 0, NULL, 0 };

static const TouchRect sBadgeViewMessageRect[] = {
    { 32, 87, 40, 216 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const G3DSceneSetup sBadgeViewScenes[BADGE_COUNT] = {
    { &sBadgeViewModel0, 1, &sBadgeViewModelActor, 1 }, { &sBadgeViewModel1, 1, &sBadgeViewModelActor, 1 },
    { &sBadgeViewModel2, 1, &sBadgeViewModelActor, 1 }, { &sBadgeViewModel3, 1, &sBadgeViewModelActor, 1 },
    { &sBadgeViewModel4, 1, &sBadgeViewModelActor, 1 }, { &sBadgeViewModel5, 1, &sBadgeViewModelActor, 1 },
    { &sBadgeViewModel6, 1, &sBadgeViewModelActor, 1 }, { &sBadgeViewModel7, 1, &sBadgeViewModelActor, 1 },
};

// The message window. BadgeView_InitBmp's use of it compiles to its values
static const BadgeViewWindowDef sBadgeViewWindowDef = { 4, 1, 1, 30, 9, 15 };

const GameProcFunctions BADGE_VIEW_PROC_FUNCTIONS = {
    BadgeView_Init,
    BadgeView_Main,
    BadgeView_Exit,
};

// The first of each Gym Leader's three messages
static const u32 sBadgeViewLeaderMessages[BADGE_COUNT] = { 65, 68, 71, 74, 77, 80, 83, 86 };

static void BadgeView_InitScenes(BadgeViewWork *work) {
    int i;

    work->g3dManager = GFL_G3DManagerCreate(10, 10, HEAPID_TRAINER_CARD_SCREEN);
    for (i = 0; i < BADGE_COUNT; i++) {
        work->scenes[i] = GFL_G3DManagerNewScene(work->g3dManager, &sBadgeViewScenes[i]);
    }
    {
        VecFx32 position = { 0, 0, 110 * FX32_ONE };
        VecFx32 target = { 0, 0, 0 };
        VecFx32 up = { 0, FX32_ONE, 0 };

        work->camera = GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, FX_SinIdx(DEG_TO_IDX(20)),
                                           FX_CosIdx(DEG_TO_IDX(20)), FX32_ONE * 4 / 3, 0, FX32_ONE, 1024 * FX32_ONE, 0,
                                           &position, &up, &target, HEAPID_TRAINER_CARD_SCREEN);
    }
}

// Nothing reads the second word but BadgeView_Draw3D, which adds the first to it
static struct {
    int step;
    int count;
    int padding8[6];
} sBadgeViewCounter;

static BadgeViewSequenceFunction sBadgeViewSequenceFuncs[] = {
    BadgeView_SequenceFadeIn,       BadgeView_SequenceMain,    BadgeView_SequenceButton,
    BadgeView_SequenceFadeOutStart, BadgeView_SequenceFadeOut,
};

static const TouchRect sBadgeViewRects[] = {
    { 88, 168, 0, 32 },     { 88, 168, 32, 64 },    { 88, 168, 64, 96 },
    { 88, 168, 96, 128 },   { 88, 168, 128, 160 },  { 88, 168, 160, 192 },
    { 88, 168, 192, 224 },  { 88, 168, 224, 0 },    { 0, 80, 0, 32 },
    { 0, 80, 32, 64 },      { 0, 80, 64, 96 },      { 0, 80, 96, 128 },
    { 0, 80, 128, 160 },    { 0, 80, 160, 192 },    { 0, 80, 192, 224 },
    { 0, 80, 224, 0 },      { 168, 191, 4, 36 },    { 168, 191, 160, 191 },
    { 168, 191, 192, 223 }, { 168, 191, 224, 255 }, { TOUCH_RECT_END, 0, 0, 0 },
};

static const BadgeViewMove sBadgeViewMoves[] = {
    { 128, 0, BADGE_MOVE_IN_START, 16 },
    { -208, -80, BADGE_MOVE_IN_START, 16 },
    { 0, 128, BADGE_MOVE_OUT_START, 16 },
    { -80, -208, BADGE_MOVE_OUT_START, 16 },
};

// How long each of a Gym Leader's two messages shows
static const s16 sBadgeViewMessageFrames[] = { 300, 480 };

// The actor of each button
static const s16 sBadgeViewButtonActors[] = {
    BADGE_ACTOR_CARD,
    BADGE_ACTOR_RETURN,
    BADGE_ACTOR_EXIT,
    BADGE_ACTOR_SHORTCUT,
};

// The same for the badge's model
static const s16 sBadgeViewModelMoves[2 * 4] = {
    -0x400, -0x140, 0, 16, // in
    -0x140, -0x400, 0, 16, // out
};

// Touching outside this closes a Gym Leader's message
static const TouchRect sBadgeViewLeaderArea[] = {
    { 88, 168, 0, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const u16 sBadgeViewBadgeSEs[BADGE_COUNT] = {
    SEQ_SE_SW_CARD_14, SEQ_SE_SW_CARD_15, SEQ_SE_SW_CARD_16, SEQ_SE_SW_CARD_17,
    SEQ_SE_SW_CARD_18, SEQ_SE_SW_CARD_19, SEQ_SE_SW_CARD_20, SEQ_SE_SW_CARD_21,
};

// And outside this, a badge's
static const TouchRect sBadgeViewBadgeArea[] = {
    { 0, 80, 0, 255 },
    { TOUCH_RECT_END, 0, 0, 0 },
};

static const s16 sBadgeViewLeaderClasses[BADGE_COUNT] = {
    TRAINER_CLASS_LEADER_CHEREN, TRAINER_CLASS_LEADER_ROXIE, TRAINER_CLASS_LEADER_BURGH,   TRAINER_CLASS_LEADER_ELESA,
    TRAINER_CLASS_LEADER_CLAY,   TRAINER_CLASS_LEADER_SKYLA, TRAINER_CLASS_LEADER_DRAYDEN, TRAINER_CLASS_LEADER_MARLON,
};

static void BadgeView_ExitScenes(BadgeViewWork *work) {
    int i;

    GFL_G3DCameraFree(work->camera);
    for (i = 0; i < BADGE_COUNT; i++) {
        GFL_G3DManagerDeleteScene(work->g3dManager, work->scenes[i]);
    }
    GFL_G3DManagerFree(work->g3dManager);
}

// Draws the model of the badge chosen, while its message shows
static void BadgeView_Draw3D(BadgeViewWork *work) {
    G3DActor *actor;

    BadgeView_UpdateRotation(work);
    GFL_G3DCameraFlush(work->camera);
    GFL_G3DSystemReset();
    GFL_G3DSystemMtxViewFlush();
    actor = GFL_G3DManagerGetActor(work->g3dManager,
                                   GFL_G3DManagerGetSceneFirstActorIdx(work->g3dManager, work->scenes[work->selected]));
    if (work->flags & BADGE_FLAG_MODEL) {
        GFL_G3DSystemDrawObj(actor, &work->srt);
    }
    GFL_G3DSystemRequestSwapBuffers();
    sBadgeViewCounter.count += sBadgeViewCounter.step;
}

static void BadgeView_InitBmp(BadgeViewWork *work) {
    const BadgeViewWindowDef *def = &sBadgeViewWindowDef;

    BmpWindow_InitAllocator(HEAPID_TRAINER_CARD_SCREEN);
    work->win = BmpWindow_CreateDynamic(def->bg, def->x, def->y, def->width, def->height, def->palette, 1);
    GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
}

static void BadgeView_ExitBmp(BadgeViewWork *work) {
    BmpWindow_Free(work->win);
    BmpWindow_FreeAllocator();
}

static void BadgeView_SetMessageVisible(BadgeViewWork *work, int visible) {
    GFL_BGSystemSetBGEnabled(7, visible);
    GFL_BGSystemSetBGEnabled(4, visible);
}

static void BadgeView_FlushWindow(BadgeViewWork *work) {
    BmpWindow *win = work->win;

    BmpWindow_FlushChar(win);
    BmpWindow_FlushMap(win);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(win));
}

static void BadgeView_InitPrint(BadgeViewWork *work) {
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_TRAINER_CARD_SCREEN);
    work->queue = PrintQueue_CreateDefault(HEAPID_TRAINER_CARD_SCREEN);
    PrintWindow_Init(&work->printWindow, work->win);
}

static void BadgeView_ExitPrint(BadgeViewWork *work) {
    PrintQueue_Free(work->queue);
    GFL_FontFree(work->font);
}

static void BadgeView_UpdatePrint(BadgeViewWork *work) {
    PrintQueue_Main(work->queue);
    PrintWindow_Flush(&work->printWindow, work->queue);
}

static BOOL BadgeView_RunSequence(BadgeViewWork *work) {
    return sBadgeViewSequenceFuncs[work->seq](work);
}

static BOOL BadgeView_SequenceFadeIn(BadgeViewWork *work) {
    if (GFL_WipeIsFinished()) {
        work->seq = BADGE_SEQUENCE_MAIN;
    }
    return TRUE;
}

static BOOL BadgeView_SequenceMain(BadgeViewWork *work) {
    if (!PrintQueue_IsEmpty(work->queue)) {
        return TRUE;
    }
    BadgeView_Input(work);
    return TRUE;
}

// Waits for the animation of the button touched. The cases fall through to each other's actors
static BOOL BadgeView_SequenceButton(BadgeViewWork *work) {
    switch (work->result) {
    case BADGE_HIT_EXIT:
        if (!CellActor_IsAnimActive(work->actors[BADGE_ACTOR_EXIT])) {
            work->seq = BADGE_SEQUENCE_FADE_OUT_START;
        }
    case BADGE_HIT_RETURN:
        if (!CellActor_IsAnimActive(work->actors[BADGE_ACTOR_RETURN])) {
            work->seq = BADGE_SEQUENCE_FADE_OUT_START;
        }
    case BADGE_HIT_CARD:
        if (!CellActor_IsAnimActive(work->actors[BADGE_ACTOR_CARD])) {
            work->seq = BADGE_SEQUENCE_FADE_OUT_START;
        }
        break;
    }
    return TRUE;
}

static BOOL BadgeView_SequenceFadeOutStart(BadgeViewWork *work) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, HEAPID_TRAINER_CARD_SCREEN);
    work->seq = BADGE_SEQUENCE_FADE_OUT;
    return TRUE;
}

// Tells the trainer card's caller where to go: out to the field, back to the menu, or back to the card
static BOOL BadgeView_SequenceFadeOut(BadgeViewWork *work) {
    if (GFL_WipeIsFinished()) {
        if (work->result == BADGE_HIT_EXIT) {
            work->param->next = TRAINER_CARD_NEXT_END;
            work->param->result = 1;
            work->seq = BADGE_SEQUENCE_FADE_IN;
        } else if (work->result == BADGE_HIT_RETURN) {
            work->param->next = TRAINER_CARD_NEXT_END;
            work->param->result = 0;
            work->seq = BADGE_SEQUENCE_FADE_IN;
        } else if (work->result == BADGE_HIT_CARD) {
            work->param->next = TRAINER_CARD_NEXT_CARD;
            work->seq = BADGE_SEQUENCE_FADE_IN;
        }
        return FALSE;
    }
    return TRUE;
}

static void BadgeView_PrintLeaderLine(BadgeViewWork *work, int message, int line, int badge, StringBuf *stringBuffer) {
    GFL_MessageDataLoadStringBuffer(work->messageData, message + sBadgeViewLeaderMessages[badge], stringBuffer);
    PrintWindow_Print(&work->printWindow, work->queue, 0, line * 40, stringBuffer, work->font, BADGE_PRINT_COLOR);
}

// A badge's message, with the date it was obtained on, or a Gym Leader's: the name and one of two lines
static void BadgeView_DrawMessage(BadgeViewWork *work, int kind, int badge, int page) {
    StringBuf *stringBuffer = GFL_StringBufCreate(104, HEAPID_TRAINER_CARD_SCREEN);
    int i;

    GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
    switch (kind) {
    case BADGE_MESSAGE_BADGE: {
        TimeSigBadgeDate date = TimeSigSave_GetBadgeDate(work->timeSig, badge);

        WordSetNumber(work->wordSet, 0, date.year + 2000, 4, 0, TRUE);
        WordSetNumber(work->wordSet, 1, date.month, 2, 0, TRUE);
        WordSetNumber(work->wordSet, 2, date.day, 2, 0, TRUE);
        GFL_MessageDataLoadStringBuffer(work->messageData, badge * 3 + 89, stringBuffer);
        GFL_WordSetFormatStringBuffer(work->wordSet, work->expandBuf, stringBuffer);
        PrintWindow_Print(&work->printWindow, work->queue, 0, 0, work->expandBuf, work->font, BADGE_PRINT_COLOR);
        for (i = 1; i < 3; i++) {
            GFL_MessageDataLoadStringBuffer(work->messageData, badge * 3 + 89 + i, stringBuffer);
            PrintWindow_Print(&work->printWindow, work->queue, 0, i * 40, stringBuffer, work->font, BADGE_PRINT_COLOR);
        }
        break;
    }
    case BADGE_MESSAGE_LEADER:
        BadgeView_PrintLeaderLine(work, 0, 0, badge, stringBuffer);
        BadgeView_PrintLeaderLine(work, page + 1, 1, badge, stringBuffer);
        break;
    }
    GFL_StringBufFree(stringBuffer);
}

static int BadgeView_Input(BadgeViewWork *work) {
    u32 x = 0;
    u32 y = 0;
    BOOL key = FALSE;
    BOOL moving;
    int hit;

    hit = GFL_HIDGetTouchPressedRect(sBadgeViewRects);
    GFL_HIDGetTouchHeldRect(sBadgeViewRects);
    GFL_HIDGetTouchPressedRect(sBadgeViewMessageRect);
    GFL_HIDGetTouchHeldRect(sBadgeViewMessageRect);
    GFL_HIDGetTouchHeldPoint(&x, &y);
    BadgeView_Update(work);
    moving = FALSE;
    if (BadgeView_IsMoving(work) == TRUE) {
        moving = TRUE;
        hit = TOUCH_RECT_NONE;
    }
    if (!moving) {
        if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
            if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_RETURN)))) {
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_04);
                key = TRUE;
                hit = BADGE_HIT_RETURN;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
            if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_EXIT)))) {
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_05);
                hit = BADGE_HIT_EXIT;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_Y) {
            if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_SHORTCUT)))) {
                hit = BADGE_HIT_SHORTCUT;
            }
        } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
            if (!(work->flags & (1 << BADGE_FLAG_BUTTON_OFF_SHIFT))) {
                hit = BADGE_HIT_CARD;
            }
        }
    }
    BadgeView_HandleHit(work, hit, key);
    return hit;
}

static void BadgeView_HandleHit(BadgeViewWork *work, int hit, BOOL key) {
    BOOL slide;
    int leader;
    int badge;
    int move;

    if (hit == TOUCH_RECT_NONE) {
        return;
    }
    switch (hit) {
    case BADGE_HIT_BADGE:
    case BADGE_HIT_BADGE + 1:
    case BADGE_HIT_BADGE + 2:
    case BADGE_HIT_BADGE + 3:
    case BADGE_HIT_BADGE + 4:
    case BADGE_HIT_BADGE + 5:
    case BADGE_HIT_BADGE + 6:
    case BADGE_HIT_BADGE + 7:
        if (PrintQueue_IsEmpty(work->queue) && work->hasBadge[hit] && work->mode <= BADGE_MODE_BADGE) {
            slide = FALSE;
            if (work->mode != BADGE_MODE_BADGE) {
                slide = TRUE;
            }
            BadgeView_Stub(work, hit);
            if (slide == TRUE) {
                BadgeView_StartMove(work, BADGE_SLIDE_BADGE_IN);
            }
            BadgeView_SelectLeader(work, TRUE, hit);
            BadgeView_SetModelVisible(work, TRUE);
            BadgeView_SetMessageVisible(work, TRUE);
            work->selected = hit;
            work->kind = BADGE_MESSAGE_BADGE;
            if (!slide) {
                BadgeView_DrawMessage(work, BADGE_MESSAGE_BADGE, hit, 0);
                BadgeView_FlushWindow(work);
                BadgeView_PlayBadgeSE(work, work->selected);
            }
            work->mode = BADGE_MODE_BADGE;
        }
        break;
    case BADGE_HIT_LEADER:
    case BADGE_HIT_LEADER + 1:
    case BADGE_HIT_LEADER + 2:
    case BADGE_HIT_LEADER + 3:
    case BADGE_HIT_LEADER + 4:
    case BADGE_HIT_LEADER + 5:
    case BADGE_HIT_LEADER + 6:
    case BADGE_HIT_LEADER + 7:
        if (PrintQueue_IsEmpty(work->queue) && (work->mode == BADGE_MODE_NONE || work->mode == BADGE_MODE_LEADER)) {
            slide = FALSE;
            if (work->mode != BADGE_MODE_LEADER) {
                slide = TRUE;
            }
            leader = hit - BADGE_HIT_LEADER;
            badge = leader % BADGE_COUNT;
            if (work->hasBadge[badge]) {
                BadgeView_Stub(work, leader);
                BadgeView_SelectLeader(work, TRUE, leader);
                BadgeView_SetModelVisible(work, TRUE);
                if (!BadgeView_IsPaletteAnim(work)) {
                    BadgeView_StartPaletteAnim(work);
                    BadgeView_SetPaletteAnim(work, TRUE);
                }
            } else {
                BadgeView_SelectLeader(work, FALSE, 0);
                BadgeView_SetModelVisible(work, FALSE);
                BadgeView_StartPaletteAnim(work);
                BadgeView_SetPaletteAnim(work, FALSE);
            }
            if (slide == TRUE) {
                BadgeView_StartMove(work, BADGE_SLIDE_LEADER_IN);
            }
            BadgeView_SetMessageVisible(work, TRUE);
            work->selected = badge;
            work->kind = BADGE_MESSAGE_LEADER;
            if (!slide) {
                BadgeView_DrawMessage(work, BADGE_MESSAGE_LEADER, badge, 0);
                BadgeView_FlushWindow(work);
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_22);
            }
            work->messagePage = 0;
            BadgeView_SetTimer(work, 0, sBadgeViewMessageFrames[work->messagePage]);
            work->mode = BADGE_MODE_LEADER;
        }
        break;
    case BADGE_HIT_CARD:
        if (!(work->flags & (1 << BADGE_FLAG_BUTTON_OFF_SHIFT))) {
            work->seq = BADGE_SEQUENCE_BUTTON;
            work->result = hit;
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_01);
            CellActor_SetSequence(work->actors[BADGE_ACTOR_CARD], 12);
        }
        break;
    case BADGE_HIT_SHORTCUT:
        if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_SHORTCUT)))) {
            BadgeView_ToggleShortcut(work);
        }
        break;
    case BADGE_HIT_EXIT:
        if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_EXIT)))) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_05);
            work->seq = BADGE_SEQUENCE_BUTTON;
            work->result = hit;
            CellActor_SetSequence(work->actors[BADGE_ACTOR_EXIT], 8);
        }
        break;
    case BADGE_HIT_RETURN:
        if (work->mode == BADGE_MODE_NONE) {
            GFL_SoundSEPlay(SEQ_SE_SW_CARD_04);
            work->seq = BADGE_SEQUENCE_BUTTON;
            work->result = hit;
            CellActor_SetSequence(work->actors[BADGE_ACTOR_RETURN], 9);
            if (key) {
                GCTX_HIDSetUsingTouch(FALSE);
            } else {
                GCTX_HIDSetUsingTouch(TRUE);
            }
        } else if (!(work->flags & (1 << (BADGE_FLAG_BUTTON_OFF_SHIFT + BADGE_BUTTON_RETURN)))) {
            // With a message open, the button closes it
            CellActor_SetSequence(work->actors[BADGE_ACTOR_RETURN], 9);
            move = BADGE_SLIDE_BADGE_OUT;
            if (work->mode == BADGE_MODE_LEADER) {
                move = BADGE_SLIDE_LEADER_OUT;
            }
            BadgeView_StartMove(work, move);
            work->mode = BADGE_MODE_NONE;
        }
        break;
    }
}

static void BadgeView_ToggleShortcut(BadgeViewWork *work) {
    BOOL registered = GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_TRAINER_CARD_BADGES) ^ 1;

    CellActor_SetSequence(work->actors[BADGE_ACTOR_SHORTCUT], registered + 6);
    GameData_SetKeyItemRegistration(work->param->gameData, SHORTCUT_TRAINER_CARD_BADGES, registered);
    GFL_SoundSEPlay(SEQ_SE_SW_CARD_03);
}

static void BadgeView_InitPages(BadgeViewWork *work) {
    work->page = 0;
    work->pageMax = work->badgeCount / 10;
    if (work->badgeCount % 10) {
        work->pageMax++;
    }
}

static void BadgeView_SetSparklesVisible(BadgeViewWork *work, int badge, BOOL visible) {
    int i;

    for (i = 0; i < 3; i++) {
        CellActor_SetVisible(work->actors[BADGE_ACTOR_SPARKLE + badge * 3 + i], visible);
    }
}

static void BadgeView_InitBadges(BadgeViewWork *work, int page, int pageMax) {
    TrainerCardSave *trainerCard = getTrainerCardDataBlkAddress(work->param->gameData);
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        if (isBadgeObtained(trainerCard, i)) {
            CellActor_SetVisible(work->actors[BADGE_ACTOR_BADGE + i], TRUE);
            work->hasBadge[i] = TRUE;
        } else {
            CellActor_SetVisible(work->actors[BADGE_ACTOR_BADGE + i], FALSE);
            work->hasBadge[i] = FALSE;
        }
        BadgeView_SetSparklesVisible(work, i, FALSE);
    }
    CellActor_SetSequence(work->actors[BADGE_ACTOR_SHORTCUT],
                          GameData_IsShortcutRegistered(work->param->gameData, SHORTCUT_TRAINER_CARD_BADGES) + 6);
}

static void BadgeView_SetPage(BadgeViewWork *work, int page) {
    work->page = page;
    BadgeView_InitBadges(work, page, work->pageMax);
    BadgeView_FlushWindow(work);
    BadgeView_SetMessageVisible(work, FALSE);
    BadgeView_SelectLeader(work, FALSE, 0);
    BadgeView_SetModelVisible(work, FALSE);
    BadgeView_LoadBadgePalettes(work);
}

// Saves how polished the badges are, and when
static void BadgeView_SavePolish(BadgeViewWork *work) {
    RTCDate date;
    RTCTime time;
    s64 seconds;
    int i;

    RTC_GetCachedDateTime(&date, &time);
    seconds = RTC_ConvertDateTimeToSecond(&date, &time);
    saveSecondsTime(work->timeSig, seconds, seconds >> 32);
    for (i = 0; i < BADGE_COUNT; i++) {
        TimeSigSave_SetBadgePolish(work->timeSig, i, work->polish[i]);
    }
}

// Reads how polished the badges were, less 2 for each hour since
static void BadgeView_LoadPolish(BadgeViewWork *work) {
    RTCDate nowDate;
    RTCDate savedDate;
    RTCTime nowTime;
    RTCTime savedTime;
    s64 saved = loadSecondsTime(work->timeSig);
    s64 hours;
    s64 decay;
    int i;

    RTC_ConvertSecondToDateTime(&savedDate, &savedTime, saved);
    RTC_GetCachedDateTime(&nowDate, &nowTime);
    hours = (RTC_ConvertDateTimeToSecond(&nowDate, &nowTime) - saved) / 3600;
    if (hours < 0) {
        hours = 0;
    }
    decay = hours * 2;
    for (i = 0; i < BADGE_COUNT; i++) {
        work->polish[i] = TimeSigSave_GetBadgePolish(work->timeSig, i);
        work->polish[i] -= decay;
        if (work->polish[i] < 0) {
            work->polish[i] = 0;
        }
    }
    for (i = 0; i < BADGE_COUNT; i++) {
        work->lastPaletteIndex[i] = 0xff;
    }
}

static void BadgeView_StartValue(BadgeViewWork *work, int index, s16 from, s16 to, s16 frames) {
    if (frames != 0) {
        work->values[index].from = from;
        work->values[index].to = to;
        work->values[index].step = (to - from) * 100 / frames;
        work->values[index].value = from * 100;
        work->values[index].flags = BADGE_VALUE_FLAG_INITIALIZED;
    }
}

// Steps a value and returns it, which is its end once it gets there
static int BadgeView_UpdateValue(BadgeViewWork *work, int index) {
    s16 *flags = &work->values[index].flags;
    int result = 0;

    if (*flags & BADGE_VALUE_FLAG_INITIALIZED) {
        if (!(*flags & BADGE_VALUE_FLAG_FINISHED)) {
            s16 now;
            BOOL down;

            work->values[index].value += work->values[index].step;
            now = work->values[index].value / 100;
            down = FALSE;
            if (work->values[index].step < 0) {
                down = TRUE;
            }
            if (!down) {
                if (now >= work->values[index].to) {
                    *flags |= BADGE_VALUE_FLAG_FINISHED;
                }
            } else {
                if (now <= work->values[index].to) {
                    *flags |= BADGE_VALUE_FLAG_FINISHED;
                }
            }
            result = now;
        } else {
            result = work->values[index].to;
        }
    }
    return result;
}

static BOOL BadgeView_IsValueMoving(BadgeViewWork *work, int index) {
    BOOL moving = FALSE;

    if ((work->values[index].flags & BADGE_VALUE_FLAG_INITIALIZED) &&
        !(work->values[index].flags & BADGE_VALUE_FLAG_FINISHED)) {
        moving = TRUE;
    }
    return moving;
}

static void BadgeView_Update(BadgeViewWork *work) {
    BadgeView_UpdateLeader(work);
    BadgeView_UpdateBadge(work);
    BadgeView_UpdateMove(work);
    BadgeView_AnimatePalette(work);
}

// Starts the message window's slide in for a badge (0) or a Gym Leader (1), or out (2 and 3), with the model's and
// the Gym Leader's picture's
static void BadgeView_StartMove(BadgeViewWork *work, int move) {
    int from;
    s16 to;
    s16 frames;
    s16 half;

    from = sBadgeViewMoves[move].from;
    to = sBadgeViewMoves[move].to;
    frames = sBadgeViewMoves[move].frames;
    BadgeView_StartValue(work, BADGE_VALUE_WINDOW_Y, from, to, frames);
    work->scrollY = from;
    GFL_BGSystemMoveBG(7, BG_MOVE_SET_Y, from);
    GFL_BGSystemMoveBG(4, BG_MOVE_SET_Y, work->scrollY);
    work->moveSequence = sBadgeViewMoves[move].moveSequence;
    half = move / 2;
    from = sBadgeViewLeaderMoves[half * 4];
    to = sBadgeViewLeaderMoves[half * 4 + 1];
    frames = sBadgeViewLeaderMoves[half * 4 + 3];
    BadgeView_StartValue(work, BADGE_VALUE_LEADER_X, from, to, frames);
    BadgeView_SetLeadersX(work, from);
    half = move / 2;
    from = sBadgeViewModelMoves[half * 4];
    to = sBadgeViewModelMoves[half * 4 + 1];
    frames = sBadgeViewModelMoves[half * 4 + 3];
    BadgeView_StartValue(work, BADGE_VALUE_MODEL_X, from, to, frames);
    work->srt.translation.x = from << 8;
}

static void BadgeView_UpdateMove(BadgeViewWork *work) {
    BOOL noLeader;

    switch (work->moveSequence) {
    case BADGE_MOVE_NONE:
        break;
    case BADGE_MOVE_IN_START:
        work->moveSequence = BADGE_MOVE_IN;
        work->flags |= BADGE_FLAG_MOVING;
        BadgeView_SetButtonActive(work, BADGE_BUTTON_SHORTCUT, FALSE);
        BadgeView_StartPaletteAnim(work);
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_12);
        break;
    case BADGE_MOVE_IN:
        work->scrollY = BadgeView_UpdateValue(work, BADGE_VALUE_WINDOW_Y);
        if (!BadgeView_IsValueMoving(work, BADGE_VALUE_WINDOW_Y)) {
            work->moveSequence = BADGE_MOVE_IN_END;
        }
        BadgeView_SetLeadersX(work, BadgeView_UpdateValue(work, BADGE_VALUE_LEADER_X));
        work->srt.translation.x = BadgeView_UpdateValue(work, BADGE_VALUE_MODEL_X) << 8;
        break;
    case BADGE_MOVE_IN_END:
        BadgeView_DrawMessage(work, work->kind, work->selected, 0);
        BadgeView_FlushWindow(work);
        if (work->mode == BADGE_MODE_LEADER && !work->hasBadge[work->selected]) {
            noLeader = TRUE;
        } else {
            noLeader = FALSE;
        }
        if (!noLeader) {
            BadgeView_SetPaletteAnim(work, TRUE);
        }
        work->flags |= BADGE_FLAG_MOVE_END;
        work->moveSequence = BADGE_MOVE_DONE;
        break;
    case BADGE_MOVE_OUT_START:
        work->moveSequence = BADGE_MOVE_OUT;
        work->flags |= BADGE_FLAG_MOVING;
        GFL_SoundSEPlay(SEQ_SE_SW_CARD_13);
        break;
    case BADGE_MOVE_OUT:
        work->scrollY = BadgeView_UpdateValue(work, BADGE_VALUE_WINDOW_Y);
        if (!BadgeView_IsValueMoving(work, BADGE_VALUE_WINDOW_Y)) {
            work->moveSequence = BADGE_MOVE_OUT_END;
        }
        BadgeView_SetLeadersX(work, BadgeView_UpdateValue(work, BADGE_VALUE_LEADER_X));
        work->srt.translation.x = BadgeView_UpdateValue(work, BADGE_VALUE_MODEL_X) << 8;
        break;
    case BADGE_MOVE_OUT_END:
        GFL_BitmapFill(BmpWindow_GetBitmap(work->win), 0);
        BadgeView_FlushWindow(work);
        BadgeView_SetMessageVisible(work, FALSE);
        BadgeView_SelectLeader(work, FALSE, 0);
        BadgeView_SetModelVisible(work, FALSE);
        BadgeView_SetButtonActive(work, BADGE_BUTTON_SHORTCUT, TRUE);
        BadgeView_SetPaletteAnim(work, FALSE);
        work->flags |= BADGE_FLAG_MOVE_END;
        work->moveSequence = BADGE_MOVE_DONE;
        break;
    case BADGE_MOVE_DONE:
        break;
    }
}

static BOOL BadgeView_IsMoving(BadgeViewWork *work) {
    BOOL moving = FALSE;

    if (work->flags & BADGE_FLAG_MOVING) {
        moving = TRUE;
    }
    return moving;
}

static void BadgeView_SetActorVisible(BadgeViewWork *work, int actor, BOOL visible) {
    CellActor_SetVisible(work->actors[actor], visible);
}

// Shows or hides a button, and keeps whether it can be used
static void BadgeView_SetButtonActive(BadgeViewWork *work, int button, BOOL active) {
    BadgeView_SetActorVisible(work, sBadgeViewButtonActors[button], active);
    if (active == TRUE) {
        work->flags &= ~(1 << (button + BADGE_FLAG_BUTTON_OFF_SHIFT));
    } else {
        work->flags |= 1 << (button + BADGE_FLAG_BUTTON_OFF_SHIFT);
    }
}

static void BadgeView_SetTimer(BadgeViewWork *work, int index, int frames) {
    work->timers[index] = frames;
}

static int BadgeView_TickTimer(BadgeViewWork *work, int index) {
    work->timers[index]--;
    if (work->timers[index] <= 0) {
        work->timers[index] = 0;
    }
    return work->timers[index];
}

// While a Gym Leader's message shows: it changes between its two lines in time, and a touch outside the Gym Leaders
// goes on to the second line and then closes it. That of a Gym Leader whose badge the player lacks only closes
static void BadgeView_UpdateLeader(BadgeViewWork *work) {
    BOOL hasBadge = FALSE;
    BOOL changed = FALSE;

    if (work->mode != BADGE_MODE_LEADER) {
        return;
    }
    if (work->hasBadge[work->selected]) {
        hasBadge = TRUE;
    }
    if (hasBadge == FALSE) {
        if (GFL_HIDGetTouchPressedRect(sBadgeViewLeaderArea) == 0) {
            BadgeView_StartMove(work, BADGE_SLIDE_LEADER_OUT);
            work->mode = BADGE_MODE_NONE;
        }
    } else if (hasBadge == TRUE) {
        if (BadgeView_TickTimer(work, 0) <= 0) {
            changed = TRUE;
            work->messagePage = 1 - work->messagePage;
            BadgeView_SetTimer(work, 0, sBadgeViewMessageFrames[work->messagePage]);
            BadgeView_DrawMessage(work, work->kind, work->selected, work->messagePage);
            BadgeView_FlushWindow(work);
        }
        if (!changed && GFL_HIDGetTouchPressedRect(sBadgeViewLeaderArea) == 0) {
            if (work->messagePage == 0) {
                work->messagePage = 1;
                BadgeView_SetTimer(work, 0, sBadgeViewMessageFrames[work->messagePage]);
                BadgeView_DrawMessage(work, work->kind, work->selected, work->messagePage);
                BadgeView_FlushWindow(work);
                GFL_SoundSEPlay(SEQ_SE_SW_CARD_02);
            } else {
                BadgeView_StartMove(work, BADGE_SLIDE_LEADER_OUT);
                work->mode = BADGE_MODE_NONE;
            }
        }
    }
}

// A touch outside the badges closes a badge's message
static void BadgeView_UpdateBadge(BadgeViewWork *work) {
    if (work->mode == BADGE_MODE_BADGE && GFL_HIDGetTouchPressedRect(sBadgeViewBadgeArea) == 0) {
        BadgeView_StartMove(work, BADGE_SLIDE_BADGE_OUT);
        work->mode = BADGE_MODE_NONE;
    }
}

static void BadgeView_PlayBadgeSE(BadgeViewWork *work, int badge) {
    GFL_SoundSEPlay(sBadgeViewBadgeSEs[badge]);
}

static void BadgeView_LoadBadgePalette(BadgeViewWork *work, int badge) {
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, badge * 0x20,
                                       (u8 *)work->paletteData->pRawData + badge * 0x20, 0x20);
}

static void BadgeView_LoadBadgePalettes(BadgeViewWork *work) {
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        if (work->hasBadge[i] == TRUE) {
            BadgeView_LoadBadgePalette(work, i);
        }
    }
}

static void BadgeView_Stub(BadgeViewWork *work, int badge) {
}

// Hides the Gym Leaders' pictures but, with show, one
static void BadgeView_SelectLeader(BadgeViewWork *work, int show, int badge) {
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        BadgeView_SetActorVisible(work, BADGE_ACTOR_LEADER + i, FALSE);
    }
    if (show == TRUE) {
        BadgeView_SetActorVisible(work, BADGE_ACTOR_LEADER + badge, TRUE);
    }
}

static void BadgeView_UpdateRotation(BadgeViewWork *work) {
    work->angle = 0x4000;
    MTX_RotX33_(&work->srt.rotation, FX_SinIdx(work->angle), FX_CosIdx(work->angle));
}

static void BadgeView_SetModelVisible(BadgeViewWork *work, int visible) {
    if (visible == TRUE) {
        work->flags |= BADGE_FLAG_MODEL;
    } else {
        work->flags &= ~BADGE_FLAG_MODEL;
    }
}

static void BadgeView_StartPaletteAnim(BadgeViewWork *work) {
    work->paletteAngle = 0x8000;
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x1a0, work->palette[0], 0x20);
}

// Fades the message window's palette between its two versions
static void BadgeView_AnimatePalette(BadgeViewWork *work) {
    int i;
    s16 ratio;

    if (work->flags & BADGE_FLAG_PALETTE_ANIM) {
        work->paletteAngle += 0x400;
        if (work->paletteAngle >= 0x10000) {
            work->paletteAngle -= 0x10000;
        }
        ratio = (FX_SinCosTable_[(work->paletteAngle >> 4) * 2 + 1] + 0x1000) / 2;
        for (i = 0; i < 16; i++) {
            u16 from = work->palette[0][i];
            u16 to = work->palette[1][i];
            u8 fr, fg, fb, trainer, tg, tb;
            u8 r, g, b;

            fg = (from & 0x3e0) >> 5;
            fr = from & 0x1f;
            fb = (from & 0x7c00) >> 10;
            tb = (to & 0x7c00) >> 10;
            b = fb + ((tb - fb) * ratio >> 12);
            trainer = to & 0x1f;
            r = fr + ((trainer - fr) * ratio >> 12);
            tg = (to & 0x3e0) >> 5;
            g = fg + ((tg - fg) * ratio >> 12);
            work->paletteOut[i] = GX_RGB(r, g, b);
        }
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_BG_PLTT_SUB, 0x1a0, work->paletteOut, 0x20);
    }
}

static void BadgeView_SetPaletteAnim(BadgeViewWork *work, int on) {
    if (on == TRUE) {
        work->flags |= BADGE_FLAG_PALETTE_ANIM;
    } else {
        work->flags &= ~BADGE_FLAG_PALETTE_ANIM;
    }
}

static BOOL BadgeView_IsPaletteAnim(BadgeViewWork *work) {
    BOOL on = FALSE;

    if (work->flags & BADGE_FLAG_PALETTE_ANIM) {
        on = TRUE;
    }
    return on;
}

// The Gym Leaders' pictures, each with its own palette
static void BadgeView_LoadLeaders(BadgeViewWork *work, u32 vramType) {
    ArcTool *arc = MakeTrainerGraphicArcHandle(HEAPID_TRAINER_CARD_SCREEN);
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        int trainerClass = sBadgeViewLeaderClasses[i];

        work->leaderResource[i].palette =
            TrainerGraphic_LoadCellActorPalette(arc, trainerClass, vramType, i * 0x20, HEAPID_TRAINER_CARD_SCREEN);
        work->leaderResource[i].chars =
            TrainerGraphic_LoadCellActorChars(arc, trainerClass, vramType, HEAPID_TRAINER_CARD_SCREEN);
        work->leaderResource[i].cellAnims =
            TrainerGraphic_LoadCellActorCellAnims(trainerClass, 0, vramType, HEAPID_TRAINER_CARD_SCREEN);
    }
    GFL_ArcToolFree(arc);
}

static void BadgeView_FreeLeaders(BadgeViewWork *work) {
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        CellActorSystem_FreeChars(work->leaderResource[i].chars);
        CellActorSystem_FreePltt(work->leaderResource[i].palette);
        CellActorSystem_FreeCellAnims(work->leaderResource[i].cellAnims);
    }
}

static void BadgeView_SetActorX(BadgeViewWork *work, int actor, int x) {
    CellActorPosition pos;

    CellActor_GetSurfacePosition(work->actors[actor], &pos, CELL_ACTOR_SURFACE_MAIN);
    pos.x = x;
    CellActor_SetSurfacePosition(work->actors[actor], &pos, CELL_ACTOR_SURFACE_MAIN);
}

static void BadgeView_SetLeadersX(BadgeViewWork *work, int x) {
    int i;

    for (i = 0; i < BADGE_COUNT; i++) {
        BadgeView_SetActorX(work, BADGE_ACTOR_LEADER + i, x);
    }
}
