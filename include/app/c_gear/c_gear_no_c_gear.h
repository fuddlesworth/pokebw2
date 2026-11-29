#ifndef POKEBW2_APP_C_GEAR_C_GEAR_NO_C_GEAR_H
#define POKEBW2_APP_C_GEAR_C_GEAR_NO_C_GEAR_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The plain touch screen shown in place of the C-Gear (FIELD_SUBSCREEN_ID_BLANK_STANDBY and
// FIELD_SUBSCREEN_ID_BLANK_STANDBY_2), overlay 80, named after the ROM's "no_gear.c". Overlay 36's field subscreen
// table calls these
#define OVERLAY_NO_GEAR OVERLAY_ID(80)

typedef struct NoGearWork NoGearWork;

// The first two arguments are unused
NoGearWork *NoGear_Create(CGearSettings *saveData, FieldSubscreen *subscreen, GameSystem *gsys);
void NoGear_Update(NoGearWork *work);
void NoGear_Draw(NoGearWork *work);
void NoGear_Free(NoGearWork *work);

#endif // POKEBW2_APP_C_GEAR_C_GEAR_NO_C_GEAR_H
