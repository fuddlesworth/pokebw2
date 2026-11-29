#ifndef POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_H
#define POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// The Medal Box screen (overlay 145, medalbox.c, a name guessed from the ROM's "medalbox_data_sys.c"): the medal case
// on the top screen, and the medals and hint medals on the touch screen

#define OVERLAY_MEDALBOX OVERLAY_ID(145)

// What the screen returns in MedalBoxParam's result
enum {
    MEDALBOX_RESULT_RETURN,
    MEDALBOX_RESULT_EXIT,
};

typedef struct {
    GameData *gameData;
    // A MEDALBOX_RESULT_*
    u32 result;
} MedalBoxParam;

extern GameProcFunctions MEDALBOX_PROC_FUNCTIONS;

#endif // POKEBW2_APP_MEDAL_BOX_MEDAL_BOX_H
