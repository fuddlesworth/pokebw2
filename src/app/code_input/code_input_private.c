#include "types.h"
#include "app/code_input/code_input.h"
#include "app/code_input/code_input_private.h"
#include "constants/sound.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/player/player_code_input_param.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_string_tool.h"
#include "system/ui/ui_wipe.h"

// The code input screen's states and input. The ROM has no name for this file; "codein_pv.c" is a guess from
// pokeplatinum, whose code input screen has the same three files. Our names

#define KEY_COLUMNS 5
#define KEY_ROWS 3
// The frames of a change of focus: the digits move, then finish scaling
#define MOVE_FRAMES 4
#define SCALE_COUNT 6

// The steps of the end, error, input and move states
enum {
    END_SEQUENCE_FADE_OUT,
    END_SEQUENCE_WAIT_FADE,
};

enum {
    ERROR_SEQUENCE_SHOW,
    ERROR_SEQUENCE_WAIT,
};

enum {
    INPUT_SEQUENCE_WAIT_WIPE,
    INPUT_SEQUENCE_RUN,
};

enum {
    MOVE_SEQUENCE_MOVE,
    MOVE_SEQUENCE_SCALE,
};

typedef BOOL (*CodeInputStateFunction)(CodeInputWork *work);

// A key's center and half its size
typedef struct {
    s16 x;
    s16 y;
    s16 halfWidth;
    s16 halfHeight;
} CodeInputKeyRect;

static void CodeInput_SetFocus(CodeInputWork *work, int focus);
static void CodeInput_SetState(CodeInputWork *work, int state);
static BOOL CodeInput_StateInit(CodeInputWork *work);
static BOOL CodeInput_StateEnd(CodeInputWork *work);
static BOOL CodeInput_StateError(CodeInputWork *work);
static BOOL CodeInput_StateInput(CodeInputWork *work);
static BOOL CodeInput_StateMove(CodeInputWork *work);
static void CodeInput_HandleKeys(CodeInputWork *work);
static int CodeInput_GetNumber(CodeInputWork *work);
static BOOL CodeInput_IsNumberValid(CodeInputWork *work);
static void CodeInput_Confirm(CodeInputWork *work);
static void CodeInput_Backspace(CodeInputWork *work);
static void CodeInput_SetKeyCursorByRect(CodeInputWork *work, int rect);
static void CodeInput_ButtonCallback(u32 button, u32 event, void *work);
static void CodeInput_RunNext(CodeInputWork *work);
static void CodeInput_ClearNext(CodeInputWork *work);
static int CodeInput_FindGroupFirst(CodeInputWork *work, int group);
static int CodeInput_FindGroupLast(CodeInputWork *work, int group);

// By CODEIN_STATE_*
static const CodeInputStateFunction sCodeInputStates[] = {
    CodeInput_StateInit, CodeInput_StateInput, CodeInput_StateMove, CodeInput_StateEnd, CodeInput_StateError,
};

// The column and row of each key, by its touch rectangle
static const u8 sCodeInputKeyCursorPosition[CODE_INPUT_KEY_COUNT][2] = {
    { 0, 0 }, { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 0, 1 },
    { 1, 1 }, { 2, 1 }, { 3, 1 }, { 4, 1 }, { 0, 2 }, { 3, 2 },
};

// The scales of a digit as it grows and as it shrinks
static fx32 sCodeInputScalesLarge[] = { 0x800, 0x333, 0x800, FX32_ONE, 0x1333, FX32_ONE, FX32_ONE };
static fx32 sCodeInputScalesSmall[] = { 0xccd, 0x99a, 0x666, 0x333, 0xccd, FX32_ONE, FX32_ONE };

static void CodeInput_SetFocus(CodeInputWork *work, int focus) {
    work->focusOld = work->focus;
    work->focus = focus;
    work->largeStart = 0;
    work->largeEnd = 0;
    work->smallStart = 0;
    work->smallEnd = 0;
    if (focus != 0) {
        work->largeStart = work->range[focus - 1].start;
        work->largeEnd = work->range[focus - 1].end;
    }
    if (work->focusOld != 0) {
        work->smallStart = work->range[work->focusOld - 1].start;
        work->smallEnd = work->range[work->focusOld - 1].end;
    }
}

void CodeInput_InitParam(CodeInputWork *work) {
    int i;
    int j;
    int count;

    work->touchMode = TRUE;
    work->range[0].start = 0;
    work->range[0].end = work->param.blocks[0];
    work->range[1].start = work->param.blocks[0];
    work->range[1].end = work->param.blocks[0] + work->param.blocks[1];
    work->range[2].start = work->param.blocks[0] + work->param.blocks[1];
    work->range[2].end = work->param.blocks[0] + work->param.blocks[1] + work->param.blocks[2];
    CodeInput_SetFocus(work, 1);
    for (i = 0; i < CODE_INPUT_BLOCK_COUNT; i++) {
        work->codeMax += work->param.blocks[i];
    }
    {
        int kind = 0;
        // For a Friend Code and for a single number
        int focusX[2][CODE_INPUT_BLOCK_COUNT] = { { 56, 20, 8 }, { 56, 12, 0 } };

        if (work->param.blocks[0] != CODE_INPUT_FRIEND_CODE_BLOCK) {
            kind = 1;
        }
        for (i = 0; i < CODE_INPUT_BLOCK_COUNT; i++) {
            work->focusX[i] = focusX[kind][i];
        }
        work->focusX[i] = focusX[kind][i - 1];
    }
    count = 0;
    for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
        count += work->param.blocks[i];
        work->bar[i].state = count - 1;
    }
    i = 0;
    count = 0;
    do {
        for (j = 0; j < work->param.blocks[i]; j++) {
            work->code[count].group = i + 1;
            count++;
        }
        i++;
    } while (count < work->codeMax);
}

static void CodeInput_SetState(CodeInputWork *work, int state) {
    work->state = state;
    work->unk230 = 0;
    work->seq = 0;
    work->count = 0;
}

static BOOL CodeInput_StateInit(CodeInputWork *work) {
    CodeInputDisplay_LoadResources(work);
    CodeInputDisplay_SetCodeSizes(work);
    CodeInputDisplay_AddCodeActors(work);
    CodeInputDisplay_SetCodePositions(work, FALSE);
    CodeInputDisplay_AddCursorActors(work);
    CodeInputDisplay_AddButtonActors(work);
    CodeInputDisplay_UpdateCodeRects(work);
    CodeInputDisplay_InitBmpOam(work);
    CodeInputDisplay_AddButtonTexts(work);
    CodeInputDisplay_CreateMessageWindow(&work->window, work->param.mode, 4, 2, 19, 27, 4, work->font, work->param.max);
    CodeInput_SetState(work, CODE_INPUT_STATE_INPUT);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_CODE_INPUT);
    return FALSE;
}

static BOOL CodeInput_StateEnd(CodeInputWork *work) {
    switch (work->seq) {
    case END_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_CODE_INPUT);
        work->seq++;
        break;
    case END_SEQUENCE_WAIT_FADE:
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL CodeInput_StateError(CodeInputWork *work) {
    switch (work->seq) {
    case ERROR_SEQUENCE_SHOW:
        CodeInputDisplay_DrawErrorMessage(work->window, work->param.mode, work->font, work->param.max);
        work->seq++;
        break;
    case ERROR_SEQUENCE_WAIT:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) ||
            GFL_HIDIsTouchPressed()) {
            CodeInputDisplay_DrawMessage(work->window, work->param.mode, work->font, work->param.max);
            CodeInput_SetState(work, CODE_INPUT_STATE_INPUT);
        }
        break;
    }
    return FALSE;
}

static BOOL CodeInput_StateInput(CodeInputWork *work) {
    if (work->seq == INPUT_SEQUENCE_WAIT_WIPE) {
        if (GFL_WipeIsFinished() == TRUE) {
            work->seq++;
        }
    } else {
        CodeInput_RunNext(work);
        GFL_BMN_Main(work->buttons);
        CodeInput_HandleKeys(work);
    }
    return FALSE;
}

static BOOL CodeInput_StateMove(CodeInputWork *work) {
    int i;
    CellActorScale scale;
    CellActorPosition pos;
    CellActorPosition barPosition;

    switch (work->seq) {
    case MOVE_SEQUENCE_MOVE:
        CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_CODE, FALSE);
        for (i = 0; i < work->codeMax; i++) {
            if (work->code[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(work->code[i].actor, &pos, 0);
            pos.x += work->code[i].move.x;
            pos.y += work->code[i].move.y;
            CellActor_SetSurfacePosition(work->code[i].actor, &pos, 0);
            work->code[i].move.wait--;
            if (i >= work->largeStart && i < work->largeEnd) {
                scale.x = sCodeInputScalesLarge[work->code[i].move.scale];
                scale.y = sCodeInputScalesLarge[work->code[i].move.scale];
                CellActor_SetScale(work->code[i].actor, &scale);
                work->code[i].move.scale++;
            }
            if (i >= work->smallStart && i < work->smallEnd) {
                scale.x = sCodeInputScalesSmall[work->code[i].move.scale];
                scale.y = sCodeInputScalesSmall[work->code[i].move.scale];
                CellActor_SetScale(work->code[i].actor, &scale);
                work->code[i].move.scale++;
            }
        }
        for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
            if (work->bar[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(work->bar[i].actor, &barPosition, 0);
            barPosition.x += work->bar[i].move.x;
            barPosition.y += work->bar[i].move.y;
            CellActor_SetSurfacePosition(work->bar[i].actor, &barPosition, 0);
            work->bar[i].move.wait--;
        }
        if (work->code[0].move.wait == 0) {
            for (i = work->largeStart; i < work->largeEnd; i++) {
                CellActor_SetSequence(work->code[i].actor,
                                      CodeInputDisplay_GetCodeSequence(work->code[i].state, work->code[i].size));
            }
            for (i = work->smallStart; i < work->smallEnd; i++) {
                CellActor_SetSequence(work->code[i].actor,
                                      CodeInputDisplay_GetCodeSequence(work->code[i].state, work->code[i].size));
            }
            work->seq++;
        }
        work->count++;
        break;
    case MOVE_SEQUENCE_SCALE:
        for (i = work->largeStart; i < work->largeEnd; i++) {
            if (work->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sCodeInputScalesLarge[work->code[i].move.scale];
            scale.y = sCodeInputScalesLarge[work->code[i].move.scale];
            CellActor_SetScale(work->code[i].actor, &scale);
            work->code[i].move.scale++;
        }
        for (i = work->smallStart; i < work->smallEnd; i++) {
            if (work->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sCodeInputScalesSmall[work->code[i].move.scale];
            scale.y = sCodeInputScalesSmall[work->code[i].move.scale];
            CellActor_SetScale(work->code[i].actor, &scale);
            work->code[i].move.scale++;
        }
        work->count++;
        if (work->count == SCALE_COUNT) {
            work->seq++;
        }
        break;
    default:
        CodeInputDisplay_UpdateCodeRects(work);
        if (work->nextLast == FALSE) {
            i = CodeInput_FindGroupFirst(work, work->nextWork);
        } else {
            i = CodeInput_FindGroupLast(work, work->nextWork);
        }
        CodeInputDisplay_SetCodeCursor(work, i);
        if (work->focus != 0) {
            CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_CODE, TRUE);
        }
        CodeInput_ClearNext(work);
        CodeInput_SetState(work, CODE_INPUT_STATE_INPUT);
        break;
    }
    return FALSE;
}

BOOL CodeInput_Main(CodeInputWork *work) {
    BOOL done = sCodeInputStates[work->state](work);

    CodeInputDisplay_UpdateCursors(work);
    CodeInputDisplay_UpdateButtons(work);
    return done;
}

static void CodeInput_HandleKeys(CodeInputWork *work) {
    int keys[KEY_ROWS][KEY_COLUMNS] = {
        { 0, 1, 2, 3, 4 },
        { 5, 6, 7, 8, 9 },
        { CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_OK, CODE_INPUT_KEY_OK },
    };
    BOOL moved = FALSE;
    int key = keys[work->cur[CODE_INPUT_CURSOR_KEY].move.y][work->cur[CODE_INPUT_CURSOR_KEY].move.x];

    // The first key press after a touch only shows the cursor
    if (work->touchMode == TRUE && GCTX_HIDGetPressedKeys()) {
        work->touchMode = FALSE;
        CodeInputDisplay_SetKeyCursor(work, key);
        if (key == CODE_INPUT_KEY_BACK || key == CODE_INPUT_KEY_OK) {
            if (work->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY) {
                work->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY;
            }
        } else {
            if (work->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_KEY) {
                work->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
            }
        }
        return;
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (work->cur[CODE_INPUT_CURSOR_KEY].move.y > 0) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.y--;
        } else {
            work->cur[CODE_INPUT_CURSOR_KEY].move.y = KEY_ROWS - 1;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        work->cur[CODE_INPUT_CURSOR_KEY].move.y++;
        work->cur[CODE_INPUT_CURSOR_KEY].move.y %= KEY_ROWS;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (key == CODE_INPUT_KEY_BACK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
        } else if (key == CODE_INPUT_KEY_OK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
        } else {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x++;
            work->cur[CODE_INPUT_CURSOR_KEY].move.x %= KEY_COLUMNS;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (key == CODE_INPUT_KEY_BACK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
        } else if (key == CODE_INPUT_KEY_OK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
        } else if (work->cur[CODE_INPUT_CURSOR_KEY].move.x > 0) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x--;
        } else {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = KEY_COLUMNS - 1;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (key == CODE_INPUT_KEY_BACK) {
            CodeInput_Backspace(work);
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
        } else if (key == CODE_INPUT_KEY_OK) {
            if (CodeInput_IsNumberValid(work)) {
                CodeInput_Confirm(work);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else {
                CodeInput_SetState(work, CODE_INPUT_STATE_ERROR);
            }
        } else {
            int digit;
            int group;
            int next;
            int nextGroup;

            if (work->focus == 0) {
                return;
            }
            digit = work->cur[CODE_INPUT_CURSOR_CODE].state;
            work->code[digit].state = key + 1;
            CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, FALSE);
            CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_PRESS, TRUE);
            CodeInputDisplay_SetCursorOnKey(work, key, CODE_INPUT_CURSOR_PRESS);
            CellActor_SetSequence(work->code[digit].actor,
                                  CodeInputDisplay_GetCodeSequence(work->code[digit].state, work->code[digit].size));
            CellActor_SetSequence(work->cur[CODE_INPUT_CURSOR_PRESS].actor, CODE_INPUT_CURSOR_SEQUENCE_PRESS);
            group = work->code[digit].group;
            next = digit + 1;
            if (next == work->codeMax) {
                work->next = CODE_INPUT_NEXT_FOCUS;
                work->nextWork = 0;
                work->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
                work->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
                moved = TRUE;
            } else {
                nextGroup = work->code[next].group;
                if (group != nextGroup) {
                    work->next = CODE_INPUT_NEXT_FOCUS;
                    work->nextWork = nextGroup;
                } else {
                    work->next = CODE_INPUT_NEXT_CURSOR;
                    work->nextWork = next;
                }
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        CodeInput_Backspace(work);
        GFL_SoundSEPlay(SEQ_SE_CANCEL3);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
        int digit;

        if (work->cur[CODE_INPUT_CURSOR_CODE].state == 0) {
            work->cur[CODE_INPUT_CURSOR_CODE].state = work->codeMax - 1;
        } else {
            work->cur[CODE_INPUT_CURSOR_CODE].state--;
        }
        digit = work->cur[CODE_INPUT_CURSOR_CODE].state;
        if (work->code[digit].size == 1) {
            work->next = CODE_INPUT_NEXT_CURSOR;
            work->nextWork = digit;
        } else {
            work->next = CODE_INPUT_NEXT_FOCUS;
            work->nextWork = work->code[digit].group;
            work->nextLast = TRUE;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
        int digit;

        if (work->cur[CODE_INPUT_CURSOR_CODE].state == work->codeMax - 1) {
            work->cur[CODE_INPUT_CURSOR_CODE].state = 0;
        } else {
            work->cur[CODE_INPUT_CURSOR_CODE].state++;
        }
        digit = work->cur[CODE_INPUT_CURSOR_CODE].state;
        if (work->code[digit].size == 1) {
            work->next = CODE_INPUT_NEXT_CURSOR;
            work->nextWork = digit;
        } else {
            work->next = CODE_INPUT_NEXT_FOCUS;
            work->nextWork = work->code[digit].group;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    if (moved == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        key = keys[work->cur[CODE_INPUT_CURSOR_KEY].move.y][work->cur[CODE_INPUT_CURSOR_KEY].move.x];
        CodeInputDisplay_SetKeyCursor(work, key);
        if (key == CODE_INPUT_KEY_BACK || key == CODE_INPUT_KEY_OK) {
            if (work->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY) {
                work->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY;
            }
        } else {
            if (work->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_KEY) {
                work->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
            }
        }
    }
}

// The number the digits make, empty ones counting as 0
static int CodeInput_GetNumber(CodeInputWork *work) {
    int i;
    int number = 0;
    int place = 1;

    for (i = work->codeMax - 1; i > -1; i--) {
        if (work->code[i].state != 0) {
            number += (work->code[i].state - 1) * place;
        }
        place *= 10;
    }
    return number;
}

// Whether the number is at most the parameter's largest. A Friend Code always is
static BOOL CodeInput_IsNumberValid(CodeInputWork *work) {
    if (work->param.mode == CODE_INPUT_MODE_FRIEND_CODE) {
        return TRUE;
    }
    if (CodeInput_GetNumber(work) <= work->param.max) {
        return TRUE;
    }
    return FALSE;
}

// Writes the digits to the parameter's string, empty ones as 0, and ends the screen
static void CodeInput_Confirm(CodeInputWork *work) {
    int i;
    StringBuf *digit = GFL_StringBufCreate(100, HEAPID_CODE_INPUT);

    work->button[1].state = CODE_INPUT_BUTTON_PRESSED;
    work->button[1].move.wait = 0;
    for (i = 0; i < work->codeMax; i++) {
        if (work->code[i].state == 0) {
            work->code[i].state = 1;
            CellActor_SetSequence(work->code[i].actor,
                                  CodeInputDisplay_GetCodeSequence(work->code[i].state, work->code[i].size));
        }
        GFL_WordSetFormatNumber(digit, work->code[i].state - 1, 1, 1, TRUE);
        GFL_StringBufConcat(work->param.str, digit);
    }
    GFL_StringBufFree(digit);
    CodeInput_SetState(work, CODE_INPUT_STATE_END);
}

// Clears the cursor's digit and steps back, or goes to the last digit when nothing is focused
static void CodeInput_Backspace(CodeInputWork *work) {
    int digit;
    int group;
    int previousGroup;

    work->button[0].state = CODE_INPUT_BUTTON_PRESSED;
    work->button[0].move.wait = 0;
    if (work->focus == 0) {
        work->cur[CODE_INPUT_CURSOR_CODE].state = work->codeMax - 1;
        group = work->code[work->cur[CODE_INPUT_CURSOR_CODE].state].group;
        work->next = CODE_INPUT_NEXT_FOCUS;
        work->nextWork = group;
        work->nextLast = TRUE;
        return;
    }
    digit = work->cur[CODE_INPUT_CURSOR_CODE].state;
    work->code[digit].state = 0;
    CellActor_SetSequence(work->code[digit].actor,
                          CodeInputDisplay_GetCodeSequence(work->code[digit].state, work->code[digit].size));
    group = work->code[digit].group;
    if (digit > 0) {
        CellActor_SetSequence(
            work->code[digit - 1].actor,
            CodeInputDisplay_GetCodeSequence(work->code[digit - 1].state, work->code[digit - 1].size));
        previousGroup = work->code[digit - 1].group;
        if (group != previousGroup) {
            work->next = CODE_INPUT_NEXT_FOCUS;
            work->nextWork = previousGroup;
            work->nextLast = TRUE;
        } else {
            work->next = CODE_INPUT_NEXT_CURSOR;
            work->nextWork = digit - 1;
        }
    }
}

void CodeInput_InitButtons(CodeInputWork *work) {
    int i;

    for (i = 0; i < CODE_INPUT_CODE_MAX; i++) {
        work->code[i].rect = &work->rects[i];
    }
    {
        CodeInputKeyRect keys[CODE_INPUT_KEY_COUNT] = {
            { 32, 80, 20, 20 },   { 80, 80, 20, 20 },   { 128, 80, 20, 20 }, { 176, 80, 20, 20 },
            { 224, 80, 20, 20 },  { 32, 128, 20, 20 },  { 80, 128, 20, 20 }, { 128, 128, 20, 20 },
            { 176, 128, 20, 20 }, { 224, 128, 20, 20 }, { 64, 176, 60, 12 }, { 192, 176, 60, 12 },
        };

        for (; i < CODE_INPUT_RECT_COUNT; i++) {
            work->rects[i].top = keys[i - CODE_INPUT_RECT_KEYS].y - keys[i - CODE_INPUT_RECT_KEYS].halfHeight;
            work->rects[i].left = keys[i - CODE_INPUT_RECT_KEYS].x - keys[i - CODE_INPUT_RECT_KEYS].halfWidth;
            work->rects[i].bottom = keys[i - CODE_INPUT_RECT_KEYS].y + keys[i - CODE_INPUT_RECT_KEYS].halfHeight;
            work->rects[i].right = keys[i - CODE_INPUT_RECT_KEYS].x + keys[i - CODE_INPUT_RECT_KEYS].halfWidth;
        }
    }
    work->rects[CODE_INPUT_RECT_COUNT].top = TOUCH_RECT_END;
    work->buttons = GFL_BMN_Create(work->rects, CodeInput_ButtonCallback, work, HEAPID_CODE_INPUT);
}

static void CodeInput_SetKeyCursorByRect(CodeInputWork *work, int rect) {
    if (rect >= CODE_INPUT_RECT_KEYS && rect < CODE_INPUT_RECT_COUNT) {
        work->cur[CODE_INPUT_CURSOR_KEY].move.x = sCodeInputKeyCursorPosition[rect - CODE_INPUT_RECT_KEYS][0];
        work->cur[CODE_INPUT_CURSOR_KEY].move.y = sCodeInputKeyCursorPosition[rect - CODE_INPUT_RECT_KEYS][1];
    }
}

static void CodeInput_ButtonCallback(u32 button, u32 event, void *data) {
    CodeInputWork *work = data;

    if (work->state != CODE_INPUT_STATE_INPUT) {
        return;
    }
    if (work->touchMode != TRUE) {
        work->touchMode = TRUE;
    }
    if (event == BMN_EVENT_TOUCH) {
        if (button <= CODE_INPUT_RECT_KEYS - 1) {
            if (work->code[button].size == 1) {
                work->next = CODE_INPUT_NEXT_CURSOR;
                work->nextWork = button;
            } else {
                work->next = CODE_INPUT_NEXT_FOCUS;
                work->nextWork = work->code[button].group;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        } else if (button == CODE_INPUT_RECT_BACK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
            work->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            CodeInput_Backspace(work);
        } else if (button == CODE_INPUT_RECT_OK) {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
            work->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
            if (CodeInput_IsNumberValid(work)) {
                CodeInput_Confirm(work);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else {
                CodeInput_SetState(work, CODE_INPUT_STATE_ERROR);
            }
        } else if (button >= CODE_INPUT_RECT_KEYS && button <= CODE_INPUT_RECT_BACK - 1) {
            int digit;
            int key;
            int group;
            int next;
            int nextGroup;

            if (work->focus != 0) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                digit = work->cur[CODE_INPUT_CURSOR_CODE].state;
                work->code[digit].state = button - CODE_INPUT_RECT_KEYS + 1;
                CellActor_SetSequence(work->code[digit].actor, CodeInputDisplay_GetCodeSequence(
                                                                   work->code[digit].state, work->code[digit].size));
                CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, TRUE);
                key = button - CODE_INPUT_RECT_KEYS;
                CodeInputDisplay_SetKeyCursor(work, key);
                CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_KEY, FALSE);
                CodeInputDisplay_SetCursorVisible(work, CODE_INPUT_CURSOR_PRESS, TRUE);
                CodeInputDisplay_SetCursorOnKey(work, key, CODE_INPUT_CURSOR_PRESS);
                CellActor_SetSequence(work->cur[CODE_INPUT_CURSOR_PRESS].actor, CODE_INPUT_CURSOR_SEQUENCE_PRESS);
                group = work->code[digit].group;
                next = digit + 1;
                if (next == work->codeMax) {
                    work->next = CODE_INPUT_NEXT_FOCUS;
                    work->nextWork = 0;
                    work->nextLast = FALSE;
                } else {
                    nextGroup = work->code[next].group;
                    if (group != nextGroup) {
                        work->next = CODE_INPUT_NEXT_FOCUS;
                        work->nextWork = nextGroup;
                        work->nextLast = FALSE;
                    } else {
                        work->next = CODE_INPUT_NEXT_CURSOR;
                        work->nextWork = next;
                    }
                }
                CodeInput_SetKeyCursorByRect(work, button);
            }
        } else {
            work->cur[CODE_INPUT_CURSOR_KEY].move.x = (button - CODE_INPUT_RECT_KEYS) % KEY_COLUMNS;
            work->cur[CODE_INPUT_CURSOR_KEY].move.y = (button - CODE_INPUT_RECT_KEYS) / KEY_COLUMNS;
        }
    }
}

// Does what the input asked for: a change of focus, which the move state animates, or a step of the cursor
static void CodeInput_RunNext(CodeInputWork *work) {
    switch (work->next) {
    case CODE_INPUT_NEXT_NONE:
        break;
    case CODE_INPUT_NEXT_FOCUS:
        CodeInput_SetFocus(work, work->nextWork);
        CodeInputDisplay_SetCodeSizes(work);
        CodeInputDisplay_SetCodePositions(work, TRUE);
        CodeInput_SetState(work, CODE_INPUT_STATE_MOVE);
        work->next = CODE_INPUT_NEXT_WAIT;
        break;
    case CODE_INPUT_NEXT_CURSOR:
        CodeInputDisplay_SetCodeCursor(work, work->nextWork);
        CodeInput_ClearNext(work);
        break;
    case CODE_INPUT_NEXT_WAIT:
        break;
    }
}

static void CodeInput_ClearNext(CodeInputWork *work) {
    work->next = CODE_INPUT_NEXT_NONE;
    work->nextWork = 0;
    work->nextLast = FALSE;
}

static int CodeInput_FindGroupFirst(CodeInputWork *work, int group) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        if (work->code[i].group == group) {
            return i;
        }
    }
    return 0;
}

static int CodeInput_FindGroupLast(CodeInputWork *work, int group) {
    int i;
    BOOL found = FALSE;

    for (i = 0; i < work->codeMax; i++) {
        if (work->code[i].group == group) {
            found = TRUE;
        } else if (found == TRUE) {
            return i - 1;
        }
    }
    return work->codeMax - 1;
}
