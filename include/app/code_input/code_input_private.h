#ifndef POKEBW2_APP_CODE_INPUT_CODE_INPUT_PRIVATE_H
#define POKEBW2_APP_CODE_INPUT_CODE_INPUT_PRIVATE_H

#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/graphics/graphics_gx_layers.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/task/task_tcb.h"
#include "system/player/player_code_input_param.h"
#include "system/ui/ui_bmp_oam.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_palette_anim.h"

// What the code input screen's files share: its work, and the functions of codein_pv.c and codein_disp.c. The ROM
// names none of the three files; this header is named after pokeplatinum's codein_pv.h, a guess. Our names

// The most digits a code has
#define CODE_INPUT_CODE_MAX 12
// A Friend Code's digits come in three groups of four
#define CODE_INPUT_FRIEND_CODE_BLOCK 4
#define CODE_INPUT_BAR_COUNT 2
#define CODE_INPUT_BUTTON_COUNT 2
// The lower screen's keys: the ten digits, then Back and OK
#define CODE_INPUT_KEY_COUNT 12
#define CODE_INPUT_KEY_BACK 10
#define CODE_INPUT_KEY_OK 11

// The touch rectangles: the digits of the code, then the keys
#define CODE_INPUT_RECT_KEYS CODE_INPUT_CODE_MAX
#define CODE_INPUT_RECT_BACK (CODE_INPUT_RECT_KEYS + CODE_INPUT_KEY_BACK)
#define CODE_INPUT_RECT_OK (CODE_INPUT_RECT_KEYS + CODE_INPUT_KEY_OK)
#define CODE_INPUT_RECT_COUNT (CODE_INPUT_RECT_KEYS + CODE_INPUT_KEY_COUNT)

// The cursors: the one under the code's digit, the one on the keys, and the flash of a key that was pressed
enum {
    CODE_INPUT_CURSOR_CODE,
    CODE_INPUT_CURSOR_KEY,
    CODE_INPUT_CURSOR_PRESS,
    CODE_INPUT_CURSOR_COUNT,
};

// The sets of OBJ resources
enum {
    CODE_INPUT_RESOURCE_CODE,
    CODE_INPUT_RESOURCE_BUTTON,
    CODE_INPUT_RESOURCE_CURSOR,
    CODE_INPUT_RESOURCE_COUNT,
};

// The states of the screen
enum {
    CODE_INPUT_STATE_INIT,
    CODE_INPUT_STATE_INPUT,
    CODE_INPUT_STATE_MOVE,
    CODE_INPUT_STATE_END,
    CODE_INPUT_STATE_ERROR,
};

// What the input state does next
enum {
    CODE_INPUT_NEXT_NONE,
    // Moves the focus to the group work
    CODE_INPUT_NEXT_FOCUS,
    // Moves the cursor to the digit work
    CODE_INPUT_NEXT_CURSOR,
    CODE_INPUT_NEXT_WAIT = 0xff,
};

// The animations of the cursors: the code's, the keys' on a digit and on Back or OK, and the flash of a pressed key
enum {
    CODE_INPUT_CURSOR_SEQUENCE_CODE,
    CODE_INPUT_CURSOR_SEQUENCE_KEY,
    CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY,
    CODE_INPUT_CURSOR_SEQUENCE_PRESS,
};

// What a button's press animation is doing
enum {
    CODE_INPUT_BUTTON_IDLE,
    CODE_INPUT_BUTTON_PRESSED,
    CODE_INPUT_BUTTON_RELEASED,
};

// An actor's movement: the step of each frame, the frames left and the index of its next scale
typedef struct {
    s16 x;
    s16 y;
    u8 wait;
    u8 scale;
} CodeInputMove;

typedef struct {
    // A digit: 0 while empty, or its value plus 1. A bar: the index of the digit before it. The code's cursor: the
    // index of its digit. Another cursor: its CODEIN_CURSOR_SEQ_*. A button: its CODEIN_BUTTON_*
    int state;
    // The group of a digit, from 1
    int group;
    // Whether a digit is shown large, as the focused group's are
    int size;
    CellActor *actor;
    TouchRect *rect;
    // The key's cursor keeps its column and row in x and y
    CodeInputMove move;
} CodeInputObj;

// The digits of a group, from start up to end
typedef struct {
    u16 start;
    u16 end;
} CodeInputRange;

typedef struct {
    CodeInputObj code[CODE_INPUT_CODE_MAX];
    CodeInputObj bar[CODE_INPUT_BAR_COUNT];
    CodeInputObj cur[CODE_INPUT_CURSOR_COUNT];
    CodeInputObj button[CODE_INPUT_BUTTON_COUNT];
    // Where the code starts for each focus, none and the three groups
    s16 focusX[CODE_INPUT_BLOCK_COUNT + 1];
    CodeInputRange range[CODE_INPUT_BLOCK_COUNT];
    u32 unk228; // never accessed
    int state;
    int unk230; // reset with the state, never read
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
    u32 plttResource[CODE_INPUT_RESOURCE_COUNT];
    u32 charResource[CODE_INPUT_RESOURCE_COUNT];
    u32 unk278[CODE_INPUT_RESOURCE_COUNT]; // never accessed
    u32 cellAnimResource[CODE_INPUT_RESOURCE_COUNT];
    PaletteFade *fade;
    ButtonManager *buttons;
    TouchRect rects[CODE_INPUT_RECT_COUNT + 1];
    // Whether the touch screen was used last, which hides the keys' cursor
    BOOL touchMode;
    BmpOamSystem *bmpOam;
    BmpOamActor *buttonText[CODE_INPUT_BUTTON_COUNT];
    u32 buttonTextPltt;
    BmpWindow *window;
    Font *font;
    TCB *vblankTask;
    // CODEIN_NEXT_*, its group or digit, and whether the cursor goes to the group's last digit
    int next;
    int nextWork;
    BOOL nextLast;
    CodeInputParam param;
} CodeInputWork;

// codein_pv.c
void CodeInput_InitParam(CodeInputWork *work);
BOOL CodeInput_Main(CodeInputWork *work);
void CodeInput_InitButtons(CodeInputWork *work);

// codein_disp.c
void CodeInputDisplay_InitActors(CodeInputWork *work, const BGSystemVRAMConfig *vramConfig);
void CodeInputDisplay_LoadResources(CodeInputWork *work);
void CodeInputDisplay_Free(CodeInputWork *work);
void CodeInputDisplay_AddCodeActors(CodeInputWork *work);
void CodeInputDisplay_AddCursorActors(CodeInputWork *work);
void CodeInputDisplay_AddButtonActors(CodeInputWork *work);
void CodeInputDisplay_SetCursorVisible(CodeInputWork *work, int cursor, BOOL visible);
void CodeInputDisplay_SetCodeCursor(CodeInputWork *work, int digit);
void CodeInputDisplay_SetKeyCursor(CodeInputWork *work, int key);
void CodeInputDisplay_SetCursorOnKey(CodeInputWork *work, int key, int cursor);
void CodeInputDisplay_UpdateCursors(CodeInputWork *work);
void CodeInputDisplay_UpdateButtons(CodeInputWork *work);
// The animation of a digit's actor
int CodeInputDisplay_GetCodeSequence(int state, int size);
void CodeInputDisplay_SetCodeSizes(CodeInputWork *work);
// Puts the digits and bars where the focus has them, at once or by starting their movement
void CodeInputDisplay_SetCodePositions(CodeInputWork *work, BOOL move);
void CodeInputDisplay_UpdateCodeRects(CodeInputWork *work);
void CodeInputDisplay_InitBmpOam(CodeInputWork *work);
void CodeInputDisplay_AddButtonTexts(CodeInputWork *work);
void CodeInputDisplay_CreateMessageWindow(BmpWindow **window, u32 messageId, int bg, int x, int y, int width,
                                          int height, Font *font, int number);
void CodeInputDisplay_DrawMessage(BmpWindow *window, u32 messageId, Font *font, int number);
void CodeInputDisplay_DrawErrorMessage(BmpWindow *window, u32 mode, Font *font, int number);

// A key's center and half its size
typedef struct {
    s16 x;
    s16 y;
    s16 halfWidth;
    s16 halfHeight;
} CodeInputKeyRect;

#endif // POKEBW2_APP_CODE_INPUT_CODE_INPUT_PRIVATE_H
