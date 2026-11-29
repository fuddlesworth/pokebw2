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

void EasyChatInputViewTool_SetupScrollWork(EasyChatInputViewToolScrollWork *wk, u32 bg, int direction, int vector,
                                           int wait) {
    wk->bg = bg;
    if (direction == EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_X) {
        wk->pos = GFL_BGSystemGetBGOffsetX2(bg);
        wk->op = BG_MOVE_SET_X;
    } else {
        wk->pos = GFL_BGSystemGetBGOffsetY2(bg);
        wk->op = BG_MOVE_SET_Y;
    }
    wk->endPosition = (wk->pos + vector) & 0x1ff;
    wk->pos <<= FX32_SHIFT;
    wk->step = (vector << FX32_SHIFT) / wait;
    wk->timer = wait;
    wk->seq = 0;
}

enum {
    STEP_ADD_TASK,
    STEP_WAIT_TIMER,
    STEP_DONE,
};

BOOL EasyChatInputViewTool_WaitScroll(EasyChatInputViewToolScrollWork *wk) {
    switch (wk->seq) {
    case STEP_ADD_TASK:
        wk->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_ScrollTask, wk, 0);
        wk->seq++;
        break;
    case STEP_WAIT_TIMER:
        if (wk->timer == 0) {
            GFL_TCBRemove(wk->tcb);
            wk->seq++;
            return TRUE;
        }
        break;
    case STEP_DONE:
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_ScrollTask(TCB *tcb, void *data) {
    EasyChatInputViewToolScrollWork *wk = data;

    if (wk->timer) {
        wk->pos += wk->step;
        GFL_BGSystemMoveBG(wk->bg, wk->op, wk->pos >> FX32_SHIFT);
        wk->timer--;
    } else {
        GFL_BGSystemMoveBG(wk->bg, wk->op, wk->endPosition);
    }
}

void EasyChatInputViewTool_SetupBlendWork(EasyChatInputViewToolBlendWork *wk, int plane1, int plane2, int start,
                                          int end, int wait) {
    wk->plane1 = plane1;
    wk->plane2 = plane2;
    wk->wait = wait;
    wk->ev = start;
    wk->evStep = (end - start) / wait;
    wk->evEnd = end;
    wk->seq = 0;
    wk->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_BlendTask, wk, 0);
}

BOOL EasyChatInputViewTool_WaitBlend(EasyChatInputViewToolBlendWork *wk) {
    if (wk->seq == 0) {
        if (wk->wait == 0) {
            GFL_TCBRemove(wk->tcb);
            wk->seq++;
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_BlendTask(TCB *tcb, void *data) {
    EasyChatInputViewToolBlendWork *wk = data;
    int ev;

    if (wk->wait) {
        wk->ev += wk->evStep;
        ev = wk->ev >> 3;
        wk->wait--;
    } else {
        ev = wk->evEnd >> 3;
    }
    if (ev > 16) {
        ev = 16;
    }
    G2x_SetBlendAlpha_(REG_BLDCNT_ADDR, wk->plane1, wk->plane2, ev, 16 - ev);
}

void EasyChatInputViewTool_SetupBrightWork(EasyChatInputViewToolBlendWork *wk, int plane, int start, int end,
                                           int wait) {
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, plane, start);
    wk->plane1 = plane;
    wk->wait = wait;
    wk->ev = start << FX32_SHIFT;
    wk->evEnd = end << FX32_SHIFT;
    wk->evStep = (wk->evEnd - wk->ev) / wait;
    wk->seq = 0;
    wk->tcb = EasyChatInputView_AddVTask(EasyChatInputViewTool_BrightTask, wk, 0);
}

BOOL EasyChatInputViewTool_WaitBright(EasyChatInputViewToolBlendWork *wk) {
    if (wk->seq == 0) {
        if (wk->wait == 0) {
            GFL_TCBRemove(wk->tcb);
            wk->seq++;
            return TRUE;
        }
    } else {
        return TRUE;
    }
    return FALSE;
}

static void EasyChatInputViewTool_BrightTask(TCB *tcb, void *data) {
    EasyChatInputViewToolBlendWork *wk = data;
    int brightness;

    if (wk->wait) {
        wk->ev += wk->evStep;
        brightness = wk->ev >> FX32_SHIFT;
        wk->wait--;
    } else {
        brightness = wk->evEnd >> FX32_SHIFT;
    }
    G2x_SetBlendBrightness_(REG_BLDCNT_ADDR, wk->plane1, brightness);
}
