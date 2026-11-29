#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "field/map/map.h"

GameEvent *EncounterEffectColumns_Create(GameSystem *gsys, Field *field) {
    VecFx32 pos = { 0, 0, FX32_CONST(264) };

    EncounterEffect_LoadCaptureGridSubOvls(Field_GetEncounterEffect(field));
    return EncounterEffectCapture_CreateFlashEvent(gsys, &pos, EncounterEffectColumns_CreateGridEvent,
                                                   EncounterEffectGrid_Draw);
}

GameEvent *EncounterEffectColumns_CreateGridEvent(GameSystem *gsys) {
    EncounterEffectGridParam param;

    param.cellWidth = 2;
    param.cellHeight = 2;
    param.init = NULL;
    param.update = EncounterEffectColumns_Update;
    param.cellUpdate = EncounterEffectColumns_UpdateCell;
    return EncounterEffectGrid_CreateEvent(gsys, &param, 1);
}

// Shows one column at a time
void EncounterEffectColumns_Update(EncounterEffectGrid *grid) {
    s32 *work = grid->work;
    int row;

    if (work[0] < grid->columns) {
        if (work[1] == 0) {
            for (row = 0; row < grid->rows; row++) {
                grid->cells[work[0] + row * grid->columns].visible = TRUE;
            }
            work[0]++;
            work[1] = 1;
        } else {
            work[1]--;
        }
    }
}

BOOL EncounterEffectColumns_UpdateCell(EncounterEffectCell *cell) {
    if (cell->frame < 64) {
        cell->offset += FX32_CONST(0.125);
        cell->frame++;
    } else {
        cell->done = TRUE;
    }
    return cell->done;
}
