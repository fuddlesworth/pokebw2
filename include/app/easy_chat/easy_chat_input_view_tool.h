#ifndef POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_TOOL_H
#define POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_TOOL_H

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"

// The phrase input's BG effects that the categories and the word window share: a BG scrolled over some frames, and
// an alpha blend or a brightness changed over some frames, each run by a V-blank task. The ROM doesn't name this file;
// pmsiv_tool.c is a guess after its neighbors. The names are ours, guessed

// Where a cursor goes to be out of sight. It sits between pmsiv_category.c's data and pmsiv_menu.c's, so it is
// placed here
extern const CellActorPosition EASY_CHAT_INPUT_VIEW_CURSOR_HIDE_POSITION;

// The direction of a scroll
#define EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_X 0
#define EASY_CHAT_INPUT_VIEW_TOOL_SCROLL_Y 1

// The largest blend, and the largest brightness
#define EASY_CHAT_INPUT_VIEW_BLEND_MAX 124
#define EASY_CHAT_INPUT_VIEW_BRIGHT_MAX 16

typedef struct {
    int plane1;
    int plane2;
    int ev;
    int evEnd;
    int evStep;
    int wait;
    int seq;
    TCB *tcb;
} EasyChatInputViewToolBlendWork;

typedef struct {
    u32 bg;
    u32 op;
    fx32 pos;
    fx32 endPosition;
    fx32 step;
    u16 timer;
    u16 seq;
    TCB *tcb;
} EasyChatInputViewToolScrollWork;

// Scrolls a BG by vector pixels over wait frames, once EasyChatInputViewTool_WaitScroll is first called
void EasyChatInputViewTool_SetupScrollWork(EasyChatInputViewToolScrollWork *work, u32 bg, int direction, int vector,
                                           int wait);
BOOL EasyChatInputViewTool_WaitScroll(EasyChatInputViewToolScrollWork *work);
void EasyChatInputViewTool_SetupBlendWork(EasyChatInputViewToolBlendWork *work, int plane1, int plane2, int start,
                                          int end, int wait);
BOOL EasyChatInputViewTool_WaitBlend(EasyChatInputViewToolBlendWork *work);
void EasyChatInputViewTool_SetupBrightWork(EasyChatInputViewToolBlendWork *work, int plane, int start, int end,
                                           int wait);
BOOL EasyChatInputViewTool_WaitBright(EasyChatInputViewToolBlendWork *work);

#endif // POKEBW2_APP_EASY_CHAT_EASY_CHAT_INPUT_VIEW_TOOL_H
