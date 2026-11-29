#include "demo/scripted_demo/scripted_demo.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "nitro/gx.h"
#include "system/sound/sound_system.h"

// Descriptive file name: the command table separates this interpreter from the demo controller.
typedef u32 (*CDemoCommandFunction)(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_WaitFrames(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_FadeInBlack(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_FadeOutBlack(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_FadeInWhite(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_FadeOutWhite(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_WaitFade(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_LoadBackground(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_EnableBackground(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_SetBackgroundPriority(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_SetBackgroundSettings(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_SetTransitionSettings(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_ResetBackgroundSettings(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_Unused12(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_ResetSound(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_PlayBGM(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_Unused15(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_Unused16(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_Unused17(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_StartMovie(CDemoWork *work, const u32 *command);
static u32 CDemoCommand_Nop19(CDemoWork *work, const u32 *command);
static const CDemoCommandFunction SCRIPTED_DEMO_COMMANDS[] = { CDemoCommand_WaitFrames,
                                                               CDemoCommand_FadeInBlack,
                                                               CDemoCommand_FadeOutBlack,
                                                               CDemoCommand_FadeInWhite,
                                                               CDemoCommand_FadeOutWhite,
                                                               CDemoCommand_WaitFade,
                                                               CDemoCommand_LoadBackground,
                                                               CDemoCommand_EnableBackground,
                                                               CDemoCommand_SetBackgroundPriority,
                                                               CDemoCommand_SetBackgroundSettings,
                                                               CDemoCommand_SetTransitionSettings,
                                                               CDemoCommand_ResetBackgroundSettings,
                                                               CDemoCommand_Unused12,
                                                               CDemoCommand_ResetSound,
                                                               CDemoCommand_PlayBGM,
                                                               CDemoCommand_Unused15,
                                                               CDemoCommand_Unused16,
                                                               CDemoCommand_Unused17,
                                                               CDemoCommand_StartMovie,
                                                               CDemoCommand_Nop19 };
static const u32 SCRIPTED_DEMO_COMMAND_LENGTHS[] = { 2, 3, 3, 3, 3, 1, 3, 3, 3, 4, 3, 1, 1, 1, 2, 2, 3, 2, 2, 2, 1 };
u32 CDemo_RunCommand(CDemoWork *work) {
    u32 result = SCRIPTED_DEMO_COMMANDS[*work->scriptCursor](work, work->scriptCursor);
    if (result != SCRIPTED_DEMO_COMMAND_RESULT_WAIT) {
        work->scriptCursor += SCRIPTED_DEMO_COMMAND_LENGTHS[*work->scriptCursor];
    }
    return result;
}
static u32 CDemoCommand_WaitFrames(CDemoWork *work, const u32 *command) {
    if (work->waitCounter == command[1]) {
        work->waitCounter = 0;
        return SCRIPTED_DEMO_COMMAND_RESULT_YIELD;
    }
    work->waitCounter++;
    return SCRIPTED_DEMO_COMMAND_RESULT_WAIT;
}
static u32 CDemoCommand_FadeInBlack(CDemoWork *work, const u32 *command) {
    CDemo_FadeInBlack(work, command[1], command[2], SCRIPTED_DEMO_STATE_SCRIPT);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_FadeOutBlack(CDemoWork *work, const u32 *command) {
    CDemo_FadeOutBlack(work, command[1], command[2], SCRIPTED_DEMO_STATE_SCRIPT);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_FadeInWhite(CDemoWork *work, const u32 *command) {
    CDemo_FadeInWhite(work, command[1], command[2], SCRIPTED_DEMO_STATE_SCRIPT);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_FadeOutWhite(CDemoWork *work, const u32 *command) {
    CDemo_FadeOutWhite(work, command[1], command[2], SCRIPTED_DEMO_STATE_SCRIPT);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_WaitFade(CDemoWork *work, const u32 *command) {
    work->state = SCRIPTED_DEMO_STATE_WAIT_FADE;
    work->resumeState = SCRIPTED_DEMO_STATE_SCRIPT;
    return SCRIPTED_DEMO_COMMAND_RESULT_YIELD;
}
static u32 CDemoCommand_LoadBackground(CDemoWork *work, const u32 *command) {
    GFL_BGSystemLoadArcNCGRStatic(work->arc, command[2], command[1], 0, 0, TRUE, HEAPID_SCRIPTED_DEMO);
    if (command[2] == 0) {
        loadBGScreenToVramByFileNoReserveNegAlign(work->arc, command[2], command[1], 0, 0, FALSE, HEAPID_SCRIPTED_DEMO);
    }
    CDemo_LoadPalette(work, command[1], command[2]);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_EnableBackground(CDemoWork *work, const u32 *command) {
    GFL_BGSystemSetBGEnabled((u8)command[1], (u8)command[2]);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_SetBackgroundPriority(CDemoWork *work, const u32 *command) {
    GFL_BGSystemSetBGPriority((u8)command[1], (u8)command[2]);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_SetBackgroundSettings(CDemoWork *work, const u32 *command) {
    if (command[1] == 0) {
        work->backgroundSettings[0] = command[2];
        work->backgroundSettings[1] = command[3];
    } else {
        work->backgroundSettings[2] = command[2];
        work->backgroundSettings[3] = command[3];
    }
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_SetTransitionSettings(CDemoWork *work, const u32 *command) {
    work->transitionSettings[0] = command[1];
    work->transitionSettings[1] = command[2];
    work->state = SCRIPTED_DEMO_STATE_TRANSITION;
    work->resumeState = SCRIPTED_DEMO_STATE_SCRIPT;
    return SCRIPTED_DEMO_COMMAND_RESULT_YIELD;
}
static u32 CDemoCommand_ResetBackgroundSettings(CDemoWork *work, const u32 *command) {
    reg_G2_BLDCNT = 0;
    work->backgroundSettings[0] = 0;
    work->backgroundSettings[1] = 0;
    work->backgroundSettings[2] = 0;
    work->backgroundSettings[3] = 0;
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_Unused12(CDemoWork *work, const u32 *command) {
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_ResetSound(CDemoWork *work, const u32 *command) {
    GFL_SoundBGMStopImmediate();
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_PlayBGM(CDemoWork *work, const u32 *command) {
    GFL_SoundBGMStop(command[1]);
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_Unused15(CDemoWork *work, const u32 *command) {
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_Unused16(CDemoWork *work, const u32 *command) {
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_Unused17(CDemoWork *work, const u32 *command) {
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
static u32 CDemoCommand_StartMovie(CDemoWork *work, const u32 *command) {
    work->nextFrame = 0;
    work->currentBuffer = 0;
    work->frameState = SCRIPTED_DEMO_MOVIE_LOAD_FIRST;
    work->lastTick = 0;
    work->elapsedFrameTime = 0;
    work->state = SCRIPTED_DEMO_STATE_MOVIE;
    return SCRIPTED_DEMO_COMMAND_RESULT_YIELD;
}
static u32 CDemoCommand_Nop19(CDemoWork *work, const u32 *command) {
    return SCRIPTED_DEMO_COMMAND_RESULT_NEXT;
}
