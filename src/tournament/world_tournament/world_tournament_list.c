#include "types.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_random.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/hw.h"
#include "nitro/mi.h"
#include "nnsys/gfd.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_nsbtx_to_cell_actor.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/world_tournament_list.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_list.h"
#include "tournament/world_tournament/world_tournament_list_graphic.h"

// The Pokémon World Tournament's list of Trainers: the upper screen's bracket of the eight entrants, which an
// announcer's messages go through on the lower screen. The ROM has no name for this file; "wbt_list.c" is a guess from
// its graphic file, "wbt_list_graphic.c"

#define ENTRANT_COUNT 8
#define COLUMN_SIZE 4
#define MATCH_COUNT 11
#define LINE_COUNT 6
#define POSITION_COUNT 0x5c
#define MESSAGE_LINE_COUNT 4
#define PALETTE_COUNT 8
// The first OBJ palette of the Trainers' sprites
#define TRAINER_PALETTE 6
#define TEXT_COLOR 0x3dc0

// What the screen shows, the mode of its WorldTournamentSetup
enum {
    MODE_OPENING,
    MODE_FIRST_ROUND,
    MODE_SECOND_ROUND,
};

enum {
    PROC_STEP_WAIT_WIPE_IN,
    PROC_STEP_WAIT_END,
    PROC_STEP_WIPE_OUT,
    PROC_STEP_WAIT_WIPE_OUT,
};

enum {
    STATE_START = 0,
    STATE_OPENING_MESSAGE = 10,
    STATE_SLIDE_IN = 100,
    STATE_MESSAGE = 200,
    STATE_SLIDE_OUT = 300,
    STATE_OPENING_SLIDE_OUT = 310,
    STATE_OPENING_END = 320,
    STATE_LOSE = 400,
    STATE_LINE = 500,
    STATE_LINE_WAIT = 510,
    STATE_NEXT_SLIDE_IN = 600,
    STATE_NEXT_MESSAGE = 700,
    STATE_END = 10000,
};

enum {
    WINDOW_TITLE,
    WINDOW_SUBTITLE,
    WINDOW_MESSAGE,
    WINDOW_COUNT,
};

// The cell actors: each entrant's panel and name plate, and the bracket's lines
enum {
    ACTOR_PANEL = 0,
    ACTOR_PLATE = ACTOR_PANEL + ENTRANT_COUNT,
    ACTOR_LINE = ACTOR_PLATE + ENTRANT_COUNT,
    ACTOR_COUNT = ACTOR_LINE + LINE_COUNT,
};

enum {
    OBJ_RESOURCE_PALETTE,
    OBJ_RESOURCE_CHARS,
    OBJ_RESOURCE_CELL,
    OBJ_RESOURCE_ANIM,
    OBJ_RESOURCE_COUNT,
};

enum {
    TIMER_0,
    TIMER_LINE,
    TIMER_LOSE,
    TIMER_3,
    TIMER_COUNT,
};

enum {
    MATCH_LOSER,
    MATCH_WINNER,
    MATCH_MASK,
    MATCH_LINE,
    MATCH_SIDE,
    MATCH_MESSAGE,
    MATCH_FIRST,
    MATCH_SECOND,
};

#define SLIDE_ACTIVE 0x1
#define SLIDE_DONE 0x2

#define MESSAGE_FLAG_LAST 0x1
#define MESSAGE_FLAG_RESULT 0x2
#define MESSAGE_FLAG_TITLE 0x4
#define MESSAGE_FLAG_ENTRANTS 0x8
#define MESSAGE_FLAG_END 0x10

#define ACTOR_FLAG_ANIMATE 0x1
#define ACTOR_FLAG_FLIP_Y 0x2
#define ACTOR_FLAG_FLIP_X 0x4

// A column of entrants sliding in or out, in hundredths of a pixel
typedef struct {
    s16 start;
    s16 end;
    s16 flags;
    s32 step;
    s32 x;
} WorldTournamentListSlide;

// A step of the list: the match it shows, or the Trainers it introduces
typedef struct {
    u8 loser;
    u8 winner;
    // The entrants that slide in, a bit each
    u8 mask;
    // The bracket's line that the winner goes on along, and which of its two ends the winner is at
    u8 line;
    u8 side;
    // The first of the five messages about the match
    u8 message;
    u8 first;
    u8 second;
} WorldTournamentListMatch;

typedef struct {
    u16 heapId;
    u32 bg;
    u32 objResource[OBJ_RESOURCE_COUNT - 1];
    CellActor *actors[ACTOR_COUNT];
    WorldTournamentListGraphic *graphic;
    Font *font;
    PrintQueue *queue;
    MessageData *messageData;
    MessageData *unk7C;
    u8 trainerActorCount;
    UIObjResource trainerResource;
    CellActor *trainerActors[ENTRANT_COUNT];
    WorldTournamentSetup *setup;
    BmpOamSystem *bmpOam;
    GFLBitmap *nameBitmaps[ENTRANT_COUNT];
    BmpOamActor *nameActors[ENTRANT_COUNT];
    PrintWindow windows[WINDOW_COUNT];
    PrintStream *stream;
    TCBExManager *tcbManager;
    StringBuf *stringBuffer;
    KeyCursor *keyCursor;
    AppPrintSystemCommon printCommon;
    s32 mode;
    s32 state;
    s32 step;
    s32 playerIndex;
    u32 mask;
    u32 messageFlags;
    u32 unk144;
    u32 unk148;
    // How many of the shuffled messages about a match have been shown
    s32 lineCount;
    s32 lineOrder[MESSAGE_LINE_COUNT];
    s32 timers[TIMER_COUNT];
    WorldTournamentListSlide slides[2];
    WorldTournamentListMatch matches[MATCH_COUNT];
    // The OBJ palettes of the Trainers' sprites, and their gray versions for the ones who lost
    u16 palettes[PALETTE_COUNT][16];
    u16 grayPalettes[PALETTE_COUNT][16];
    // The positions of everything on the screen, x and y, from the archive
    s16 *positions;
} WorldTournamentList;

typedef struct {
    u8 title;
    u8 last;
    u8 first;
    u8 second;
} WorldTournamentListMessages;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} WorldTournamentListWindowSetup;

typedef struct {
    s16 fileId;
    s16 index;
    u16 offset;
    u16 count;
} WorldTournamentListObjResourceSetup;

typedef struct {
    u8 unk0;
    u8 unk1;
    u8 palette;
    u8 position;
    u8 priority;
    u8 unk5;
} WorldTournamentListTrainerSetup;

typedef struct {
    u8 width;
    u8 height;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 paletteOffset;
    u8 position;
    u8 pad7;
} WorldTournamentListNameSetup;

// What sWorldTournamentListLines has for each end of a line
enum {
    LINE_POSITION,
    LINE_FLAGS,
    // Drawing itself, and drawn
    LINE_SEQUENCE,
    LINE_SEQUENCE_DRAWN,
    LINE_VALUE_COUNT,
};

typedef struct {
    u8 sequence;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unk4;
    u8 flags;
    u8 position;
    u8 pad7;
} WorldTournamentListActorSetup;

static BOOL WorldTournamentListProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentListProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WorldTournamentListProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WorldTournamentList_LoadBG(u32 *bg, HeapID heapId);
static void WorldTournamentList_CreateTrainerActors(WorldTournamentList *work,
                                                    const WorldTournamentListTrainerSetup *setups);
static void WorldTournamentList_FreeTrainerActors(WorldTournamentList *work);
static void WorldTournamentList_InitView(WorldTournamentList *work);
static void WorldTournamentList_Main(WorldTournamentList *work);
static void WorldTournamentList_FreeView(WorldTournamentList *work);
static void WorldTournamentList_FlushWindows(WorldTournamentList *work);
static void WorldTournamentList_MainSequence(WorldTournamentList *work);
static void WorldTournamentList_SequenceStep(WorldTournamentList *work);
static void WorldTournamentList_Sequence(WorldTournamentList *work);
static void WorldTournamentList_SetTimer(WorldTournamentList *work, s32 timer, s32 frames);
static s32 WorldTournamentList_TickTimer(WorldTournamentList *work, s32 timer);
static void WorldTournamentList_CreateWindows(WorldTournamentList *work);
static void WorldTournamentList_PrintTitle(WorldTournamentList *work, s32 window, s32 x, s32 y,
                                           StringBuf *stringBuffer);
static void WorldTournamentList_FreeWindows(WorldTournamentList *work);
static void WorldTournamentList_InitObjects(WorldTournamentList *work);
static void WorldTournamentList_LoadObjResources(WorldTournamentList *work, u32 vramType,
                                                 const WorldTournamentListObjResourceSetup *resourceSetups);
static void WorldTournamentList_CreateActors(WorldTournamentList *work, u32 vramType,
                                             const WorldTournamentListActorSetup *setups,
                                             const WorldTournamentListObjResourceSetup *resourceSetups);
static void WorldTournamentList_CreateNameActors(WorldTournamentList *work, u32 vramType,
                                                 const WorldTournamentListNameSetup *setups,
                                                 const WorldTournamentListObjResourceSetup *resourceSetups);
static void WorldTournamentList_FreeObjects(WorldTournamentList *work);
static void WorldTournamentList_SetActorAnim(WorldTournamentList *work, s32 actor, s32 sequence);
static void WorldTournamentList_SetActorVisible(WorldTournamentList *work, s32 actor, BOOL visible);
static BOOL WorldTournamentList_IsActorAnimating(WorldTournamentList *work, s32 actor);
static void WorldTournamentList_SavePalettes(WorldTournamentList *work, s32 count, s32 start, s32 sub);
static void WorldTournamentList_SetPaletteGray(WorldTournamentList *work, s32 palette, s32 start, BOOL restore);
static void WorldTournamentList_StartSlide(WorldTournamentList *work, s32 column, s16 start, s16 end, s16 frames);
static s16 WorldTournamentList_UpdateSlide(WorldTournamentList *work, s32 column);
static BOOL WorldTournamentList_IsSliding(WorldTournamentList *work, s32 column);
static void WorldTournamentList_SlideColumns(WorldTournamentList *work, BOOL out);
static void WorldTournamentList_PlaceEntrant(WorldTournamentList *work, s32 entrant, BOOL hidden);
static void WorldTournamentList_MoveColumns(WorldTournamentList *work);
static void WorldTournamentList_PrintMessage(WorldTournamentList *work, u32 messageId);
static BOOL WorldTournamentList_UpdateMessage(WorldTournamentList *work);
static u32 WorldTournamentList_GetMessage(WorldTournamentList *work);
static void WorldTournamentList_ClearMessage(WorldTournamentList *work);
static s32 WorldTournamentList_GetPosition(WorldTournamentList *work, u32 index);
static void WorldTournamentList_ShowLine(WorldTournamentList *work, int line, s32 drawn, s32 side);
static BOOL WorldTournamentList_IsLineAnimating(WorldTournamentList *work, s32 line);
static void WorldTournamentList_ShowLineJoint(WorldTournamentList *work);
static void WorldTournamentList_ResetBracket(WorldTournamentList *work);
static void WorldTournamentList_InitEntrants(WorldTournamentList *work);
static void WorldTournamentList_InitMatches(WorldTournamentList *work);
static s16 WorldTournamentList_GetMatchValue(WorldTournamentList *work, s32 field, s32 offset);
static BOOL WorldTournamentList_NextStep(WorldTournamentList *work);
static BOOL WorldTournamentList_IsLastStep(WorldTournamentList *work);
static void WorldTournamentList_ShuffleLines(WorldTournamentList *work);
static void WorldTournamentList_Stub(WorldTournamentList *work);

// The x of the two titles
static const s16 sWorldTournamentListTitleX[2] = { 112, 112 };

// The x of the two columns of entrants, hidden and shown
static const s16 sWorldTournamentListColumnX[2][2] = { { -72, 0 }, { 220, 148 } };

static const WorldTournamentListMessages sWorldTournamentListMessages[4] = {
    { WorldTournamentList_Text_The, WorldTournamentList_Text_StartsNow, WorldTournamentList_Text_The,
      WorldTournamentList_Text_ThesePokemonTrainersWho },
    { WorldTournamentList_Text_FirstRoundVs, WorldTournamentList_Text_LetsMoveNextBattle, 0, 0 },
    { WorldTournamentList_Text_SecondRoundVs, WorldTournamentList_Text_WhichTrainerWillWin, 0, 0 },
    { 0, 0, 0, 0 }
};

// clang-format off
static const WorldTournamentListWindowSetup sWorldTournamentListWindows[WINDOW_COUNT + 1] = {
    { 4, 2, 4, 28, 2, 2 },
    { 4, 2, 17, 28, 2, 2 },
    { 0, 1, 19, 30, 4, 9 },
    { 0xff, 0, 0, 0, 0, 0 }
};

// clang-format on

// clang-format off
static const WorldTournamentListObjResourceSetup sWorldTournamentListObjResource[OBJ_RESOURCE_COUNT] = {
    { 2, OBJ_RESOURCE_PALETTE, 0, 6 },
    { 5, OBJ_RESOURCE_CHARS, 0, 0 },
    { 6, OBJ_RESOURCE_CELL, 0, 0 },
    { 11, -1, 0, 0 }
};

// clang-format on

// clang-format off
static const WorldTournamentListTrainerSetup sWorldTournamentListTrainers[ENTRANT_COUNT + 1] = {
    { 0x07, 0x03, TRAINER_PALETTE + 0, 0, 64, 0 },
    { 0x0d, 0x03, TRAINER_PALETTE + 1, 1, 64, 0 },
    { 0x88, 0x03, TRAINER_PALETTE + 2, 2, 64, 0 },
    { 0x26, 0x02, TRAINER_PALETTE + 3, 3, 64, 0 },
    { 0x5e, 0x03, TRAINER_PALETTE + 4, 4, 64, 0 },
    { 0x25, 0x02, TRAINER_PALETTE + 5, 5, 64, 0 },
    { 0x24, 0x02, TRAINER_PALETTE + 6, 6, 64, 0 },
    { 0x5d, 0x03, TRAINER_PALETTE + 7, 7, 64, 0 },
    { 0xff, 0, 0, 0, 0, 0 }
};

// clang-format on

const GameProcFunctions WORLD_TOURNAMENT_LIST_PROC_FUNCTIONS = { WorldTournamentListProc_Init,
                                                                 WorldTournamentListProc_Main,
                                                                 WorldTournamentListProc_Exit };

// clang-format off
static const WorldTournamentListNameSetup sWorldTournamentListNames[ENTRANT_COUNT + 1] = {
    { 8, 2, 56, 1, TRUE, 0, 16, 0 },
    { 8, 2, 56, 1, TRUE, 0, 17, 0 },
    { 8, 2, 56, 1, TRUE, 0, 18, 0 },
    { 8, 2, 56, 1, TRUE, 0, 19, 0 },
    { 8, 2, 56, 1, TRUE, 0, 20, 0 },
    { 8, 2, 56, 1, TRUE, 0, 21, 0 },
    { 8, 2, 56, 1, TRUE, 0, 22, 0 },
    { 8, 2, 56, 1, TRUE, 0, 23, 0 },
    { 0xff, 0, 0, 0, 0, 0, 0, 0 }
};

// clang-format on

// The bracket's lines: the four of the first round and the two of the second, each from either of its two entrants
// clang-format off
static const u16 sWorldTournamentListLines[LINE_COUNT * 2 * LINE_VALUE_COUNT] = {
    32, ACTOR_FLAG_ANIMATE, 8, 9,
    33, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_X, 8, 9,
    34, ACTOR_FLAG_ANIMATE, 8, 9,
    35, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_X, 8, 9,
    36, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y, 8, 9,
    37, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y | ACTOR_FLAG_FLIP_X, 8, 9,
    38, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y, 8, 9,
    39, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y | ACTOR_FLAG_FLIP_X, 8, 9,
    40, ACTOR_FLAG_ANIMATE, 10, 11,
    41, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_X, 10, 11,
    42, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y, 10, 11,
    43, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y | ACTOR_FLAG_FLIP_X, 10, 11,
};

// clang-format on

static const WorldTournamentListActorSetup sWorldTournamentListActors[ACTOR_COUNT + 1] = {
    { 0, 48, 1, TRUE, 0, 0, 8, 0 },
    { 0, 48, 1, TRUE, 0, 0, 9, 0 },
    { 0, 48, 1, TRUE, 0, 0, 10, 0 },
    { 0, 48, 1, TRUE, 0, 0, 11, 0 },
    { 4, 48, 1, TRUE, 0, 0, 12, 0 },
    { 4, 48, 1, TRUE, 0, 0, 13, 0 },
    { 4, 48, 1, TRUE, 0, 0, 14, 0 },
    { 4, 48, 1, TRUE, 0, 0, 15, 0 },
    { 2, 64, 1, TRUE, 0, 0, 16, 0 },
    { 2, 64, 1, TRUE, 0, 0, 17, 0 },
    { 2, 64, 1, TRUE, 0, 0, 18, 0 },
    { 2, 64, 1, TRUE, 0, 0, 19, 0 },
    { 6, 64, 1, TRUE, 0, 0, 20, 0 },
    { 6, 64, 1, TRUE, 0, 0, 21, 0 },
    { 6, 64, 1, TRUE, 0, 0, 22, 0 },
    { 6, 64, 1, TRUE, 0, 0, 23, 0 },
    { 8, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE, 32, 0 },
    { 8, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_X, 35, 0 },
    { 8, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y, 36, 0 },
    { 8, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y | ACTOR_FLAG_FLIP_X, 39, 0 },
    { 10, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_X, 41, 0 },
    { 10, 80, 1, FALSE, 3, ACTOR_FLAG_ANIMATE | ACTOR_FLAG_FLIP_Y | ACTOR_FLAG_FLIP_X, 43, 0 },
    { 0xff, 0, 0, 0, 0, 0, 0, 0 }
};

static BOOL WorldTournamentListProc_Init(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentList *list;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_LIST, 0x30000);
    list = GFL_ProcInitSubsystem(proc, sizeof(WorldTournamentList), HEAPID_WORLD_TOURNAMENT_LIST);
    MI_CpuFill8(list, 0, sizeof(WorldTournamentList));
    list->heapId = HEAPID_WORLD_TOURNAMENT_LIST;
    list->setup = param;
    list->graphic = WorldTournamentListGraphic_Create(1, list->heapId);
    list->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, list->heapId);
    list->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WORLD_TOURNAMENT_LIST, list->heapId);
    list->unk7C = NULL;
    list->queue = PrintQueue_CreateDefault(list->heapId);
    list->tcbManager = GFL_TCBExManagerCreate(list->heapId, list->heapId, 32, 32);
    list->stream = NULL;
    list->stringBuffer = NULL;
    WorldTournamentList_LoadBG(&list->bg, list->heapId);
    WorldTournamentList_InitView(list);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, list->heapId);
    return TRUE;
}

static BOOL WorldTournamentListProc_Exit(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentList *list = work;
    HeapID heapId;

    WorldTournamentList_FreeView(list);
    WorldTournamentList_FreeTrainerActors(list);
    if (list->messageData != NULL) {
        GFL_MessageDataFree(list->messageData);
    }
    if (list->unk7C != NULL) {
        GFL_MessageDataFree(list->unk7C);
    }
    PrintQueue_Free(list->queue);
    GFL_FontFree(list->font);
    GFL_TCBExManagerFree(list->tcbManager);
    WorldTournamentListGraphic_Free(list->graphic);
    heapId = list->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

static BOOL WorldTournamentListProc_Main(GameProc *proc, u32 *state, void *param, void *work) {
    WorldTournamentList *list = work;

    switch (*state) {
    case PROC_STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case PROC_STEP_WAIT_END:
        if (list->state == STATE_END && PrintQueue_IsEmpty(list->queue) == TRUE) {
            (*state)++;
        }
        break;
    case PROC_STEP_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, list->heapId);
        (*state)++;
        break;
    case PROC_STEP_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    WorldTournamentList_Main(list);
    GFL_TCBExManagerUpdate(list->tcbManager);
    WorldTournamentList_FlushWindows(list);
    WorldTournamentListGraphic_Update(list->graphic);
    WorldTournamentListGraphic_Begin3D(list->graphic);
    WorldTournamentListGraphic_End3D(list->graphic);
    return FALSE;
}

static void WorldTournamentList_LoadBG(u32 *bg, HeapID heapId) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WBT_SUBSCREEN, heapId);

    GFL_G2DIOLoadArcNCLRDefault(arc, 1, PALTYPE_MAIN_BG, 0, 0xa0, heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, PALTYPE_SUB_BG, 0, 0x60, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 7, 6, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 8, 5, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 4, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 9, 3, 0, 0, FALSE, heapId);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 10, 2, 0, 0, FALSE, heapId);
    GFL_ArcToolFree(arc);
}

// The entrants' overworld sprites, each with the app menu's resources and its own palette
static void WorldTournamentList_CreateTrainerActors(WorldTournamentList *work,
                                                    const WorldTournamentListTrainerSetup *setups) {
    CellActorUnit *unit = WorldTournamentListGraphic_GetCellActorUnit(work->graphic);
    u32 i;

    for (i = 0; i < ENTRANT_COUNT; i++) {
        UIObjResourceSetup resourceSetup;
        u32 position;
        s32 x;
        s32 y;

        if (setups->unk0 == 0xff) {
            break;
        }
        resourceSetup.vramType = CELL_ACTOR_VRAM_MAIN;
        resourceSetup.flags = 0;
        resourceSetup.arcId = getUINarcIdx();
        resourceSetup.paletteFile = AppMenuCommon_GetMModelIconPaletteFile();
        resourceSetup.charFile = AppMenuCommon_GetMModelIconCharFile();
        resourceSetup.cellFile = AppMenuCommon_GetMModelIconCellFile(2);
        resourceSetup.animFile = AppMenuCommon_GetMModelIconAnimFile(2);
        resourceSetup.paletteOffset = setups->palette;
        resourceSetup.paletteStart = 0;
        resourceSetup.paletteCount = 1;
        UIObjResource_Load(&work->trainerResource, &resourceSetup, unit, work->heapId);
        position = setups->position * 2;
        x = WorldTournamentList_GetPosition(work, position);
        y = WorldTournamentList_GetPosition(work, position + 1);
        work->trainerActors[i] = UIObjResource_CreateActor(&work->trainerResource, unit, x, y, 0, work->heapId);
        NsbtxToCellActorWork_LoadTexture(work->trainerActors[i], ARCID_MMODEL_GRA,
                                         work->setup->entrants[i].resourceIndex, work->setup->entrants[i].face, 4, 4, 0,
                                         resourceSetup.vramType, work->heapId);
        work->trainerActorCount++;
        CellActor_SetPriority(work->trainerActors[i], setups->priority);
        setups++;
    }
}

static void WorldTournamentList_FreeTrainerActors(WorldTournamentList *work) {
    u32 i;

    for (i = 0; i < work->trainerActorCount; i++) {
        CellActor_Delete(work->trainerActors[i]);
    }
    UIObjResource_Free(&work->trainerResource);
}

static void WorldTournamentList_InitView(WorldTournamentList *work) {
    s32 i;
    ArcTool *arc;

    WorldTournamentList_Stub(work);
    work->stringBuffer = GFL_StringBufCreate(200, work->heapId);
    work->mode = work->setup->mode;
    work->state = STATE_START;
    work->step = 0;
    work->playerIndex = 0;
    work->mask = 0;
    work->messageFlags = 0;
    work->unk144 = 0;
    work->unk148 = 0;
    work->lineCount = 0;
    for (i = 0; i < MESSAGE_LINE_COUNT; i++) {
        work->lineOrder[i] = -1;
    }
    for (i = 0; i < TIMER_COUNT; i++) {
        work->timers[i] = 0;
    }
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_WBT_SUBSCREEN, 12, work->heapId);
    WorldTournamentList_CreateWindows(work);
    WorldTournamentList_PrintTitle(work, WINDOW_TITLE, sWorldTournamentListTitleX[WINDOW_TITLE], 0,
                                   work->setup->tournamentName);
    WorldTournamentList_PrintTitle(work, WINDOW_SUBTITLE, sWorldTournamentListTitleX[WINDOW_SUBTITLE], 0,
                                   work->setup->styleName);
    WorldTournamentList_InitObjects(work);
    for (i = 0; i < ENTRANT_COUNT; i++) {
        GFL_BitmapFill(work->nameBitmaps[i], 0);
        GFL_StringBufClear(work->stringBuffer);
        GFL_StringBufUncompress(work->stringBuffer, work->setup->entrants[i].name);
        GFL_TextRendererDrawToBitmapEx(work->nameBitmaps[i], 0, 0, work->stringBuffer, work->font, TEXT_COLOR);
        BmpOam_ActorBmpTrans(work->nameActors[i]);
    }
    WorldTournamentList_InitEntrants(work);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, PALTYPE_MAIN_BG, 9 * 0x20, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
    LoadSystemMessageBox(0, 1, 8, 0, work->heapId);
    BmpWindow_DrawFrame(work->windows[WINDOW_MESSAGE].window, FALSE, 1, 8);
    BmpWindow_FlushMap(work->windows[WINDOW_MESSAGE].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[WINDOW_MESSAGE].window));
    WorldTournamentList_ClearMessage(work);
    AppPrintSystemCommon_Init(&work->printCommon, APP_PRINT_SYSTEM_COMMON_KEYS);
    work->keyCursor = KeyCursor_Create(15, TRUE, FALSE, work->heapId);
}

static void WorldTournamentList_Main(WorldTournamentList *work) {
    WorldTournamentList_MainSequence(work);
}

static void WorldTournamentList_FreeView(WorldTournamentList *work) {
    GFL_HeapFree(work->positions);
    WorldTournamentList_FreeWindows(work);
    WorldTournamentList_FreeObjects(work);
}

static void WorldTournamentList_FlushWindows(WorldTournamentList *work) {
    s32 i;

    PrintQueue_Main(work->queue);
    for (i = 0; i < WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->queue);
    }
}

static void WorldTournamentList_MainSequence(WorldTournamentList *work) {
    WorldTournamentList_Sequence(work);
}

static void WorldTournamentList_SequenceStep(WorldTournamentList *work) {
    s32 loser;
    s32 winner;
    s32 line;
    s32 side;

    switch (work->state) {
    case STATE_START:
        work->state = STATE_SLIDE_IN;
        WorldTournamentList_SlideColumns(work, FALSE);
        WorldTournamentList_ResetBracket(work);
        if (work->mode == MODE_OPENING) {
            work->state = STATE_OPENING_MESSAGE;
            WorldTournamentList_PrintMessage(work, WorldTournamentList_GetMessage(work));
        } else {
            GFL_SoundSEPlay(SEQ_SE_SW_WBT_06);
        }
        break;
    case STATE_OPENING_MESSAGE:
        if (!WorldTournamentList_UpdateMessage(work)) {
            WorldTournamentList_NextStep(work);
            work->mask = WorldTournamentList_GetMatchValue(work, MATCH_MASK, 0);
            work->state = STATE_SLIDE_IN;
            WorldTournamentList_SlideColumns(work, FALSE);
            WorldTournamentList_ClearMessage(work);
            GFL_SoundSEPlay(SEQ_SE_SW_WBT_06);
        }
        break;
    case STATE_SLIDE_IN:
        WorldTournamentList_MoveColumns(work);
        if (!WorldTournamentList_IsSliding(work, 0)) {
            work->state = STATE_MESSAGE;
            WorldTournamentList_PrintMessage(work, WorldTournamentList_GetMessage(work));
        }
        break;
    case STATE_MESSAGE:
        if (WorldTournamentList_UpdateMessage(work)) {
            break;
        }
        if (work->mode == MODE_OPENING) {
            WorldTournamentList_NextStep(work);
            work->mask = WorldTournamentList_GetMatchValue(work, MATCH_MASK, 0);
            work->state = STATE_OPENING_SLIDE_OUT;
            WorldTournamentList_SlideColumns(work, TRUE);
            WorldTournamentList_ClearMessage(work);
            GFL_SoundSEPlay(SEQ_SE_SW_WBT_09);
        } else {
            work->state = STATE_SLIDE_OUT;
            WorldTournamentList_SlideColumns(work, TRUE);
            WorldTournamentList_ClearMessage(work);
            GFL_SoundSEPlay(SEQ_SE_SW_WBT_09);
        }
        break;
    case STATE_SLIDE_OUT:
        WorldTournamentList_MoveColumns(work);
        if (!WorldTournamentList_IsSliding(work, 0)) {
            WorldTournamentList_NextStep(work);
            work->mask = WorldTournamentList_GetMatchValue(work, MATCH_MASK, 0);
            loser = WorldTournamentList_GetMatchValue(work, MATCH_LOSER, -1);
            WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + loser, loser >= COLUMN_SIZE ? 13 : 12);
            work->state = STATE_LOSE;
            WorldTournamentList_SetTimer(work, TIMER_LOSE, 10);
        }
        break;
    case STATE_OPENING_SLIDE_OUT:
        WorldTournamentList_MoveColumns(work);
        if (!WorldTournamentList_IsSliding(work, 0)) {
            work->state = STATE_OPENING_END;
            WorldTournamentList_PrintMessage(work, WorldTournamentList_GetMessage(work));
        }
        break;
    case STATE_OPENING_END:
        if (!WorldTournamentList_UpdateMessage(work)) {
            work->state = STATE_END;
        }
        break;
    case STATE_LOSE:
        if (WorldTournamentList_IsActorAnimating(work, ACTOR_PANEL +
                                                           WorldTournamentList_GetMatchValue(work, MATCH_LOSER, -1))) {
            break;
        }
        WorldTournamentList_SetPaletteGray(work, WorldTournamentList_GetMatchValue(work, MATCH_LOSER, -1),
                                           TRAINER_PALETTE, FALSE);
        loser = WorldTournamentList_GetMatchValue(work, MATCH_LOSER, -1);
        WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + loser, loser >= COLUMN_SIZE ? 5 : 1);
        work->state = STATE_LINE;
        WorldTournamentList_SetTimer(work, TIMER_LINE, 60);
        WorldTournamentList_ShowLine(work, WorldTournamentList_GetMatchValue(work, MATCH_LINE, -1), 0,
                                     WorldTournamentList_GetMatchValue(work, MATCH_SIDE, -1));
        WorldTournamentList_ShowLineJoint(work);
        winner = WorldTournamentList_GetMatchValue(work, MATCH_WINNER, -1);
        WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + winner, winner >= COLUMN_SIZE ? 16 : 15);
        GFL_SoundSEPlay(SEQ_SE_SW_WBT_05);
        break;
    case STATE_LINE:
        WorldTournamentList_TickTimer(work, TIMER_LINE);
        line = WorldTournamentList_GetMatchValue(work, MATCH_LINE, -1);
        side = WorldTournamentList_GetMatchValue(work, MATCH_SIDE, -1);
        if (WorldTournamentList_IsLineAnimating(work, line)) {
            break;
        }
        work->state = STATE_LINE_WAIT;
        WorldTournamentList_ShowLine(work, line, 1, side);
        winner = WorldTournamentList_GetMatchValue(work, MATCH_WINNER, -1);
        WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + winner, winner >= COLUMN_SIZE ? 4 : 0);
        GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(SEQ_SE_SW_WBT_05));
        break;
    case STATE_LINE_WAIT:
        if (WorldTournamentList_TickTimer(work, TIMER_LINE) > 0) {
            break;
        }
        work->state = STATE_NEXT_SLIDE_IN;
        WorldTournamentList_SlideColumns(work, FALSE);
        GFL_SoundSEPlay(SEQ_SE_SW_WBT_06);
        break;
    case STATE_NEXT_SLIDE_IN:
        WorldTournamentList_MoveColumns(work);
        if (!WorldTournamentList_IsSliding(work, 0)) {
            work->state = STATE_NEXT_MESSAGE;
            WorldTournamentList_PrintMessage(work, WorldTournamentList_GetMessage(work));
        }
        break;
    case STATE_NEXT_MESSAGE:
        if (WorldTournamentList_UpdateMessage(work)) {
            break;
        }
        work->state = STATE_SLIDE_OUT;
        if (WorldTournamentList_IsLastStep(work) == TRUE) {
            work->state = STATE_END;
        } else {
            WorldTournamentList_SlideColumns(work, TRUE);
            WorldTournamentList_ClearMessage(work);
            GFL_SoundSEPlay(SEQ_SE_SW_WBT_09);
        }
        break;
    case STATE_END:
        break;
    }
}

static void WorldTournamentList_Sequence(WorldTournamentList *work) {
    WorldTournamentList_SequenceStep(work);
}

static void WorldTournamentList_SetTimer(WorldTournamentList *work, s32 timer, s32 frames) {
    work->timers[timer] = frames;
}

static s32 WorldTournamentList_TickTimer(WorldTournamentList *work, s32 timer) {
    work->timers[timer]--;
    if (work->timers[timer] <= 0) {
        work->timers[timer] = 0;
    }
    return work->timers[timer];
}

static void WorldTournamentList_CreateWindows(WorldTournamentList *work) {
    s32 i;
    const WorldTournamentListWindowSetup *setup = sWorldTournamentListWindows;

    for (i = 0; i < WINDOW_COUNT; i++) {
        if (setup->bg == 0xff) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(setup->bg, setup->x, setup->y, setup->width, setup->height, setup->palette, TRUE);
        setup++;
    }
}

static void WorldTournamentList_PrintTitle(WorldTournamentList *work, s32 window, s32 x, s32 y,
                                           StringBuf *stringBuffer) {
    PrintStringAligned(&work->windows[window], work->queue, x, y, stringBuffer, work->font, TEXT_COLOR,
                       PRINT_ALIGN_CENTER);
    BmpWindow_FlushMap(work->windows[window].window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[window].window));
}

static void WorldTournamentList_FreeWindows(WorldTournamentList *work) {
    s32 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
    if (work->stringBuffer != NULL) {
        GFL_StringBufFree(work->stringBuffer);
    }
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    KeyCursor_Free(work->keyCursor);
}

static void WorldTournamentList_InitObjects(WorldTournamentList *work) {
    CellActorUnit *unit = WorldTournamentListGraphic_GetCellActorUnit(work->graphic);

    WorldTournamentList_LoadObjResources(work, CELL_ACTOR_VRAM_MAIN, sWorldTournamentListObjResource);
    WorldTournamentList_CreateActors(work, CELL_ACTOR_VRAM_MAIN, sWorldTournamentListActors,
                                     sWorldTournamentListObjResource);
    work->bmpOam = BmpOam_Init(work->heapId, unit);
    WorldTournamentList_CreateNameActors(work, CELL_ACTOR_VRAM_MAIN, sWorldTournamentListNames,
                                         sWorldTournamentListObjResource);
    WorldTournamentList_CreateTrainerActors(work, sWorldTournamentListTrainers);
    WorldTournamentList_SavePalettes(work, PALETTE_COUNT, TRAINER_PALETTE, CELL_ACTOR_VRAM_MAIN);
    GFL_NetSetIconScreen(FALSE, work->heapId);
}

static void WorldTournamentList_LoadObjResources(WorldTournamentList *work, u32 vramType,
                                                 const WorldTournamentListObjResourceSetup *resourceSetups) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WBT_SUBSCREEN, work->heapId);

    WorldTournamentListGraphic_GetCellActorUnit(work->graphic);
    work->objResource[resourceSetups[OBJ_RESOURCE_PALETTE].index] = CellActorSystem_LoadPlttRange(
        arc, resourceSetups[OBJ_RESOURCE_PALETTE].fileId, vramType, resourceSetups[OBJ_RESOURCE_PALETTE].offset, 0,
        resourceSetups[OBJ_RESOURCE_PALETTE].count, work->heapId);
    work->objResource[resourceSetups[OBJ_RESOURCE_CHARS].index] =
        CellActorSystem_LoadChars(arc, resourceSetups[OBJ_RESOURCE_CHARS].fileId, FALSE, vramType, work->heapId);
    work->objResource[resourceSetups[OBJ_RESOURCE_CELL].index] = CellActorSystem_LoadCellAnims(
        arc, resourceSetups[OBJ_RESOURCE_CELL].fileId, resourceSetups[OBJ_RESOURCE_ANIM].fileId, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WorldTournamentList_CreateActors(WorldTournamentList *work, u32 vramType,
                                             const WorldTournamentListActorSetup *setups,
                                             const WorldTournamentListObjResourceSetup *resourceSetups) {
    s32 i;
    CellActorUnit *unit = WorldTournamentListGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    for (i = 0; i < ACTOR_COUNT; i++) {
        u32 position;
        s32 x;
        s32 y;
        BOOL visible;
        BOOL animate;

        if (setups->sequence == 0xff) {
            break;
        }
        position = setups->position * 2;
        x = WorldTournamentList_GetPosition(work, position);
        y = WorldTournamentList_GetPosition(work, position + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = setups->sequence;
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        work->actors[i] = CellActor_Create(unit, work->objResource[resourceSetups[OBJ_RESOURCE_CHARS].index],
                                           work->objResource[resourceSetups[OBJ_RESOURCE_PALETTE].index],
                                           work->objResource[resourceSetups[OBJ_RESOURCE_CELL].index], &setup, vramType,
                                           work->heapId);
        visible = FALSE;
        if (setups->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(work->actors[i], visible);
        animate = FALSE;
        if (setups->flags & ACTOR_FLAG_ANIMATE) {
            animate = TRUE;
        }
        CellActor_SetAutoAnim(work->actors[i], animate);
        if (setups->flags & ACTOR_FLAG_FLIP_Y) {
            CellActor_SetFlip(work->actors[i], 1, TRUE);
        }
        if (setups->flags & ACTOR_FLAG_FLIP_X) {
            CellActor_SetFlip(work->actors[i], 0, TRUE);
        }
        setups++;
    }
}

// The entrants' names, each a bitmap shown as OBJs
static void WorldTournamentList_CreateNameActors(WorldTournamentList *work, u32 vramType,
                                                 const WorldTournamentListNameSetup *setups,
                                                 const WorldTournamentListObjResourceSetup *resourceSetups) {
    s32 i;

    for (i = 0; i < ENTRANT_COUNT; i++) {
        BmpOamActorSetup setup;
        u32 position;
        s32 x;
        s32 y;

        if (setups->width == 0xff) {
            break;
        }
        work->nameBitmaps[i] = GFL_BitmapCreate(setups->width, setups->height, 0x20, work->heapId);
        position = setups->position * 2;
        x = WorldTournamentList_GetPosition(work, position);
        y = WorldTournamentList_GetPosition(work, position + 1);
        MI_CpuFill8(&setup, 0, sizeof(BmpOamActorSetup));
        setup.bitmap = work->nameBitmaps[i];
        setup.x = x;
        setup.y = y;
        setup.palette = work->objResource[resourceSetups[OBJ_RESOURCE_PALETTE].index];
        setup.priority = setups->priority;
        setup.bgPriority = setups->bgPriority;
        setup.paletteOffset = setups->paletteOffset;
        setup.surface = vramType;
        setup.vramType = vramType;
        work->nameActors[i] = BmpOam_ActorAdd(work->bmpOam, &setup);
        if (!setups->visible) {
            BmpOam_ActorSetDrawEnable(work->nameActors[i], FALSE);
        }
        // BUG: the loop doesn't go on to the next setup, so every name is created with the first one's. They only
        // differ in their positions, which WorldTournamentList_PlaceEntrant sets again
#ifdef BUGFIX
        setups++;
#endif
    }
}

static void WorldTournamentList_FreeObjects(WorldTournamentList *work) {
    s32 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        if (work->actors[i] != NULL) {
            CellActor_Delete(work->actors[i]);
        }
    }
    CellActorSystem_FreePltt(work->objResource[OBJ_RESOURCE_PALETTE]);
    CellActorSystem_FreeChars(work->objResource[OBJ_RESOURCE_CHARS]);
    CellActorSystem_FreeCellAnims(work->objResource[OBJ_RESOURCE_CELL]);
    for (i = 0; i < ENTRANT_COUNT; i++) {
        BmpOam_ActorDel(work->nameActors[i]);
        GFL_BitmapFree(work->nameBitmaps[i]);
    }
    BmpOam_Exit(work->bmpOam);
}

static void WorldTournamentList_SetActorAnim(WorldTournamentList *work, s32 actor, s32 sequence) {
    CellActor_SetSequence(work->actors[actor], sequence);
    CellActor_SetAutoAnim(work->actors[actor], TRUE);
}

static void WorldTournamentList_SetActorVisible(WorldTournamentList *work, s32 actor, BOOL visible) {
    CellActor_SetVisible(work->actors[actor], visible);
}

static BOOL WorldTournamentList_IsActorAnimating(WorldTournamentList *work, s32 actor) {
    BOOL animating = TRUE;

    if (!CellActor_IsAnimActive(work->actors[actor])) {
        animating = FALSE;
    }
    return animating;
}

// Keeps the OBJ palettes from `start` on
static void WorldTournamentList_SavePalettes(WorldTournamentList *work, s32 count, s32 start, s32 sub) {
    u16 *src = (u16 *)HW_OBJ_PLTT;

    if (sub == 1) {
        src += 0x400 / sizeof(u16);
    }
    MIi_CpuCopy16(src + start * 16, work->palettes, count * 0x20);
}

// Makes the gray version of one of the kept palettes
static inline void WorldTournamentList_MakeGrayPalette(WorldTournamentList *work, u32 palette) {
    s32 i;

    for (i = 0; i < 16; i++) {
        u16 color = work->palettes[palette][i];
        u16 b = (color >> 10) & 0x1f;
        u16 r = color & 0x1f;
        u16 g = (color >> 5) & 0x1f;
        u16 gray = (r + g + b) / 3;

        work->grayPalettes[palette][i] = (gray << 10) + (gray << 5) + gray;
    }
}

// Turns one of the kept palettes gray, or back; with palette -1, all back
static void WorldTournamentList_SetPaletteGray(WorldTournamentList *work, s32 palette, s32 start, BOOL restore) {
    if (palette == -1) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, start * 0x20, work->palettes,
                                           sizeof(work->palettes));
        return;
    }
    WorldTournamentList_MakeGrayPalette(work, palette);
    if (!restore) {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, (palette + start) * 0x20,
                                           work->grayPalettes[palette], sizeof(work->grayPalettes[palette]));
    } else {
        NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, (palette + start) * 0x20,
                                           work->palettes[palette], sizeof(work->palettes[palette]));
    }
}

static void WorldTournamentList_StartSlide(WorldTournamentList *work, s32 column, s16 start, s16 end, s16 frames) {
    if (column < 2 && frames != 0) {
        work->slides[column].start = start;
        work->slides[column].end = end;
        work->slides[column].step = (end - start) * 100 / frames;
        work->slides[column].x = start * 100;
        work->slides[column].flags = SLIDE_ACTIVE;
    }
}

// Returns the column's x
static s16 WorldTournamentList_UpdateSlide(WorldTournamentList *work, s32 column) {
    s16 x = 0;

    if (work->slides[column].flags & SLIDE_ACTIVE) {
        if (!(work->slides[column].flags & SLIDE_DONE)) {
            BOOL left = FALSE;
            s16 next;

            work->slides[column].x += work->slides[column].step;
            next = work->slides[column].x / 100;
            if (work->slides[column].step < 0) {
                left = TRUE;
            }
            if (!left) {
                if (next >= work->slides[column].end) {
                    work->slides[column].flags |= SLIDE_DONE;
                }
            } else {
                if (next <= work->slides[column].end) {
                    work->slides[column].flags |= SLIDE_DONE;
                }
            }
            x = next;
        } else {
            x = work->slides[column].end;
        }
    }
    return x;
}

static BOOL WorldTournamentList_IsSliding(WorldTournamentList *work, s32 column) {
    BOOL sliding = FALSE;

    if ((work->slides[column].flags & SLIDE_ACTIVE) && !(work->slides[column].flags & SLIDE_DONE)) {
        sliding = TRUE;
    }
    return sliding;
}

static void WorldTournamentList_SlideColumns(WorldTournamentList *work, BOOL out) {
    s32 frames;
    s32 leftStart;
    s32 leftEnd;
    s32 rightStart;
    s32 rightEnd;

    if (!out) {
        leftStart = sWorldTournamentListColumnX[0][0];
        leftEnd = sWorldTournamentListColumnX[0][1];
        rightStart = sWorldTournamentListColumnX[1][0];
        rightEnd = sWorldTournamentListColumnX[1][1];
        frames = 9;
    } else {
        leftStart = sWorldTournamentListColumnX[0][1];
        leftEnd = sWorldTournamentListColumnX[0][0];
        rightStart = sWorldTournamentListColumnX[1][1];
        rightEnd = sWorldTournamentListColumnX[1][0];
        frames = 9;
    }
    WorldTournamentList_StartSlide(work, 0, leftStart, leftEnd, frames);
    WorldTournamentList_StartSlide(work, 1, rightStart, rightEnd, frames);
}

// Puts an entrant's plate and name where its column is shown, or hidden
static void WorldTournamentList_PlaceEntrant(WorldTournamentList *work, s32 entrant, BOOL hidden) {
    s32 left;
    s32 right;
    s32 nameX;
    s32 nameY;
    CellActor **plates;
    CellActorPosition pos;

    if (!hidden) {
        left = sWorldTournamentListColumnX[0][1];
        right = sWorldTournamentListColumnX[1][1];
        nameX = WorldTournamentList_GetPosition(work, 88);
        nameY = WorldTournamentList_GetPosition(work, 89);
    } else {
        left = sWorldTournamentListColumnX[0][0];
        right = sWorldTournamentListColumnX[1][0];
        nameX = WorldTournamentList_GetPosition(work, 90);
        nameY = WorldTournamentList_GetPosition(work, 91);
    }
    plates = &work->actors[ACTOR_PLATE];
    CellActor_GetSurfacePosition(plates[entrant], &pos, 0);
    pos.x = right;
    if (entrant < COLUMN_SIZE) {
        pos.x = left;
    }
    CellActor_SetSurfacePosition(plates[entrant], &pos, 0);
    BmpOam_ActorSetPosition(work->nameActors[entrant], pos.x + nameX, pos.y + nameY);
}

// Moves the plates and names of the step's entrants with their columns
static void WorldTournamentList_MoveColumns(WorldTournamentList *work) {
    s16 i;
    s16 leftX;
    s32 rightNameY;
    s32 rightNameX;
    s32 leftNameY;
    s32 leftNameX;
    s16 rightX;
    CellActorPosition rightPosition;
    CellActorPosition leftPosition;

    leftX = WorldTournamentList_UpdateSlide(work, 0);
    leftNameX = WorldTournamentList_GetPosition(work, 88);
    leftNameY = WorldTournamentList_GetPosition(work, 89);
    for (i = 0; i < COLUMN_SIZE; i++) {
        if (work->mask & (1 << i)) {
            CellActor_GetSurfacePosition(work->actors[ACTOR_PLATE + i], &leftPosition, 0);
            leftPosition.x = leftX;
            CellActor_SetSurfacePosition(work->actors[ACTOR_PLATE + i], &leftPosition, 0);
            BmpOam_ActorSetPosition(work->nameActors[i], leftPosition.x + leftNameX, leftPosition.y + leftNameY);
        }
    }
    rightX = WorldTournamentList_UpdateSlide(work, 1);
    rightNameX = WorldTournamentList_GetPosition(work, 90);
    rightNameY = WorldTournamentList_GetPosition(work, 91);
    for (i = 0; i < COLUMN_SIZE; i++) {
        if (work->mask & (1 << (i + COLUMN_SIZE))) {
            CellActor_GetSurfacePosition(work->actors[ACTOR_PLATE + COLUMN_SIZE + i], &rightPosition, 0);
            rightPosition.x = rightX;
            CellActor_SetSurfacePosition(work->actors[ACTOR_PLATE + COLUMN_SIZE + i], &rightPosition, 0);
            BmpOam_ActorSetPosition(work->nameActors[COLUMN_SIZE + i], rightPosition.x + rightNameX,
                                    rightPosition.y + rightNameY);
        }
    }
}

// Starts a message, with the tournament's two names or the step's two Trainers as its words
static void WorldTournamentList_PrintMessage(WorldTournamentList *work, u32 messageId) {
    WordSet *wordSet = GFL_WordSetSystemCreate(8, 40, work->heapId);
    s32 words = 0;
    s16 first;
    s16 second;
    StringBuf *src;
    BmpWindow *window;

    if ((work->messageFlags & MESSAGE_FLAG_TITLE) || (work->messageFlags & MESSAGE_FLAG_ENTRANTS)) {
        words = 1;
    }
    if (work->messageFlags & MESSAGE_FLAG_END) {
        words = 2;
    }
    if (work->mode == MODE_OPENING && words == 1) {
        GFL_WordSetSetStringBuffer(wordSet, 0, work->setup->tournamentName, 0, 1, 2);
        GFL_WordSetSetStringBuffer(wordSet, 1, work->setup->styleName, 0, 1, 2);
    } else {
        first = WorldTournamentList_GetMatchValue(work, MATCH_FIRST, 0);
        second = WorldTournamentList_GetMatchValue(work, MATCH_SECOND, 0);
        if (work->messageFlags & MESSAGE_FLAG_RESULT) {
            first = WorldTournamentList_GetMatchValue(work, MATCH_WINNER, 0);
        }
        if (words == 2) {
            GFL_WordSetSetStringBuffer(wordSet, 0, work->setup->tournamentName, 0, 1, 2);
            GFL_WordSetSetStringBuffer(wordSet, 1, work->setup->styleName, 0, 1, 2);
        } else {
            GFL_WordSetSetStringBuffer(wordSet, 0, work->setup->entrants[first].name, 0, 1, 2);
            GFL_WordSetSetStringBuffer(wordSet, 1, work->setup->entrants[second].name, 0, 1, 2);
        }
    }
    if (work->stream != NULL) {
        PrintStream_Delete(work->stream);
    }
    if (work->stringBuffer != NULL) {
        GFL_StringBufFree(work->stringBuffer);
        work->stringBuffer = GFL_StringBufCreate(200, work->heapId);
    }
    src = GFL_MessageDataLoadStringBufferNew(work->messageData, messageId);
    GFL_WordSetFormatStringBuffer(wordSet, work->stringBuffer, src);
    work->stream = PrintStream_Create(work->windows[WINDOW_MESSAGE].window, 0, 0, work->stringBuffer, work->font,
                                      TextSpeed_GetCurrentWait(), work->tcbManager, 4, work->heapId, 15);
    window = work->windows[WINDOW_MESSAGE].window;
    BmpWindow_TransferNow(window);
    GFL_WordSetSystemFree(wordSet);
    GFL_StringBufFree(src);
}

// Returns whether the step's messages are still going. After a message that isn't the step's last comes one of the
// shuffled messages about the match
static BOOL WorldTournamentList_UpdateMessage(WorldTournamentList *work) {
    s32 line;
    u16 message;

    if (work->stream == NULL) {
        return FALSE;
    }
    KeyCursor_Update(work->keyCursor, work->stream, work->windows[WINDOW_MESSAGE].window);
    if (AppPrintSystemCommon_Update(&work->printCommon, work->stream) == TRUE) {
        if (work->messageFlags & MESSAGE_FLAG_LAST) {
            return FALSE;
        }
        work->messageFlags |= MESSAGE_FLAG_LAST;
        work->messageFlags |= MESSAGE_FLAG_RESULT;
        WorldTournamentList_ClearMessage(work);
        line = work->lineOrder[work->lineCount];
        work->lineCount++;
        if (work->lineCount >= MESSAGE_LINE_COUNT - 1) {
            work->lineCount = MESSAGE_LINE_COUNT - 1;
        }
        message = WorldTournamentList_GetMatchValue(work, MATCH_MESSAGE, 0);
        WorldTournamentList_PrintMessage(work, message + line);
        return TRUE;
    }
    return TRUE;
}

// The message that starts the step, and what its words are
static u32 WorldTournamentList_GetMessage(WorldTournamentList *work) {
    s32 mode = work->mode;
    u32 messageId = sWorldTournamentListMessages[mode].title;

    work->messageFlags = 0;
    if (mode == MODE_OPENING) {
        work->messageFlags = MESSAGE_FLAG_LAST;
        if (work->step == 0) {
            messageId = sWorldTournamentListMessages[mode].first;
            work->messageFlags |= MESSAGE_FLAG_TITLE;
        } else if (work->step == 1) {
            messageId = sWorldTournamentListMessages[mode].second;
            work->messageFlags |= MESSAGE_FLAG_ENTRANTS;
        } else if (work->step == 2) {
            messageId = sWorldTournamentListMessages[mode].last;
            work->messageFlags |= MESSAGE_FLAG_END;
        }
    } else if (mode == MODE_FIRST_ROUND) {
        if (work->step == 4) {
            work->messageFlags = MESSAGE_FLAG_LAST;
            messageId = sWorldTournamentListMessages[mode].last;
            work->messageFlags |= MESSAGE_FLAG_END;
        }
    } else if (mode == MODE_SECOND_ROUND) {
        if (work->step == 2) {
            work->messageFlags = MESSAGE_FLAG_LAST;
            messageId = sWorldTournamentListMessages[mode].last;
            work->messageFlags |= MESSAGE_FLAG_END;
        }
    }
    return messageId;
}

static void WorldTournamentList_ClearMessage(WorldTournamentList *work) {
    GFL_BitmapFill(BmpWindow_GetBitmap(work->windows[WINDOW_MESSAGE].window), 15);
    BmpWindow_FlushChar(work->windows[WINDOW_MESSAGE].window);
}

static s32 WorldTournamentList_GetPosition(WorldTournamentList *work, u32 index) {
    if (index >= POSITION_COUNT) {
        return 0;
    }
    return work->positions[index];
}

// Shows one of the bracket's lines from the winner's end, drawing itself or drawn
static void WorldTournamentList_ShowLine(WorldTournamentList *work, int line, s32 drawn, s32 side) {
    s32 index = line * 2 * LINE_VALUE_COUNT;
    s16 position;
    s16 flags;
    CellActorPosition pos;

    index += side * LINE_VALUE_COUNT;
    CellActor_SetSequence(work->actors[ACTOR_LINE + line], sWorldTournamentListLines[drawn + (index + LINE_SEQUENCE)]);
    CellActor_SetVisible(work->actors[ACTOR_LINE + line], TRUE);
    CellActor_SetAutoAnim(work->actors[ACTOR_LINE + line], TRUE);
    position = sWorldTournamentListLines[index + LINE_POSITION];
    // The sum's order folds the column into the load's base, as *(data + pos + 1) does
    flags = *(sWorldTournamentListLines + index + LINE_FLAGS);
    if (flags & ACTOR_FLAG_FLIP_Y) {
        CellActor_SetFlip(work->actors[ACTOR_LINE + line], 1, TRUE);
    } else {
        CellActor_SetFlip(work->actors[ACTOR_LINE + line], 1, FALSE);
    }
    if (flags & ACTOR_FLAG_FLIP_X) {
        CellActor_SetFlip(work->actors[ACTOR_LINE + line], 0, TRUE);
    } else {
        CellActor_SetFlip(work->actors[ACTOR_LINE + line], 0, FALSE);
    }
    pos.x = WorldTournamentList_GetPosition(work, position * 2);
    pos.y = WorldTournamentList_GetPosition(work, position * 2 + 1);
    CellActor_SetSurfacePosition(work->actors[ACTOR_LINE + line], &pos, 0);
}

static BOOL WorldTournamentList_IsLineAnimating(WorldTournamentList *work, s32 line) {
    return WorldTournamentList_IsActorAnimating(work, ACTOR_LINE + line);
}

// In the second round, the piece that joins the first round's line to the second's
static void WorldTournamentList_ShowLineJoint(WorldTournamentList *work) {
    s32 joint;
    s32 line;
    s32 side;

    if (work->mode == MODE_SECOND_ROUND) {
        joint = 3;
        line = WorldTournamentList_GetMatchValue(work, MATCH_LINE, -1);
        side = WorldTournamentList_GetMatchValue(work, MATCH_SIDE, -1);
        if (line == 4) {
            if (side == 0) {
                joint = 1;
            } else {
                joint = 0;
            }
        } else if (side != 0) {
            joint = 2;
        }
        WorldTournamentList_SetActorAnim(work, ACTOR_LINE + joint, 14);
    }
}

// Shows the bracket as it is before the screen's first step: nothing, or in the second round the first round's
// losers and lines
static void WorldTournamentList_ResetBracket(WorldTournamentList *work) {
    s32 i;
    s32 j;

    if (work->mode == MODE_FIRST_ROUND) {
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + i, i >= COLUMN_SIZE ? 4 : 0);
        }
        WorldTournamentList_SetPaletteGray(work, -1, TRAINER_PALETTE, TRUE);
        for (j = 0; j < LINE_COUNT; j++) {
            WorldTournamentList_SetActorVisible(work, ACTOR_LINE + j, FALSE);
        }
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_PlaceEntrant(work, i, TRUE);
        }
    } else if (work->mode == MODE_SECOND_ROUND) {
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + i, i >= COLUMN_SIZE ? 4 : 0);
        }
        WorldTournamentList_SetPaletteGray(work, -1, TRAINER_PALETTE, TRUE);
        for (i = 0; i < 4; i++) {
            s32 loser = work->matches[3 + i].loser;

            WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + loser, i >= 2 ? 5 : 1);
            WorldTournamentList_SetPaletteGray(work, loser, TRAINER_PALETTE, FALSE);
        }
        for (j = 0; j < LINE_COUNT; j++) {
            WorldTournamentList_SetActorVisible(work, ACTOR_LINE + j, FALSE);
        }
        for (i = 0; i < 4; i++) {
            WorldTournamentList_ShowLine(work, work->matches[3 + i].line, 1, work->matches[3 + i].side);
        }
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_PlaceEntrant(work, i, TRUE);
        }
    } else {
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_SetActorAnim(work, ACTOR_PANEL + i, i >= COLUMN_SIZE ? 4 : 0);
        }
        WorldTournamentList_SetPaletteGray(work, -1, TRAINER_PALETTE, TRUE);
        for (j = 0; j < LINE_COUNT; j++) {
            WorldTournamentList_SetActorVisible(work, ACTOR_LINE + j, FALSE);
        }
        for (i = 0; i < ENTRANT_COUNT; i++) {
            WorldTournamentList_PlaceEntrant(work, i, TRUE);
        }
    }
}

static void WorldTournamentList_InitEntrants(WorldTournamentList *work) {
    BOOL found = FALSE;
    s16 i;

    for (i = 0; i < ENTRANT_COUNT; i++) {
        s32 sequence;
        s32 palette;

        if (i < COLUMN_SIZE) {
            sequence = 2;
            if (work->setup->entrants[i].gender == 1) {
                sequence = 3;
            }
        } else {
            sequence = 6;
            if (work->setup->entrants[i].gender == 1) {
                sequence = 7;
            }
        }
        WorldTournamentList_SetActorAnim(work, ACTOR_PLATE + i, sequence);
        palette = 0;
        if (work->setup->entrants[i].gender == 1) {
            palette = 1;
        }
        BmpOam_ActorSetPaletteOffset(work->nameActors[i], (u8)palette);
        if (work->setup->entrants[i].isPlayer == TRUE && !found) {
            found = TRUE;
            work->playerIndex = i;
        }
    }
    WorldTournamentList_InitMatches(work);
    work->mask = WorldTournamentList_GetMatchValue(work, MATCH_MASK, 0);
    WorldTournamentList_ShuffleLines(work);
}

// The steps of the three modes: the opening's three at 0, where the last has everyone but the player's first match
// slide out; the first round's four matches and the player's next match at 3; and the second round's two matches and
// the final at 8
static void WorldTournamentList_InitMatches(WorldTournamentList *work) {
    int i;

    for (i = 0; i < MATCH_COUNT; i++) {
        work->matches[i].loser = 0;
        work->matches[i].winner = 0;
        work->matches[i].mask = 0xff;
        work->matches[i].line = 0;
        work->matches[i].side = 0;
        work->matches[i].message = 0;
        work->matches[i].first = 0;
        work->matches[i].second = 0;
    }
    if (work->mode == MODE_OPENING) {
        work->matches[0].mask = 0;
        i = 2;
        if (work->playerIndex % 2 == 0) {
            work->matches[i].first = work->playerIndex;
            work->matches[i].second = work->playerIndex + 1;
            work->matches[i].mask = 0xff;
            work->matches[i].mask &= ~(1 << work->playerIndex);
            work->matches[i].mask &= ~(1 << (work->playerIndex + 1));
        } else {
            work->matches[i].first = work->playerIndex - 1;
            work->matches[i].second = work->playerIndex;
            work->matches[i].mask = 0xff;
            work->matches[i].mask &= ~(1 << (work->playerIndex - 1));
            work->matches[i].mask &= ~(1 << work->playerIndex);
        }
    }
    if (work->mode == MODE_FIRST_ROUND || work->mode == MODE_SECOND_ROUND) {
        for (i = 0; i < 4; i++) {
            if (work->setup->firstRound[i].firstWon == 1) {
                work->matches[3 + i].winner = i * 2;
                work->matches[3 + i].loser = i * 2 + 1;
                work->matches[3 + i].side = 0;
            } else {
                work->matches[3 + i].winner = i * 2 + 1;
                work->matches[3 + i].loser = i * 2;
                work->matches[3 + i].side = 1;
            }
            work->matches[3 + i].mask = 1 << (i * 2);
            work->matches[3 + i].mask |= 1 << (i * 2 + 1);
            work->matches[3 + i].line = i;
            work->matches[3 + i].message = work->setup->firstRound[i].message;
            work->matches[3 + i].first = i * 2;
            work->matches[3 + i].second = i * 2 + 1;
        }
        // The step after the four matches
        i = 7;
        if (work->playerIndex < COLUMN_SIZE) {
            work->matches[i].mask = 1 << work->matches[3].winner;
            work->matches[i].mask |= 1 << work->matches[4].winner;
            work->matches[i].first = work->matches[3].winner;
            work->matches[i].second = work->matches[4].winner;
        } else {
            work->matches[i].mask = 1 << work->matches[5].winner;
            work->matches[i].mask |= 1 << work->matches[6].winner;
            work->matches[i].first = work->matches[5].winner;
            work->matches[i].second = work->matches[6].winner;
        }
        work->matches[i].message = WorldTournamentList_Text_LetsMoveNextBattle;
    }
    if (work->mode == MODE_SECOND_ROUND) {
        for (i = 0; i < 2; i++) {
            if (work->setup->secondRound[i].firstWon == 1) {
                work->matches[8 + i].winner = work->matches[3 + i * 2].winner;
                work->matches[8 + i].loser = work->matches[4 + i * 2].winner;
                work->matches[8 + i].side = 0;
            } else {
                work->matches[8 + i].winner = work->matches[4 + i * 2].winner;
                work->matches[8 + i].loser = work->matches[3 + i * 2].winner;
                work->matches[8 + i].side = 1;
            }
            work->matches[8 + i].mask = 1 << work->matches[3 + i * 2].winner;
            work->matches[8 + i].mask |= 1 << work->matches[4 + i * 2].winner;
            work->matches[8 + i].line = 4 + i;
            work->matches[8 + i].message = work->setup->secondRound[i].message;
            work->matches[8 + i].first = work->matches[3 + i * 2].winner;
            work->matches[8 + i].second = work->matches[4 + i * 2].winner;
        }
        // The step after the two matches
        i = 10;
        work->matches[i].mask = 1 << work->matches[8].winner;
        work->matches[i].mask |= 1 << work->matches[9].winner;
        work->matches[i].message = WorldTournamentList_Text_WhichTrainerWillWin;
        work->matches[i].first = work->matches[8].winner;
        work->matches[i].second = work->matches[9].winner;
    }
}

// A MATCH_* value of the mode's current step, or of one at an offset from it
static s16 WorldTournamentList_GetMatchValue(WorldTournamentList *work, s32 field, s32 offset) {
    s16 value = 0;

    if (work->mode == MODE_FIRST_ROUND) {
        offset += work->step + 3;
        if (offset >= 8) {
            offset = 7;
        }
    } else if (work->mode == MODE_SECOND_ROUND) {
        offset += work->step + 8;
        if (offset >= 11) {
            offset = 10;
        }
    } else if (work->mode == MODE_OPENING) {
        offset += work->step;
        if (offset >= 3) {
            offset = 2;
        }
    }
    if (field == MATCH_LOSER) {
        value = work->matches[offset].loser;
    } else if (field == MATCH_WINNER) {
        value = work->matches[offset].winner;
    } else if (field == MATCH_MASK) {
        value = work->matches[offset].mask;
    } else if (field == MATCH_LINE) {
        value = work->matches[offset].line;
    } else if (field == MATCH_SIDE) {
        value = work->matches[offset].side;
    } else if (field == MATCH_MESSAGE) {
        value = work->matches[offset].message;
    } else if (field == MATCH_FIRST) {
        value = work->matches[offset].first;
    } else if (field == MATCH_SECOND) {
        value = work->matches[offset].second;
    }
    return value;
}

// Returns whether the step is the mode's last
static BOOL WorldTournamentList_NextStep(WorldTournamentList *work) {
    BOOL last = FALSE;

    work->step++;
    if (work->mode == MODE_FIRST_ROUND) {
        if (work->step >= 4) {
            work->step = 4;
            last = TRUE;
        }
    } else if (work->mode == MODE_SECOND_ROUND) {
        if (work->step >= 2) {
            work->step = 2;
            last = TRUE;
        }
    } else if (work->mode == MODE_OPENING) {
        if (work->step >= 2) {
            work->step = 2;
            last = TRUE;
        }
    }
    return last;
}

static BOOL WorldTournamentList_IsLastStep(WorldTournamentList *work) {
    BOOL last = FALSE;

    if (work->mode == MODE_FIRST_ROUND) {
        if (work->step >= 4) {
            last = TRUE;
        }
    } else if (work->mode == MODE_SECOND_ROUND) {
        if (work->step >= 2) {
            last = TRUE;
        }
    } else if (work->mode == MODE_OPENING) {
        if (work->step >= 2) {
            last = TRUE;
        }
    }
    return last;
}

// Picks which four of the five messages about a match are shown, and in which order
static void WorldTournamentList_ShuffleLines(WorldTournamentList *work) {
    s32 count = 0;
    s32 tries;
    s32 i;

    for (tries = 0; tries < 128; tries++) {
        BOOL used = FALSE;
        u32 line = GFL_RandomLC(5);

        for (i = 0; i < MESSAGE_LINE_COUNT; i++) {
            if (line == work->lineOrder[i]) {
                used = TRUE;
                break;
            }
        }
        if (!used) {
            work->lineOrder[count] = line;
            count++;
            if (count >= MESSAGE_LINE_COUNT) {
                break;
            }
        }
    }
    if (tries == 128) {
        for (i = 0; i < MESSAGE_LINE_COUNT; i++) {
            work->lineOrder[i] = i;
        }
    }
    work->lineCount = 0;
}

static void WorldTournamentList_Stub(WorldTournamentList *work) {
}
