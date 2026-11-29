#ifndef POKEBW2_APP_TRIAL_HOUSE_TRIAL_HOUSE_AWARD_GRAPHIC_H
#define POKEBW2_APP_TRIAL_HOUSE_TRIAL_HOUSE_AWARD_GRAPHIC_H

// The BGs and cell actors of the Trial House's results screen (overlay 313), named after the ROM's "th_award_graphic.c"

#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"

typedef struct TrialHouseAwardGraphic TrialHouseAwardGraphic;

TrialHouseAwardGraphic *TrialHouseAwardGraphic_Create(u32 layout, HeapID heapId);
void TrialHouseAwardGraphic_Free(TrialHouseAwardGraphic *graphic);
void TrialHouseAwardGraphic_Update(TrialHouseAwardGraphic *graphic);
CellActorUnit *TrialHouseAwardGraphic_GetCellActorUnit(TrialHouseAwardGraphic *graphic);

typedef struct {
    u32 bg;
    BGSetup setup;
    u32 mode;
    u32 enabled;
} TrialHouseAwardBGSetup;

#endif // POKEBW2_APP_TRIAL_HOUSE_TRIAL_HOUSE_AWARD_GRAPHIC_H
