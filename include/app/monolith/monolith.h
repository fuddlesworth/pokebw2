#ifndef POKEBW2_APP_MONOLITH_MONOLITH_H
#define POKEBW2_APP_MONOLITH_MONOLITH_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "gfl/task/task_proc_system.h"
#include "struct_decls.h"

// Overlay 143, the Entralink monolith (monolith_main.c and the files in app/monolith/)
#define OVERLAY_MONOLITH OVERLAY_ID(143)

typedef struct {
    GameSystem *gsys;
    u8 padding4[0x28];
    // The special pass powers' flags, the two bytes of HighLinkSave_GetSpecialFlags, then byte 2 set
    u8 powerFlags[4];
    // The net ID passed to GameCommSystem_LogPassPowerReceived once a pass power is received
    u8 netId;
    u8 unk31;
} MonolithParam;

extern const GameProcFunctions MONOLITH_PROC_FUNCTIONS;

#endif // POKEBW2_APP_MONOLITH_H
