// The states and the input of the Battle Recorder's code input, which is by touch only. The ROM has no name for this
// file; "br_codein_pv.c" is a guess after overlay 205's codein_pv.c, which it is a copy of. Our names

#include "types.h"
#include "app/battle_recorder/battle_recorder_code_input.h"
#include "app/battle_recorder/battle_recorder_code_input_private.h"
#include "app/battle_recorder/battle_recorder_util.h"
#include "constants/sound.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/input/input_button_manager.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/text/text_string_buffer.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_string_tool.h"

#define KEY_COLUMNS 5
// The frames of a change of focus: the digits move, then finish scaling
#define SCALE_COUNT 6

typedef BOOL (*BattleRecorderCodeInputStateFunction)(BattleRecorderCodeInputWork *wk);

// A key's center and half its size
typedef struct {
    s16 x;
    s16 y;
    s16 halfWidth;
    s16 halfHeight;
} BattleRecorderCodeInputKeyRect;

static void BattleRecorderCodeInput_SetFocus(BattleRecorderCodeInputWork *wk, int focus);
static void BattleRecorderCodeInput_SetState(BattleRecorderCodeInputWork *wk, int state);
// Move-state steps; FINISH is reached by increment and handled by the existing default branch.
enum {
    BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_MOVE = 0,
    BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_SCALE = 1,
    BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_FINISH = 2,
};

// Input-state steps: the first update only advances; later updates poll buttons.
enum {
    BATTLE_RECORDER_CODE_INPUT_INPUT_STEP_START = 0,
    BATTLE_RECORDER_CODE_INPUT_INPUT_STEP_POLL_BUTTONS = 1,
};

static BOOL BattleRecorderCodeInput_StateInit(BattleRecorderCodeInputWork *wk);
static BOOL BattleRecorderCodeInput_StateEnd(BattleRecorderCodeInputWork *wk);
static BOOL BattleRecorderCodeInput_StateInput(BattleRecorderCodeInputWork *wk);
static BOOL BattleRecorderCodeInput_StateMove(BattleRecorderCodeInputWork *wk);
static void BattleRecorderCodeInput_Confirm(BattleRecorderCodeInputWork *wk);
static void BattleRecorderCodeInput_Backspace(BattleRecorderCodeInputWork *wk);
static void BattleRecorderCodeInput_ButtonCallback(u32 button, u32 event, void *work);
static void BattleRecorderCodeInput_RunNext(BattleRecorderCodeInputWork *wk);
static void BattleRecorderCodeInput_ClearNext(BattleRecorderCodeInputWork *wk);
static int BattleRecorderCodeInput_FindGroupFirst(BattleRecorderCodeInputWork *wk, int group);
static int BattleRecorderCodeInput_FindGroupLast(BattleRecorderCodeInputWork *wk, int group);

// By BR_CODEIN_STATE_*
static const BattleRecorderCodeInputStateFunction sBattleRecorderCodeInputStates[] = {
    BattleRecorderCodeInput_StateInit,
    BattleRecorderCodeInput_StateInput,
    BattleRecorderCodeInput_StateMove,
    BattleRecorderCodeInput_StateEnd,
};

// The scales of a digit as it grows and as it shrinks
static fx32 sBattleRecorderCodeInputScalesLarge[] = { 0x800, 0x333, 0x800, FX32_ONE, 0x1333, FX32_ONE, FX32_ONE };
static fx32 sBattleRecorderCodeInputScalesSmall[] = { 0xccd, 0x99a, 0x666, 0x333, 0xccd, FX32_ONE, FX32_ONE };

static void BattleRecorderCodeInput_SetFocus(BattleRecorderCodeInputWork *wk, int focus) {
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

void BattleRecorderCodeInput_InitParam(BattleRecorderCodeInputWork *wk) {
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
    BattleRecorderCodeInput_SetFocus(wk, 1);
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT; i++) {
        wk->codeMax += wk->param.blocks[i];
    }
    {
        int kind = 0;
        // For a Friend Code and for another number, as a battle video's is
        int focusX[2][BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT] = { { 56, 20, 8 }, { 56, 12, 0 } };

        if (wk->param.blocks[0] != 4) {
            kind = 1;
        }
        for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT; i++) {
            wk->focusX[i] = focusX[kind][i];
        }
        wk->focusX[i] = focusX[kind][i - 1];
    }
    count = 0;
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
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

static void BattleRecorderCodeInput_SetState(BattleRecorderCodeInputWork *wk, int state) {
    wk->state = state;
    wk->reserved230 = 0;
    wk->seq = 0;
    wk->count = 0;
}

static BOOL BattleRecorderCodeInput_StateInit(BattleRecorderCodeInputWork *wk) {
    BattleRecorderCodeInputDisplay_GetResources(wk);
    BattleRecorderCodeInputDisplay_SetCodeSizes(wk);
    BattleRecorderCodeInputDisplay_AddCodeActors(wk);
    BattleRecorderCodeInputDisplay_SetCodePositions(wk, FALSE);
    BattleRecorderCodeInputDisplay_AddCursorActors(wk);
    BattleRecorderCodeInputDisplay_AddButtonActors(wk);
    BattleRecorderCodeInputDisplay_UpdateCodeRects(wk);
    BattleRecorderCodeInputDisplay_InitBmpOam(wk);
    BattleRecorderCodeInputDisplay_AddButtonTexts(wk);
    BattleRecorderCodeInput_SetState(wk, BATTLE_RECORDER_CODE_INPUT_STATE_INPUT);
    return FALSE;
}

static BOOL BattleRecorderCodeInput_StateEnd(BattleRecorderCodeInputWork *wk) {
    return TRUE;
}

static BOOL BattleRecorderCodeInput_StateInput(BattleRecorderCodeInputWork *wk) {
    if (wk->seq == BATTLE_RECORDER_CODE_INPUT_INPUT_STEP_START) {
        wk->seq++;
    } else {
        BattleRecorderCodeInput_RunNext(wk);
        GFL_BMN_Main(wk->buttons);
    }
    return FALSE;
}

static BOOL BattleRecorderCodeInput_StateMove(BattleRecorderCodeInputWork *wk) {
    int i;
    CellActorScale scale;
    CellActorPosition pos;
    CellActorPosition barPosition;

    switch (wk->seq) {
    case BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_MOVE:
        BattleRecorderCodeInputDisplay_SetCursorVisible(wk, BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE, FALSE);
        for (i = 0; i < wk->codeMax; i++) {
            if (wk->code[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(wk->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
            pos.x += wk->code[i].move.x;
            pos.y += wk->code[i].move.y;
            CellActor_SetSurfacePosition(wk->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
            wk->code[i].move.wait--;
            if (i >= wk->largeStart && i < wk->largeEnd) {
                scale.x = sBattleRecorderCodeInputScalesLarge[wk->code[i].move.scale];
                scale.y = sBattleRecorderCodeInputScalesLarge[wk->code[i].move.scale];
                CellActor_SetScale(wk->code[i].actor, &scale);
                wk->code[i].move.scale++;
            }
            if (i >= wk->smallStart && i < wk->smallEnd) {
                scale.x = sBattleRecorderCodeInputScalesSmall[wk->code[i].move.scale];
                scale.y = sBattleRecorderCodeInputScalesSmall[wk->code[i].move.scale];
                CellActor_SetScale(wk->code[i].actor, &scale);
                wk->code[i].move.scale++;
            }
        }
        for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
            if (wk->bar[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(wk->bar[i].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
            barPosition.x += wk->bar[i].move.x;
            barPosition.y += wk->bar[i].move.y;
            CellActor_SetSurfacePosition(wk->bar[i].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
            wk->bar[i].move.wait--;
        }
        if (wk->code[0].move.wait == 0) {
            for (i = wk->largeStart; i < wk->largeEnd; i++) {
                CellActor_SetSequence(wk->code[i].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                             wk->code[i].state, wk->code[i].size));
            }
            for (i = wk->smallStart; i < wk->smallEnd; i++) {
                CellActor_SetSequence(wk->code[i].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                             wk->code[i].state, wk->code[i].size));
            }
            wk->seq++;
        }
        wk->count++;
        break;
    case BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_SCALE:
        for (i = wk->largeStart; i < wk->largeEnd; i++) {
            if (wk->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sBattleRecorderCodeInputScalesLarge[wk->code[i].move.scale];
            scale.y = sBattleRecorderCodeInputScalesLarge[wk->code[i].move.scale];
            CellActor_SetScale(wk->code[i].actor, &scale);
            wk->code[i].move.scale++;
        }
        for (i = wk->smallStart; i < wk->smallEnd; i++) {
            if (wk->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sBattleRecorderCodeInputScalesSmall[wk->code[i].move.scale];
            scale.y = sBattleRecorderCodeInputScalesSmall[wk->code[i].move.scale];
            CellActor_SetScale(wk->code[i].actor, &scale);
            wk->code[i].move.scale++;
        }
        wk->count++;
        if (wk->count == SCALE_COUNT) {
            wk->seq++;
        }
        break;
    default:
        BattleRecorderCodeInputDisplay_UpdateCodeRects(wk);
        if (wk->nextLast == FALSE) {
            i = BattleRecorderCodeInput_FindGroupFirst(wk, wk->nextWork);
        } else {
            i = BattleRecorderCodeInput_FindGroupLast(wk, wk->nextWork);
        }
        BattleRecorderCodeInputDisplay_SetCodeCursor(wk, i);
        if (wk->focus != 0) {
            BattleRecorderCodeInputDisplay_SetCursorVisible(wk, BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE, TRUE);
        }
        BattleRecorderCodeInput_ClearNext(wk);
        BattleRecorderCodeInput_SetState(wk, BATTLE_RECORDER_CODE_INPUT_STATE_INPUT);
        break;
    }
    return FALSE;
}

BOOL BattleRecorderCodeInput_MainPrivate(BattleRecorderCodeInputWork *wk) {
    BOOL done = sBattleRecorderCodeInputStates[wk->state](wk);

    BattleRecorderCodeInputDisplay_UpdateCursors(wk);
    return done;
}

// Writes the digits to the parameter's string, empty ones as 0, works out the number and each group's, and ends the
// input
static void BattleRecorderCodeInput_Confirm(BattleRecorderCodeInputWork *wk) {
    int i;
    int block = 0;
    int blockCount = 0;
    StrBuf *digit = GFL_StringBufCreate(100, wk->heapId);

    wk->btn[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].state = 1;
    wk->btn[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].move.wait = 0;
    wk->blockNumber[0] = 0;
    wk->blockNumber[1] = 0;
    wk->blockNumber[2] = 0;
    wk->number = 0;
    for (i = 0; i < wk->codeMax; i++) {
        u32 value;

        if (wk->code[i].state == 0) {
            wk->code[i].state = 1;
            CellActor_SetSequence(wk->code[i].actor,
                                  BattleRecorderCodeInputDisplay_GetCodeSequence(wk->code[i].state, wk->code[i].size));
        }
        value = wk->code[i].state - 1;
        GFL_WordSetFormatNumber(digit, value, 1, 1, TRUE);
        GFL_StringBufConcat(wk->param.stringBuffer, digit);
        wk->blockNumber[block] *= 10;
        wk->blockNumber[block] += value;
        blockCount++;
        if (blockCount >= wk->param.blocks[block]) {
            block++;
            blockCount = 0;
        }
        wk->number *= 10;
        wk->number += value;
    }
    GFL_StringBufFree(digit);
    BattleRecorderCodeInput_SetState(wk, BATTLE_RECORDER_CODE_INPUT_STATE_END);
    wk->result = BATTLE_RECORDER_CODE_INPUT_RESULT_DECIDE;
}

// Clears the cursor's digit and steps back, or goes to the last digit when nothing is focused. At the first digit
// it ends the input instead
static void BattleRecorderCodeInput_Backspace(BattleRecorderCodeInputWork *wk) {
    int digit;
    int group;
    int previousGroup;

    wk->btn[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].state = 1;
    wk->btn[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].move.wait = 0;
    if (wk->focus == 0) {
        wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state = wk->codeMax - 1;
        group = wk->code[wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state].group;
        wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
        wk->nextWork = group;
        wk->nextLast = TRUE;
        return;
    }
    digit = wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state;
    wk->code[digit].state = 0;
    CellActor_SetSequence(wk->code[digit].actor,
                          BattleRecorderCodeInputDisplay_GetCodeSequence(wk->code[digit].state, wk->code[digit].size));
    group = wk->code[digit].group;
    if (digit > 0) {
        CellActor_SetSequence(wk->code[digit - 1].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                             wk->code[digit - 1].state, wk->code[digit - 1].size));
        previousGroup = wk->code[digit - 1].group;
        if (group != previousGroup) {
            wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
            wk->nextWork = previousGroup;
            wk->nextLast = TRUE;
        } else {
            wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
            wk->nextWork = digit - 1;
        }
    } else {
        wk->result = BATTLE_RECORDER_CODE_INPUT_RESULT_CANCEL;
    }
}

void BattleRecorderCodeInput_InitButtons(BattleRecorderCodeInputWork *wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_CODE_MAX; i++) {
        wk->code[i].rect = &wk->rects[i];
    }
    {
        BattleRecorderCodeInputKeyRect keys[BATTLE_RECORDER_CODE_INPUT_KEY_COUNT] = {
            { 32, 80, 20, 20 },   { 80, 80, 20, 20 },   { 128, 80, 20, 20 }, { 176, 80, 20, 20 },
            { 224, 80, 20, 20 },  { 32, 128, 20, 20 },  { 80, 128, 20, 20 }, { 128, 128, 20, 20 },
            { 176, 128, 20, 20 }, { 224, 128, 20, 20 }, { 80, 168, 48, 16 }, { 176, 168, 48, 16 },
        };

        for (; i < BATTLE_RECORDER_CODE_INPUT_RECT_COUNT; i++) {
            wk->rects[i].top = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].y -
                               keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfHeight;
            wk->rects[i].left = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].x -
                                keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfWidth;
            wk->rects[i].bottom = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].y +
                                  keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfHeight;
            wk->rects[i].right = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].x +
                                 keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfWidth;
        }
    }
    wk->rects[BATTLE_RECORDER_CODE_INPUT_RECT_COUNT].top = TOUCH_RECT_END;
    wk->buttons = GFL_BMN_Create(wk->rects, BattleRecorderCodeInput_ButtonCallback, wk, wk->heapId);
}

static void BattleRecorderCodeInput_ButtonCallback(u32 button, u32 event, void *work) {
    BattleRecorderCodeInputWork *wk = work;

    if (wk->state != BATTLE_RECORDER_CODE_INPUT_STATE_INPUT) {
        return;
    }
    if (event == BMN_EVENT_TOUCH) {
        if (button <= BATTLE_RECORDER_CODE_INPUT_RECT_KEYS - 1) {
            if (wk->code[button].size == 1) {
                wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
                wk->nextWork = button;
            } else {
                wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                wk->nextWork = wk->code[button].group;
            }
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            return;
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_BACK) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x = 0;
            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(wk->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_OK) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x = 3;
            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(wk->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        } else {
            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x =
                (button - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS) % KEY_COLUMNS;
            wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y =
                (button - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS) / KEY_COLUMNS;
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
        }
        if (button >= BATTLE_RECORDER_CODE_INPUT_RECT_KEYS && button <= BATTLE_RECORDER_CODE_INPUT_RECT_BACK - 1) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;
            int digit;
            int group;
            int next;
            int nextGroup;

            if (wk->focus != 0) {
                GFL_HIDGetTouchPressedPoint(&x, &y);
                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(wk->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                digit = wk->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state;
                wk->code[digit].state = button - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + 1;
                CellActor_SetSequence(wk->code[digit].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                                 wk->code[digit].state, wk->code[digit].size));
                group = wk->code[digit].group;
                next = digit + 1;
                if (next == wk->codeMax) {
                    wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                    wk->nextWork = 0;
                    wk->nextLast = FALSE;
                } else {
                    nextGroup = wk->code[next].group;
                    if (group != nextGroup) {
                        wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                        wk->nextWork = nextGroup;
                        wk->nextLast = FALSE;
                    } else {
                        wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
                        wk->nextWork = next;
                    }
                }
            }
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_BACK) {
            BattleRecorderCodeInput_Backspace(wk);
        } else {
            BattleRecorderCodeInput_Confirm(wk);
        }
    }
}

// Does what the input asked for: a change of focus, which the move state animates, or a step of the cursor
static void BattleRecorderCodeInput_RunNext(BattleRecorderCodeInputWork *wk) {
    switch (wk->next) {
    case BATTLE_RECORDER_CODE_INPUT_NEXT_NONE:
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS:
        BattleRecorderCodeInput_SetFocus(wk, wk->nextWork);
        BattleRecorderCodeInputDisplay_SetCodeSizes(wk);
        BattleRecorderCodeInputDisplay_SetCodePositions(wk, TRUE);
        BattleRecorderCodeInput_SetState(wk, BATTLE_RECORDER_CODE_INPUT_STATE_MOVE);
        wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_WAIT;
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR:
        BattleRecorderCodeInputDisplay_SetCodeCursor(wk, wk->nextWork);
        BattleRecorderCodeInput_ClearNext(wk);
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_WAIT:
        break;
    }
}

static void BattleRecorderCodeInput_ClearNext(BattleRecorderCodeInputWork *wk) {
    wk->next = BATTLE_RECORDER_CODE_INPUT_NEXT_NONE;
    wk->nextWork = 0;
    wk->nextLast = FALSE;
}

static int BattleRecorderCodeInput_FindGroupFirst(BattleRecorderCodeInputWork *wk, int group) {
    int i;

    for (i = 0; i < wk->codeMax; i++) {
        if (wk->code[i].group == group) {
            return i;
        }
    }
    return 0;
}

static int BattleRecorderCodeInput_FindGroupLast(BattleRecorderCodeInputWork *wk, int group) {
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
