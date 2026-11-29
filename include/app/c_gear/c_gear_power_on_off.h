#ifndef POKEBW2_APP_C_GEAR_C_GEAR_POWER_ON_OFF_H
#define POKEBW2_APP_C_GEAR_C_GEAR_POWER_ON_OFF_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The touch screen that asks whether to turn the C-Gear on or off, or says that wireless communication is disabled,
// overlay 88, named after the ROM's "c_gear_power_onoff.c". Overlay 36's field subscreen table calls these. The names
// are ours
#define OVERLAY_C_GEAR_POWER_ONOFF OVERLAY_ID(88)

typedef struct CGearPowerOnOff CGearPowerOnOff;

CGearPowerOnOff *CGearPowerOnOff_Create(FieldSubscreen *subscreen, GameSystem *gsys, HeapID heapId);
void CGearPowerOnOff_Free(CGearPowerOnOff *work);
// active is unused
void CGearPowerOnOff_Update(CGearPowerOnOff *work, BOOL active);

// Saved return marker when any power prompt finishes, including No or disabled wireless.
enum {
    CGEAR_POWER_ONOFF_DONE = 14,
};

#endif // POKEBW2_APP_C_GEAR_C_GEAR_POWER_ON_OFF_H
