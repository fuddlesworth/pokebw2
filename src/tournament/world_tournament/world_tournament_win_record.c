#include "types.h"
#include "app/ui/ui_frame_list.h"
#include "app/ui/ui_print_message.h"
#include "app/ui/ui_scene.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "constants/text_banks.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "pml/pml_pokemon_graphic.h"
#include "system/player/player_my_status.h"
#include "system/save_data/save_data_world_tournament.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/win_record.h"
#include "tournament/world_tournament/world_tournament.h"
#include "tournament/world_tournament/world_tournament_win_record.h"
#include "tournament/world_tournament/world_tournament_win_record_graphic.h"

// End marker for the byte-sized BG and actor resource tables.
#define WIN_RECORD_TABLE_END 0xff

// The Pokémon World Tournament's win record: the player, their total of wins, and a list of the wins in each
// tournament that is open. The name is ours, after the ROM's "win_record_graphic.c", which draws it

// The kinds of cell actors, each with its own array in the work
enum {
    // The scroll bar and its arrow
    WIN_RECORD_ACTOR_SCROLL,
    // The buttons: the list's two arrows, then the X and return buttons
    WIN_RECORD_ACTOR_BUTTON,
    // The player's trainer sprite
    WIN_RECORD_ACTOR_TRAINER,
};

#define WIN_RECORD_SCROLL_ACTOR_COUNT 2
#define WIN_RECORD_BUTTON_COUNT 4
#define WIN_RECORD_TRAINER_ACTOR_COUNT 1
#define WIN_RECORD_WINDOW_COUNT 5
// The rectangles of the touch screen, from the archive, and the table's end
#define WIN_RECORD_TOUCH_RECT_COUNT 5
#define WIN_RECORD_TOURNAMENT_COUNT 29
// The rows the list shows at once
#define WIN_RECORD_LIST_ROWS 6
#define WIN_RECORD_MAX_WINS 9999

// The buttons
enum {
    WIN_RECORD_BUTTON_UP,
    WIN_RECORD_BUTTON_DOWN,
    WIN_RECORD_BUTTON_X,
    WIN_RECORD_BUTTON_RETURN,
};

// The bits of the work's flags. The first four are the buttons whose pressed animation is playing
#define WIN_RECORD_FLAG_BUTTONS 0xf
// The list has no more items than its rows, so it doesn't scroll
#define WIN_RECORD_FLAG_NO_SCROLL 0x40
#define WIN_RECORD_FLAG_RETURN 0x100
#define WIN_RECORD_FLAG_X 0x200
// The last input was with the keys
#define WIN_RECORD_FLAG_KEYS 0x400
// The list has been updated once, which is all a list that doesn't scroll needs
#define WIN_RECORD_FLAG_LIST_DONE 0x800
#define WIN_RECORD_FLAG_END 0x1000
// The list has been printed
#define WIN_RECORD_FLAG_LIST_PRINTED 0x10000

// The sequence
enum {
    WIN_RECORD_SEQUENCE_INIT = 0,
    WIN_RECORD_SEQUENCE_MAIN = 100,
    WIN_RECORD_SEQUENCE_DOWN = 110,
    WIN_RECORD_SEQUENCE_UP = 120,
    WIN_RECORD_SEQUENCE_CLOSE = 200,
    WIN_RECORD_SEQUENCE_END = 10000,
};

// The resources of the cell actors: the touch bar's, the screen's own and the trainer's, each a palette, characters
// and cells
enum {
    WIN_RECORD_RESOURCE_UI_PLTT,
    WIN_RECORD_RESOURCE_UI_CHARS,
    WIN_RECORD_RESOURCE_UI_CELLS,
    WIN_RECORD_RESOURCE_OBJ_PLTT,
    WIN_RECORD_RESOURCE_OBJ_CHARS,
    WIN_RECORD_RESOURCE_OBJ_CELLS,
    WIN_RECORD_RESOURCE_TRAINER_PLTT,
    WIN_RECORD_RESOURCE_TRAINER_CHARS,
    WIN_RECORD_RESOURCE_TRAINER_CELLS,
    WIN_RECORD_RESOURCE_COUNT,
};

typedef struct {
    HeapID heapId;
    u32 res[WIN_RECORD_RESOURCE_COUNT];
    CellActor *buttons[WIN_RECORD_BUTTON_COUNT];
    CellActor *scrollActors[WIN_RECORD_SCROLL_ACTOR_COUNT];
    CellActor *trainer[WIN_RECORD_TRAINER_ACTOR_COUNT];
    WinRecordGraphic *graphic;
    WorldTournamentOv326Param *param;
    Font *font;
    PrintQueue *printQueue;
    MessageData *messageData[2];
    PrintWindow windows[WIN_RECORD_WINDOW_COUNT];
    WordSet *wordSet;
    int seq;
    u32 unk8C;
    u32 flags;
    // The trainer class of the player's sprite
    u32 trainerClass;
    // The scroll of the background, in 1/256 pixels
    int bgScroll;
    // The tournaments in the list, and their total of wins
    int count;
    int totalWins;
    // The wins of each tournament, in the order of sWinRecordTournaments, and the indexes into it of the list's items
    s16 wins[31];
    s16 items[31];
    FrameList *list;
    // The positions of the cell actors, and the rectangles of the buttons, as x, y, width and height
    s16 *positions;
    s16 (*rects)[4];
    TouchRect touchRects[WIN_RECORD_TOUCH_RECT_COUNT + 1];
} WinRecordWork;

// A palette, characters or a screen of the BGs to load
typedef struct {
    u8 bg;
    u8 file;
    u8 offset;
    u8 size;
} WinRecordBGResource;

// A resource of a set of cell actors to load: its file, and where it goes in the work's resources
typedef struct {
    s16 file;
    s16 index;
    u16 offset;
    u16 count;
} WinRecordObjResourceFile;

typedef struct {
    WinRecordObjResourceFile pltt;
    WinRecordObjResourceFile chars;
    WinRecordObjResourceFile cells;
    WinRecordObjResourceFile anims;
} WinRecordObjResource;

// Which resources a set of cell actors is drawn with, how many there are, and which array of the work holds them
typedef struct {
    s16 pltt;
    s16 chars;
    s16 cells;
    s16 count;
    s16 kind;
} WinRecordActorResource;

// A cell actor: its setup, and its position as an index into the work's positions
typedef struct {
    u8 anim;
    u8 priority;
    u8 bgPriority;
    u8 visible;
    u8 unk4;
    u8 flags;
    u8 pos;
    u8 unk7;
} WinRecordActorData;

typedef struct {
    u8 bg;
    u8 x;
    u8 y;
    u8 width;
    u8 height;
    u8 palette;
} WinRecordWindowData;

// The animations of a button, normal, pressed and disabled, and an unused entry kept for the layout
typedef struct {
    s16 normal;
    s16 pressed;
    s16 disabled;
    s16 unk6;
} WinRecordButtonAnims;

static BOOL WinRecord_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WinRecord_Exit(GameProc *proc, u32 *state, void *param, void *work);
static BOOL WinRecord_Main(GameProc *proc, u32 *state, void *param, void *work);
static void WinRecord_InitWork(WinRecordWork *work);
static void WinRecord_Update(WinRecordWork *work);
static void WinRecord_ExitWork(WinRecordWork *work);
static void WinRecord_RunSequence(WinRecordWork *work);
static void WinRecord_Sequence(WinRecordWork *work);
static void WinRecord_FlushWindows(WinRecordWork *work);
static s16 WinRecord_GetPosition(WinRecordWork *work, u32 index);
static void WinRecord_LoadBG(WinRecordWork *work);
static void WinRecord_CreateActors(WinRecordWork *work, u32 surface, const WinRecordActorData *data,
                                   const WinRecordActorResource *res);
static void WinRecord_LoadObjResource(WinRecordWork *work, u32 vramType, const WinRecordObjResource *res);
static void WinRecord_LoadUIResource(WinRecordWork *work, u32 vramType);
static void WinRecord_LoadTrainerResource(WinRecordWork *work, u32 vramType, u32 trainerClass);
static void WinRecord_InitObj(WinRecordWork *work);
static void WinRecord_ExitObj(WinRecordWork *work);
static void WinRecord_SetActorAnim(WinRecordWork *work, int kind, int index, int anim);
static void WinRecord_SetActorVisible(WinRecordWork *work, int kind, int index, BOOL visible);
static BOOL WinRecord_IsActorAnimating(WinRecordWork *work, int kind, int index);
static void WinRecord_InitWindows(WinRecordWork *work);
static void WinRecord_Print(WinRecordWork *work, int window, int x, int y, const StringBuf *stringBuffer, u32 align,
                            u16 color);
static void WinRecord_ExitWindows(WinRecordWork *work);
static void WinRecord_PrintMessage(WinRecordWork *work, int window, u32 messageId, int x, int y, u32 align);
static void WinRecord_PrintTotal(WinRecordWork *work);
static void WinRecord_InitTouch(WinRecordWork *work);
static void WinRecord_InitWins(WinRecordWork *work);
static void WinRecord_PressButton(WinRecordWork *work, int button);
static void WinRecord_SequenceMain(WinRecordWork *work);
static BOOL WinRecord_KeyInput(WinRecordWork *work);
static void WinRecord_GetTouchRect(WinRecordWork *work, int index, TouchRect *rect);
static BOOL WinRecord_TouchInput(WinRecordWork *work);
static void WinRecord_UpdateButtons(WinRecordWork *work);
static BOOL WinRecord_IsTournamentShown(WinRecordWork *work, int recordIndex);
static void WinRecord_InitList(WinRecordWork *work);
static u32 WinRecord_UpdateList(WinRecordWork *work);
static int WinRecord_ListResult(WinRecordWork *work, u32 result);
static void WinRecord_FreeList(WinRecordWork *work);
static void WinRecord_ListPrint(void *work, u32 index, PrintWindow *window, s16 y, BOOL firstBG);
static void WinRecord_ListSelect(void *work, u32 index, BOOL moved);
static void WinRecord_ListScroll(void *work, s16 delta);
static void WinRecord_PrintItem(WinRecordWork *work, u32 index, PrintWindow *window, MessageData *messageData);
static void WinRecord_PrintItemAt(WinRecordWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                                  u32 messageId, u16 color, int y, u32 index);
static void WinRecord_PrintItemLine(WinRecordWork *work, PrintWindow *window, PrintQueue *queue,
                                    MessageData *messageData, u32 messageId, u32 index);
static void WinRecord_UpdateScrollBar(WinRecordWork *work);
static void WinRecord_ScrollBG(WinRecordWork *work);
static void WinRecord_ListInput(WinRecordWork *work, BOOL updated);

static const WinRecordActorResource sWinRecordButtonActorResource = {
    WIN_RECORD_RESOURCE_UI_PLTT, WIN_RECORD_RESOURCE_UI_CHARS, WIN_RECORD_RESOURCE_UI_CELLS,
    WIN_RECORD_BUTTON_COUNT,     WIN_RECORD_ACTOR_BUTTON,
};

static const WinRecordActorResource sWinRecordTrainerActorResource = {
    WIN_RECORD_RESOURCE_TRAINER_PLTT, WIN_RECORD_RESOURCE_TRAINER_CHARS, WIN_RECORD_RESOURCE_TRAINER_CELLS,
    WIN_RECORD_TRAINER_ACTOR_COUNT,   WIN_RECORD_ACTOR_TRAINER,
};

static const WinRecordActorResource sWinRecordScrollActorResource = {
    WIN_RECORD_RESOURCE_OBJ_PLTT,  WIN_RECORD_RESOURCE_OBJ_CHARS, WIN_RECORD_RESOURCE_OBJ_CELLS,
    WIN_RECORD_SCROLL_ACTOR_COUNT, WIN_RECORD_ACTOR_SCROLL,
};

static const WinRecordBGResource sWinRecordBGPltts[] = {
    { 4, 1, 0, 4 },
    { 0, 0, 0, 3 },
    { WIN_RECORD_TABLE_END },
};

static const FrameListCallbacks sWinRecordListCallbacks = {
    WinRecord_ListPrint,
    WinRecord_ListSelect,
    WinRecord_ListScroll,
};

static const WinRecordBGResource sWinRecordBGScreens[] = {
    { 7, 10 }, { 6, 11 }, { 5, 12 }, { 3, 7 }, { 1, 8 }, { WIN_RECORD_TABLE_END },
};

static const WinRecordActorData sWinRecordScrollActors[] = {
    { 0, 0x30, 2, TRUE, 0, 1, 4 },
    { 1, 0x38, 2, TRUE, 0, 1, 14 },
    { WIN_RECORD_TABLE_END },
};

static const WinRecordBGResource sWinRecordBGChars[] = {
    { 7, 4 }, { 6, 4 }, { 5, 4 }, { 3, 3 }, { 1, 3 }, { WIN_RECORD_TABLE_END },
};

static const WinRecordActorData sWinRecordButtonActors[] = {
    { 4, 0x30, 1, TRUE, 0, 1, 7 },  { 5, 0x30, 1, TRUE, 0, 1, 8 }, { 0, 0x30, 1, TRUE, 0, 1, 9 },
    { 1, 0x30, 1, TRUE, 0, 1, 10 }, { WIN_RECORD_TABLE_END },
};

static const WinRecordObjResource sWinRecordObjResource = {
    { 2, WIN_RECORD_RESOURCE_OBJ_PLTT, 0, 11 },
    { 5, WIN_RECORD_RESOURCE_OBJ_CHARS },
    { 6, WIN_RECORD_RESOURCE_OBJ_CELLS },
    { 13, -1 },
};

static const WinRecordButtonAnims sWinRecordButtonAnims[WIN_RECORD_BUTTON_COUNT] = {
    { 4, 12, 18, 0 },
    { 5, 13, 19, 0 },
    { 0, 8, 0, 0 },
    { 1, 9, 1, 0 },
};

static const WinRecordActorData sWinRecordTrainerActors[] = {
    { 0, 0x30, 1, TRUE, 0, 1, 13 },
    { WIN_RECORD_TABLE_END },
};

static const WinRecordWindowData sWinRecordWindows[] = {
    { 0, 1, 1, 30, 2, 8 },  { 4, 2, 7, 16, 2, 2 },  { 4, 4, 9, 16, 2, 2 },
    { 4, 2, 12, 20, 2, 2 }, { 4, 4, 14, 16, 2, 2 }, { WIN_RECORD_TABLE_END },
};

// The rows and buttons of a list that doesn't scroll
static const FrameListTouch sWinRecordListTouchRectsNoScroll[] = {
    { { 0x18, 0x2f, 0x08, 0xe8 }, 0 }, { { 0x30, 0x47, 0x08, 0xe8 }, 0 }, { { 0x48, 0x5f, 0x08, 0xe8 }, 0 },
    { { 0x60, 0x77, 0x08, 0xe8 }, 0 }, { { 0x78, 0x8f, 0x08, 0xe8 }, 0 }, { { 0x90, 0xa7, 0x08, 0xe8 }, 0 },
    { { 0xa8, 0xc0, 0x88, 0xa0 }, 4 }, { { 0xa8, 0xc0, 0xa8, 0xc0 }, 5 }, { { TOUCH_RECT_END } },
};

// The rows, the scroll bar and the buttons
static const FrameListTouch sWinRecordListTouchRects[] = {
    { { 0x18, 0x2f, 0x08, 0xe8 }, 0 }, { { 0x30, 0x47, 0x08, 0xe8 }, 0 },
    { { 0x48, 0x5f, 0x08, 0xe8 }, 0 }, { { 0x60, 0x77, 0x08, 0xe8 }, 0 },
    { { 0x78, 0x8f, 0x08, 0xe8 }, 0 }, { { 0x90, 0xa7, 0x08, 0xe8 }, 0 },
    { { 0x20, 0xa0, 0xf4, 0xfc }, 1 }, { { 0xa8, 0xc0, 0x88, 0xa0 }, 4 },
    { { 0xa8, 0xc0, 0xa8, 0xc0 }, 5 }, { { TOUCH_RECT_END } },
};

static const FrameListSetup sWinRecordListSetup = {
    { 2, FRAMELIST_BG_NONE, 1, 3, 28, 3, 1, 0, 26, 3, 2, 24, 12, 8, 6, 4, 3, 2, 16, 0 },
    7,
    1,
    0,
    6,
    0,
    sWinRecordListTouchRects,
    NULL,
    NULL,
};

// The message of each tournament's name
static const s16 sWinRecordTournamentNames[WIN_RECORD_TOURNAMENT_COUNT] = {
    20, 21, 22, 23, 24, 25, 26, 27, 28, 29, 30, 31, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19,
};

const GameProcFunctions WIN_RECORD_PROC_FUNCTIONS = {
    WinRecord_Init,
    WinRecord_Main,
    WinRecord_Exit,
};

// The tournaments in the order of the list, by their count in the save
static const s16 sWinRecordTournaments[WIN_RECORD_TOURNAMENT_COUNT] = {
    WORLD_TOURNAMENT_RECORD_DRIFTVEIL,
    WORLD_TOURNAMENT_RECORD_UNOVA_LEADERS,
    WORLD_TOURNAMENT_RECORD_KANTO_LEADERS,
    WORLD_TOURNAMENT_RECORD_JOHTO_LEADERS,
    WORLD_TOURNAMENT_RECORD_HOENN_LEADERS,
    WORLD_TOURNAMENT_RECORD_SINNOH_LEADERS,
    WORLD_TOURNAMENT_RECORD_WORLD_LEADERS,
    WORLD_TOURNAMENT_RECORD_CHAMPIONS,
    WORLD_TOURNAMENT_RECORD_RENTAL,
    WORLD_TOURNAMENT_RECORD_RENTAL_MASTER,
    WORLD_TOURNAMENT_RECORD_MIX,
    WORLD_TOURNAMENT_RECORD_MIX_MASTER,
    0,
    9,
    10,
    11,
    12,
    14,
    1,
    3,
    4,
    2,
    13,
    6,
    5,
    7,
    15,
    16,
    8,
};

static BOOL WinRecord_Init(GameProc *proc, u32 *state, void *param, void *data) {
    WinRecordWork *work;

    GFL_OvlLoad(OVERLAY_APP_UI);
    GFL_HeapCreateChild(HEAPID_USER, HEAPID_WORLD_TOURNAMENT_RECORD, 0x30000);
    work = GFL_ProcInitSubsystem(proc, sizeof(WinRecordWork), HEAPID_WORLD_TOURNAMENT_RECORD);
    MI_CpuFill8(work, 0, sizeof(WinRecordWork));
    work->heapId = HEAPID_WORLD_TOURNAMENT_RECORD;
    work->param = param;
    work->graphic = WinRecordGraphic_Create(0, work->heapId);
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, work->heapId);
    work->messageData[0] = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_WIN_RECORD, work->heapId);
    work->messageData[1] = NULL;
    work->printQueue = PrintQueue_CreateDefault(work->heapId);
    work->wordSet = GFL_WordSetSystemCreateDefault(work->heapId);
    WinRecord_InitWork(work);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, work->heapId);
    return TRUE;
}

static BOOL WinRecord_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    WinRecordWork *work = data;
    HeapID heapId;
    int i;

    if (work->flags & WIN_RECORD_FLAG_KEYS) {
        GCTX_HIDSetUsingTouch(FALSE);
    } else {
        GCTX_HIDSetUsingTouch(TRUE);
    }
    WinRecord_ExitWork(work);
    for (i = 0; i < 2; i++) {
        if (work->messageData[i] != NULL) {
            // BUG: Frees the first message data for each of them. It is latent and harmless, as only the first is ever
            // loaded
#ifdef BUGFIX
            GFL_MessageDataFree(work->messageData[i]);
#else
            GFL_MessageDataFree(work->messageData[0]);
#endif
            work->messageData[i] = NULL;
        }
    }
    GFL_WordSetSystemFree(work->wordSet);
    PrintQueue_Free(work->printQueue);
    GFL_FontFree(work->font);
    WinRecordGraphic_Delete(work->graphic);
    heapId = work->heapId;
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(heapId);
    GFL_OvlUnload(OVERLAY_APP_UI);
    return TRUE;
}

enum {
    STEP_WAIT_WIPE_IN,
    STEP_WAIT_SEQUENCE_END,
    STEP_WIPE_OUT,
    STEP_WAIT_WIPE_OUT,
};

static BOOL WinRecord_Main(GameProc *proc, u32 *state, void *param, void *data) {
    WinRecordWork *work = data;

    switch (*state) {
    case STEP_WAIT_WIPE_IN:
        if (GFL_WipeIsFinished()) {
            (*state)++;
        }
        break;
    case STEP_WAIT_SEQUENCE_END:
        if (work->seq == WIN_RECORD_SEQUENCE_END && PrintQueue_IsEmpty(work->printQueue) == TRUE) {
            (*state)++;
        }
        break;
    case STEP_WIPE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, work->heapId);
        (*state)++;
        break;
    case STEP_WAIT_WIPE_OUT:
        if (GFL_WipeIsFinished()) {
            return TRUE;
        }
        break;
    }
    WinRecord_Update(work);
    WinRecord_FlushWindows(work);
    WinRecordGraphic_Main(work->graphic);
    WinRecordGraphic_Begin3D(work->graphic);
    WinRecordGraphic_End3D(work->graphic);
    return FALSE;
}

static void WinRecord_InitWork(WinRecordWork *work) {
    int i;

    work->seq = WIN_RECORD_SEQUENCE_INIT;
    work->unk8C = work->param->unk0;
    work->flags = 0;
    work->trainerClass = 0;
    work->count = 0;
    work->bgScroll = 0;
    work->totalWins = 0;
    for (i = 0; i < 31; i++) {
        work->wins[i] = i;
        work->items[i] = 0;
    }
    work->positions = GFL_ArcSystemReadHeapNew(ARCID_WIN_RECORD, 15, work->heapId);
    work->rects = GFL_ArcSystemReadHeapNew(ARCID_WIN_RECORD, 14, work->heapId);
    WinRecord_InitWins(work);
    WinRecord_LoadBG(work);
    WinRecord_InitWindows(work);
    WinRecord_InitObj(work);
    WinRecord_InitTouch(work);
    WinRecord_InitList(work);
}

static void WinRecord_Update(WinRecordWork *work) {
    WinRecord_RunSequence(work);
    WinRecord_ScrollBG(work);
}

static void WinRecord_ExitWork(WinRecordWork *work) {
    if (work->flags & WIN_RECORD_FLAG_X) {
        if (work->param->closedWithXVar != NULL) {
            *work->param->closedWithXVar = TRUE;
        }
    } else {
        if (work->param->closedWithXVar != NULL) {
            *work->param->closedWithXVar = FALSE;
        }
    }
    GFL_HeapFree(work->positions);
    GFL_HeapFree(work->rects);
    WinRecord_FreeList(work);
    WinRecord_ExitWindows(work);
    WinRecord_ExitObj(work);
}

static void WinRecord_RunSequence(WinRecordWork *work) {
    WinRecord_Sequence(work);
}

static void WinRecord_Sequence(WinRecordWork *work) {
    switch (work->seq) {
    case WIN_RECORD_SEQUENCE_INIT:
        if (!(work->flags & WIN_RECORD_FLAG_LIST_PRINTED)) {
            if (FrameList_Draw(work->list) == FALSE) {
                work->seq = WIN_RECORD_SEQUENCE_MAIN;
                work->flags |= WIN_RECORD_FLAG_LIST_PRINTED;
                WinRecord_ListInput(work, FALSE);
            }
        } else {
            work->seq = WIN_RECORD_SEQUENCE_MAIN;
            WinRecord_ListInput(work, FALSE);
        }
        break;
    case WIN_RECORD_SEQUENCE_MAIN:
        WinRecord_SequenceMain(work);
        break;
    case WIN_RECORD_SEQUENCE_DOWN:
        if (WinRecord_IsActorAnimating(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_DOWN) == FALSE) {
            WinRecord_SetActorAnim(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_DOWN, 5);
            work->flags &= ~(1 << WIN_RECORD_BUTTON_DOWN);
            work->seq = WIN_RECORD_SEQUENCE_MAIN;
        }
        break;
    case WIN_RECORD_SEQUENCE_UP:
        if (WinRecord_IsActorAnimating(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_UP) == FALSE) {
            WinRecord_SetActorAnim(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_UP, 4);
            work->flags &= ~(1 << WIN_RECORD_BUTTON_UP);
            work->seq = WIN_RECORD_SEQUENCE_MAIN;
        }
        break;
    case WIN_RECORD_SEQUENCE_CLOSE:
        WinRecord_UpdateButtons(work);
        if (work->flags & WIN_RECORD_FLAG_END) {
            work->seq = WIN_RECORD_SEQUENCE_END;
        }
        break;
    case WIN_RECORD_SEQUENCE_END:
        break;
    }
}

static void WinRecord_FlushWindows(WinRecordWork *work) {
    int i;

    PrintQueue_Main(work->printQueue);
    for (i = 0; i < WIN_RECORD_WINDOW_COUNT; i++) {
        PrintWindow_Flush(&work->windows[i], work->printQueue);
    }
}

static s16 WinRecord_GetPosition(WinRecordWork *work, u32 index) {
    if (index >= 30) {
        return 0;
    }
    return work->positions[index];
}

static void WinRecord_LoadBG(WinRecordWork *work) {
    int i;
    const WinRecordBGResource *pltts = sWinRecordBGPltts;
    const WinRecordBGResource *chars = sWinRecordBGChars;
    const WinRecordBGResource *screens = sWinRecordBGScreens;
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIN_RECORD, work->heapId);

    for (i = 0; i < 8; i++) {
        if (pltts->bg == WIN_RECORD_TABLE_END) {
            break;
        }
        GFL_G2DIOLoadArcNCLRDefault(arc, pltts->file, pltts->bg, pltts->offset * 32, pltts->size * 32, work->heapId);
        pltts++;
    }
    for (i = 0; i < 8; i++) {
        if (chars->bg == WIN_RECORD_TABLE_END) {
            break;
        }
        GFL_BGSystemLoadArcNCGRStatic(arc, chars->file, chars->bg, chars->offset, 0, FALSE, work->heapId);
        chars++;
    }
    for (i = 0; i < 8; i++) {
        if (screens->bg == WIN_RECORD_TABLE_END) {
            break;
        }
        loadBGScreenToVramByFileNoReserveNegAlign(arc, screens->file, screens->bg, screens->offset, 0, FALSE,
                                                  work->heapId);
        screens++;
    }
    GFL_ArcToolFree(arc);
}

static void WinRecord_CreateActors(WinRecordWork *work, u32 surface, const WinRecordActorData *data,
                                   const WinRecordActorResource *res) {
    int i;
    CellActorUnit *unit = WinRecordGraphic_GetCellActorUnit(work->graphic);
    CellActorSetup setup;
    CellActor **actors;
    s16 pltt, chars, cells, count;
    u32 pos;
    s16 x, y;
    BOOL visible, autoAnim;

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    pltt = res->pltt;
    chars = res->chars;
    cells = res->cells;
    count = res->count;
    if (res->kind == WIN_RECORD_ACTOR_SCROLL) {
        actors = work->scrollActors;
    } else if (res->kind == WIN_RECORD_ACTOR_BUTTON) {
        actors = work->buttons;
    } else {
        actors = work->trainer;
    }
    for (i = 0; i < count; i++) {
        if (data->anim == WIN_RECORD_TABLE_END) {
            break;
        }
        pos = data->pos * 2;
        x = WinRecord_GetPosition(work, pos);
        y = WinRecord_GetPosition(work, pos + 1);
        setup.x = x;
        setup.y = y;
        setup.sequence = data->anim;
        setup.priority = data->priority;
        setup.bgPriority = data->bgPriority;
        actors[i] =
            CellActor_Create(unit, work->res[chars], work->res[pltt], work->res[cells], &setup, surface, work->heapId);
        visible = FALSE;
        if (data->visible == TRUE) {
            visible = TRUE;
        }
        CellActor_SetVisible(actors[i], visible);
        autoAnim = FALSE;
        if (data->flags & 1) {
            autoAnim = TRUE;
        }
        CellActor_SetAutoAnim(actors[i], autoAnim);
        if (data->flags & 2) {
            CellActor_SetFlip(actors[i], 1, TRUE);
        }
        if (data->flags & 4) {
            CellActor_SetFlip(actors[i], 0, TRUE);
        }
        data++;
    }
}

static void WinRecord_LoadObjResource(WinRecordWork *work, u32 vramType, const WinRecordObjResource *res) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_WIN_RECORD, work->heapId);
    CellActorUnit *unit = WinRecordGraphic_GetCellActorUnit(work->graphic);

    work->res[res->pltt.index] = CellActorSystem_LoadPlttRange(arc, res->pltt.file, vramType, res->pltt.offset, 0,
                                                               res->pltt.count, work->heapId);
    work->res[res->chars.index] = CellActorSystem_LoadChars(arc, res->chars.file, FALSE, vramType, work->heapId);
    work->res[res->cells.index] = CellActorSystem_LoadCellAnims(arc, res->cells.file, res->anims.file, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WinRecord_LoadUIResource(WinRecordWork *work, u32 vramType) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), work->heapId);
    CellActorUnit *unit = WinRecordGraphic_GetCellActorUnit(work->graphic);
    u32 pltt = AppMenuCommon_GetTouchBarPaletteFile();
    u32 chars = AppMenuCommon_GetTouchBarCharFile();
    u32 cells = AppMenuCommon_GetTouchBarCellFile(2);
    u32 anims = AppMenuCommon_GetTouchBarAnimFile(2);

    work->res[WIN_RECORD_RESOURCE_UI_PLTT] =
        CellActorSystem_LoadPlttRange(arc, pltt, vramType, 0x160, 0, 4, work->heapId);
    work->res[WIN_RECORD_RESOURCE_UI_CHARS] = CellActorSystem_LoadChars(arc, chars, FALSE, vramType, work->heapId);
    work->res[WIN_RECORD_RESOURCE_UI_CELLS] = CellActorSystem_LoadCellAnims(arc, cells, anims, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WinRecord_LoadTrainerResource(WinRecordWork *work, u32 vramType, u32 trainerClass) {
    ArcTool *arc = MakeTrainerGraphicArcHandle(work->heapId);

    work->res[WIN_RECORD_RESOURCE_TRAINER_PLTT] =
        TrainerGraphic_LoadCellActorPalette(arc, trainerClass, vramType, 0, work->heapId);
    work->res[WIN_RECORD_RESOURCE_TRAINER_CHARS] =
        TrainerGraphic_LoadCellActorChars(arc, trainerClass, vramType, work->heapId);
    work->res[WIN_RECORD_RESOURCE_TRAINER_CELLS] =
        TrainerGraphic_LoadCellActorCellAnims(trainerClass, 0, vramType, work->heapId);
    GFL_ArcToolFree(arc);
}

static void WinRecord_InitObj(WinRecordWork *work) {
    CellActorUnit *unit = WinRecordGraphic_GetCellActorUnit(work->graphic);

    WinRecord_LoadObjResource(work, 0, &sWinRecordObjResource);
    WinRecord_LoadUIResource(work, 0);
    WinRecord_LoadTrainerResource(work, 1, work->trainerClass);
    WinRecord_CreateActors(work, 0, sWinRecordScrollActors, &sWinRecordScrollActorResource);
    WinRecord_CreateActors(work, 0, sWinRecordButtonActors, &sWinRecordButtonActorResource);
    WinRecord_CreateActors(work, 1, sWinRecordTrainerActors, &sWinRecordTrainerActorResource);
    GFL_NetSetIconScreen(TRUE, work->heapId);
}

static void WinRecord_ExitObj(WinRecordWork *work) {
    int i;

    for (i = 0; i < WIN_RECORD_SCROLL_ACTOR_COUNT; i++) {
        CellActor_Delete(work->scrollActors[i]);
    }
    for (i = 0; i < WIN_RECORD_BUTTON_COUNT; i++) {
        CellActor_Delete(work->buttons[i]);
    }
    CellActor_Delete(work->trainer[0]);
    CellActorSystem_FreePltt(work->res[WIN_RECORD_RESOURCE_OBJ_PLTT]);
    CellActorSystem_FreeChars(work->res[WIN_RECORD_RESOURCE_OBJ_CHARS]);
    CellActorSystem_FreeCellAnims(work->res[WIN_RECORD_RESOURCE_OBJ_CELLS]);
    CellActorSystem_FreePltt(work->res[WIN_RECORD_RESOURCE_UI_PLTT]);
    CellActorSystem_FreeChars(work->res[WIN_RECORD_RESOURCE_UI_CHARS]);
    CellActorSystem_FreeCellAnims(work->res[WIN_RECORD_RESOURCE_UI_CELLS]);
    CellActorSystem_FreePltt(work->res[WIN_RECORD_RESOURCE_TRAINER_PLTT]);
    CellActorSystem_FreeChars(work->res[WIN_RECORD_RESOURCE_TRAINER_CHARS]);
    CellActorSystem_FreeCellAnims(work->res[WIN_RECORD_RESOURCE_TRAINER_CELLS]);
}

static void WinRecord_SetActorAnim(WinRecordWork *work, int kind, int index, int anim) {
    if (kind == WIN_RECORD_ACTOR_SCROLL) {
        if (index < WIN_RECORD_SCROLL_ACTOR_COUNT) {
            CellActor_SetSequence(work->scrollActors[index], anim);
            CellActor_SetAutoAnim(work->scrollActors[index], TRUE);
        }
    } else if (kind == WIN_RECORD_ACTOR_BUTTON) {
        if (index < WIN_RECORD_BUTTON_COUNT) {
            CellActor_SetSequence(work->buttons[index], anim);
            CellActor_SetAutoAnim(work->buttons[index], TRUE);
        }
    } else if (kind == WIN_RECORD_ACTOR_TRAINER) {
        if (index < WIN_RECORD_TRAINER_ACTOR_COUNT) {
            CellActor_SetSequence(work->trainer[index], anim);
            CellActor_SetAutoAnim(work->trainer[index], TRUE);
        }
    }
}

static void WinRecord_SetActorVisible(WinRecordWork *work, int kind, int index, BOOL visible) {
    if (kind == WIN_RECORD_ACTOR_SCROLL) {
        if (index < WIN_RECORD_SCROLL_ACTOR_COUNT) {
            CellActor_SetVisible(work->scrollActors[index], visible);
        }
    } else if (kind == WIN_RECORD_ACTOR_BUTTON) {
        if (index < WIN_RECORD_BUTTON_COUNT) {
            CellActor_SetVisible(work->buttons[index], visible);
        }
    } else if (kind == WIN_RECORD_ACTOR_TRAINER) {
        if (index < WIN_RECORD_TRAINER_ACTOR_COUNT) {
            CellActor_SetVisible(work->trainer[index], visible);
        }
    }
}

static BOOL WinRecord_IsActorAnimating(WinRecordWork *work, int kind, int index) {
    BOOL animating = TRUE;

    if (kind == WIN_RECORD_ACTOR_SCROLL) {
        if (index >= WIN_RECORD_SCROLL_ACTOR_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(work->scrollActors[index]) == FALSE) {
            animating = FALSE;
        }
    } else if (kind == WIN_RECORD_ACTOR_BUTTON) {
        if (index >= WIN_RECORD_BUTTON_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(work->buttons[index]) == FALSE) {
            animating = FALSE;
        }
    } else if (kind == WIN_RECORD_ACTOR_TRAINER) {
        if (index >= WIN_RECORD_TRAINER_ACTOR_COUNT) {
            return FALSE;
        }
        if (CellActor_IsAnimActive(work->trainer[index]) == FALSE) {
            animating = FALSE;
        }
    }
    return animating;
}

static void WinRecord_InitWindows(WinRecordWork *work) {
    int i;
    const WinRecordWindowData *data = sWinRecordWindows;
    ArcTool *arc;

    for (i = 0; i < WIN_RECORD_WINDOW_COUNT; i++) {
        if (data->bg == WIN_RECORD_TABLE_END) {
            break;
        }
        work->windows[i].window =
            BmpWindow_CreateDynamic(data->bg, data->x, data->y, data->width, data->height, data->palette, TRUE);
        BmpWindow_FlushMap(work->windows[i].window);
        GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(work->windows[i].window));
        data++;
    }
    arc = GFL_ArcSystemCreateFileHandle(ARCID_FONT, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 4, 0x100, 0x20, work->heapId);
    GFL_G2DIOLoadArcNCLRDefault(arc, 6, 0, 0x100, 0x20, work->heapId);
    GFL_ArcToolFree(arc);
    WinRecord_PrintMessage(work, 0, 1, 0, 0, 0);
    WinRecord_PrintTotal(work);
}

static void WinRecord_Print(WinRecordWork *work, int window, int x, int y, const StringBuf *stringBuffer, u32 align,
                            u16 color) {
    PrintStringAligned(&work->windows[window], work->printQueue, x, y, stringBuffer, work->font, color, align);
}

static void WinRecord_ExitWindows(WinRecordWork *work) {
    int i;

    for (i = 0; i < WIN_RECORD_WINDOW_COUNT; i++) {
        BmpWindow_Free(work->windows[i].window);
    }
}

static void WinRecord_PrintMessage(WinRecordWork *work, int window, u32 messageId, int x, int y, u32 align) {
    StringBuf *stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], messageId);

    WinRecord_Print(work, window, x, y, stringBuffer, align, 0x3c40);
    GFL_StringBufFree(stringBuffer);
}

static void WinRecord_PrintTotal(WinRecordWork *work) {
    // Unused, and only here for the layout of .rodata. As u16s it reads 1, 2, 0x22, 0x21 and 0x20, which may be the
    // messages the record prints
    static const u32 unused[] = { 0x00020001, 0x00210022, 0x00000020 };
    StringBuf *stringBuffer;
    StringBuf *name;
    StringBuf *format;
    StringBuf *number;

    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], WinRecord_Text_Name);
    WinRecord_Print(work, 1, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    name = GFL_StringBufCreate(64, work->heapId);
    textCopy(work->param->playerInfo->name, name);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, name, 0, 1, 2);
    stringBuffer = GFL_StringBufCreate(64, work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], WinRecord_Text_Empty_3);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    WinRecord_Print(work, 2, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(format);
    GFL_StringBufFree(name);
    GFL_StringBufFree(stringBuffer);

    stringBuffer = GFL_MessageDataLoadStringBufferNew(work->messageData[0], WinRecord_Text_TotalWins);
    WinRecord_Print(work, 3, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(stringBuffer);

    number = GFL_StringBufCreate(64, work->heapId);
    GFL_WordSetFormatNumber(number, work->totalWins, 4, 1, TRUE);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, number, 0, 1, 2);
    stringBuffer = GFL_StringBufCreate(64, work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], WinRecord_Text_Empty_2);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    WinRecord_Print(work, 4, 0, 0, stringBuffer, 0, 0x39e0);
    GFL_StringBufFree(format);
    GFL_StringBufFree(number);
    GFL_StringBufFree(stringBuffer);
}

static void WinRecord_InitTouch(WinRecordWork *work) {
    s16 i;
    TouchRect *rect = work->touchRects;

    for (i = 0; i < WIN_RECORD_TOUCH_RECT_COUNT; i++) {
        WinRecord_GetTouchRect(work, i, rect);
        rect++;
    }
    rect->top = TOUCH_RECT_END;
    rect->bottom = 0;
    rect->left = 0;
    rect->right = 0;
    if (work->flags & WIN_RECORD_FLAG_NO_SCROLL) {
        WinRecord_SetActorVisible(work, WIN_RECORD_ACTOR_SCROLL, 0, FALSE);
        WinRecord_SetActorVisible(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_UP, FALSE);
        WinRecord_SetActorVisible(work, WIN_RECORD_ACTOR_BUTTON, WIN_RECORD_BUTTON_DOWN, FALSE);
    }
}

static void WinRecord_InitWins(WinRecordWork *work) {
    int i;
    int count;
    int total;
    u16 wins;
    u32 gender = getTrainerGender(work->param->playerInfo);

    work->trainerClass = 0;
    if (gender == GENDER_FEMALE) {
        work->trainerClass = 1;
    }
    for (i = 0; i < WIN_RECORD_TOURNAMENT_COUNT; i++) {
        wins = WorldTournamentSave_GetCount(work->param->save, sWinRecordTournaments[i]);
        if (wins >= WIN_RECORD_MAX_WINS) {
            wins = WIN_RECORD_MAX_WINS;
        }
        work->wins[i] = wins;
    }
    count = 0;
    for (i = 0; i < WIN_RECORD_TOURNAMENT_COUNT; i++) {
        if (WinRecord_IsTournamentShown(work, sWinRecordTournaments[i]) == TRUE) {
            work->items[count] = i;
            count++;
        }
    }
    work->count = count;
    if (count <= WIN_RECORD_LIST_ROWS) {
        work->flags |= WIN_RECORD_FLAG_NO_SCROLL;
    }
    total = 0;
    for (i = 0; i < work->count; i++) {
        total += work->wins[work->items[i]];
    }
    if (total >= WIN_RECORD_MAX_WINS) {
        total = WIN_RECORD_MAX_WINS;
    }
    work->totalWins = total;
}

static void WinRecord_PressButton(WinRecordWork *work, int button) {
    WinRecord_SetActorAnim(work, WIN_RECORD_ACTOR_BUTTON, button, sWinRecordButtonAnims[button].pressed);
    work->flags |= 1 << button;
}

static void WinRecord_SequenceMain(WinRecordWork *work) {
    BOOL done = FALSE;

    WinRecord_UpdateButtons(work);
    if (WinRecord_ListResult(work, WinRecord_UpdateList(work))) {
        done = TRUE;
    }
    if (done == FALSE && WinRecord_TouchInput(work) == FALSE) {
        WinRecord_KeyInput(work);
    }
    WinRecord_UpdateScrollBar(work);
}

static BOOL WinRecord_KeyInput(WinRecordWork *work) {
    BOOL pressed = FALSE;
    BOOL result = FALSE;

    if (work->flags & WIN_RECORD_FLAG_END) {
        return FALSE;
    }
    if (work->flags & WIN_RECORD_FLAG_BUTTONS) {
        return FALSE;
    }
    if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) {
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_X);
        pressed = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_RETURN);
        pressed = TRUE;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    if (pressed == TRUE) {
        work->seq = WIN_RECORD_SEQUENCE_CLOSE;
        result = TRUE;
        work->flags |= WIN_RECORD_FLAG_KEYS;
    }
    return result;
}

static void WinRecord_GetTouchRect(WinRecordWork *work, int index, TouchRect *rect) {
    s16 i;
    s16 bounds[4];

    for (i = 0; i < 4; i++) {
        bounds[i] = work->rects[index][i];
    }
    bounds[2] += bounds[0];
    bounds[3] += bounds[1];
    for (i = 0; i < 4; i++) {
        if (bounds[i] < 0) {
            bounds[i] = 0;
        }
        if (bounds[i] > 255) {
            bounds[i] = 255;
        }
    }
    rect->left = bounds[0];
    rect->top = bounds[1];
    rect->right = bounds[2];
    rect->bottom = bounds[3];
}

static BOOL WinRecord_TouchInput(WinRecordWork *work) {
    int pressed = 0;
    int touched = GFL_HIDGetTouchPressedRect(work->touchRects);
    BOOL result = FALSE;

    if (work->flags & WIN_RECORD_FLAG_END) {
        return FALSE;
    }
    if (work->flags & WIN_RECORD_FLAG_BUTTONS) {
        return FALSE;
    }
    if (touched == WIN_RECORD_BUTTON_X) {
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_X);
        pressed = 2;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    } else if (touched == WIN_RECORD_BUTTON_RETURN) {
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_RETURN);
        pressed = 2;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    if (pressed) {
        result = TRUE;
        work->seq = WIN_RECORD_SEQUENCE_CLOSE;
    }
    return result;
}

static void WinRecord_UpdateButtons(WinRecordWork *work) {
    BOOL pressed = FALSE;
    s16 button = 0;

    if (work->flags & (1 << WIN_RECORD_BUTTON_X)) {
        button = WIN_RECORD_BUTTON_X;
        pressed = TRUE;
    } else if (work->flags & (1 << WIN_RECORD_BUTTON_RETURN)) {
        button = WIN_RECORD_BUTTON_RETURN;
        pressed = TRUE;
    }
    if (pressed == TRUE && WinRecord_IsActorAnimating(work, WIN_RECORD_ACTOR_BUTTON, button) == FALSE) {
        WinRecord_SetActorAnim(work, WIN_RECORD_ACTOR_BUTTON, button, sWinRecordButtonAnims[button].normal);
        work->flags &= ~(1 << button);
        if (button == WIN_RECORD_BUTTON_X || button == WIN_RECORD_BUTTON_RETURN) {
            work->flags |= WIN_RECORD_FLAG_END;
            if (button == WIN_RECORD_BUTTON_X) {
                work->flags |= WIN_RECORD_FLAG_X;
            } else if (button == WIN_RECORD_BUTTON_RETURN) {
                work->flags |= WIN_RECORD_FLAG_RETURN;
            }
        }
    }
}

static BOOL WinRecord_IsTournamentShown(WinRecordWork *work, int recordIndex) {
    BOOL shown = FALSE;

    if (work->param->open[recordIndex] == TRUE) {
        shown = TRUE;
    }
    // The save's count 18 is listed even when its tournament isn't open
    if (recordIndex == WORLD_TOURNAMENT_RECORD_DRIFTVEIL) {
        shown = TRUE;
    }
    return shown;
}

static void WinRecord_InitList(WinRecordWork *work) {
    FrameListSetup setup = sWinRecordListSetup;
    ArcTool *arc;
    int i;

    setup.work = work;
    WinRecord_FreeList(work);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_WIN_RECORD, work->heapId);
    GFL_BGSystemLoadArcNCGRStatic(arc, 3, 2, 0, 0, FALSE, work->heapId);
    setup.callbacks = &sWinRecordListCallbacks;
    setup.count = work->count;
    setup.cursorPos = 0;
    setup.scroll = 0;
    if (work->count <= WIN_RECORD_LIST_ROWS) {
        setup.touch = sWinRecordListTouchRectsNoScroll;
    }
    work->list = FrameList_Create(&setup, work->heapId);
    FrameList_LoadScreen(work->list, arc, 9, FALSE, 0);
    FrameList_LoadCursorPalette(work->list, arc, 0, 2, 2);
    GFL_ArcToolFree(arc);
    for (i = 0; i < setup.count; i++) {
        FrameList_AddItem(work->list, 0, sWinRecordTournamentNames[work->items[i]]);
    }
    work->flags &= ~WIN_RECORD_FLAG_LIST_PRINTED;
    if (FrameList_Draw(work->list) == FALSE) {
        work->flags |= WIN_RECORD_FLAG_LIST_PRINTED;
    }
    FrameList_SetShownRows(work->list, 7);
}

static u32 WinRecord_UpdateList(WinRecordWork *work) {
    u32 result = FRAMELIST_NONE;

    if (work->flags & WIN_RECORD_FLAG_LIST_DONE) {
        return result;
    }
    WinRecord_ListInput(work, TRUE);
    if (work->list != NULL) {
        result = FrameList_Main(work->list);
    }
    if (work->flags & WIN_RECORD_FLAG_NO_SCROLL) {
        work->flags |= WIN_RECORD_FLAG_LIST_DONE;
    }
    return result;
}

static int WinRecord_ListResult(WinRecordWork *work, u32 result) {
    int handled = FALSE;

    switch (result) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
    case 6:
        handled = 2;
        break;
    case FRAMELIST_PAGE_UP:
    case FRAMELIST_CURSOR_TOP:
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_UP);
        handled = TRUE;
        work->seq = WIN_RECORD_SEQUENCE_UP;
        break;
    case FRAMELIST_PAGE_DOWN:
    case FRAMELIST_CURSOR_BOTTOM:
        WinRecord_PressButton(work, WIN_RECORD_BUTTON_DOWN);
        handled = TRUE;
        work->seq = WIN_RECORD_SEQUENCE_DOWN;
        break;
    case FRAMELIST_JUMP_TOP:
    case FRAMELIST_JUMP_BOTTOM:
        handled = TRUE;
        break;
    case FRAMELIST_CURSOR_MOVE:
    case FRAMELIST_SCROLL:
        handled = TRUE;
        break;
    }
    if (handled == TRUE) {
        FrameList_SetShownRows(work->list, 7);
    }
    return handled;
}

static void WinRecord_FreeList(WinRecordWork *work) {
    if (work->list != NULL) {
        FrameList_Free(work->list);
        work->list = NULL;
    }
}

static void WinRecord_ListPrint(void *data, u32 index, PrintWindow *window, s16 y, BOOL firstBG) {
    WinRecordWork *work = data;

    WinRecord_PrintItem(work, index, window, work->messageData[0]);
}

static void WinRecord_ListSelect(void *data, u32 index, BOOL moved) {
}

static void WinRecord_ListScroll(void *data, s16 delta) {
}

static void WinRecord_PrintItem(WinRecordWork *work, u32 index, PrintWindow *window, MessageData *messageData) {
    PrintQueue *queue = FrameList_GetPrintQueue(work->list);

    WinRecord_PrintItemLine(work, window, queue, messageData, FrameList_GetValue(work->list, index), index);
}

static void WinRecord_PrintItemAt(WinRecordWork *work, PrintWindow *window, PrintQueue *queue, MessageData *messageData,
                                  u32 messageId, u16 color, int y, u32 index) {
    // The x of the tournament's name and of its wins
    static const u16 columns[] = { 0, 144 };
    StringBuf *stringBuffer;
    StringBuf *number;
    StringBuf *format;

    stringBuffer = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    PrintWindow_Print(window, queue, columns[0], y, stringBuffer, work->font, color);
    GFL_StringBufFree(stringBuffer);
    number = GFL_StringBufCreate(64, work->heapId);
    GFL_WordSetFormatNumber(number, work->wins[work->items[index]], 4, 1, TRUE);
    GFL_WordSetSetStringBuffer(work->wordSet, 0, number, 0, 1, 2);
    stringBuffer = GFL_StringBufCreate(64, work->heapId);
    format = GFL_MessageDataLoadStringBufferNew(work->messageData[0], WinRecord_Text_Empty_2);
    GFL_WordSetFormatStringBuffer(work->wordSet, stringBuffer, format);
    PrintWindow_Print(window, queue, columns[1], y, stringBuffer, work->font, color);
    GFL_StringBufFree(number);
    GFL_StringBufFree(format);
    GFL_StringBufFree(stringBuffer);
}

static void WinRecord_PrintItemLine(WinRecordWork *work, PrintWindow *window, PrintQueue *queue,
                                    MessageData *messageData, u32 messageId, u32 index) {
    WinRecord_PrintItemAt(work, window, queue, messageData, messageId, 0x39e0, 4, index);
}

static void WinRecord_UpdateScrollBar(WinRecordWork *work) {
    CellActorPosition pos;

    if (!(work->flags & WIN_RECORD_FLAG_NO_SCROLL)) {
        CellActor_GetSurfacePosition(work->scrollActors[0], &pos, 0);
        pos.y = FrameList_ClampBarPosition(work->list, pos.y);
        if (pos.y < 40) {
            pos.y = 40;
        } else if (pos.y > 152) {
            pos.y = 152;
        }
        CellActor_SetSurfacePosition(work->scrollActors[0], &pos, 0);
    }
}

static void WinRecord_ScrollBG(WinRecordWork *work) {
    // The speed of the scroll, and where it wraps around
    static const u16 scroll[] = { 0x40, 0x2000 };
    int y;

    work->bgScroll += scroll[0];
    if (work->bgScroll >= scroll[1]) {
        work->bgScroll = 0;
    }
    y = -(u8)(work->bgScroll >> 8);
    GFL_BGSystemMoveBGRequest(3, BG_MOVE_SET_Y, y);
    GFL_BGSystemMoveBGRequest(7, BG_MOVE_SET_Y, y);
}

static void WinRecord_ListInput(WinRecordWork *work, BOOL updated) {
    BOOL touch = GCTX_HIDIsUsingTouch();
    int pos;

    if (work->flags & WIN_RECORD_FLAG_NO_SCROLL) {
        if (updated == FALSE) {
            if (GCTX_HIDGetHeldKeys() & (PAD_KEY_LEFT | PAD_KEY_UP)) {
                FrameList_SetCursor(work->list, 0);
            } else if (GCTX_HIDGetHeldKeys() & (PAD_KEY_RIGHT | PAD_KEY_DOWN)) {
                pos = work->count - 1;
                if (pos < 0) {
                    pos = 0;
                } else if (pos >= WIN_RECORD_LIST_ROWS) {
                    pos = WIN_RECORD_LIST_ROWS - 1;
                }
                FrameList_SetCursor(work->list, pos);
            }
        }
    } else {
        if (touch == TRUE) {
            GCTX_HIDSetUsingTouch(FALSE);
        }
        if (updated == FALSE) {
            if (GCTX_HIDGetHeldKeys() & (PAD_KEY_LEFT | PAD_KEY_UP)) {
                FrameList_SetCursor(work->list, 0);
            } else if (GCTX_HIDGetHeldKeys() & (PAD_KEY_RIGHT | PAD_KEY_DOWN)) {
                FrameList_SetCursor(work->list, WIN_RECORD_LIST_ROWS - 1);
            }
        } else {
            if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
                FrameList_SetCursor(work->list, 0);
            } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
                FrameList_SetCursor(work->list, WIN_RECORD_LIST_ROWS - 1);
            }
        }
    }
}
