#ifndef POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PRIVATE_H
#define POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PRIVATE_H

#include "types.h"
#include "app/battle_recorder/battle_recorder_code_input.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"

// What the files of the Battle Recorder's code input share: its work, and the functions of br_codein_pv.c and
// br_codein_disp.c. The ROM names neither file; the names are guesses after overlay 205's codein_pv.c and
// codein_disp.c, which they are copies of (app/codein_pv.h). Our names

// The most digits a code has
#define BATTLE_RECORDER_CODE_INPUT_CODE_MAX 12
#define BATTLE_RECORDER_CODE_INPUT_BAR_COUNT 2
#define BATTLE_RECORDER_CODE_INPUT_BUTTON_COUNT 2
// Indices of the Back and OK actors and their text; not animation IDs or touched-state flags.
enum {
    BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK = 0,
    BATTLE_RECORDER_CODE_INPUT_BUTTON_OK = 1,
};

// The lower screen's keys: the ten digits, then Back and OK
#define BATTLE_RECORDER_CODE_INPUT_KEY_COUNT 12
#define BATTLE_RECORDER_CODE_INPUT_KEY_BACK 10
#define BATTLE_RECORDER_CODE_INPUT_KEY_OK 11

// The touch rectangles: the digits of the code, then the keys
#define BATTLE_RECORDER_CODE_INPUT_RECT_KEYS BATTLE_RECORDER_CODE_INPUT_CODE_MAX
#define BATTLE_RECORDER_CODE_INPUT_RECT_BACK                                                                           \
    (BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + BATTLE_RECORDER_CODE_INPUT_KEY_BACK)
#define BATTLE_RECORDER_CODE_INPUT_RECT_OK (BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + BATTLE_RECORDER_CODE_INPUT_KEY_OK)
#define BATTLE_RECORDER_CODE_INPUT_RECT_COUNT                                                                          \
    (BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + BATTLE_RECORDER_CODE_INPUT_KEY_COUNT)

// The cursors: the one under the code's digit, the one on the keys, and the flash of a key that was pressed. Nothing
// shows the last two here
enum {
    BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE,
    BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY,
    BATTLE_RECORDER_CODE_INPUT_CURSOR_PRESS,
    BATTLE_RECORDER_CODE_INPUT_CURSOR_COUNT,
};

// The sets of OBJ resources
enum {
    BATTLE_RECORDER_CODE_INPUT_RESOURCE_CODE,
    BATTLE_RECORDER_CODE_INPUT_RESOURCE_BUTTON,
    BATTLE_RECORDER_CODE_INPUT_RESOURCE_CURSOR,
    BATTLE_RECORDER_CODE_INPUT_RESOURCE_COUNT,
};

// The states of the code input
enum {
    BATTLE_RECORDER_CODE_INPUT_STATE_INIT,
    BATTLE_RECORDER_CODE_INPUT_STATE_INPUT,
    BATTLE_RECORDER_CODE_INPUT_STATE_MOVE,
    BATTLE_RECORDER_CODE_INPUT_STATE_END,
};

// What the input state does next
enum {
    BATTLE_RECORDER_CODE_INPUT_NEXT_NONE,
    // Moves the focus to the group work
    BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS,
    // Moves the cursor to the digit work
    BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR,
    BATTLE_RECORDER_CODE_INPUT_NEXT_WAIT = 0xff,
};

// An actor's movement: the step of each frame, the frames left and the index of its next scale
typedef struct {
    s16 x;
    s16 y;
    u8 wait;
    u8 scale;
} BattleRecorderCodeInputMove;

typedef struct {
    // A digit: 0 while empty, or its value plus 1. A bar: the index of the digit before it. The code's cursor: the
    // index of its digit. Another cursor: its animation. A button: 1 once it was touched
    int state;
    // The group of a digit, from 1
    int group;
    // Whether a digit is shown large, as the focused group's are
    int size;
    CellActor *actor;
    TouchRect *rect;
    // The key's cursor keeps its column and row in x and y
    BattleRecorderCodeInputMove move;
} BattleRecorderCodeInputObj;

// The digits of a group, from start up to end
typedef struct {
    u16 start;
    u16 end;
} BattleRecorderCodeInputRange;

struct BattleRecorderCodeInputWork {
    BattleRecorderCodeInputObj code[BATTLE_RECORDER_CODE_INPUT_CODE_MAX];
    BattleRecorderCodeInputObj bar[BATTLE_RECORDER_CODE_INPUT_BAR_COUNT];
    BattleRecorderCodeInputObj cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_COUNT];
    BattleRecorderCodeInputObj button[BATTLE_RECORDER_CODE_INPUT_BUTTON_COUNT];
    // Where the code starts for each focus, none and the three groups
    s16 focusX[BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT + 1];
    BattleRecorderCodeInputRange range[BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT];
    u32 padding228;
    int state;
    int reserved230;
    int seq;
    int count;
    int codeMax;
    // The group that is shown large, from 1, or 0 for none, and the one before it
    int focus;
    int focusOld;
    // The digits that grow and the digits that shrink
    int largeStart;
    int largeEnd;
    int smallStart;
    int smallEnd;
    ArcTool *arc;
    CellActorUnit *unit;
    u32 plttResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_COUNT];
    u32 charResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_COUNT];
    u32 padding278[BATTLE_RECORDER_CODE_INPUT_RESOURCE_COUNT];
    u32 cellAnimResource[BATTLE_RECORDER_CODE_INPUT_RESOURCE_COUNT];
    u32 padding290;
    ButtonManager *buttons;
    TouchRect rects[BATTLE_RECORDER_CODE_INPUT_RECT_COUNT + 1];
    // Set at the start and never cleared: there is no input by keys
    BOOL touchMode;
    BmpOamSystem *bmpOam;
    BmpOamActor *buttonText[BATTLE_RECORDER_CODE_INPUT_BUTTON_COUNT];
    u32 padding30C;
    Font *font;
    TCB *vblankTask;
    // BR_CODEIN_NEXT_*, its group or digit, and whether the cursor goes to the group's last digit
    int next;
    int nextWork;
    BOOL nextLast;
    BattleRecorderCodeInputParam param;
    HeapID heapId;
    // BR_CODEIN_RESULT_*
    int result;
    // The number of each group, and the whole number
    u32 blockNumber[BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT];
    u64 number;
};

// br_codein_pv.c
void BattleRecorderCodeInput_InitParam(BattleRecorderCodeInputWork *work);
BOOL BattleRecorderCodeInput_MainPrivate(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInput_InitButtons(BattleRecorderCodeInputWork *work);

// br_codein_disp.c
void BattleRecorderCodeInputDisplay_GetResources(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_Free(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_AddCodeActors(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_AddCursorActors(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_AddButtonActors(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_SetCursorVisible(BattleRecorderCodeInputWork *work, int cursor, BOOL visible);
void BattleRecorderCodeInputDisplay_SetCodeCursor(BattleRecorderCodeInputWork *work, int digit);
void BattleRecorderCodeInputDisplay_SetKeyCursor(BattleRecorderCodeInputWork *work, int key);
void BattleRecorderCodeInputDisplay_UpdateCursors(BattleRecorderCodeInputWork *work);
// The animation of a digit's actor
int BattleRecorderCodeInputDisplay_GetCodeSequence(int state, int size);
void BattleRecorderCodeInputDisplay_SetCodeSizes(BattleRecorderCodeInputWork *work);
// Puts the digits and bars where the focus has them, at once or by starting their movement
void BattleRecorderCodeInputDisplay_SetCodePositions(BattleRecorderCodeInputWork *work, BOOL move);
void BattleRecorderCodeInputDisplay_UpdateCodeRects(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_InitBmpOam(BattleRecorderCodeInputWork *work);
void BattleRecorderCodeInputDisplay_AddButtonTexts(BattleRecorderCodeInputWork *work);

#endif // POKEBW2_APP_BATTLE_RECORDER_BATTLE_RECORDER_CODE_INPUT_PRIVATE_H
