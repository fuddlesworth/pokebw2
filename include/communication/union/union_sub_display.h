#ifndef POKEBW2_COMMUNICATION_UNION_UNION_SUB_DISPLAY_H
#define POKEBW2_COMMUNICATION_UNION_UNION_SUB_DISPLAY_H

#include "types.h"
#include "gfl/task/task_gf_overlay.h"
#include "struct_decls.h"

// The Union Room's touch screen (FIELD_SUBSCREEN_ID_UNION_ROOM_STANDBY), overlay 82, named after the ROM's
// "union_subdisp.c": the icons that pick what to do, and the chat of what the players around say, in three lines that
// scroll. Overlay 36's field subscreen table calls these
#define OVERLAY_UNION_SUB_DISPLAY OVERLAY_ID(82)

typedef struct UnionSubDisplay UnionSubDisplay;

UnionSubDisplay *UnionSubDisplay_Create(GameSystem *gsys);
void UnionSubDisplay_Free(UnionSubDisplay *work);
// Both take whether the field lets the screen act, which is not while the Union Room system is busy
void UnionSubDisplay_Update(UnionSubDisplay *work, BOOL active);
void UnionSubDisplay_UpdateAltFrame(UnionSubDisplay *work, BOOL active);

#endif // POKEBW2_COMMUNICATION_UNION_UNION_SUB_DISPLAY_H
