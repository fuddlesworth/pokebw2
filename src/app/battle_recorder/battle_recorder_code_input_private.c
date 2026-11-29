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

typedef BOOL (*BattleRecorderCodeInputStateFunction)(BattleRecorderCodeInputWork *work);

// A key's center and half its size
typedef struct {
    s16 x;
    s16 y;
    s16 halfWidth;
    s16 halfHeight;
} BattleRecorderCodeInputKeyRect;

static void BattleRecorderCodeInput_SetFocus(BattleRecorderCodeInputWork *work, int focus);
static void BattleRecorderCodeInput_SetState(BattleRecorderCodeInputWork *work, int state);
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

static BOOL BattleRecorderCodeInput_StateInit(BattleRecorderCodeInputWork *work);
static BOOL BattleRecorderCodeInput_StateEnd(BattleRecorderCodeInputWork *work);
static BOOL BattleRecorderCodeInput_StateInput(BattleRecorderCodeInputWork *work);
static BOOL BattleRecorderCodeInput_StateMove(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInput_Confirm(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInput_Backspace(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInput_ButtonCallback(u32 button, u32 event, void *work);
static void BattleRecorderCodeInput_RunNext(BattleRecorderCodeInputWork *work);
static void BattleRecorderCodeInput_ClearNext(BattleRecorderCodeInputWork *work);
static int BattleRecorderCodeInput_FindGroupFirst(BattleRecorderCodeInputWork *work, int group);
static int BattleRecorderCodeInput_FindGroupLast(BattleRecorderCodeInputWork *work, int group);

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

static void BattleRecorderCodeInput_SetFocus(BattleRecorderCodeInputWork *work, int focus) {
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

void BattleRecorderCodeInput_InitParam(BattleRecorderCodeInputWork *work) {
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
    BattleRecorderCodeInput_SetFocus(work, 1);
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT; i++) {
        work->codeMax += work->param.blocks[i];
    }
    {
        int kind = 0;
        // For a Friend Code and for another number, as a battle video's is
        int focusX[2][BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT] = { { 56, 20, 8 }, { 56, 12, 0 } };

        if (work->param.blocks[0] != 4) {
            kind = 1;
        }
        for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BLOCK_COUNT; i++) {
            work->focusX[i] = focusX[kind][i];
        }
        work->focusX[i] = focusX[kind][i - 1];
    }
    count = 0;
    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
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

static void BattleRecorderCodeInput_SetState(BattleRecorderCodeInputWork *work, int state) {
    work->state = state;
    work->reserved230 = 0;
    work->seq = 0;
    work->count = 0;
}

static BOOL BattleRecorderCodeInput_StateInit(BattleRecorderCodeInputWork *work) {
    BattleRecorderCodeInputDisplay_GetResources(work);
    BattleRecorderCodeInputDisplay_SetCodeSizes(work);
    BattleRecorderCodeInputDisplay_AddCodeActors(work);
    BattleRecorderCodeInputDisplay_SetCodePositions(work, FALSE);
    BattleRecorderCodeInputDisplay_AddCursorActors(work);
    BattleRecorderCodeInputDisplay_AddButtonActors(work);
    BattleRecorderCodeInputDisplay_UpdateCodeRects(work);
    BattleRecorderCodeInputDisplay_InitBmpOam(work);
    BattleRecorderCodeInputDisplay_AddButtonTexts(work);
    BattleRecorderCodeInput_SetState(work, BATTLE_RECORDER_CODE_INPUT_STATE_INPUT);
    return FALSE;
}

static BOOL BattleRecorderCodeInput_StateEnd(BattleRecorderCodeInputWork *work) {
    return TRUE;
}

static BOOL BattleRecorderCodeInput_StateInput(BattleRecorderCodeInputWork *work) {
    if (work->seq == BATTLE_RECORDER_CODE_INPUT_INPUT_STEP_START) {
        work->seq++;
    } else {
        BattleRecorderCodeInput_RunNext(work);
        GFL_BMN_Main(work->buttons);
    }
    return FALSE;
}

static BOOL BattleRecorderCodeInput_StateMove(BattleRecorderCodeInputWork *work) {
    int i;
    CellActorScale scale;
    CellActorPosition pos;
    CellActorPosition barPosition;

    switch (work->seq) {
    case BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_MOVE:
        BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE, FALSE);
        for (i = 0; i < work->codeMax; i++) {
            if (work->code[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(work->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
            pos.x += work->code[i].move.x;
            pos.y += work->code[i].move.y;
            CellActor_SetSurfacePosition(work->code[i].actor, &pos, CELL_ACTOR_SURFACE_SUB);
            work->code[i].move.wait--;
            if (i >= work->largeStart && i < work->largeEnd) {
                scale.x = sBattleRecorderCodeInputScalesLarge[work->code[i].move.scale];
                scale.y = sBattleRecorderCodeInputScalesLarge[work->code[i].move.scale];
                CellActor_SetScale(work->code[i].actor, &scale);
                work->code[i].move.scale++;
            }
            if (i >= work->smallStart && i < work->smallEnd) {
                scale.x = sBattleRecorderCodeInputScalesSmall[work->code[i].move.scale];
                scale.y = sBattleRecorderCodeInputScalesSmall[work->code[i].move.scale];
                CellActor_SetScale(work->code[i].actor, &scale);
                work->code[i].move.scale++;
            }
        }
        for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_BAR_COUNT; i++) {
            if (work->bar[i].move.wait == 0) {
                continue;
            }
            CellActor_GetSurfacePosition(work->bar[i].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
            barPosition.x += work->bar[i].move.x;
            barPosition.y += work->bar[i].move.y;
            CellActor_SetSurfacePosition(work->bar[i].actor, &barPosition, CELL_ACTOR_SURFACE_SUB);
            work->bar[i].move.wait--;
        }
        if (work->code[0].move.wait == 0) {
            for (i = work->largeStart; i < work->largeEnd; i++) {
                CellActor_SetSequence(work->code[i].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                               work->code[i].state, work->code[i].size));
            }
            for (i = work->smallStart; i < work->smallEnd; i++) {
                CellActor_SetSequence(work->code[i].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                               work->code[i].state, work->code[i].size));
            }
            work->seq++;
        }
        work->count++;
        break;
    case BATTLE_RECORDER_CODE_INPUT_MOVE_STEP_SCALE:
        for (i = work->largeStart; i < work->largeEnd; i++) {
            if (work->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sBattleRecorderCodeInputScalesLarge[work->code[i].move.scale];
            scale.y = sBattleRecorderCodeInputScalesLarge[work->code[i].move.scale];
            CellActor_SetScale(work->code[i].actor, &scale);
            work->code[i].move.scale++;
        }
        for (i = work->smallStart; i < work->smallEnd; i++) {
            if (work->code[i].move.scale == SCALE_COUNT) {
                continue;
            }
            scale.x = sBattleRecorderCodeInputScalesSmall[work->code[i].move.scale];
            scale.y = sBattleRecorderCodeInputScalesSmall[work->code[i].move.scale];
            CellActor_SetScale(work->code[i].actor, &scale);
            work->code[i].move.scale++;
        }
        work->count++;
        if (work->count == SCALE_COUNT) {
            work->seq++;
        }
        break;
    default:
        BattleRecorderCodeInputDisplay_UpdateCodeRects(work);
        if (work->nextLast == FALSE) {
            i = BattleRecorderCodeInput_FindGroupFirst(work, work->nextWork);
        } else {
            i = BattleRecorderCodeInput_FindGroupLast(work, work->nextWork);
        }
        BattleRecorderCodeInputDisplay_SetCodeCursor(work, i);
        if (work->focus != 0) {
            BattleRecorderCodeInputDisplay_SetCursorVisible(work, BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE, TRUE);
        }
        BattleRecorderCodeInput_ClearNext(work);
        BattleRecorderCodeInput_SetState(work, BATTLE_RECORDER_CODE_INPUT_STATE_INPUT);
        break;
    }
    return FALSE;
}

BOOL BattleRecorderCodeInput_MainPrivate(BattleRecorderCodeInputWork *work) {
    BOOL done = sBattleRecorderCodeInputStates[work->state](work);

    BattleRecorderCodeInputDisplay_UpdateCursors(work);
    return done;
}

// Writes the digits to the parameter's string, empty ones as 0, works out the number and each group's, and ends the
// input
static void BattleRecorderCodeInput_Confirm(BattleRecorderCodeInputWork *work) {
    int i;
    int block = 0;
    int blockCount = 0;
    StringBuf *digit = GFL_StringBufCreate(100, work->heapId);

    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].state = 1;
    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_OK].move.wait = 0;
    work->blockNumber[0] = 0;
    work->blockNumber[1] = 0;
    work->blockNumber[2] = 0;
    work->number = 0;
    for (i = 0; i < work->codeMax; i++) {
        u32 value;

        if (work->code[i].state == 0) {
            work->code[i].state = 1;
            CellActor_SetSequence(work->code[i].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                           work->code[i].state, work->code[i].size));
        }
        value = work->code[i].state - 1;
        GFL_WordSetFormatNumber(digit, value, 1, 1, TRUE);
        GFL_StringBufConcat(work->param.stringBuffer, digit);
        work->blockNumber[block] *= 10;
        work->blockNumber[block] += value;
        blockCount++;
        if (blockCount >= work->param.blocks[block]) {
            block++;
            blockCount = 0;
        }
        work->number *= 10;
        work->number += value;
    }
    GFL_StringBufFree(digit);
    BattleRecorderCodeInput_SetState(work, BATTLE_RECORDER_CODE_INPUT_STATE_END);
    work->result = BATTLE_RECORDER_CODE_INPUT_RESULT_DECIDE;
}

// Clears the cursor's digit and steps back, or goes to the last digit when nothing is focused. At the first digit
// it ends the input instead
static void BattleRecorderCodeInput_Backspace(BattleRecorderCodeInputWork *work) {
    int digit;
    int group;
    int previousGroup;

    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].state = 1;
    work->button[BATTLE_RECORDER_CODE_INPUT_BUTTON_BACK].move.wait = 0;
    if (work->focus == 0) {
        work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state = work->codeMax - 1;
        group = work->code[work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state].group;
        work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
        work->nextWork = group;
        work->nextLast = TRUE;
        return;
    }
    digit = work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state;
    work->code[digit].state = 0;
    CellActor_SetSequence(work->code[digit].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                       work->code[digit].state, work->code[digit].size));
    group = work->code[digit].group;
    if (digit > 0) {
        CellActor_SetSequence(
            work->code[digit - 1].actor,
            BattleRecorderCodeInputDisplay_GetCodeSequence(work->code[digit - 1].state, work->code[digit - 1].size));
        previousGroup = work->code[digit - 1].group;
        if (group != previousGroup) {
            work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
            work->nextWork = previousGroup;
            work->nextLast = TRUE;
        } else {
            work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
            work->nextWork = digit - 1;
        }
    } else {
        work->result = BATTLE_RECORDER_CODE_INPUT_RESULT_CANCEL;
    }
}

void BattleRecorderCodeInput_InitButtons(BattleRecorderCodeInputWork *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_CODE_INPUT_CODE_MAX; i++) {
        work->code[i].rect = &work->rects[i];
    }
    {
        BattleRecorderCodeInputKeyRect keys[BATTLE_RECORDER_CODE_INPUT_KEY_COUNT] = {
            { 32, 80, 20, 20 },   { 80, 80, 20, 20 },   { 128, 80, 20, 20 }, { 176, 80, 20, 20 },
            { 224, 80, 20, 20 },  { 32, 128, 20, 20 },  { 80, 128, 20, 20 }, { 128, 128, 20, 20 },
            { 176, 128, 20, 20 }, { 224, 128, 20, 20 }, { 80, 168, 48, 16 }, { 176, 168, 48, 16 },
        };

        for (; i < BATTLE_RECORDER_CODE_INPUT_RECT_COUNT; i++) {
            work->rects[i].top = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].y -
                                 keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfHeight;
            work->rects[i].left = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].x -
                                  keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfWidth;
            work->rects[i].bottom = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].y +
                                    keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfHeight;
            work->rects[i].right = keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].x +
                                   keys[i - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS].halfWidth;
        }
    }
    work->rects[BATTLE_RECORDER_CODE_INPUT_RECT_COUNT].top = TOUCH_RECT_END;
    work->buttons = GFL_BMN_Create(work->rects, BattleRecorderCodeInput_ButtonCallback, work, work->heapId);
}

static void BattleRecorderCodeInput_ButtonCallback(u32 button, u32 event, void *data) {
    BattleRecorderCodeInputWork *work = data;

    if (work->state != BATTLE_RECORDER_CODE_INPUT_STATE_INPUT) {
        return;
    }
    if (event == BMN_EVENT_TOUCH) {
        if (button <= BATTLE_RECORDER_CODE_INPUT_RECT_KEYS - 1) {
            if (work->code[button].size == 1) {
                work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
                work->nextWork = button;
            } else {
                work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                work->nextWork = work->code[button].group;
            }
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            return;
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_BACK) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x = 0;
            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_OK) {
            u32 x;
            u32 y;
            BattleRecorderPoint pos;

            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x = 3;
            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y = 2;
            GFL_SoundSEPlay(SEQ_SE_BREC_06);
            GFL_HIDGetTouchPressedPoint(&x, &y);
            pos.x = x;
            pos.y = y;
            BattleRecorderBallEffect_Start(work->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
        } else {
            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.x =
                (button - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS) % KEY_COLUMNS;
            work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_KEY].move.y =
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

            if (work->focus != 0) {
                GFL_HIDGetTouchPressedPoint(&x, &y);
                pos.x = x;
                pos.y = y;
                BattleRecorderBallEffect_Start(work->param.ballEffect, BATTLE_RECORDER_BALL_EFFECT_SPREAD, &pos);
                digit = work->cur[BATTLE_RECORDER_CODE_INPUT_CURSOR_CODE].state;
                work->code[digit].state = button - BATTLE_RECORDER_CODE_INPUT_RECT_KEYS + 1;
                CellActor_SetSequence(work->code[digit].actor, BattleRecorderCodeInputDisplay_GetCodeSequence(
                                                                   work->code[digit].state, work->code[digit].size));
                group = work->code[digit].group;
                next = digit + 1;
                if (next == work->codeMax) {
                    work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                    work->nextWork = 0;
                    work->nextLast = FALSE;
                } else {
                    nextGroup = work->code[next].group;
                    if (group != nextGroup) {
                        work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS;
                        work->nextWork = nextGroup;
                        work->nextLast = FALSE;
                    } else {
                        work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR;
                        work->nextWork = next;
                    }
                }
            }
        } else if (button == BATTLE_RECORDER_CODE_INPUT_RECT_BACK) {
            BattleRecorderCodeInput_Backspace(work);
        } else {
            BattleRecorderCodeInput_Confirm(work);
        }
    }
}

// Does what the input asked for: a change of focus, which the move state animates, or a step of the cursor
static void BattleRecorderCodeInput_RunNext(BattleRecorderCodeInputWork *work) {
    switch (work->next) {
    case BATTLE_RECORDER_CODE_INPUT_NEXT_NONE:
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_FOCUS:
        BattleRecorderCodeInput_SetFocus(work, work->nextWork);
        BattleRecorderCodeInputDisplay_SetCodeSizes(work);
        BattleRecorderCodeInputDisplay_SetCodePositions(work, TRUE);
        BattleRecorderCodeInput_SetState(work, BATTLE_RECORDER_CODE_INPUT_STATE_MOVE);
        work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_WAIT;
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_CURSOR:
        BattleRecorderCodeInputDisplay_SetCodeCursor(work, work->nextWork);
        BattleRecorderCodeInput_ClearNext(work);
        break;
    case BATTLE_RECORDER_CODE_INPUT_NEXT_WAIT:
        break;
    }
}

static void BattleRecorderCodeInput_ClearNext(BattleRecorderCodeInputWork *work) {
    work->next = BATTLE_RECORDER_CODE_INPUT_NEXT_NONE;
    work->nextWork = 0;
    work->nextLast = FALSE;
}

static int BattleRecorderCodeInput_FindGroupFirst(BattleRecorderCodeInputWork *work, int group) {
    int i;

    for (i = 0; i < work->codeMax; i++) {
        if (work->code[i].group == group) {
            return i;
        }
    }
    return 0;
}

static int BattleRecorderCodeInput_FindGroupLast(BattleRecorderCodeInputWork *work, int group) {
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
