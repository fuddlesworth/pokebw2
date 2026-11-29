#ifndef POKEBW2_SYSTEM_GAME_GAME_GFL_USE_H
#define POKEBW2_SYSTEM_GAME_GAME_GFL_USE_H

#include "types.h"

// The game's setup of the GFL library (gfl_use.c): the heaps, the archive paths, the HBlank and VBlank tasks and the
// linear congruential random numbers. Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0). The
// tasks are declared in gfl/task/task_tcb.h, the random numbers in gfl/gfl_random.h, the archive paths in
// gfl/archive/archive_arc_tool.h and the lid's volume callbacks in system/sound/sound_system.h

void GFLAppInit(void);
void GFLAppUpdate(void);
// Does nothing, at the end of the main loop's updates
void GflUse_NoOpFrameHook(void);
// Runs the HBlank tasks, from the HBlank interrupt
void GFL_HBlankTCBUpdate(void);
// Runs the VBlank callback, from the VBlank interrupt
void GFL_VBlankExecCallback(void);
// Runs the VBlank tasks and the library's VBlank updates, from the main loop after the VBlank
void GFL_VBlankUpdate(void);
// Silences the sound and restores it, as the callbacks of closing and opening the lid
void GFL_SoundMute(void *work);
void GFL_SoundSetMaxVol(void *work);

#endif // POKEBW2_SYSTEM_GAME_GAME_GFL_USE_H
