#include "app/easy_chat/easy_chat_input_view_tool.h"
#include "types.h"
#include "app/easy_chat/easy_chat_input_view.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/task/task_tcb.h"
#include "nitro/hw.h"

// The phrase input's BG effects: a BG scrolled by a step each frame, and a blend or a brightness changed by a step
// each frame, run by V-blank tasks. The ROM doesn't name this file; pmsiv_tool.c is a guess after its neighbors. The
// names are ours, guessed

static void EasyChatInputViewTool_ScrollTask(TCB *tcb, void *data);
static void EasyChatInputViewTool_BlendTask(TCB *tcb, void *data);
static void EasyChatInputViewTool_BrightTask(TCB *tcb, void *data);

const CellActorPosition EASY_CHAT_INPUT_VIEW_CURSOR_HIDE_POSITION = { 400, 300 };

void EasyChatInputViewTool_SetupScrollWork(EasyChatInputViewToolScrollWork *work, u32 bg, int direction, int vector,
                                           int wait) {
    work->bg = bg;
    if (direction == EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_X) {
        work->pos = GFL_BGSystemGetBGOffsetX2(bg);
        work->op = BG_MOVE_SET_X;
    } else {
        work->pos = GFL_BGSystemGetBGOffsetY2(bg);
        work->op = BG_MOVE_SET_Y;
    }
    work->endPosition = (work->pos + vector) & 0x1ff;
    work->pos <<= FX32_SHIFT;
    work->step = (vector << FX32_SHIFT) / wait;
    work->timer = wait;
    work->seq = 0;
}

enum {
    STEP_ADD_TASK,
    STEP_WAIT_TIMER,
    STEP_DONE,
};

BOOL EasyChatInputViewTool_WaitScroll(EasyChatInputViewToolScrollWork *work) {
    switch (work->seq) {
    case STEP_ADD_TASK:
        work->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_ScrollTask, work, 0);
        work->seq++;
        break;
    case STEP_WAIT_TIMER:
        if (work->timer == 0) {
            GFL_TCBRemove(work->tcb);
            work->seq++;
            return TRUE;
        }
        break;
    case STEP_DONE:
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_ScrollTask(TCB *tcb, void *data) {
    EasyChatInputViewToolScrollWork *work = data;

    if (work->timer) {
        work->pos += work->step;
        GFL_BGSystemMoveBG(work->bg, work->op, work->pos >> FX32_SHIFT);
        work->timer--;
    } else {
        GFL_BGSystemMoveBG(work->bg, work->op, work->endPosition);
    }
}

void EasyChatInputViewTool_SetupBlendWork(EasyChatInputViewToolBlendWork *work, int plane1, int plane2, int start,
                                          int end, int wait) {
    work->plane1 = plane1;
    work->plane2 = plane2;
    work->wait = wait;
    work->ev = start;
    work->evStep = (end - start) / wait;
    work->evEnd = end;
    work->seq = 0;
    work->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_BlendTask, work, 0);
}

BOOL EasyChatInputViewTool_WaitBlend(EasyChatInputViewToolBlendWork *work) {
    if (work->seq == 0) {
        if (work->wait == 0) {
            GFL_TCBRemove(work->tcb);
            work->seq++;
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_BlendTask(TCB *tcb, void *data) {
    EasyChatInputViewToolBlendWork *work = data;
    int ev;

    if (work->wait) {
        work->ev += work->evStep;
        ev = work->ev >> 3;
        work->wait--;
    } else {
        ev = work->evEnd >> 3;
    }
    if (ev > 16) {
        ev = 16;
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, work->plane1, work->plane2, ev, 16 - ev);
}

void EasyChatInputViewTool_SetupBrightWork(EasyChatInputViewToolBlendWork *work, int plane, int start, int end,
                                           int wait) {
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, plane, start);
    work->plane1 = plane;
    work->wait = wait;
    work->ev = start << FX32_SHIFT;
    work->evEnd = end << FX32_SHIFT;
    work->evStep = (work->evEnd - work->ev) / wait;
    work->seq = 0;
    work->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_BrightTask, work, 0);
}

BOOL EasyChatInputViewTool_WaitBright(EasyChatInputViewToolBlendWork *work) {
    if (work->seq == 0) {
        if (work->wait == 0) {
            GFL_TCBRemove(work->tcb);
            work->seq++;
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_BrightTask(TCB *tcb, void *data) {
    EasyChatInputViewToolBlendWork *work = data;
    int brightness;

    if (work->wait) {
        work->ev += work->evStep;
        brightness = work->ev >> FX32_SHIFT;
        work->wait--;
    } else {
        brightness = work->evEnd >> FX32_SHIFT;
    }
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, work->plane1, brightness);
}
