// The ROM names this file demo3d_cmdsys.c.
#include "types.h"
#include "constants/arc.h"
#include "demo/demo_3d/demo_3d_capture.h"
#include "demo/demo_3d/demo_3d_command.h"
#include "demo/demo_3d/demo_3d_command_system.h"
#include "demo/demo_3d/demo_3d_data.h"
#include "demo/demo_3d/demo_3d_engine.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb_list.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_gf_font.h"
#include "system/ui/ui_text_speed.h"

// What runs a 3D demo's commands, named after the ROM's "demo3d_cmdsys.c". A demo's commands are sorted by the frame
// of the camera's animation they run at; the ones that come first with DEMO3D_COMMAND_FRAME_START run when the demo
// starts, and a second list runs when it ends

// No list is longer than this
#define COMMAND_MAX 9999

static void Demo3DCommandSystem_Init(Demo3DCommandSystem *sys);
static void Demo3DCommandSystem_Exit(Demo3DCommandSystem *sys);
static BOOL Demo3DCommandSystem_RunStartCmds(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *index);
static void Demo3DCommandSystem_Run(Demo3DCommandSystem *sys, Demo3DEngine *engine, const Demo3DCommand *cmd);

Demo3DCommandSystem *Demo3DCommandSystem_Create(Demo3DEngine *engine, HeapID heapId) {
    Demo3DCommandSystem *sys = GFL_HeapAllocate(heapId, sizeof(Demo3DCommandSystem), TRUE, "demo3d_cmdsys.c", 78);

    sys->engine = engine;
    sys->heapId = heapId;
    sys->tailHeapId = HEAPID_TAIL(heapId);
    sys->demoId = engine->scene.demoId;
    sys->lastFrame = -1;
    Demo3DCommandSystem_Init(sys);
    sys->finished = Demo3DCommandSystem_RunStartCmds(sys, engine, &sys->commandIndex);
    return sys;
}

void Demo3DCommandSystem_Free(Demo3DCommandSystem *sys) {
    Demo3DEngine *engine = sys->engine;
    const Demo3DCommand *cmd = Demo3DData_GetEndCmds(sys->demoId);
    int i;

    for (i = 0; i < COMMAND_MAX; i++) {
        if (cmd->type == DEMO3D_COMMAND_END) {
            break;
        }
        Demo3DCommandSystem_Run(sys, engine, cmd);
        cmd++;
    }
    sys->ending = TRUE;
    GFL_TCBExManagerUpdate(sys->tcbManager);
    Demo3DCommandSystem_Exit(sys);
    GFL_HeapFree(sys);
}

void Demo3DCommandSystem_Main(Demo3DCommandSystem *sys, fx32 frame, u32 droppedFrame) {
    Demo3DEngine *engine = sys->engine;
    const Demo3DCommand *cmd;
    int i;

    sys->droppedFrame = droppedFrame != 0;
    GFL_TCBExManagerUpdate(sys->tcbManager);
    if (sys->finished || frame == -FX32_ONE) {
        return;
    }
    cmd = &Demo3DData_GetCmds(sys->demoId)[sys->commandIndex];
    frame >>= FX32_SHIFT;
    if (cmd->frame == frame && sys->lastFrame != frame) {
        for (i = 0; i < COMMAND_MAX; i++) {
            Demo3DCommandSystem_Run(sys, engine, cmd);
            cmd++;
            sys->finished = cmd->type == DEMO3D_COMMAND_END;
            sys->commandIndex++;
            if (sys->finished == TRUE || cmd->frame != frame) {
                break;
            }
        }
    }
    sys->lastFrame = frame;
}

static void Demo3DCommandSystem_Init(Demo3DCommandSystem *sys) {
    sys->tcbManager = GFL_TCBExManagerCreate(sys->heapId, sys->heapId, 16, 0x80);
    sys->font = GFL_FontCreate(ARCID_FONT, 0, 0, FALSE, sys->heapId);
    sys->arc = GFL_ArcSystemCreateFileHandle(ARCID_DEMO3D_2D, sys->heapId);
    sys->textSpeed = TextSpeed_GetCurrentWait();
}

static void Demo3DCommandSystem_Exit(Demo3DCommandSystem *sys) {
    if (sys->capture != NULL) {
        Demo3DCapture_Stop(sys->capture);
    }
    GFL_TCBExManagerFreeTasks(sys->tcbManager);
    if (sys->bgmPushed) {
        GFL_SoundBGMPop();
        GFL_SoundBGMSetPaused(FALSE);
        GFL_SoundBGMFadeIn(60);
    }
    GFL_ArcToolFree(sys->arc);
    GFL_FontFree(sys->font);
    GFL_TCBExManagerFree(sys->tcbManager);
}

// Runs the commands of the demo's start, and finds the first command at or after the frame the demo starts at.
// Returns whether the demo has no commands left
static BOOL Demo3DCommandSystem_RunStartCmds(Demo3DCommandSystem *sys, Demo3DEngine *engine, s32 *index) {
    const Demo3DCommand *cmds = Demo3DData_GetCmds(engine->scene.demoId);
    int i;

    for (i = 0; i < COMMAND_MAX; i++) {
        const Demo3DCommand *cmd = &cmds[i];

        if (cmd->type == DEMO3D_COMMAND_END) {
            return TRUE;
        }
        if (cmd->frame == DEMO3D_COMMAND_FRAME_START) {
            Demo3DCommandSystem_Run(sys, engine, cmd);
        } else if (cmd->frame >= engine->scene.startFrame) {
            *index = i;
            return FALSE;
        }
    }
    return FALSE;
}

static void Demo3DCommandSystem_Run(Demo3DCommandSystem *sys, Demo3DEngine *engine, const Demo3DCommand *cmd) {
    gDemo3DCommandFuncs[cmd->type](sys, engine, (s32 *)cmd->params);
}
