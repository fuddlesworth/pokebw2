#ifndef POKEBW2_APP_CODE_INPUT_CODE_INPUT_H
#define POKEBW2_APP_CODE_INPUT_CODE_INPUT_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"

// The code input screen (overlay 205), where the player types a number such as a Friend Code. Its parameter is the
// CodeInputParam of system/player/player_code_input_param.h; with none it asks for a Friend Code of its own. The names
// are ours
#define OVERLAY_CODE_INPUT OVERLAY_ID(205)

#define HEAPID_CODE_INPUT 0x32

extern const GameProcFunctions CODE_INPUT_PROC_FUNCTIONS;

#endif // POKEBW2_APP_CODE_INPUT_CODE_INPUT_H
