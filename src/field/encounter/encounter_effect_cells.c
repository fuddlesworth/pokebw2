#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/map/map.h"

GameEvent *EncounterEffectCells_Create(GameSystem *gsys, Field *field) {
    VecFx32 pos = { 0, 0, FX32_CONST(264) };

    EncounterEffect_LoadCaptureGridSubOvls(Field_GetEncounterEffect(field));
    return EncounterEffectCapture_CreateFlashEvent(gsys, &pos, EncounterEffectCells_CreateGridEvent,
                                                   EncounterEffectGrid_Draw);
}

GameEvent *EncounterEffectCells_CreateGridEvent(GameSystem *gsys) {
    EncounterEffectGridParam param;

    param.cellWidth = 4;
    param.cellHeight = 4;
    param.init = NULL;
    param.update = EncounterEffectCells_Update;
    param.cellUpdate = EncounterEffectCells_UpdateCell;
    return EncounterEffectGrid_CreateEvent(gsys, &param, 0);
}

// Shows one cell at a time
void EncounterEffectCells_Update(EncounterEffectGrid *grid) {
    s32 *work = grid->work;

    if (work[0] < grid->columns * grid->rows) {
        if (work[1] == 0) {
            grid->cells[work[0]].visible = TRUE;
            work[0]++;
            work[1] = 0;
        } else {
            work[1]--;
        }
    }
}

BOOL EncounterEffectCells_UpdateCell(EncounterEffectCell *cell) {
    if (cell->frame < 1) {
        cell->offset += FX32_ONE;
        if (cell->offset >= FX32_CONST(16)) {
            cell->offset -= FX32_CONST(16);
            cell->frame++;
        }
    } else if (cell->frame == 1) {
        cell->offset += FX32_ONE;
        if (cell->offset >= FX32_CONST(8)) {
            cell->offset = FX32_CONST(8);
            cell->frame++;
        }
    } else {
        cell->done = TRUE;
    }
    return cell->done;
}
