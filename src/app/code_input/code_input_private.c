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

typedef BOOL (*CodeInputStateFunction)(CodeInputWork *wk);

// A key's center and half its size
typedef struct {
    s16 x;
    s16 y;
    s16 halfWidth;
    s16 halfHeight;
} CodeInputKeyRect;

static void CodeInput_SetFocus(CodeInputWork *wk, int focus);
static void CodeInput_SetState(CodeInputWork *wk, int state);
static BOOL CodeInput_StateInit(CodeInputWork *wk);
static BOOL CodeInput_StateEnd(CodeInputWork *wk);
static BOOL CodeInput_StateError(CodeInputWork *wk);
static BOOL CodeInput_StateInput(CodeInputWork *wk);
static BOOL CodeInput_StateMove(CodeInputWork *wk);
static void CodeInput_HandleKeys(CodeInputWork *wk);
static int CodeInput_GetNumber(CodeInputWork *wk);
static BOOL CodeInput_IsNumberValid(CodeInputWork *wk);
static void CodeInput_Confirm(CodeInputWork *wk);
static void CodeInput_Backspace(CodeInputWork *wk);
static void CodeInput_SetKeyCursorByRect(CodeInputWork *wk, int rect);
static void CodeInput_ButtonCallback(u32 button, u32 event, void *work);
static void CodeInput_RunNext(CodeInputWork *wk);
static void CodeInput_ClearNext(CodeInputWork *wk);
static int CodeInput_FindGroupFirst(CodeInputWork *wk, int group);
static int CodeInput_FindGroupLast(CodeInputWork *wk, int group);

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

static void CodeInput_SetFocus(CodeInputWork *wk, int focus) {
    wk->focusOld = wk->focus;
    wk->focus = focus;
    wk->largeStart = 0;
    wk->largeEnd = 0;
    wk->smallStart = 0;
    wk->smallEnd = 0;
    if (focus != 0) {
        wk->largeStart = wk->range[focus - 1].start;
        wk->largeEnd = wk->range[focus - 1].end;
    }
    if (wk->focusOld != 0) {
        wk->smallStart = wk->range[wk->focusOld - 1].start;
        wk->smallEnd = wk->range[wk->focusOld - 1].end;
    }
}

void CodeInput_InitParam(CodeInputWork *wk) {
    int i;
    int j;
    int count;

    wk->touchMode = TRUE;
    wk->range[0].start = 0;
    wk->range[0].end = wk->param.blocks[0];
    wk->range[1].start = wk->param.blocks[0];
    wk->range[1].end = wk->param.blocks[0] + wk->param.blocks[1];
    wk->range[2].start = wk->param.blocks[0] + wk->param.blocks[1];
    wk->range[2].end = wk->param.blocks[0] + wk->param.blocks[1] + wk->param.blocks[2];
    CodeInput_SetFocus(wk, 1);
    for (i = 0; i < CODE_INPUT_BLOCK_COUNT; i++) {
        wk->codeMax += wk->param.blocks[i];
    }
    {
        int kind = 0;
        // For a Friend Code and for a single number
        int focusX[2][CODE_INPUT_BLOCK_COUNT] = { { 56, 20, 8 }, { 56, 12, 0 } };

        if (wk->param.blocks[0] != CODE_INPUT_FRIEND_CODE_BLOCK) {
            kind = 1;
        }
        for (i = 0; i < CODE_INPUT_BLOCK_COUNT; i++) {
            wk->focusX[i] = focusX[kind][i];
        }
        wk->focusX[i] = focusX[kind][i - 1];
    }
    count = 0;
    for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
        count += wk->param.blocks[i];
        wk->bar[i].state = count - 1;
    }
    i = 0;
    count = 0;
    do {
        for (j = 0; j < wk->param.blocks[i]; j++) {
            wk->code[count].group = i + 1;
            count++;
        }
        i++;
    } while (count < wk->codeMax);
}

static void CodeInput_SetState(CodeInputWork *wk, int state) {
    wk->state = state;
    wk->unk230 = 0;
    wk->seq = 0;
    wk->count = 0;
}

static BOOL CodeInput_StateInit(CodeInputWork *wk) {
    CodeInputDisplay_LoadResources(wk);
    CodeInputDisplay_SetCodeSizes(wk);
    CodeInputDisplay_AddCodeActors(wk);
    CodeInputDisplay_SetCodePositions(wk, FALSE);
    CodeInputDisplay_AddCursorActors(wk);
    CodeInputDisplay_AddButtonActors(wk);
    CodeInputDisplay_UpdateCodeRects(wk);
    CodeInputDisplay_InitBmpOam(wk);
    CodeInputDisplay_AddButtonTexts(wk);
    CodeInputDisplay_CreateMessageWindow(&wk->window, wk->param.mode, 4, 2, 19, 27, 4, wk->font, wk->param.max);
    CodeInput_SetState(wk, CODE_INPUT_STATE_INPUT);
    GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, WIPE_COLOR_BLACK, 6, 1, HEAPID_CODE_INPUT);
    return FALSE;
}

static BOOL CodeInput_StateEnd(CodeInputWork *wk) {
    switch (wk->seq) {
    case END_SEQUENCE_FADE_OUT:
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, WIPE_COLOR_BLACK, 6, 1, HEAPID_CODE_INPUT);
        wk->seq++;
        break;
    case END_SEQUENCE_WAIT_FADE:
        if (GFL_WipeIsFinished() == TRUE) {
            wk->seq++;
        }
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

static BOOL CodeInput_StateError(CodeInputWork *wk) {
    switch (wk->seq) {
    case ERROR_SEQUENCE_SHOW:
        CodeInputDisplay_DrawErrorMessage(wk->window, wk->param.mode, wk->font, wk->param.max);
        wk->seq++;
        break;
    case ERROR_SEQUENCE_WAIT:
        if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) ||
            GFL_HIDIsTouchPressed()) {
            CodeInputDisplay_DrawMessage(wk->window, wk->param.mode, wk->font, wk->param.max);
            CodeInput_SetState(wk, CODE_INPUT_STATE_INPUT);
        }
        break;
    }
    return FALSE;
}

static BOOL CodeInput_StateInput(CodeInputWork *wk) {
    if (wk->seq == INPUT_SEQUENCE_WAIT_WIPE) {
        if (GFL_WipeIsFinished() == TRUE) {
            wk->seq++;
        }
    } else {
        CodeInput_RunNext(wk);
        GFL_BMN_Main(wk->buttons);
        CodeInput_HandleKeys(wk);
    }
    return FALSE;
}

static BOOL CodeInput_StateMove(CodeInputWork *wk) {
    int i;
    CellActorScale scale;
    CellActorPosition pos;
    CellActorPosition barPosition;

    switch (wk->seq) {
    case MOVE_SEQUENCE_MOVE:
        CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_CODE, FALSE);
        for (i = 0; i < wk->codeMax; i++) {
            if (wk->code[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(wk->code[i].actor, &pos, 0);
            pos.x += wk->code[i].move.x;
            pos.y += wk->code[i].move.y;
            CellActor_SetSurfacePosition(wk->code[i].actor, &pos, 0);
            wk->code[i].move.wait--;
            if (i >= wk->largeStart && i < wk->largeEnd) {
                scale.x = sCodeInputScalesLarge[wk->code[i].move.scale];
                scale.y = sCodeInputScalesLarge[wk->code[i].move.scale];
                CellActor_SetScale(wk->code[i].actor, &scale);
                wk->code[i].move.scale++;
            }
            if (i >= wk->smallStart && i < wk->smallEnd) {
                scale.x = sCodeInputScalesSmall[wk->code[i].move.scale];
                scale.y = sCodeInputScalesSmall[wk->code[i].move.scale];
                CellActor_SetScale(wk->code[i].actor, &scale);
                wk->code[i].move.scale++;
            }
        }
        for (i = 0; i < CODE_INPUT_BAR_COUNT; i++) {
            if (wk->bar[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(wk->bar[i].actor, &barPosition, 0);
            barPosition.x += wk->bar[i].move.x;
            barPosition.y += wk->bar[i].move.y;
            CellActor_SetSurfacePosition(wk->bar[i].actor, &barPosition, 0);
            wk->bar[i].move.wait--;
        }
        if (wk->code[0].move.wait == 0) {
            for (i = wk->largeStart; i < wk->largeEnd; i++) {
                CellActor_SetSequence(wk->code[i].actor,
                                      CodeInputDisplay_GetCodeSequence(wk->code[i].state, wk->code[i].size));
            }
            for (i = wk->smallStart; i < wk->smallEnd; i++) {
                CellActor_SetSequence(wk->code[i].actor,
                                      CodeInputDisplay_GetCodeSequence(wk->code[i].state, wk->code[i].size));
            }
            wk->seq++;
        }
        wk->count++;
        break;
    case MOVE_SEQUENCE_SCALE:
        for (i = wk->largeStart; i < wk->largeEnd; i++) {
            if (wk->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sCodeInputScalesLarge[wk->code[i].move.scale];
            scale.y = sCodeInputScalesLarge[wk->code[i].move.scale];
            CellActor_SetScale(wk->code[i].actor, &scale);
            wk->code[i].move.scale++;
        }
        for (i = wk->smallStart; i < wk->smallEnd; i++) {
            if (wk->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sCodeInputScalesSmall[wk->code[i].move.scale];
            scale.y = sCodeInputScalesSmall[wk->code[i].move.scale];
            CellActor_SetScale(wk->code[i].actor, &scale);
            wk->code[i].move.scale++;
        }
        wk->count++;
        if (wk->count == SCALE_COUNT) {
            wk->seq++;
        }
        break;
    default:
        CodeInputDisplay_UpdateCodeRects(wk);
        if (wk->nextLast == FALSE) {
            i = CodeInput_FindGroupFirst(wk, wk->nextWork);
        } else {
            i = CodeInput_FindGroupLast(wk, wk->nextWork);
        }
        CodeInputDisplay_SetCodeCursor(wk, i);
        if (wk->focus != 0) {
            CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_CODE, TRUE);
        }
        CodeInput_ClearNext(wk);
        CodeInput_SetState(wk, CODE_INPUT_STATE_INPUT);
        break;
    }
    return FALSE;
}

BOOL CodeInput_Main(CodeInputWork *wk) {
    BOOL done = sCodeInputStates[wk->state](wk);

    CodeInputDisplay_UpdateCursors(wk);
    CodeInputDisplay_UpdateButtons(wk);
    return done;
}

static void CodeInput_HandleKeys(CodeInputWork *wk) {
    int keys[KEY_ROWS][KEY_COLUMNS] = {
        { 0, 1, 2, 3, 4 },
        { 5, 6, 7, 8, 9 },
        { CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_BACK, CODE_INPUT_KEY_OK, CODE_INPUT_KEY_OK },
    };
    BOOL moved = FALSE;
    int key = keys[wk->cur[CODE_INPUT_CURSOR_KEY].move.y][wk->cur[CODE_INPUT_CURSOR_KEY].move.x];

    // The first key press after a touch only shows the cursor
    if (wk->touchMode == TRUE && GCTX_HIDGetPressedKeys()) {
        wk->touchMode = FALSE;
        CodeInputDisplay_SetKeyCursor(wk, key);
        if (key == CODE_INPUT_KEY_BACK || key == CODE_INPUT_KEY_OK) {
            if (wk->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY) {
                wk->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY;
            }
        } else {
            if (wk->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_KEY) {
                wk->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
            }
        }
        return;
    }
    if (GCTX_HIDGetTypedKeys() & PAD_KEY_UP) {
        if (wk->cur[CODE_INPUT_CURSOR_KEY].move.y > 0) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.y--;
        } else {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.y = KEY_ROWS - 1;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_DOWN) {
        wk->cur[CODE_INPUT_CURSOR_KEY].move.y++;
        wk->cur[CODE_INPUT_CURSOR_KEY].move.y %= KEY_ROWS;
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_RIGHT) {
        if (key == CODE_INPUT_KEY_BACK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
        } else if (key == CODE_INPUT_KEY_OK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
        } else {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x++;
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x %= KEY_COLUMNS;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetTypedKeys() & PAD_KEY_LEFT) {
        if (key == CODE_INPUT_KEY_BACK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
        } else if (key == CODE_INPUT_KEY_OK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
        } else if (wk->cur[CODE_INPUT_CURSOR_KEY].move.x > 0) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x--;
        } else {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = KEY_COLUMNS - 1;
        }
        moved = TRUE;
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_A) {
        if (key == CODE_INPUT_KEY_BACK) {
            CodeInput_Backspace(wk);
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
        } else if (key == CODE_INPUT_KEY_OK) {
            if (CodeInput_IsNumberValid(wk)) {
                CodeInput_Confirm(wk);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else {
                CodeInput_SetState(wk, CODE_INPUT_STATE_ERROR);
            }
        } else {
            int digit;
            int group;
            int next;
            int nextGroup;

            if (wk->focus == 0) {
                return;
            }
            digit = wk->cur[CODE_INPUT_CURSOR_CODE].state;
            wk->code[digit].state = key + 1;
            CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, FALSE);
            CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_PRESS, TRUE);
            CodeInputDisplay_SetCursorOnKey(wk, key, CODE_INPUT_CURSOR_PRESS);
            CellActor_SetSequence(wk->code[digit].actor,
                                  CodeInputDisplay_GetCodeSequence(wk->code[digit].state, wk->code[digit].size));
            CellActor_SetSequence(wk->cur[CODE_INPUT_CURSOR_PRESS].actor, CODE_INPUT_CURSOR_SEQUENCE_PRESS);
            group = wk->code[digit].group;
            next = digit + 1;
            if (next == wk->codeMax) {
                wk->next = CODE_INPUT_NEXT_FOCUS;
                wk->nextWork = 0;
                wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
                wk->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
                moved = TRUE;
            } else {
                nextGroup = wk->code[next].group;
                if (group != nextGroup) {
                    wk->next = CODE_INPUT_NEXT_FOCUS;
                    wk->nextWork = nextGroup;
                } else {
                    wk->next = CODE_INPUT_NEXT_CURSOR;
                    wk->nextWork = next;
                }
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
            }
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        CodeInput_Backspace(wk);
        GFL_SoundSEPlay(SEQ_SE_CANCEL3);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_L) {
        int digit;

        if (wk->cur[CODE_INPUT_CURSOR_CODE].state == 0) {
            wk->cur[CODE_INPUT_CURSOR_CODE].state = wk->codeMax - 1;
        } else {
            wk->cur[CODE_INPUT_CURSOR_CODE].state--;
        }
        digit = wk->cur[CODE_INPUT_CURSOR_CODE].state;
        if (wk->code[digit].size == 1) {
            wk->next = CODE_INPUT_NEXT_CURSOR;
            wk->nextWork = digit;
        } else {
            wk->next = CODE_INPUT_NEXT_FOCUS;
            wk->nextWork = wk->code[digit].group;
            wk->nextLast = TRUE;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    } else if (GCTX_HIDGetTypedKeys() & PAD_BUTTON_R) {
        int digit;

        if (wk->cur[CODE_INPUT_CURSOR_CODE].state == wk->codeMax - 1) {
            wk->cur[CODE_INPUT_CURSOR_CODE].state = 0;
        } else {
            wk->cur[CODE_INPUT_CURSOR_CODE].state++;
        }
        digit = wk->cur[CODE_INPUT_CURSOR_CODE].state;
        if (wk->code[digit].size == 1) {
            wk->next = CODE_INPUT_NEXT_CURSOR;
            wk->nextWork = digit;
        } else {
            wk->next = CODE_INPUT_NEXT_FOCUS;
            wk->nextWork = wk->code[digit].group;
        }
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
    }
    if (moved == TRUE) {
        GFL_SoundSEPlay(SEQ_SE_SELECT1);
        key = keys[wk->cur[CODE_INPUT_CURSOR_KEY].move.y][wk->cur[CODE_INPUT_CURSOR_KEY].move.x];
        CodeInputDisplay_SetKeyCursor(wk, key);
        if (key == CODE_INPUT_KEY_BACK || key == CODE_INPUT_KEY_OK) {
            if (wk->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY) {
                wk->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_WIDE_KEY;
            }
        } else {
            if (wk->cur[CODE_INPUT_CURSOR_KEY].state != CODE_INPUT_CURSOR_SEQUENCE_KEY) {
                wk->cur[CODE_INPUT_CURSOR_KEY].state = CODE_INPUT_CURSOR_SEQUENCE_KEY;
            }
        }
    }
}

// The number the digits make, empty ones counting as 0
static int CodeInput_GetNumber(CodeInputWork *wk) {
    int i;
    int number = 0;
    int place = 1;

    for (i = wk->codeMax - 1; i > -1; i--) {
        if (wk->code[i].state != 0) {
            number += (wk->code[i].state - 1) * place;
        }
        place *= 10;
    }
    return number;
}

// Whether the number is at most the parameter's largest. A Friend Code always is
static BOOL CodeInput_IsNumberValid(CodeInputWork *wk) {
    if (wk->param.mode == CODE_INPUT_MODE_FRIEND_CODE) {
        return TRUE;
    }
    if (CodeInput_GetNumber(wk) <= wk->param.max) {
        return TRUE;
    }
    return FALSE;
}

// Writes the digits to the parameter's string, empty ones as 0, and ends the screen
static void CodeInput_Confirm(CodeInputWork *wk) {
    int i;
    StrBuf *digit = GFL_StringBufCreate(100, HEAPID_CODE_INPUT);

    wk->btn[1].state = CODE_INPUT_BUTTON_PRESSED;
    wk->btn[1].move.wait = 0;
    for (i = 0; i < wk->codeMax; i++) {
        if (wk->code[i].state == 0) {
            wk->code[i].state = 1;
            CellActor_SetSequence(wk->code[i].actor,
                                  CodeInputDisplay_GetCodeSequence(wk->code[i].state, wk->code[i].size));
        }
        GFL_WordSetFormatNumber(digit, wk->code[i].state - 1, 1, 1, TRUE);
        GFL_StringBufConcat(wk->param.str, digit);
    }
    GFL_StringBufFree(digit);
    CodeInput_SetState(wk, CODE_INPUT_STATE_END);
}

// Clears the cursor's digit and steps back, or goes to the last digit when nothing is focused
static void CodeInput_Backspace(CodeInputWork *wk) {
    int digit;
    int group;
    int previousGroup;

    wk->btn[0].state = CODE_INPUT_BUTTON_PRESSED;
    wk->btn[0].move.wait = 0;
    if (wk->focus == 0) {
        wk->cur[CODE_INPUT_CURSOR_CODE].state = wk->codeMax - 1;
        group = wk->code[wk->cur[CODE_INPUT_CURSOR_CODE].state].group;
        wk->next = CODE_INPUT_NEXT_FOCUS;
        wk->nextWork = group;
        wk->nextLast = TRUE;
        return;
    }
    digit = wk->cur[CODE_INPUT_CURSOR_CODE].state;
    wk->code[digit].state = 0;
    CellActor_SetSequence(wk->code[digit].actor,
                          CodeInputDisplay_GetCodeSequence(wk->code[digit].state, wk->code[digit].size));
    group = wk->code[digit].group;
    if (digit > 0) {
        CellActor_SetSequence(wk->code[digit - 1].actor,
                              CodeInputDisplay_GetCodeSequence(wk->code[digit - 1].state, wk->code[digit - 1].size));
        previousGroup = wk->code[digit - 1].group;
        if (group != previousGroup) {
            wk->next = CODE_INPUT_NEXT_FOCUS;
            wk->nextWork = previousGroup;
            wk->nextLast = TRUE;
        } else {
            wk->next = CODE_INPUT_NEXT_CURSOR;
            wk->nextWork = digit - 1;
        }
    }
}

void CodeInput_InitButtons(CodeInputWork *wk) {
    int i;

    for (i = 0; i < CODE_INPUT_CODE_MAX; i++) {
        wk->code[i].rect = &wk->rects[i];
    }
    {
        CodeInputKeyRect keys[CODE_INPUT_KEY_COUNT] = {
            { 32, 80, 20, 20 },   { 80, 80, 20, 20 },   { 128, 80, 20, 20 }, { 176, 80, 20, 20 },
            { 224, 80, 20, 20 },  { 32, 128, 20, 20 },  { 80, 128, 20, 20 }, { 128, 128, 20, 20 },
            { 176, 128, 20, 20 }, { 224, 128, 20, 20 }, { 64, 176, 60, 12 }, { 192, 176, 60, 12 },
        };

        for (; i < CODE_INPUT_RECT_COUNT; i++) {
            wk->rects[i].top = keys[i - CODE_INPUT_RECT_KEYS].y - keys[i - CODE_INPUT_RECT_KEYS].halfHeight;
            wk->rects[i].left = keys[i - CODE_INPUT_RECT_KEYS].x - keys[i - CODE_INPUT_RECT_KEYS].halfWidth;
            wk->rects[i].bottom = keys[i - CODE_INPUT_RECT_KEYS].y + keys[i - CODE_INPUT_RECT_KEYS].halfHeight;
            wk->rects[i].right = keys[i - CODE_INPUT_RECT_KEYS].x + keys[i - CODE_INPUT_RECT_KEYS].halfWidth;
        }
    }
    wk->rects[CODE_INPUT_RECT_COUNT].top = TOUCH_RECT_END;
    wk->buttons = GFL_BMN_Create(wk->rects, CodeInput_ButtonCallback, wk, HEAPID_CODE_INPUT);
}

static void CodeInput_SetKeyCursorByRect(CodeInputWork *wk, int rect) {
    if (rect >= CODE_INPUT_RECT_KEYS && rect < CODE_INPUT_RECT_COUNT) {
        wk->cur[CODE_INPUT_CURSOR_KEY].move.x = sCodeInputKeyCursorPosition[rect - CODE_INPUT_RECT_KEYS][0];
        wk->cur[CODE_INPUT_CURSOR_KEY].move.y = sCodeInputKeyCursorPosition[rect - CODE_INPUT_RECT_KEYS][1];
    }
}

static void CodeInput_ButtonCallback(u32 button, u32 event, void *work) {
    CodeInputWork *wk = work;

    if (wk->state != CODE_INPUT_STATE_INPUT) {
        return;
    }
    if (wk->touchMode != TRUE) {
        wk->touchMode = TRUE;
    }
    if (event == BMN_EVENT_TOUCH) {
        if (button <= CODE_INPUT_RECT_KEYS - 1) {
            if (wk->code[button].size == 1) {
                wk->next = CODE_INPUT_NEXT_CURSOR;
                wk->nextWork = button;
            } else {
                wk->next = CODE_INPUT_NEXT_FOCUS;
                wk->nextWork = wk->code[button].group;
            }
            GFL_SoundSEPlay(SEQ_SE_SELECT1);
        } else if (button == CODE_INPUT_RECT_BACK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 0;
            wk->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_CANCEL3);
            CodeInput_Backspace(wk);
        } else if (button == CODE_INPUT_RECT_OK) {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = 3;
            wk->cur[CODE_INPUT_CURSOR_KEY].move.y = 2;
            if (CodeInput_IsNumberValid(wk)) {
                CodeInput_Confirm(wk);
                GFL_SoundSEPlay(SEQ_SE_DECIDE2);
            } else {
                CodeInput_SetState(wk, CODE_INPUT_STATE_ERROR);
            }
        } else if (button >= CODE_INPUT_RECT_KEYS && button <= CODE_INPUT_RECT_BACK - 1) {
            int digit;
            int key;
            int group;
            int next;
            int nextGroup;

            if (wk->focus != 0) {
                GFL_SoundSEPlay(SEQ_SE_DECIDE1);
                digit = wk->cur[CODE_INPUT_CURSOR_CODE].state;
                wk->code[digit].state = button - CODE_INPUT_RECT_KEYS + 1;
                CellActor_SetSequence(wk->code[digit].actor,
                                      CodeInputDisplay_GetCodeSequence(wk->code[digit].state, wk->code[digit].size));
                CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, TRUE);
                key = button - CODE_INPUT_RECT_KEYS;
                CodeInputDisplay_SetKeyCursor(wk, key);
                CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_KEY, FALSE);
                CodeInputDisplay_SetCursorVisible(wk, CODE_INPUT_CURSOR_PRESS, TRUE);
                CodeInputDisplay_SetCursorOnKey(wk, key, CODE_INPUT_CURSOR_PRESS);
                CellActor_SetSequence(wk->cur[CODE_INPUT_CURSOR_PRESS].actor, CODE_INPUT_CURSOR_SEQUENCE_PRESS);
                group = wk->code[digit].group;
                next = digit + 1;
                if (next == wk->codeMax) {
                    wk->next = CODE_INPUT_NEXT_FOCUS;
                    wk->nextWork = 0;
                    wk->nextLast = FALSE;
                } else {
                    nextGroup = wk->code[next].group;
                    if (group != nextGroup) {
                        wk->next = CODE_INPUT_NEXT_FOCUS;
                        wk->nextWork = nextGroup;
                        wk->nextLast = FALSE;
                    } else {
                        wk->next = CODE_INPUT_NEXT_CURSOR;
                        wk->nextWork = next;
                    }
                }
                CodeInput_SetKeyCursorByRect(wk, button);
            }
        } else {
            wk->cur[CODE_INPUT_CURSOR_KEY].move.x = (button - CODE_INPUT_RECT_KEYS) % KEY_COLUMNS;
            wk->cur[CODE_INPUT_CURSOR_KEY].move.y = (button - CODE_INPUT_RECT_KEYS) / KEY_COLUMNS;
        }
    }
}

// Does what the input asked for: a change of focus, which the move state animates, or a step of the cursor
static void CodeInput_RunNext(CodeInputWork *wk) {
    switch (wk->next) {
    case CODE_INPUT_NEXT_NONE:
        break;
    case CODE_INPUT_NEXT_FOCUS:
        CodeInput_SetFocus(wk, wk->nextWork);
        CodeInputDisplay_SetCodeSizes(wk);
        CodeInputDisplay_SetCodePositions(wk, TRUE);
        CodeInput_SetState(wk, CODE_INPUT_STATE_MOVE);
        wk->next = CODE_INPUT_NEXT_WAIT;
        break;
    case CODE_INPUT_NEXT_CURSOR:
        CodeInputDisplay_SetCodeCursor(wk, wk->nextWork);
        CodeInput_ClearNext(wk);
        break;
    case CODE_INPUT_NEXT_WAIT:
        break;
    }
}

static void CodeInput_ClearNext(CodeInputWork *wk) {
    wk->next = CODE_INPUT_NEXT_NONE;
    wk->nextWork = 0;
    wk->nextLast = FALSE;
}

static int CodeInput_FindGroupFirst(CodeInputWork *wk, int group) {
    int i;

    for (i = 0; i < wk->codeMax; i++) {
        if (wk->code[i].group == group) {
            return i;
        }
    }
    return 0;
}

static int CodeInput_FindGroupLast(CodeInputWork *wk, int group) {
    int i;
    BOOL found = FALSE;

    for (i = 0; i < wk->codeMax; i++) {
        if (wk->code[i].group == group) {
            found = TRUE;
        } else if (found == TRUE) {
            return i - 1;
        }
    }
    return wk->codeMax - 1;
}
