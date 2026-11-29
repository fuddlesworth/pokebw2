#ifndef POKEBW2_DEMO_SCRIPTED_DEMO_SCRIPTED_DEMO_H
#define POKEBW2_DEMO_SCRIPTED_DEMO_SCRIPTED_DEMO_H

#include "types.h"
#include "gfl/task/task_proc_system.h"
#include "gfl/task/task_tcb.h"

// The demos the game plays before the title screen, the Game Freak logo and the opening (ov264, cdemo_main.c). The
// names are ours

// The states of CDemo_Main, indices into its table of state functions; a state function returns the next one
enum {
    SCRIPTED_DEMO_STATE_INIT,
    SCRIPTED_DEMO_STATE_EXIT,
    SCRIPTED_DEMO_STATE_WAIT_FADE,
    SCRIPTED_DEMO_STATE_TRANSITION,
    SCRIPTED_DEMO_STATE_MOVIE,
    SCRIPTED_DEMO_STATE_SCRIPT,
    SCRIPTED_DEMO_STATE_END,
};

// A demo script's opcodes, indices into the table of command functions. SCRIPTED_DEMO_COMMAND_END has no function: it
// ends the script
enum {
    SCRIPTED_DEMO_COMMAND_WAIT_FRAMES,
    SCRIPTED_DEMO_COMMAND_FADE_IN_BLACK,
    SCRIPTED_DEMO_COMMAND_FADE_OUT_BLACK,
    SCRIPTED_DEMO_COMMAND_FADE_IN_WHITE,
    SCRIPTED_DEMO_COMMAND_FADE_OUT_WHITE,
    SCRIPTED_DEMO_COMMAND_WAIT_FADE,
    SCRIPTED_DEMO_COMMAND_LOAD_BACKGROUND,
    SCRIPTED_DEMO_COMMAND_ENABLE_BACKGROUND,
    SCRIPTED_DEMO_COMMAND_SET_BACKGROUND_PRIORITY,
    SCRIPTED_DEMO_COMMAND_SET_BACKGROUND_SETTINGS,
    SCRIPTED_DEMO_COMMAND_SET_TRANSITION_SETTINGS,
    SCRIPTED_DEMO_COMMAND_RESET_BACKGROUND_SETTINGS,
    SCRIPTED_DEMO_COMMAND_UNUSED12,
    SCRIPTED_DEMO_COMMAND_RESET_SOUND,
    SCRIPTED_DEMO_COMMAND_PLAY_BGM,
    SCRIPTED_DEMO_COMMAND_UNUSED15,
    SCRIPTED_DEMO_COMMAND_UNUSED16,
    SCRIPTED_DEMO_COMMAND_UNUSED17,
    SCRIPTED_DEMO_COMMAND_START_MOVIE,
    SCRIPTED_DEMO_COMMAND_NOP19,
    SCRIPTED_DEMO_COMMAND_END,
};

// What a command function returns: stay on this command, go on to the next in the same frame, or go to the next and
// return to CDemo_Main
enum {
    SCRIPTED_DEMO_COMMAND_RESULT_WAIT,
    SCRIPTED_DEMO_COMMAND_RESULT_NEXT,
    SCRIPTED_DEMO_COMMAND_RESULT_YIELD,
};

// The steps of the movie, in CDemoWork's frameState
enum {
    SCRIPTED_DEMO_MOVIE_LOAD_FIRST,
    SCRIPTED_DEMO_MOVIE_PLAY,
    SCRIPTED_DEMO_MOVIE_SHOW_LAST,
    SCRIPTED_DEMO_MOVIE_DONE,
};

struct CDemoParam {
    // Which demo plays
    u16 demo;
    // Whether A, B or Start skips the demo
    u8 canSkip;
    // Set when the demo was skipped
    u8 skipped;
};

struct CDemoPalette {
    u8 data[0x2000];
    u32 size;
};

struct CDemoWork {
    CDemoParam *param;
    ArcTool *arc;
    CDemoPalette palettes[3];
    TCB *vblankTask;
    const u32 *scriptStart;
    const u32 *scriptCursor;
    u32 waitCounter;
    u32 backgroundSettings[4];
    u32 transitionSettings[2];
    u16 nextFrame;
    u8 currentBuffer;
    u8 frameState;
    u64 lastTick;
    u64 elapsedFrameTime;
    u32 state;
    u32 resumeState;
    BOOL initialized;
};

u32 CDemo_RunCommand(CDemoWork *work);
BOOL CDemo_Main(CDemoWork *work);
void CDemo_ConfigureVRAM(void);
void CDemo_InitGraphics(CDemoWork *work);
void CDemo_DisableGraphics(void);
void CDemo_InitScript(CDemoWork *work);
void CDemo_FreeScript(CDemoWork *work);
void CDemo_StartVBlank(CDemoWork *work);
void CDemo_StopVBlank(CDemoWork *work);
void CDemo_FadeInBlack(CDemoWork *work, int division, int sync, u32 resumeState);
void CDemo_FadeOutBlack(CDemoWork *work, int division, int sync, u32 resumeState);
void CDemo_FadeInWhite(CDemoWork *work, int division, int sync, u32 resumeState);
void CDemo_FadeOutWhite(CDemoWork *work, int division, int sync, u32 resumeState);
void CDemo_LoadPalette(CDemoWork *work, u32 index, u32 fileId);

extern const GameProcFunctions SCRIPTED_DEMO_PROC_FUNCTIONS;

#endif // POKEBW2_DEMO_SCRIPTED_DEMO_SCRIPTED_DEMO_H
