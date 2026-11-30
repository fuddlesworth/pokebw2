#include "types.h"
#include "app/pokemon_status/pokemon_status.h"
#include "constants/arc.h"
#include "constants/pokemon.h"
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
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"
#include "gfl/task/task_tcb_list.h"
#include "gfl/text/text_message_data.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/gx.h"
#include "nitro/hw.h"
#include "nitro/os.h"
#include "nnsys/g2d.h"
#include "pml/pml_move_reminder.h"
#include "pml/pml_move_tool.h"
#include "pml/pml_pokemon_graphic.h"
#include "pml/pml_pokemon_party.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_key_cursor.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_app_task_menu.h"
#include "system/ui/ui_bmp_menu_work.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_cursor_move.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_text_speed.h"
#include "system/ui/ui_wipe.h"
#include "system/ui/ui_word_set.h"
#include "text/system/move_learning.h"

// The move reminder's screen, which the move tutors' scripts show too: the Pokémon and its moves on the top screen,
// and on the touch screen the list of moves to pick from with the picked move's data. Replacing a move goes through
// the summary screen, which ends this screen's graphics and builds them again on return. The ROM has no name for this
// file; "waza_oshie_main.c" is a guess from "waza_oshie.c", the file of overlay 12 that allocates its parameter

#define RESOURCE_COUNT 9
#define TYPE_ICON_COUNT 8
#define LIST_ROWS 4
#define MOVE_END 0xffff
// What the info windows are drawn for when the cursor's row has no move
#define NO_MOVE 0xfffffffe

// The windows
// Windows 8, 10 and 12 are made but nothing is drawn in them
enum {
    WINDOW_POWER_LABEL = 2,
    WINDOW_ACCURACY_LABEL,
    WINDOW_POWER,
    WINDOW_ACCURACY,
    WINDOW_DESCRIPTION,
    WINDOW_MESSAGE,
    WINDOW_TEACH = 9,
    WINDOW_LIST = 11,
    WINDOW_TITLE = 13,
    WINDOW_KNOWN_MOVES,
    WINDOW_POKEMON,
    WINDOW_COUNT,
};

// The actors
// 5 to 7 are ACTOR_LIST_TYPE + 1 to 3; 9 to 11 are ACTOR_KNOWN_TYPE + 1 to 3
enum {
    ACTOR_ARROW_DOWN,
    ACTOR_ARROW_UP,
    ACTOR_CURSOR,
    ACTOR_CATEGORY,
    ACTOR_LIST_TYPE,
    ACTOR_KNOWN_TYPE = 8,
    ACTOR_POKEMON = 12,
    ACTOR_RETURN,
    ACTOR_COUNT,
};

// The cursor's positions: the list's rows, then
enum {
    POSITION_ROW_0,
    POSITION_ROW_1,
    POSITION_ROW_2,
    POSITION_ROW_3,
    POSITION_ARROW_DOWN,
    POSITION_ARROW_UP,
    POSITION_RETURN,
    POSITION_TEACH,
    POSITION_QUIT,
};

// The events of the messages' stream
enum {
    STREAM_EVENT_WAIT_SOUND = 1,
    STREAM_EVENT_WAIT_SOUND_ALT,
    STREAM_EVENT_PLAY_FORGET_SOUND,
    STREAM_EVENT_START_FANFARE,
    STREAM_EVENT_WAIT_FANFARE,
};

// The buttons shown once a move is picked by touch
enum {
    BUTTON_TEACH,
    BUTTON_QUIT,
};

// The sequences of the process
enum {
    SEQUENCE_FADE_WAIT,
    SEQUENCE_SELECT,
    SEQUENCE_MESSAGE,
    SEQUENCE_YES_NO_INIT,
    SEQUENCE_YES_NUMBER,
    SEQUENCE_SET_MOVE,
    SEQUENCE_FORGOT,
    SEQUENCE_STATUS_RESULT,
    SEQUENCE_FADE_OUT,
    SEQUENCE_END,
    SEQUENCE_STATUS_FADE_OUT,
    SEQUENCE_STATUS_CALL,
    SEQUENCE_STATUS_RETURN,
    SEQUENCE_DECIDE_WAIT,
    SEQUENCE_QUIT,
    SEQUENCE_MOVE_CHOSEN,
};

// The messages, which index a row of sMoveTutorMessages
enum {
    MESSAGE_SELECT,
    MESSAGE_LEARN,
    MESSAGE_QUIT,
    MESSAGE_LEARNED,
    MESSAGE_REPLACE,
    // "1, 2, and... Ta-da!"
    MESSAGE_FORGET,
    MESSAGE_FORGOT,
    MESSAGE_GIVE_UP,
    MESSAGE_NOT_LEARNED,
    MESSAGE_PAID,
    MESSAGE_FORGET_CONFIRM,
    MESSAGE_COUNT,
};

// The questions, which index sMoveTutorYesNoFuncs
enum {
    YES_NO_LEARN,
    YES_NO_QUIT,
    YES_NO_REPLACE,
    YES_NO_GIVE_UP,
    YES_NO_FORGET,
};

// What SEQUENCE_DECIDE_WAIT waits for
enum {
    DECIDE_ACTOR,
    DECIDE_BUTTON,
};

// How MoveTutor_PrintText places the text in its window
enum {
    ALIGN_LEFT,
    ALIGN_RIGHT,
    ALIGN_CENTER,
};

typedef struct {
    u32 type;
    BOOL dirty;
} MoveTutorTypeIcon;

// What SEQUENCE_DECIDE_WAIT waits for: an actor's animation or a button's flash, and the sequence that follows
typedef struct {
    u8 padding00[6]; // Never read or written; six bytes before index
    u16 index;
    u16 seq;
    u16 type;
} MoveTutorDecide;

typedef struct {
    MoveReminderProcessData *param;
    BmpWindow *windows[WINDOW_COUNT];
    MessageData *messageData;
    WordSet *wordSet;
    StringBuf *stringBuffer;
    StringBuf *ppLabel;
    StringBuf *ppFormat;
    ListMenuOption *moveList;
    u32 padding5C; // Never read or written
    Font *font;
    TCBExManager *tcbManager;
    TCB *vblankTcb;
    PrintStream *stream;
    u32 chars[RESOURCE_COUNT];
    u32 palettes[RESOURCE_COUNT];
    u32 cellAnims[RESOURCE_COUNT];
    u32 paddingDC[RESOURCE_COUNT]; // Never read or written; a fourth resource array, which nothing loads
    CellActorUnit *unit;
    CellActor *actors[ACTOR_COUNT];
    ArcTool *commonArc;
    // The type icons whose characters the next VBlank loads
    MoveTutorTypeIcon typeIcons[TYPE_ICON_COUNT];
    PokemonStatusParam status;
    u8 padding1A8[8]; // Never read or written; eight bytes before nextSequence
    u32 nextSequence;
    u32 padding1B4; // Never read or written
    u8 moveCount;
    u8 padding1B9; // Never read or written
    u8 yesNumber;
    u8 unk1BB; // Cleared in MoveTutor_InitList, never read
    u8 unk1BC; // Set to the cursor's row in MoveTutor_InitList, never read
    void *screenBuffer;
    NNSG2dScreenData *screen;
    CursorMove *cursor;
    u16 previousPosition;
    u16 buttonsShown;
    MoveTutorDecide decide;
    AppTaskMenuResource *menuResource;
    AppTaskMenu *menu;
    AppTaskMenuItem buttonItems[2];
    AppTaskMenuItem yesNoItems[2];
    u32 padding214; // Never read or written
    PrintQueue *printQueue;
    KeyCursor *keyCursor;
    AppTaskMenuWindow *buttons[2];
} MoveTutorWork;

typedef struct {
    u32 msg;
    u32 type;
} MoveTutorMenuItem;

typedef u32 (*MoveTutorYesNoFunction)(MoveTutorWork *work);

typedef struct {
    MoveTutorYesNoFunction yes;
    MoveTutorYesNoFunction no;
} MoveTutorYesNoFuncs;

typedef struct {
    u32 bg;
    u32 x;
    u32 y;
    u32 width;
    u32 height;
    u32 palette;
    u32 charOffset;
} MoveTutorWindowData;

typedef struct {
    s16 x;
    s16 y;
    u16 padding04; // No code reads it
    u16 sequence;
    u32 priority;
    u32 padding0C; // No code reads it
    u32 surface;
    // Indices of the work's resources
    u32 chars;
    u32 palette;
    u32 cellAnims;
    u32 padding20; // No code reads it
    u32 bgPriority;
    u32 padding28; // No code reads it
} MoveTutorActorData;

static BOOL MoveTutorProc_Init(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MoveTutorProc_Main(GameProc *proc, u32 *state, void *param, void *work);
static BOOL MoveTutorProc_Exit(GameProc *proc, u32 *state, void *param, void *work);
static void MoveTutor_InitMenu(MoveTutorWork *work);
static void MoveTutor_FreeMenu(MoveTutorWork *work);
static void MoveTutor_UpdateButtons(MoveTutorWork *work);
static void MoveTutor_InitScreen(MoveTutorWork *work);
static void MoveTutor_FreeScreen(MoveTutorWork *work);
static void MoveTutor_VBlank(TCB *tcb, void *data);
static void MoveTutor_SetVRAMBanks(void);
static void MoveTutor_InitBG(void);
static void MoveTutor_FreeBG(void);
static void MoveTutor_LoadBG(MoveTutorWork *work, ArcTool *arc);
static void MoveTutor_FreeScreenBuffer(MoveTutorWork *work);
static void MoveTutor_InitWindows(MoveTutorWork *work);
static void MoveTutor_FreeWindows(MoveTutorWork *work);
static void MoveTutor_InitMessage(MoveTutorWork *work);
static void MoveTutor_FreeMessage(MoveTutorWork *work);
static u32 MoveTutor_SequenceFadeWait(MoveTutorWork *work);
static u32 MoveTutor_SequenceSelect(MoveTutorWork *work);
static u32 MoveTutor_SequenceMessage(MoveTutorWork *work);
static u32 MoveTutor_SequenceYesNoInit(MoveTutorWork *work);
static u32 MoveTutor_SequenceYesNumber(MoveTutorWork *work);
static u32 MoveTutor_SequenceSetMove(MoveTutorWork *work);
static u32 MoveTutor_SequenceForgot(MoveTutorWork *work);
static u32 MoveTutor_SequenceStatusResult(MoveTutorWork *work);
static u32 MoveTutor_SequenceFadeOut(MoveTutorWork *work);
static void MoveTutor_DrawCursorMoveInfo(MoveTutorWork *work);
static void MoveTutor_PrintText(MoveTutorWork *work, u32 window, Font *font, u16 color, u32 align, u8 y);
static void MoveTutor_FormatNumber(MoveTutorWork *work, u32 msg, u32 number, u32 digits, u8 pad);
static void MoveTutor_DrawText(MoveTutorWork *work);
static u32 MoveTutor_CountMoves(MoveTutorWork *work);
static void MoveTutor_DrawListRow(MoveTutorWork *work, u8 scroll, u8 row);
static void MoveTutor_DrawList(MoveTutorWork *work);
static void MoveTutor_InitList(MoveTutorWork *work);
static void MoveTutor_FreeList(MoveTutorWork *work);
static void MoveTutor_DrawMoveInfo(MoveTutorWork *work, u32 move);
static void MoveTutor_FormatMessage(MoveTutorWork *work, u32 msg);
static u16 MoveTutor_GetCursorMove(MoveTutorWork *work);
static u16 MoveTutor_GetReplacedMove(MoveTutorWork *work);
static void MoveTutor_PrintMessage(MoveTutorWork *work, u32 msg);
static void MoveTutor_ClearMessage(MoveTutorWork *work);
static BOOL MoveTutor_StreamCallback(u32 event);
static u8 MoveTutor_CountKnownMoves(MoveTutorWork *work);
static u32 MoveTutor_LearnYes(MoveTutorWork *work);
static u32 MoveTutor_LearnNumber(MoveTutorWork *work);
static u32 MoveTutor_QuitYes(MoveTutorWork *work);
static u32 MoveTutor_QuitNumber(MoveTutorWork *work);
static u32 MoveTutor_ReplaceYes(MoveTutorWork *work);
static u32 MoveTutor_ReplaceNumber(MoveTutorWork *work);
static u32 MoveTutor_GiveUpYes(MoveTutorWork *work);
static u32 MoveTutor_GiveUpNumber(MoveTutorWork *work);
static u32 MoveTutor_ForgetYes(MoveTutorWork *work);
static u32 MoveTutor_ForgetNumber(MoveTutorWork *work);
static void MoveTutor_InitActorSystem(MoveTutorWork *work);
static void MoveTutor_FreeActors(MoveTutorWork *work);
static void MoveTutor_LoadActorResources(MoveTutorWork *work, ArcTool *arc);
static void MoveTutor_ReplaceChars(ArcTool *arc, u32 chars, u32 fileId, BOOL compressed, HeapID heapId);
static void MoveTutor_SetKnownMoveType(MoveTutorWork *work, u16 move, u16 index);
static void MoveTutor_LoadTypeIcons(MoveTutorWork *work);
static void MoveTutor_UpdateListTypes(MoveTutorWork *work);
static void MoveTutor_SetCategory(MoveTutorWork *work, u16 move);
static void MoveTutor_InitActors(MoveTutorWork *work, ArcTool *arc);
static void MoveTutor_SetCursorActor(MoveTutorWork *work, u8 pos, u32 unused);
static u32 MoveTutor_SequenceStatusFadeOut(MoveTutorWork *work);
static u32 MoveTutor_SequenceStatusCall(MoveTutorWork *work);
static u32 MoveTutor_SequenceStatusReturn(MoveTutorWork *work);
static void MoveTutor_InitCursor(MoveTutorWork *work);
static void MoveTutor_FreeCursor(MoveTutorWork *work);
static void MoveTutor_CursorDummy(void *data, int pos, int previousPosition);
static void MoveTutor_CursorMove(void *data, int pos, int previousPosition);
static void MoveTutor_CursorTouch(void *data, int pos, int previousPosition);
static void MoveTutor_ShowButtons(MoveTutorWork *work, BOOL show);
static BOOL MoveTutor_AreButtonsShown(MoveTutorWork *work);
static void MoveTutor_UpdateArrowPositions(MoveTutorWork *work);
static void MoveTutor_AnimateArrows(MoveTutorWork *work, int direction);
static void MoveTutor_InitArrows(MoveTutorWork *work);
static u32 MoveTutor_DecideActor(MoveTutorWork *work, u16 seq);
static u32 MoveTutor_DecideTeach(MoveTutorWork *work, u16 seq);
static u32 MoveTutor_DecideQuit(MoveTutorWork *work, u16 seq);
static u32 MoveTutor_SequenceDecideWait(MoveTutorWork *work);
static u32 MoveTutor_SequenceQuit(MoveTutorWork *work);
static u32 MoveTutor_SequenceMoveChosen(MoveTutorWork *work);
static void MoveTutor_SetDimmed(BOOL dimmed);

// BmpWindow_ClearScreenNow with the screen copied at the next VBlank
static inline void MoveTutor_ClearWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemQueueScriptLoad(BmpWindow_GetBGIndex(window));
}

const GameProcFunctions MoveTutorProcFunctions = { MoveTutorProc_Init, MoveTutorProc_Main, MoveTutorProc_Exit };

// The tables are declared in the order that gives the ROM's .rodata, with those of the actors and the cursor ahead
// of the functions that read them

// clang-format off
static const BGSystemVRAMConfig sMoveTutorVRAMConfig = {
    GX_VRAM_BG_128_B,
    GX_VRAM_BGEXTPLTT_NONE,
    GX_VRAM_SUB_BG_128_C,
    GX_VRAM_SUB_BGEXTPLTT_NONE,
    GX_VRAM_OBJ_64_E,
    GX_VRAM_OBJEXTPLTT_NONE,
    GX_VRAM_SUB_OBJ_128_D,
    GX_VRAM_SUB_OBJEXTPLTT_NONE,
    GX_VRAM_TEX_0_A,
    GX_VRAM_TEXPLTT_0_F,
    GX_OBJVRAMMODE_CHAR_1D_64K,
    GX_OBJVRAMMODE_CHAR_1D_64K,
};

// clang-format on

static const MoveTutorMenuItem sMoveTutorButtonItems[2] = {
    { MoveLearning_Text_Teach, 0 },
    { MoveLearning_Text_Quit, APP_TASKMENU_ITEM_RETURN },
};

static const MoveTutorMenuItem sMoveTutorYesNoItems[2] = {
    { MoveLearning_Text_Yes, 0 },
    { MoveLearning_Text_No, 0 },
};

// clang-format off
static const MoveTutorWindowData sMoveTutorMainWindows[WINDOW_COUNT] = {
    { 2, 0, 25, 1, 1, 0, 0 },      { 6, 0, 25, 1, 1, 0, 0 },       { 6, 8, 6, 6, 2, 15, 43 },
    { 6, 19, 6, 8, 2, 15, 55 },    { 6, 14, 6, 3, 2, 15, 71 },     { 6, 27, 6, 3, 2, 15, 77 },
    { 6, 1, 0, 30, 6, 15, 83 },    { 4, 2, 19, 27, 4, 14, 263 },   { 6, 1, 0, 30, 3, 15, 371 },
    { 6, 17, 21, 6, 3, 15, 461 },  { 6, 25, 21, 6, 3, 15, 479 },   { 6, 8, 9, 21, 11, 15, 497 },
    { 4, 23, 13, 7, 4, 14, 728 },  { 2, 1, 0, 20, 3, 15, 1 },      { 2, 7, 5, 11, 16, 15, 61 },
    { 2, 21, 4, 9, 8, 15, 237 },
};

// clang-format on

// The messages, by the parameter's mode
static const u32 sMoveTutorMessages[2][MESSAGE_COUNT] = {
    {
        MoveLearning_Text_Empty,
        MoveLearning_Text_Empty_2,
        MoveLearning_Text_Empty_3,
        MoveLearning_Text_Learned,
        MoveLearning_Text_WantsLearnMoveHowever,
        MoveLearning_Text_12TaDa,
        MoveLearning_Text_LearnedHowUse,
        MoveLearning_Text_GiveUpLearningMove,
        MoveLearning_Text_DidNotLearn,
        MoveLearning_Text_Empty_4,
        MoveLearning_Text_Empty_5,
    },
    {
        MoveLearning_Text_WhichMoveShouldRemember,
        MoveLearning_Text_ShouldMoveRemembered,
        MoveLearning_Text_GiveUpTryingMake,
        MoveLearning_Text_RememberedMove,
        MoveLearning_Text_WantsRememberMoveBut,
        MoveLearning_Text_12TaDa_2,
        MoveLearning_Text_RememberedMove_2,
        MoveLearning_Text_GiveUpMakingPokemon,
        MoveLearning_Text_DidNotRememberMove,
        MoveLearning_Text_HandedOverOneHeart,
        MoveLearning_Text_OkForgetMove,
    },
};

// clang-format off
static const MoveTutorYesNoFuncs sMoveTutorYesNoFuncs[5] = {
    { MoveTutor_LearnYes, MoveTutor_LearnNumber },
    { MoveTutor_QuitYes, MoveTutor_QuitNumber },
    { MoveTutor_ReplaceYes, MoveTutor_ReplaceNumber },
    { MoveTutor_GiveUpYes, MoveTutor_GiveUpNumber },
    { MoveTutor_ForgetYes, MoveTutor_ForgetNumber },
};

// clang-format on

static const CellActorSystemSetup sMoveTutorActorSystemSetup = { 0, 0, 0, 512, 4, 124, 4, 124, 0, 9, 5, 6, 32, 16, 16 };

static BOOL MoveTutorProc_Init(GameProc *proc, u32 *state, void *param, void *data) {
    MoveTutorWork *work;

    GFL_HeapCreateChild(HEAPID_USER, HEAPID_MOVE_TUTOR, 0x50000);
    work = GFL_ProcInitSubsystem(proc, sizeof(MoveTutorWork), HEAPID_MOVE_TUTOR);
    MI_CpuFill8(work, 0, sizeof(MoveTutorWork));
    work->param = param;
    work->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, HEAPID_MOVE_TUTOR);
    work->tcbManager = GFL_TCBExManagerCreate(HEAPID_MOVE_TUTOR, HEAPID_MOVE_TUTOR, 32, 32);
    MoveTutor_InitScreen(work);
    MoveTutor_SetCursorActor(work, work->param->cursorPos, 3);
    work->nextSequence = SEQUENCE_SELECT;
    GFL_NetSetIconScreen(TRUE, HEAPID_MOVE_TUTOR);
    return TRUE;
}

static BOOL MoveTutorProc_Main(GameProc *proc, u32 *state, void *param, void *data) {
    MoveTutorWork *work = data;

    switch (*state) {
    case SEQUENCE_FADE_WAIT:
        *state = MoveTutor_SequenceFadeWait(work);
        break;
    case SEQUENCE_SELECT:
        *state = MoveTutor_SequenceSelect(work);
        break;
    case SEQUENCE_MESSAGE:
        *state = MoveTutor_SequenceMessage(work);
        break;
    case SEQUENCE_YES_NO_INIT:
        *state = MoveTutor_SequenceYesNoInit(work);
        break;
    case SEQUENCE_YES_NUMBER:
        *state = MoveTutor_SequenceYesNumber(work);
        break;
    case SEQUENCE_SET_MOVE:
        *state = MoveTutor_SequenceSetMove(work);
        break;
    case SEQUENCE_FORGOT:
        *state = MoveTutor_SequenceForgot(work);
        break;
    case SEQUENCE_STATUS_RESULT:
        *state = MoveTutor_SequenceStatusResult(work);
        break;
    case SEQUENCE_FADE_OUT:
        *state = MoveTutor_SequenceFadeOut(work);
        break;
    case SEQUENCE_END:
        return TRUE;
    case SEQUENCE_STATUS_FADE_OUT:
        *state = MoveTutor_SequenceStatusFadeOut(work);
        break;
    case SEQUENCE_STATUS_CALL:
        *state = MoveTutor_SequenceStatusCall(work);
        return FALSE;
    case SEQUENCE_STATUS_RETURN:
        *state = MoveTutor_SequenceStatusReturn(work);
        return FALSE;
    case SEQUENCE_DECIDE_WAIT:
        *state = MoveTutor_SequenceDecideWait(work);
        break;
    case SEQUENCE_QUIT:
        *state = MoveTutor_SequenceQuit(work);
        break;
    case SEQUENCE_MOVE_CHOSEN:
        *state = MoveTutor_SequenceMoveChosen(work);
        break;
    }
    MoveTutor_UpdateButtons(work);
    CellActorSystem_Draw();
    GFL_TCBExManagerUpdate(work->tcbManager);
    PrintQueue_Main(work->printQueue);
    return FALSE;
}

static BOOL MoveTutorProc_Exit(GameProc *proc, u32 *state, void *param, void *data) {
    MoveTutorWork *work = data;

    MoveTutor_FreeScreen(work);
    GFL_TCBExManagerFree(work->tcbManager);
    GFL_FontFree(work->font);
    GFL_ProcReleaseSubsystem(proc);
    GFL_HeapDelete(HEAPID_MOVE_TUTOR);
    return TRUE;
}

static void MoveTutor_InitMenu(MoveTutorWork *data) {
    int i;

    data->printQueue = PrintQueue_CreateDefault(HEAPID_MOVE_TUTOR);
    data->menuResource = AppTaskMenuResource_Create(4, 10, data->font, data->printQueue, HEAPID_MOVE_TUTOR);
    for (i = 0; i < 2; i++) {
        data->buttonItems[i].str = GFL_MessageDataLoadStringBufferNew(data->messageData, sMoveTutorButtonItems[i].msg);
        data->buttonItems[i].color = PRINT_COLOR(14, 15, 3);
        data->buttonItems[i].type = sMoveTutorButtonItems[i].type;
    }
    for (i = 0; i < 2; i++) {
        data->yesNoItems[i].str = GFL_MessageDataLoadStringBufferNew(data->messageData, sMoveTutorYesNoItems[i].msg);
        data->yesNoItems[i].color = PRINT_COLOR(14, 15, 3);
        data->yesNoItems[i].type = sMoveTutorYesNoItems[i].type;
    }
    data->buttons[BUTTON_TEACH] = NULL;
    data->buttons[BUTTON_QUIT] = NULL;
}

static void MoveTutor_FreeMenu(MoveTutorWork *data) {
    MoveTutor_ShowButtons(data, FALSE);
    GFL_StringBufFree(data->buttonItems[0].str);
    GFL_StringBufFree(data->buttonItems[1].str);
    GFL_StringBufFree(data->yesNoItems[0].str);
    GFL_StringBufFree(data->yesNoItems[1].str);
    AppTaskMenuResource_Free(data->menuResource);
    PrintQueue_Free(data->printQueue);
}

static void MoveTutor_UpdateButtons(MoveTutorWork *data) {
    if (data->buttons[BUTTON_TEACH] != NULL) {
        AppTaskMenuWindow_Update(data->buttons[BUTTON_TEACH]);
        AppTaskMenuWindow_Update(data->buttons[BUTTON_QUIT]);
    }
}

static void MoveTutor_InitScreen(MoveTutorWork *data) {
    ArcTool *arc;

    GFL_BGSystemDisableAllA();
    GFL_BGSystemDisableAllB();
    GX_SetVisiblePlane(0);
    GXS_SetVisiblePlane(0);
    arc = GFL_ArcSystemCreateFileHandle(ARCID_MOVE_TUTOR, HEAPID_MOVE_TUTOR);
    MoveTutor_SetVRAMBanks();
    MoveTutor_InitBG();
    MoveTutor_LoadBG(data, arc);
    MoveTutor_InitActors(data, arc);
    MoveTutor_InitMessage(data);
    MoveTutor_InitWindows(data);
    MoveTutor_InitList(data);
    MoveTutor_DrawCursorMoveInfo(data);
    MoveTutor_DrawText(data);
    MoveTutor_InitCursor(data);
    MoveTutor_InitArrows(data);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_MOVE_TUTOR);
    GFL_BGSystemSetDisplayLayout(1);
    data->vblankTcb = GFL_VBlankTCBAdd(MoveTutor_VBlank, data, 16);
    GFL_ArcToolFree(arc);
    MoveTutor_InitMenu(data);
}

static void MoveTutor_FreeScreen(MoveTutorWork *data) {
    MoveTutor_FreeMenu(data);
    MoveTutor_FreeCursor(data);
    MoveTutor_FreeList(data);
    MoveTutor_FreeWindows(data);
    MoveTutor_FreeScreenBuffer(data);
    MoveTutor_FreeBG();
    MoveTutor_FreeMessage(data);
    MoveTutor_FreeActors(data);
    GFL_TCBRemove(data->vblankTcb);
}

static void MoveTutor_VBlank(TCB *tcb, void *data) {
    MoveTutor_LoadTypeIcons(data);
    GFL_BGSystemUpdate();
    CellActorSystem_VBlank();
    OS_SetIrqCheckFlag(OS_IE_V_BLANK);
}

static void MoveTutor_SetVRAMBanks(void) {
    GFL_BGSystemSetVRAMBanks(&sMoveTutorVRAMConfig);
}

static void MoveTutor_InitBG(void) {
    GFL_BGSystemCreate(HEAPID_MOVE_TUTOR);
    BmpWindow_InitAllocator(HEAPID_MOVE_TUTOR);
    {
        BGSystemLCDConfig config = { GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BGMODE_0, GX_BG0_AS_3D };

        GFL_BGSystemSetLCDConfig(&config);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(2, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(2);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x08000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          3,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(3, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(3);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf800),
                          GX_BG_CHARBASE(0x00000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          0,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(4, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(4);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xf000),
                          GX_BG_CHARBASE(0x18000),
                          0x8000,
                          GX_BG_EXTPLTT_01,
                          2,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(6, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(6);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x800,
                          0,
                          BGRES_256x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xc000),
                          GX_BG_CHARBASE(0x08000),
                          0x4000,
                          GX_BG_EXTPLTT_01,
                          2,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(5, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(5);
    }
    {
        BGSetup setup = { 0,
                          0,
                          0x1000,
                          0,
                          BGRES_512x256,
                          GX_BG_COLORMODE_16,
                          GX_BG_SCRBASE(0xe000),
                          GX_BG_CHARBASE(0x10000),
                          0x2000,
                          GX_BG_EXTPLTT_01,
                          3,
                          0,
                          FALSE };

        GFL_BGSystemCreateBG(7, &setup, BGMODE_TEXT);
        GFL_BGSystemClearScript(7);
    }
    GFL_BGSystemSetBGEnabled(2, TRUE);
    GFL_BGSystemSetBGEnabled(3, TRUE);
    GFL_BGSystemSetBGEnabled(4, TRUE);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GFL_BGSystemSetBGEnabled(6, TRUE);
    GFL_BGSystemSetBGEnabled(7, TRUE);
    GFL_BGSystemClearCharCore(2, 0x20, 0, HEAPID_MOVE_TUTOR);
    GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_MOVE_TUTOR);
    GFL_BGSystemClearCharCore(5, 0x20, 0, HEAPID_MOVE_TUTOR);
    GFL_BGSystemClearCharCore(2, 0x20, 0, HEAPID_MOVE_TUTOR);
    GFL_BGSystemClearCharCore(4, 0x20, 0, HEAPID_MOVE_TUTOR);
    G2_BlendNone();
    G2S_BlendNone();
}

static void MoveTutor_FreeBG(void) {
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_BG0 | GX_PLANEMASK_BG2 | GX_PLANEMASK_BG3 | GX_PLANEMASK_OBJ, FALSE);
    GFL_BGSystemReleaseBG(5);
    GFL_BGSystemReleaseBG(7);
    GFL_BGSystemReleaseBG(6);
    GFL_BGSystemReleaseBG(4);
    GFL_BGSystemReleaseBG(3);
    GFL_BGSystemReleaseBG(2);
    GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    GFL_BGSystemFree();
}

static void MoveTutor_LoadBG(MoveTutorWork *data, ArcTool *arc) {
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 3, 0, 0, FALSE, HEAPID_MOVE_TUTOR);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 4, 3, 0, 0x800, FALSE, HEAPID_MOVE_TUTOR);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 0, 0, 0, HEAPID_MOVE_TUTOR);
    GFL_BGSystemLoadArcNCGRStatic(arc, 1, 7, 0, 0, FALSE, HEAPID_MOVE_TUTOR);
    loadBGScreenToVramByFileNoReserveNegAlign(arc, 2, 7, 0, 0x800, FALSE, HEAPID_MOVE_TUTOR);
    GFL_G2DIOLoadArcNCLRDefault(arc, 0, 4, 0, 0, HEAPID_MOVE_TUTOR);
    data->screenBuffer = GFL_G2DIOReadNSCRArc(arc, 3, FALSE, &data->screen, HEAPID_MOVE_TUTOR);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 14 * 0x20, 0x20, HEAPID_MOVE_TUTOR);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 0, 15 * 0x20, 0x20, HEAPID_MOVE_TUTOR);
    GFL_BGSystemLoadNCLRDefault(ARCID_FONT, 5, 4, 15 * 0x20, 0x20, HEAPID_MOVE_TUTOR);
    LoadSystemMessageBox(4, 1, 13, 0, HEAPID_MOVE_TUTOR);
}

static void MoveTutor_FreeScreenBuffer(MoveTutorWork *data) {
    GFL_HeapFree(data->screenBuffer);
}

static void MoveTutor_InitWindows(MoveTutorWork *data) {
    u32 i;

    for (i = 0; i < WINDOW_COUNT; i++) {
        data->windows[i] = BmpWindow_CreateDynamic(
            sMoveTutorMainWindows[i].bg, sMoveTutorMainWindows[i].x, sMoveTutorMainWindows[i].y,
            sMoveTutorMainWindows[i].width, sMoveTutorMainWindows[i].height, sMoveTutorMainWindows[i].palette, 1);
        GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[i]), 0);
    }
    MoveTutor_ClearWindow(data->windows[WINDOW_TEACH]);
    data->keyCursor = KeyCursor_Create(15, TRUE, TRUE, HEAPID_MOVE_TUTOR);
}

static void MoveTutor_FreeWindows(MoveTutorWork *data) {
    u32 i;

    KeyCursor_Free(data->keyCursor);
    for (i = 0; i < WINDOW_COUNT; i++) {
        BmpWindow_Free(data->windows[i]);
    }
    BmpWindow_FreeAllocator();
}

static void MoveTutor_InitMessage(MoveTutorWork *data) {
    data->messageData =
        GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_LEARNING, HEAPID_MOVE_TUTOR);
    data->wordSet = GFL_WordSetSystemCreateDefault(HEAPID_MOVE_TUTOR);
    data->stringBuffer = GFL_StringBufCreate(0x100, HEAPID_MOVE_TUTOR);
    data->ppLabel = GFL_MessageDataLoadStringBufferNew(data->messageData, MoveLearning_Text_Pp);
    data->ppFormat = GFL_MessageDataLoadStringBufferNew(data->messageData, MoveLearning_Text_Empty_12);
}

static void MoveTutor_FreeMessage(MoveTutorWork *data) {
    GFL_MessageDataFree(data->messageData);
    GFL_WordSetSystemFree(data->wordSet);
    GFL_StringBufFree(data->stringBuffer);
    GFL_StringBufFree(data->ppLabel);
    GFL_StringBufFree(data->ppFormat);
}

static u32 MoveTutor_SequenceFadeWait(MoveTutorWork *data) {
    if (GFL_WipeIsFinished() == TRUE) {
        return data->nextSequence;
    }
    return SEQUENCE_FADE_WAIT;
}

static u32 MoveTutor_SequenceSelect(MoveTutorWork *data) {
    u32 pos;

    data->previousPosition = CursorMove_GetPosition(data->cursor);
    pos = CursorMove_Update(data->cursor);
    switch (pos) {
    case POSITION_ROW_0:
    case POSITION_ROW_1:
    case POSITION_ROW_2:
    case POSITION_ROW_3:
        if (!GFL_HIDIsTouchPressed()) {
            if (data->param->scroll + pos < data->moveCount) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                return MoveTutor_SequenceMoveChosen(data);
            }
        } else {
            if (data->param->scroll + pos < data->moveCount) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
        }
        break;
    case POSITION_RETURN:
    case POSITION_QUIT:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        if (MoveTutor_AreButtonsShown(data)) {
            return MoveTutor_DecideQuit(data, SEQUENCE_QUIT);
        }
        return MoveTutor_DecideActor(data, SEQUENCE_QUIT);
    case CURSOR_MOVE_CANCEL:
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        MoveTutor_ShowButtons(data, FALSE);
        return MoveTutor_DecideActor(data, SEQUENCE_QUIT);
    case POSITION_TEACH:
        if (MoveTutor_AreButtonsShown(data)) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            return MoveTutor_DecideTeach(data, SEQUENCE_MOVE_CHOSEN);
        }
        break;
    case CURSOR_MOVE_EDGE_UP:
        if (data->param->scroll != 0) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            data->param->scroll--;
            MoveTutor_DrawMoveInfo(data, MoveTutor_GetCursorMove(data));
            MoveTutor_DrawList(data);
            MoveTutor_UpdateArrowPositions(data);
            MoveTutor_AnimateArrows(data, -1);
        }
        break;
    case CURSOR_MOVE_NONE:
    case CURSOR_MOVE_MOVED:
    case CURSOR_MOVE_CURSOR_ON:
        break;
    }
    return SEQUENCE_SELECT;
}

static u32 MoveTutor_SequenceMessage(MoveTutorWork *data) {
    u32 state = PrintStream_GetState(data->stream);

    KeyCursor_Update(data->keyCursor, data->stream, data->windows[WINDOW_MESSAGE]);
    if (state == PRINT_STREAM_RUNNING) {
        if (GCTX_HIDGetHeldKeys() & PAD_BUTTON_A) {
            PrintStream_SkipWait(data->stream, 0);
        }
    } else if (state == PRINT_STREAM_DONE) {
        PrintStream_Delete(data->stream);
        return data->nextSequence;
    } else if (state == PRINT_STREAM_PAUSED) {
        if ((GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) || GFL_HIDIsTouchPressed()) {
            PrintStream_Continue(data->stream);
            GFL_SoundSEPlay(SEQ_SE_MESSAGE);
        }
    }
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_SequenceYesNoInit(MoveTutorWork *data) {
    AppTaskMenuInit init;

    init.heapId = HEAPID_MOVE_TUTOR;
    init.itemCount = 2;
    init.items = data->yesNoItems;
    init.positionType = APP_TASKMENU_POSITION_TOP_LEFT;
    init.x = 21;
    init.y = 8;
    init.width = 10;
    init.height = 3;
    data->menu = AppTaskMenu_Create(&init, data->menuResource);
    MoveTutor_SetDimmed(TRUE);
    return SEQUENCE_YES_NUMBER;
}

static u32 MoveTutor_SequenceYesNumber(MoveTutorWork *data) {
    u32 seq = SEQUENCE_YES_NUMBER;

    if (AppTaskMenu_IsFlashFinished(data->menu)) {
        if (AppTaskMenu_GetCursorPosition(data->menu) == 0) {
            seq = sMoveTutorYesNoFuncs[data->yesNumber].yes(data);
        } else {
            seq = sMoveTutorYesNoFuncs[data->yesNumber].no(data);
        }
        MoveTutor_SetDimmed(FALSE);
    }
    AppTaskMenu_Update(data->menu);
    if (seq != SEQUENCE_YES_NUMBER) {
        AppTaskMenu_Free(data->menu);
    }
    return seq;
}

static u32 MoveTutor_SequenceSetMove(MoveTutorWork *data) {
    PokemonParty_SetParam(data->param->pkm, PKM_PARAM_MOVE1 + data->param->slot, MoveTutor_GetCursorMove(data));
    PokemonParty_SetParam(data->param->pkm, PKM_PARAM_MOVE1_PP_UP + data->param->slot, 0);
    PokemonParty_SetParam(data->param->pkm, PKM_PARAM_MOVE1_PP + data->param->slot,
                          PML_MoveGetMaxPP(MoveTutor_GetCursorMove(data), 0));
    data->param->status = MOVE_REMINDER_STATUS_LEARNED;
    return SEQUENCE_FADE_OUT;
}

static u32 MoveTutor_SequenceForgot(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_FORGOT);
    data->nextSequence = SEQUENCE_SET_MOVE;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_SequenceStatusResult(MoveTutorWork *data) {
    if (data->param->slot < 4) {
        MoveTutor_PrintMessage(data, MESSAGE_FORGET_CONFIRM);
        data->yesNumber = YES_NO_FORGET;
    } else {
        MoveTutor_PrintMessage(data, MESSAGE_GIVE_UP);
        data->yesNumber = YES_NO_GIVE_UP;
    }
    data->nextSequence = SEQUENCE_YES_NO_INIT;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_SequenceFadeOut(MoveTutorWork *data) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_MOVE_TUTOR);
    data->nextSequence = SEQUENCE_END;
    return SEQUENCE_FADE_WAIT;
}

static void MoveTutor_DrawCursorMoveInfo(MoveTutorWork *data) {
    u32 move = MoveTutor_GetCursorMove(data);

    if (move != MOVE_END) {
        MoveTutor_DrawMoveInfo(data, move);
    } else {
        MoveTutor_DrawMoveInfo(data, NO_MOVE);
    }
    MoveTutor_UpdateListTypes(data);
}

// Draws the work's string buffer into a window
static void MoveTutor_PrintText(MoveTutorWork *data, u32 window, Font *font, u16 color, u32 align, u8 y) {
    u8 x;
    u8 width;
    u8 windowWidth;

    switch (align) {
    case ALIGN_LEFT:
        x = 0;
        break;
    case ALIGN_RIGHT:
        width = GFL_FontGetBlockWidth(data->stringBuffer, font, 0);
        windowWidth = BmpWindow_GetSizeX(data->windows[window]) * 8;
        x = windowWidth - width;
        break;
    case ALIGN_CENTER:
        width = GFL_FontGetBlockWidth(data->stringBuffer, font, 0);
        windowWidth = BmpWindow_GetSizeX(data->windows[window]) * 8;
        x = (windowWidth - width) / 2;
        break;
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[window]), x, y, data->stringBuffer, font, color);
}

// Formats a message with a number into the work's string buffer
static void MoveTutor_FormatNumber(MoveTutorWork *data, u32 msg, u32 number, u32 digits, u8 pad) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(data->messageData, msg);

    WordSetNumber(data->wordSet, 0, number, digits, pad, TRUE);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, str);
    GFL_StringBufFree(str);
}

// Draws the labels, and on the top screen the Pokémon's name, level and moves
static void MoveTutor_DrawText(MoveTutorWork *data) {
    StringBuf *str;
    MessageData *moveNames;
    BoxPkm *boxPkm;
    u32 i;
    u16 move;

    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Teach, data->stringBuffer);
    MoveTutor_PrintText(data, WINDOW_TEACH, data->font, PRINT_COLOR(15, 2, 0), ALIGN_CENTER, 4);
    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Power, data->stringBuffer);
    MoveTutor_PrintText(data, WINDOW_POWER_LABEL, data->font, PRINT_COLOR(1, 2, 0), ALIGN_LEFT, 0);
    BmpWindow_Transfer(data->windows[WINDOW_POWER_LABEL]);
    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Accuracy, data->stringBuffer);
    MoveTutor_PrintText(data, WINDOW_ACCURACY_LABEL, data->font, PRINT_COLOR(1, 2, 0), ALIGN_LEFT, 0);
    BmpWindow_Transfer(data->windows[WINDOW_ACCURACY_LABEL]);

    str = GFL_StringBufCreate(0x100, HEAPID_MOVE_TUTOR);
    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_LearnedMoves, str);
    loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, str);
    MoveTutor_PrintText(data, WINDOW_TITLE, data->font, PRINT_COLOR(15, 2, 0), ALIGN_LEFT, 4);
    BmpWindow_Transfer(data->windows[WINDOW_TITLE]);

    moveNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_NAMES, HEAPID_MOVE_TUTOR);
    boxPkm = PokemonParty_ToBoxPkm(data->param->pkm);
    for (i = 0; i < 4; i++) {
        move = PML_PkmGetParam(boxPkm, PKM_PARAM_MOVE1 + i, NULL);
        if (move == 0) {
            CellActor_SetVisible(data->actors[ACTOR_KNOWN_TYPE + i], FALSE);
        } else {
            CellActor_SetVisible(data->actors[ACTOR_KNOWN_TYPE + i], TRUE);
            MoveTutor_SetKnownMoveType(data, move, i);
            GFL_MessageDataLoadStringBuffer(moveNames, move, data->stringBuffer);
            MoveTutor_PrintText(data, WINDOW_KNOWN_MOVES, data->font, PRINT_COLOR(15, 2, 0), ALIGN_LEFT, i * 32);
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_KNOWN_MOVES]), 8, i * 32 + 16,
                                           data->ppLabel, data->font, PRINT_COLOR(1, 2, 0));
            BmpWindow_Transfer(data->windows[WINDOW_KNOWN_MOVES]);
            WordSetNumber(data->wordSet, 0, PML_PkmGetParam(boxPkm, PKM_PARAM_MOVE1_PP + i, NULL), 2, 1, TRUE);
            WordSetNumber(data->wordSet, 1, PML_PkmGetParam(boxPkm, PKM_PARAM_MOVE1_MAX_PP + i, NULL), 2, 0, TRUE);
            GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, data->ppFormat);
            GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_KNOWN_MOVES]), 32, i * 32 + 16,
                                           data->stringBuffer, data->font, PRINT_COLOR(1, 2, 0));
            BmpWindow_Transfer(data->windows[WINDOW_KNOWN_MOVES]);
        }
    }
    BmpWindow_Transfer(data->windows[WINDOW_KNOWN_MOVES]);

    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Empty_16, str);
    setPartyPokemonSpeciesNameToStringBuffer(data->wordSet, 0, data->param->pkm);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, str);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_POKEMON]), 0, 0, data->stringBuffer,
                                   data->font, PRINT_COLOR(1, 2, 0));
    BmpWindow_Transfer(data->windows[WINDOW_POKEMON]);
    GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Lv, str);
    WordSetNumber(data->wordSet, 0, PML_PkmGetParam(boxPkm, PKM_PARAM_LEVEL, NULL), 3, 1, TRUE);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, str);
    MoveTutor_PrintText(data, WINDOW_POKEMON, data->font, PRINT_COLOR(1, 2, 0), ALIGN_RIGHT, 16);
    BmpWindow_Transfer(data->windows[WINDOW_POKEMON]);

    GFL_MessageDataFree(moveNames);
    GFL_StringBufFree(str);
}

static u32 MoveTutor_CountMoves(MoveTutorWork *data) {
    u32 i;

    for (i = 0; i < 256; i++) {
        if (data->param->moves[i] == MOVE_END) {
            break;
        }
    }
    return i;
}

static void MoveTutor_DrawListRow(MoveTutorWork *data, u8 scroll, u8 row) {
    int y = row * 24;
    int index = scroll + row;
    u32 pp;

    if (index >= data->moveCount) {
        return;
    }
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_LIST]), 0, y, data->moveList[index].text,
                                   data->font, PRINT_COLOR(15, 2, 0));
    BmpWindow_Transfer(data->windows[WINDOW_LIST]);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_LIST]), 96, y, data->ppLabel, data->font,
                                   PRINT_COLOR(1, 2, 0));
    BmpWindow_Transfer(data->windows[WINDOW_LIST]);
    pp = PML_MoveGetMaxPP(data->moveList[index].value, 0);
    WordSetNumber(data->wordSet, 0, pp, 2, 1, TRUE);
    WordSetNumber(data->wordSet, 1, pp, 2, 0, TRUE);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, data->ppFormat);
    GFL_TextRendererDrawToBitmapEx(BmpWindow_GetBitmap(data->windows[WINDOW_LIST]), 120, y, data->stringBuffer,
                                   data->font, PRINT_COLOR(1, 2, 0));
    BmpWindow_Transfer(data->windows[WINDOW_LIST]);
}

static void MoveTutor_DrawList(MoveTutorWork *data) {
    u32 i;

    GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[WINDOW_LIST]), 0);
    for (i = 0; i < LIST_ROWS; i++) {
        MoveTutor_DrawListRow(data, data->param->scroll, i);
    }
    BmpWindow_Transfer(data->windows[WINDOW_LIST]);
    GFL_BGSystemQueueScriptLoad(7);
    MoveTutor_UpdateListTypes(data);
}

static void MoveTutor_InitList(MoveTutorWork *data) {
    MessageData *moveNames;
    u32 i;

    data->moveCount = MoveTutor_CountMoves(data);
    data->moveList = ListMenuCore_CreateOptionList(data->moveCount, HEAPID_MOVE_TUTOR);
    moveNames = GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_NAMES, HEAPID_MOVE_TUTOR);
    for (i = 0; i < data->moveCount; i++) {
        if (data->param->moves[i] != MOVE_END) {
            ListMenuCore_AppendMessageOption(data->moveList, moveNames, data->param->moves[i], data->param->moves[i],
                                             HEAPID_MOVE_TUTOR);
        } else {
            ListMenuCore_AppendMessageOption(data->moveList, data->messageData, MoveLearning_Text_Empty_13, -2,
                                             HEAPID_MOVE_TUTOR);
            break;
        }
    }
    GFL_MessageDataFree(moveNames);
    data->unk1BB = 0;
    data->unk1BC = data->param->cursorPos;
    MoveTutor_DrawList(data);
}

static void MoveTutor_FreeList(MoveTutorWork *data) {
    ListMenuCore_FreeOptionList(data->moveList);
}

// Draws a move's power, accuracy, description and category, or clears them for NO_MOVE
static void MoveTutor_DrawMoveInfo(MoveTutorWork *data, u32 move) {
    u32 power;
    u32 accuracy;
    MessageData *descriptions;

    GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[WINDOW_DESCRIPTION]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[WINDOW_POWER]), 0);
    GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[WINDOW_ACCURACY]), 0);
    CellActor_SetVisible(data->actors[ACTOR_CATEGORY], FALSE);
    if (move != NO_MOVE) {
        power = PML_MoveGetParam(move, MOVE_PARAM_POWER);
        if (power <= 1) {
            GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Empty_14, data->stringBuffer);
        } else {
            MoveTutor_FormatNumber(data, MoveLearning_Text_Empty_10, power, 3, 0);
        }
        MoveTutor_PrintText(data, WINDOW_POWER, data->font, PRINT_COLOR(1, 2, 0), ALIGN_RIGHT, 0);
        accuracy = PML_MoveGetParam(move, MOVE_PARAM_ACCURACY);
        if (accuracy == 0 || PML_MoveIsAlwaysHit(move)) {
            GFL_MessageDataLoadStringBuffer(data->messageData, MoveLearning_Text_Empty_14, data->stringBuffer);
        } else {
            MoveTutor_FormatNumber(data, MoveLearning_Text_Empty_11, accuracy, 3, 0);
        }
        MoveTutor_PrintText(data, WINDOW_ACCURACY, data->font, PRINT_COLOR(1, 2, 0), ALIGN_RIGHT, 0);
        descriptions =
            GFL_MessageSystemLoadData(FALSE, ARCID_SYSTEM_MESSAGE, TEXT_BANK_MOVE_DESCRIPTIONS, HEAPID_MOVE_TUTOR);
        GFL_MessageDataLoadStringBuffer(descriptions, move, data->stringBuffer);
        MoveTutor_PrintText(data, WINDOW_DESCRIPTION, data->font, PRINT_COLOR(1, 2, 0), ALIGN_LEFT, 0);
        GFL_MessageDataFree(descriptions);
        MoveTutor_SetCategory(data, move);
        CellActor_SetVisible(data->actors[ACTOR_CATEGORY], TRUE);
        BmpWindow_Transfer(data->windows[WINDOW_POWER_LABEL]);
        BmpWindow_Transfer(data->windows[WINDOW_ACCURACY_LABEL]);
    } else {
        MoveTutor_ClearWindow(data->windows[WINDOW_POWER_LABEL]);
        MoveTutor_ClearWindow(data->windows[WINDOW_ACCURACY_LABEL]);
    }
    BmpWindow_Transfer(data->windows[WINDOW_DESCRIPTION]);
    BmpWindow_Transfer(data->windows[WINDOW_POWER]);
    BmpWindow_Transfer(data->windows[WINDOW_ACCURACY]);
}

// Formats one of the mode's messages into the work's string buffer
static void MoveTutor_FormatMessage(MoveTutorWork *data, u32 msg) {
    StringBuf *str;

    switch (msg) {
    case MESSAGE_SELECT:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        break;
    case MESSAGE_LEARN:
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_QUIT:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        break;
    case MESSAGE_LEARNED:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_REPLACE:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_FORGET:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetReplacedMove(data));
        break;
    case MESSAGE_FORGOT:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_GIVE_UP:
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_NOT_LEARNED:
        loadPokemonNicknameToStringBuffer(data->wordSet, 0, data->param->pkm);
        loadMoveNameToStringBuffer(data->wordSet, 1, MoveTutor_GetCursorMove(data));
        break;
    case MESSAGE_PAID:
        copyVarForText(data->wordSet, 2, data->param->playerInfo);
        break;
    case MESSAGE_FORGET_CONFIRM:
        loadMoveNameToStringBuffer(data->wordSet, 0, MoveTutor_GetReplacedMove(data));
        break;
    }
    str = GFL_MessageDataLoadStringBufferNew(data->messageData, sMoveTutorMessages[data->param->mode][msg]);
    GFL_WordSetFormatStringBuffer(data->wordSet, data->stringBuffer, str);
    GFL_StringBufFree(str);
}

static u16 MoveTutor_GetCursorMove(MoveTutorWork *data) {
    return data->param->moves[data->param->scroll + data->param->cursorPos];
}

static u16 MoveTutor_GetReplacedMove(MoveTutorWork *data) {
    return PokemonParty_GetParam(data->param->pkm, PKM_PARAM_MOVE1 + data->param->slot, NULL);
}

static void MoveTutor_PrintMessage(MoveTutorWork *data, u32 msg) {
    GFL_BitmapFill(BmpWindow_GetBitmap(data->windows[WINDOW_MESSAGE]), 15);
    BmpWindow_DrawFrame(data->windows[WINDOW_MESSAGE], 0, 1, 13);
    MoveTutor_FormatMessage(data, msg);
    data->stream = PrintStream_CreateWithCallback(data->windows[WINDOW_MESSAGE], 0, 0, data->stringBuffer, data->font,
                                                  TextSpeed_GetCurrentWait(), data->tcbManager, 0, HEAPID_MOVE_TUTOR,
                                                  0xffff, MoveTutor_StreamCallback);
    BmpWindow_TransferNow(data->windows[WINDOW_MESSAGE]);
}

static void MoveTutor_ClearMessage(MoveTutorWork *data) {
    BmpWindow_ClearFrame(data->windows[WINDOW_MESSAGE], 2);
    MoveTutor_ClearWindow(data->windows[WINDOW_MESSAGE]);
}

// The messages' events: wait for the sounds, play the forgetting sound, and play the fanfare and wait for it
static BOOL MoveTutor_StreamCallback(u32 event) {
    switch (event) {
    case STREAM_EVENT_WAIT_SOUND:
        return GFL_SoundPlayerIsActiveAny();
    case STREAM_EVENT_WAIT_SOUND_ALT:
        return GFL_SoundPlayerIsActiveAny();
    case STREAM_EVENT_PLAY_FORGET_SOUND:
        GFL_SoundSEPlay(SEQ_SE_KON);
        break;
    case STREAM_EVENT_START_FANFARE:
        GFL_SoundBGMSetPaused(TRUE);
        GFL_SoundBGMPush();
        GFL_SoundBGMPlay(SEQ_ME_LVUP, 0xffff);
        break;
    case STREAM_EVENT_WAIT_FANFARE:
        if (!GFL_SoundBGMIsPlaying()) {
            GFL_SoundBGMPop();
            GFL_SoundBGMSetPaused(FALSE);
            break;
        }
        return TRUE;
    }
    return FALSE;
}

static u8 MoveTutor_CountKnownMoves(MoveTutorWork *data) {
    u8 i;

    for (i = 0; i < 4; i++) {
        if (PokemonParty_GetParam(data->param->pkm, PKM_PARAM_MOVE1 + i, NULL) == 0) {
            break;
        }
    }
    return i;
}

static u32 MoveTutor_LearnYes(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_LEARNED);
    data->param->slot = MoveTutor_CountKnownMoves(data);
    data->nextSequence = SEQUENCE_SET_MOVE;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_LearnNumber(MoveTutorWork *data) {
    MoveTutor_ClearMessage(data);
    return SEQUENCE_SELECT;
}

static u32 MoveTutor_QuitYes(MoveTutorWork *data) {
    data->param->status = MOVE_REMINDER_STATUS_CANCELLED;
    return SEQUENCE_FADE_OUT;
}

static u32 MoveTutor_QuitNumber(MoveTutorWork *data) {
    MoveTutor_ClearMessage(data);
    return SEQUENCE_SELECT;
}

static u32 MoveTutor_ReplaceYes(MoveTutorWork *data) {
    data->nextSequence = SEQUENCE_STATUS_FADE_OUT;
    return SEQUENCE_FADE_WAIT;
}

static u32 MoveTutor_ReplaceNumber(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_GIVE_UP);
    data->yesNumber = YES_NO_GIVE_UP;
    data->nextSequence = SEQUENCE_YES_NO_INIT;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_GiveUpYes(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_NOT_LEARNED);
    data->nextSequence = SEQUENCE_FADE_OUT;
    data->param->status = MOVE_REMINDER_STATUS_CANCELLED;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_GiveUpNumber(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_REPLACE);
    data->yesNumber = YES_NO_REPLACE;
    data->nextSequence = SEQUENCE_YES_NO_INIT;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_ForgetYes(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_FORGET);
    data->nextSequence = SEQUENCE_FORGOT;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_ForgetNumber(MoveTutorWork *data) {
    data->nextSequence = SEQUENCE_STATUS_FADE_OUT;
    return SEQUENCE_FADE_WAIT;
}

static void MoveTutor_InitActorSystem(MoveTutorWork *data) {
    CellActorSystem_Create(&sMoveTutorActorSystemSetup, &sMoveTutorVRAMConfig, HEAPID_MOVE_TUTOR);
    data->unit = CellActorUnit_Create(ACTOR_COUNT, 0, HEAPID_MOVE_TUTOR);
    CellActorUnit_UseSystemRenderer(data->unit);
    GFL_BGSystemSetBGEnabledA(GX_PLANEMASK_OBJ, TRUE);
    GFL_BGSystemSetBGEnabledB(GX_PLANEMASK_OBJ, TRUE);
}

static void MoveTutor_FreeActors(MoveTutorWork *data) {
    u32 i;

    for (i = 0; i < ACTOR_COUNT; i++) {
        CellActor_Delete(data->actors[i]);
    }
    CellActorUnit_Delete(data->unit);
    CellActorSystem_Delete();
    GFL_ArcToolFree(data->commonArc);
}

static void MoveTutor_LoadActorResources(MoveTutorWork *data, ArcTool *arc) {
    ArcTool *commonArc;
    ArcTool *pokemonArc;
    BoxPkm *boxPkm;
    BOOL wasEncrypted;
    u32 i;

    commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_MOVE_TUTOR);
    data->chars[0] = CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetTouchBarCharFile(), FALSE,
                                               CELL_ACTOR_VRAM_SUB, HEAPID_MOVE_TUTOR);
    data->chars[1] = CellActorSystem_LoadChars(arc, 17, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_MOVE_TUTOR);
    data->chars[2] = CellActorSystem_LoadChars(arc, 26, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_MOVE_TUTOR);
    for (i = 4; i < 8; i++) {
        data->chars[i] = CellActorSystem_LoadChars(commonArc, AppMenuCommon_GetTypeIconCharFile(0), FALSE,
                                                   CELL_ACTOR_VRAM_MAIN, HEAPID_MOVE_TUTOR);
    }
    data->chars[3] = CellActorSystem_LoadChars(arc, 23, FALSE, CELL_ACTOR_VRAM_SUB, HEAPID_MOVE_TUTOR);
    data->palettes[0] = CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetTouchBarPaletteFile(),
                                                      CELL_ACTOR_VRAM_SUB, 0, 0, 4, HEAPID_MOVE_TUTOR);
    data->palettes[1] = CellActorSystem_LoadPlttRange(arc, 5, CELL_ACTOR_VRAM_SUB, 4 * 0x20, 0, 1, HEAPID_MOVE_TUTOR);
    data->palettes[2] = CellActorSystem_LoadPlttRange(commonArc, AppMenuCommon_GetTypeIconPaletteFile(),
                                                      CELL_ACTOR_VRAM_SUB, 6 * 0x20, 0, 3, HEAPID_MOVE_TUTOR);
    data->palettes[3] = CellActorSystem_LoadPltt(commonArc, AppMenuCommon_GetTypeIconPaletteFile(),
                                                 CELL_ACTOR_VRAM_MAIN, 0, HEAPID_MOVE_TUTOR);
    data->cellAnims[0] = CellActorSystem_LoadCellAnims(commonArc, AppMenuCommon_GetTouchBarCellFile(1),
                                                       AppMenuCommon_GetTouchBarAnimFile(1), HEAPID_MOVE_TUTOR);
    data->cellAnims[1] = CellActorSystem_LoadCellAnims(arc, 7, 8, HEAPID_MOVE_TUTOR);
    data->cellAnims[2] = CellActorSystem_LoadCellAnims(commonArc, AppMenuCommon_GetTypeIconCellFile(1),
                                                       AppMenuCommon_GetTypeIconAnimFile(1), HEAPID_MOVE_TUTOR);
    data->cellAnims[3] = CellActorSystem_LoadCellAnims(arc, 24, 25, HEAPID_MOVE_TUTOR);
    data->cellAnims[4] = CellActorSystem_LoadCellAnims(arc, 27, 28, HEAPID_MOVE_TUTOR);
    GFL_ArcToolFree(commonArc);

    pokemonArc = MakePokemonGraphicArcHandle(HEAPID_MOVE_TUTOR);
    boxPkm = PokemonParty_GetBoxPkm(data->param->pkm);
    wasEncrypted = PML_PkmDecrypt(boxPkm);
    data->chars[8] = PokemonGraphic_LoadCellActorCharsByBoxData(pokemonArc, boxPkm, POKEMON_GRAPHIC_DIRECTION_FRONT,
                                                                CELL_ACTOR_VRAM_MAIN, HEAPID_MOVE_TUTOR);
    data->palettes[4] = PokemonGraphic_LoadCellActorPaletteByBoxData(
        pokemonArc, boxPkm, POKEMON_GRAPHIC_DIRECTION_FRONT, CELL_ACTOR_VRAM_MAIN, 4 * 0x20, HEAPID_MOVE_TUTOR);
    data->cellAnims[5] = PokemonGraphic_LoadCellActorCellAnimsByBoxData(boxPkm, POKEMON_GRAPHIC_DIRECTION_FRONT, 1,
                                                                        CELL_ACTOR_VRAM_MAIN, HEAPID_MOVE_TUTOR);
    PML_PkmReEncrypt(boxPkm, wasEncrypted);
    GFL_ArcToolFree(pokemonArc);
}

static void MoveTutor_ReplaceChars(ArcTool *arc, u32 chars, u32 fileId, BOOL compressed, HeapID heapId) {
    NNSG2dCharacterData *character;
    void *buffer = GFL_G2DIOReadOBJNCGRArc(arc, fileId, compressed, &character, heapId);

    CellActorSystem_ReplaceCharData(chars, character);
    GFL_HeapFree(buffer);
}

// Gives the icon of one of the Pokémon's moves its type, loaded at the next VBlank
static void MoveTutor_SetKnownMoveType(MoveTutorWork *data, u16 move, u16 index) {
    u32 type = PML_MoveGetParam(move, MOVE_PARAM_TYPE);

    data->typeIcons[index].type = type;
    data->typeIcons[index].dirty = TRUE;
    CellActor_SetPalette(data->actors[ACTOR_KNOWN_TYPE + index], AppMenuCommon_GetTypeIconPaletteIndex(type), 1);
}

static void MoveTutor_LoadTypeIcons(MoveTutorWork *data) {
    int i;

    for (i = 0; i < TYPE_ICON_COUNT; i++) {
        if (data->typeIcons[i].dirty) {
            MoveTutor_ReplaceChars(data->commonArc, data->chars[4 + i],
                                   AppMenuCommon_GetTypeIconCharFile(data->typeIcons[i].type), FALSE,
                                   HEAPID_MOVE_TUTOR);
            data->typeIcons[i].dirty = FALSE;
        }
    }
}

// Places the list's type icons and sets them to the types of the moves shown
static void MoveTutor_UpdateListTypes(MoveTutorWork *data) {
    u32 i;
    CellActorPosition pos;
    u32 type;

    for (i = 0; i < LIST_ROWS; i++) {
        pos.x = 47;
        pos.y = i * 24 + 80;
        CellActor_SetSurfacePosition(data->actors[ACTOR_LIST_TYPE + i], &pos, CELL_ACTOR_SURFACE_SUB);
        if (data->param->scroll + i >= data->moveCount) {
            CellActor_SetVisible(data->actors[ACTOR_LIST_TYPE + i], FALSE);
        } else {
            type = PML_MoveGetParam(data->param->moves[data->param->scroll + i], MOVE_PARAM_TYPE);
            CellActor_SetVisible(data->actors[ACTOR_LIST_TYPE + i], TRUE);
            CellActor_SetSequence(data->actors[ACTOR_LIST_TYPE + i], type);
        }
    }
}

static void MoveTutor_SetCategory(MoveTutorWork *data, u16 move) {
    CellActor_SetSequence(data->actors[ACTOR_CATEGORY], PML_MoveGetParam(move, MOVE_PARAM_CATEGORY));
}

static const MoveTutorActorData sMoveTutorActors[ACTOR_COUNT] = {
    { 8, 168, 0, 2, 1, 2, CELL_ACTOR_SURFACE_SUB, 0, 0, 0, 0, 2, 0 },
    { 40, 168, 0, 3, 1, 2, CELL_ACTOR_SURFACE_SUB, 0, 0, 0, 0, 2, 0 },
    { 130, 84, 0, 0, 0, 3, CELL_ACTOR_SURFACE_SUB, 1, 1, 1, 1, 2, 0 },
    { 33, 56, 0, 0, 0, 6, CELL_ACTOR_SURFACE_SUB, 2, 2, 4, 4, 2, 0 },
    { 47, 80, 0, 0, 1, 6, CELL_ACTOR_SURFACE_SUB, 3, 2, 3, 3, 2, 0 },
    { 47, 104, 0, 0, 1, 6, CELL_ACTOR_SURFACE_SUB, 3, 2, 3, 3, 2, 0 },
    { 47, 128, 0, 0, 1, 6, CELL_ACTOR_SURFACE_SUB, 3, 2, 3, 3, 2, 0 },
    { 47, 152, 0, 0, 1, 6, CELL_ACTOR_SURFACE_SUB, 3, 2, 3, 3, 2, 0 },
    { 38, 48, 0, 0, 1, 0, CELL_ACTOR_SURFACE_MAIN, 4, 3, 2, 2, 2, 0 },
    { 38, 80, 0, 0, 1, 0, CELL_ACTOR_SURFACE_MAIN, 5, 3, 2, 2, 2, 0 },
    { 38, 112, 0, 0, 1, 0, CELL_ACTOR_SURFACE_MAIN, 6, 3, 2, 2, 2, 0 },
    { 38, 144, 0, 0, 1, 0, CELL_ACTOR_SURFACE_MAIN, 7, 3, 2, 2, 2, 0 },
    { 204, 124, 0, 0, 0, 0, CELL_ACTOR_SURFACE_MAIN, 8, 4, 5, 5, 2, 0 },
    { 224, 168, 0, 1, 0, 0, CELL_ACTOR_SURFACE_SUB, 0, 0, 0, 0, 2, 0 },
};

static void MoveTutor_InitActors(MoveTutorWork *data, ArcTool *arc) {
    u32 i;
    CellActorSetup setup;

    MoveTutor_InitActorSystem(data);
    MoveTutor_LoadActorResources(data, arc);
    data->commonArc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), HEAPID_MOVE_TUTOR);
    for (i = 0; i < ACTOR_COUNT; i++) {
        setup.x = sMoveTutorActors[i].x;
        setup.y = sMoveTutorActors[i].y;
        setup.sequence = sMoveTutorActors[i].sequence;
        setup.priority = sMoveTutorActors[i].priority;
        setup.bgPriority = sMoveTutorActors[i].bgPriority;
        data->actors[i] = CellActor_Create(
            data->unit, data->chars[sMoveTutorActors[i].chars], data->palettes[sMoveTutorActors[i].palette],
            data->cellAnims[sMoveTutorActors[i].cellAnims], &setup, sMoveTutorActors[i].surface, HEAPID_MOVE_TUTOR);
        CellActor_SetAutoAnim(data->actors[i], FALSE);
    }
    CellActor_SetAutoAnim(data->actors[ACTOR_RETURN], TRUE);
    CellActor_SetAutoAnim(data->actors[ACTOR_CURSOR], TRUE);
    CellActor_SetAutoAnim(data->actors[ACTOR_ARROW_UP], TRUE);
    CellActor_SetAutoAnim(data->actors[ACTOR_ARROW_DOWN], TRUE);
}

// Moves the cursor's actor to a row of the list, an arrow or the buttons, with the frame for each
static void MoveTutor_SetCursorActor(MoveTutorWork *data, u8 pos, u32 unused) {
    CellActorPosition actorPosition;

    if (pos < LIST_ROWS) {
        actorPosition.x = 130;
        actorPosition.y = pos * 24 + 84;
        CellActor_SetSurfacePosition(data->actors[ACTOR_CURSOR], &actorPosition, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAnimTime(data->actors[ACTOR_CURSOR], 0);
    } else if (pos < POSITION_RETURN) {
        actorPosition.x = (pos - POSITION_ARROW_DOWN) * 40;
        actorPosition.y = 168;
        CellActor_SetSurfacePosition(data->actors[ACTOR_CURSOR], &actorPosition, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAnimTime(data->actors[ACTOR_CURSOR], 1);
    } else {
        actorPosition.x = 192;
        actorPosition.y = 160;
        CellActor_SetSurfacePosition(data->actors[ACTOR_CURSOR], &actorPosition, CELL_ACTOR_SURFACE_SUB);
        CellActor_SetAnimTime(data->actors[ACTOR_CURSOR], 2);
    }
}

static u32 MoveTutor_SequenceStatusFadeOut(MoveTutorWork *data) {
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_MOVE_TUTOR);
    data->nextSequence = SEQUENCE_STATUS_CALL;
    return SEQUENCE_FADE_WAIT;
}

// Ends the screen's graphics and runs the summary screen to pick the move to forget
static u32 MoveTutor_SequenceStatusCall(MoveTutorWork *data) {
    MoveTutor_FreeScreen(data);
    data->status.party = data->param->pkm;
    data->status.trainerData = data->param->trainerData;
    data->status.gameData = GSYS_GetGameData(data->param->gsys);
    data->status.dataType = PSTATUS_DATA_PARTY_PKM;
    data->status.partyIndex = 0;
    data->status.partyCount = 1;
    data->status.move = MoveTutor_GetCursorMove(data);
    data->status.mode = PSTATUS_MODE_FORGET_MOVE;
    data->status.page = PSTATUS_PAGE_INFO;
    data->status.isNationalDex = FALSE;
    GSYS_QueueProc(data->param->gsys, OVERLAY_PSTATUS, &PSTATUS_PROC_FUNCTIONS, &data->status);
    return SEQUENCE_STATUS_RETURN;
}

static u32 MoveTutor_SequenceStatusReturn(MoveTutorWork *data) {
    MoveTutor_InitScreen(data);
    MoveTutor_SetCursorActor(data, data->param->cursorPos, 3);
    GFL_NetSetIconScreen(TRUE, HEAPID_MOVE_TUTOR);
    if (data->status.result == PSTATUS_RESULT_FORGET) {
        data->param->slot = data->status.slot;
    } else {
        data->param->slot = 4;
    }
    data->nextSequence = SEQUENCE_STATUS_RESULT;
    return SEQUENCE_FADE_WAIT;
}

// The list's rows, the arrows, the return icon and the two buttons
// clang-format off
static const CursorMoveData sMoveTutorCursorData[] = {
    { 40, 52, 0, 0, 0, 1, 0, 0, { 69, 90, 21, 233 } },
    { 80, 60, 0, 0, 0, 2, 1, 1, { 93, 114, 21, 233 } },
    { 40, 84, 0, 0, 1, 3, 2, 2, { 117, 138, 21, 233 } },
    { 80, 92, 0, 0, 2, 6, 3, 3, { 141, 162, 21, 233 } },
    { 40, 116, 0, 0, 4, 4, 4, 4, { 168, 191, 0, 39 } },
    { 80, 124, 0, 0, 5, 5, 5, 5, { 168, 191, 40, 79 } },
    { 224, 168, 0, 0, 3, 6, 6, 6, { 166, 191, 224, 247 } },
    { 224, 168, 0, 0, 7, 7, 7, 7, { 166, 191, 128, 191 } },
    { 224, 168, 0, 0, 8, 8, 8, 8, { 166, 191, 192, 255 } },
    { 0, 0, 0, 0, 0, 0, 0, 0, { TOUCH_RECT_END, 0, 0, 0 } },
};

// clang-format on

static const CursorMoveCallbacks sMoveTutorCursorCallbacks = {
    MoveTutor_CursorDummy,
    MoveTutor_CursorDummy,
    MoveTutor_CursorMove,
    MoveTutor_CursorTouch,
};

static void MoveTutor_InitCursor(MoveTutorWork *data) {
    data->cursor =
        CursorMove_Create(sMoveTutorCursorData, &sMoveTutorCursorCallbacks, data, TRUE, 0, HEAPID_MOVE_TUTOR);
    CursorMove_DisablePosition(data->cursor, POSITION_QUIT);
    MoveTutor_UpdateArrowPositions(data);
}

static void MoveTutor_FreeCursor(MoveTutorWork *data) {
    CursorMove_Delete(data->cursor);
}

static void MoveTutor_CursorDummy(void *data, int pos, int previousPosition) {
}

// The cursor moved with the keys: onto a row, or past the list's ends, which scrolls it
static void MoveTutor_CursorMove(void *data, int pos, int previousPosition) {
    MoveTutorWork *arg = data;

    MoveTutor_ShowButtons(arg, FALSE);
    if (pos <= 3) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        arg->param->cursorPos = pos;
        if (arg->param->scroll + arg->param->cursorPos < arg->moveCount) {
            MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
        } else {
            MoveTutor_DrawMoveInfo(arg, NO_MOVE);
        }
    } else if (pos == POSITION_RETURN) {
        if (previousPosition == LIST_ROWS - 1 && arg->param->scroll + LIST_ROWS < arg->moveCount) {
            GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            pos = 3;
            CursorMove_SetPosition(arg->cursor, pos);
            arg->param->scroll++;
            MoveTutor_DrawList(arg);
            MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
            MoveTutor_UpdateArrowPositions(arg);
            MoveTutor_AnimateArrows(arg, 1);
        } else if (previousPosition == 0) {
            if (arg->param->scroll != 0) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                arg->param->scroll--;
                MoveTutor_DrawList(arg);
                MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
                MoveTutor_UpdateArrowPositions(arg);
                MoveTutor_AnimateArrows(arg, -1);
            }
            pos = 0;
            CursorMove_SetPosition(arg->cursor, pos);
        } else {
            pos = 3;
            CursorMove_SetPosition(arg->cursor, pos);
        }
    } else {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
    }
    MoveTutor_SetCursorActor(arg, pos, 3);
}

// A position was touched: a row, which shows the buttons, or an arrow, which scrolls the list
static void MoveTutor_CursorTouch(void *data, int pos, int previousPosition) {
    MoveTutorWork *arg = data;

    if (pos <= 3) {
        arg->param->cursorPos = pos;
        if (arg->param->scroll + arg->param->cursorPos < arg->moveCount) {
            MoveTutor_ShowButtons(arg, TRUE);
            MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
        } else {
            MoveTutor_ShowButtons(arg, FALSE);
            MoveTutor_DrawMoveInfo(arg, NO_MOVE);
        }
    } else if (pos == POSITION_ARROW_DOWN) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        pos = arg->param->cursorPos;
        arg->param->scroll++;
        MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
        MoveTutor_DrawList(arg);
        MoveTutor_ShowButtons(arg, FALSE);
        MoveTutor_UpdateArrowPositions(arg);
        MoveTutor_AnimateArrows(arg, 1);
        CursorMove_SetPosition(arg->cursor, pos);
    } else if (pos == POSITION_ARROW_UP) {
        GFL_SoundSEPlay(SEQ_SE_DECIDE1);
        pos = arg->param->cursorPos;
        arg->param->scroll--;
        MoveTutor_DrawMoveInfo(arg, MoveTutor_GetCursorMove(arg));
        MoveTutor_DrawList(arg);
        MoveTutor_ShowButtons(arg, FALSE);
        MoveTutor_UpdateArrowPositions(arg);
        MoveTutor_AnimateArrows(arg, -1);
        CursorMove_SetPosition(arg->cursor, pos);
    } else if (pos == POSITION_RETURN) {
        if (arg->previousPosition != POSITION_RETURN) {
            pos = arg->param->cursorPos;
            CursorMove_SetPosition(arg->cursor, pos);
        }
    } else if (pos == POSITION_TEACH) {
        pos = arg->param->cursorPos;
        CursorMove_SetPosition(arg->cursor, pos);
    } else if (pos == POSITION_QUIT) {
        if (arg->previousPosition != POSITION_RETURN) {
            pos = arg->param->cursorPos;
            CursorMove_SetPosition(arg->cursor, pos);
        }
    }
    MoveTutor_SetCursorActor(arg, pos, 3);
}

// Shows or removes the Teach and Quit buttons
static void MoveTutor_ShowButtons(MoveTutorWork *data, BOOL show) {
    if (show == TRUE) {
        if (data->buttons[BUTTON_TEACH] == NULL) {
            data->buttons[BUTTON_TEACH] = AppTaskMenuWindow_Create(data->menuResource, &data->buttonItems[BUTTON_TEACH],
                                                                   13, 21, 9, HEAPID_MOVE_TUTOR);
            data->buttons[BUTTON_QUIT] = AppTaskMenuWindow_Create(data->menuResource, &data->buttonItems[BUTTON_QUIT],
                                                                  22, 21, 9, HEAPID_MOVE_TUTOR);
            CursorMove_EnablePosition(data->cursor, POSITION_QUIT);
            data->buttonsShown = TRUE;
        }
    } else {
        if (data->buttons[BUTTON_TEACH] != NULL) {
            AppTaskMenuWindow_Free(data->buttons[BUTTON_TEACH]);
            AppTaskMenuWindow_Free(data->buttons[BUTTON_QUIT]);
            GFL_BGSystemLoadScript(4);
            data->buttons[BUTTON_TEACH] = NULL;
            data->buttons[BUTTON_QUIT] = NULL;
        }
        CursorMove_DisablePosition(data->cursor, POSITION_QUIT);
        data->buttonsShown = FALSE;
    }
}

static BOOL MoveTutor_AreButtonsShown(MoveTutorWork *data) {
    if (data->buttons[BUTTON_TEACH] != NULL) {
        return TRUE;
    }
    return FALSE;
}

// Lets the cursor onto the arrows that can scroll the list
static void MoveTutor_UpdateArrowPositions(MoveTutorWork *data) {
    if (data->moveCount < LIST_ROWS) {
        CursorMove_DisablePosition(data->cursor, POSITION_ARROW_DOWN);
        CursorMove_DisablePosition(data->cursor, POSITION_ARROW_UP);
        return;
    }
    if (data->param->scroll == 0) {
        CursorMove_DisablePosition(data->cursor, POSITION_ARROW_UP);
    } else {
        CursorMove_EnablePosition(data->cursor, POSITION_ARROW_UP);
    }
    if (data->param->scroll + LIST_ROWS >= data->moveCount) {
        CursorMove_DisablePosition(data->cursor, POSITION_ARROW_DOWN);
    } else {
        CursorMove_EnablePosition(data->cursor, POSITION_ARROW_DOWN);
    }
}

// Plays the arrows' animations after the list scrolled down (direction above 0) or up
static void MoveTutor_AnimateArrows(MoveTutorWork *data, int direction) {
    CellActor_SetAnimTime(data->actors[ACTOR_ARROW_UP], 0);
    CellActor_SetAnimTime(data->actors[ACTOR_ARROW_DOWN], 0);
    if (direction > 0) {
        if (data->param->scroll + LIST_ROWS < data->moveCount) {
            CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 10);
        } else {
            CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 23);
        }
        CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 3);
    } else {
        if (data->param->scroll == 0) {
            CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 24);
        } else {
            CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 11);
        }
        CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 2);
    }
}

static void MoveTutor_InitArrows(MoveTutorWork *data) {
    if (data->moveCount <= LIST_ROWS) {
        CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 17);
        CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 16);
    } else if (data->param->scroll + LIST_ROWS < data->moveCount) {
        CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 17);
        CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 2);
    } else if (data->param->scroll == 0) {
        CellActor_SetSequence(data->actors[ACTOR_ARROW_UP], 3);
        CellActor_SetSequence(data->actors[ACTOR_ARROW_DOWN], 16);
    }
}

// Start the animation of the return icon or the flash of a button, after which the process goes to seq
static u32 MoveTutor_DecideActor(MoveTutorWork *data, u16 seq) {
    MoveTutorDecide *decide = &data->decide;

    decide->type = DECIDE_ACTOR;
    decide->index = ACTOR_RETURN;
    decide->seq = seq;
    CellActor_SetSequence(data->actors[ACTOR_RETURN], 9);
    return SEQUENCE_DECIDE_WAIT;
}

static u32 MoveTutor_DecideTeach(MoveTutorWork *data, u16 seq) {
    MoveTutorDecide *decide = &data->decide;

    decide->type = DECIDE_BUTTON;
    decide->index = BUTTON_TEACH;
    decide->seq = seq;
    AppTaskMenuWindow_SetFlashing(data->buttons[decide->index], TRUE);
    return SEQUENCE_DECIDE_WAIT;
}

static u32 MoveTutor_DecideQuit(MoveTutorWork *data, u16 seq) {
    MoveTutorDecide *decide = &data->decide;

    decide->type = DECIDE_BUTTON;
    decide->index = BUTTON_QUIT;
    decide->seq = seq;
    AppTaskMenuWindow_SetFlashing(data->buttons[decide->index], TRUE);
    return SEQUENCE_DECIDE_WAIT;
}

static u32 MoveTutor_SequenceDecideWait(MoveTutorWork *data) {
    MoveTutorDecide *decide = &data->decide;

    if (decide->type == DECIDE_ACTOR) {
        if (!CellActor_IsAnimActive(data->actors[decide->index])) {
            return decide->seq;
        }
    } else if (decide->type == DECIDE_BUTTON) {
        if (AppTaskMenuWindow_IsFlashFinished(data->buttons[decide->index])) {
            MoveTutor_ShowButtons(data, FALSE);
            return decide->seq;
        }
    }
    return SEQUENCE_DECIDE_WAIT;
}

static u32 MoveTutor_SequenceQuit(MoveTutorWork *data) {
    MoveTutor_PrintMessage(data, MESSAGE_QUIT);
    data->yesNumber = YES_NO_QUIT;
    data->nextSequence = SEQUENCE_YES_NO_INIT;
    return SEQUENCE_MESSAGE;
}

static u32 MoveTutor_SequenceMoveChosen(MoveTutorWork *data) {
    u8 yesNumber;

    if (MoveTutor_CountKnownMoves(data) < 4) {
        MoveTutor_PrintMessage(data, MESSAGE_LEARN);
        yesNumber = YES_NO_LEARN;
    } else {
        MoveTutor_PrintMessage(data, MESSAGE_REPLACE);
        yesNumber = YES_NO_REPLACE;
    }
    data->yesNumber = yesNumber;
    data->nextSequence = SEQUENCE_YES_NO_INIT;
    return SEQUENCE_MESSAGE;
}

// Darkens the touch screen behind the yes/no menu
static void MoveTutor_SetDimmed(BOOL dimmed) {
    if (dimmed == TRUE) {
        G2x_SetBlendBrightness_(
            REG_DB_BLDCNT_ADDR,
            GX_BLEND_PLANEMASK_BG1 | GX_BLEND_PLANEMASK_BG2 | GX_BLEND_PLANEMASK_BG3 | GX_BLEND_PLANEMASK_OBJ, -8);
    } else {
        G2S_BlendNone();
    }
}
