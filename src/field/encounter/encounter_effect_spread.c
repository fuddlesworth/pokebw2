#include "types.h"
#include "field/encounter/encounter_effect_spread.h"
#include "field/map/map.h"

GameEvent *EncounterEffectSpread_Create(GameSystem *gsys, Field *field) {
    VecFx32 pos = { 0, 0, FX32_CONST(264) };

    EncounterEffect_LoadCaptureGridSubOvls(Field_GetEncounterEffect(field));
    return EncounterEffectCapture_CreateFlashEvent(gsys, &pos, EncounterEffectSpread_CreateGridEvent,
                                                   EncounterEffectGrid_Draw);
}

GameEvent *EncounterEffectSpread_CreateGridEvent(GameSystem *gsys) {
    EncounterEffectGridParam param;

    param.cellWidth = 2;
    param.cellHeight = 2;
    param.init = EncounterEffectSpread_Init;
    param.update = EncounterEffectSpread_Update;
    param.cellUpdate = EncounterEffectSpread_UpdateCell;
    return EncounterEffectGrid_CreateEvent(gsys, &param, 1);
}

// Starts the waves at three cells
void EncounterEffectSpread_Init(EncounterEffectGrid *grid) {
    EncounterEffectSpread *spread = (EncounterEffectSpread *)grid->effectWork;

    spread->nextCount = 0;
    spread->waveCount = 0;
    spread->next[0] = 51;
    spread->nextCount++;
    spread->next[1] = 149;
    spread->nextCount++;
    spread->next[2] = 91;
    spread->nextCount++;
}

// Shows the next wave every other frame
void EncounterEffectSpread_Update(EncounterEffectGrid *grid) {
    s32 *work = grid->work;
    EncounterEffectSpread *spread = (EncounterEffectSpread *)grid->effectWork;
    int i;

    if (work[0] < grid->columns * grid->rows) {
        if (work[1] == 0) {
            for (i = 0; i < spread->waveCount; i++) {
                EncounterEffectSpread_AddNeighbors(grid, spread->wave[i]);
            }
            EncounterEffectSpread_ShowNextWave(grid);
            work[1] = 1;
        } else {
            work[1]--;
        }
    }
}

// Flies off to the right, faster each frame, while turning half a turn
BOOL EncounterEffectSpread_UpdateCell(EncounterEffectCell *cell) {
    if (cell->pos.x < FX32_CONST(256)) {
        cell->pos.z = FX32_ONE;
        cell->pos.x += cell->speed;
        cell->speed += FX32_ONE;
        if (cell->offset < FX32_CONST(8)) {
            cell->offset += FX32_CONST(0.125);
        } else {
            cell->offset = FX32_CONST(8);
        }
    } else {
        cell->done = TRUE;
    }
    return cell->done;
}

// Whether a cell is already in the next wave
BOOL EncounterEffectSpread_IsCellNext(int cell, EncounterEffectSpread *spread) {
    int i;

    for (i = 0; i < spread->nextCount; i++) {
        if (cell == spread->next[i]) {
            return TRUE;
        }
    }
    return FALSE;
}

// Adds a cell to the next wave, unless it is shown or already there
void EncounterEffectSpread_AddCell(EncounterEffectGrid *grid, int column, int row) {
    EncounterEffectSpread *spread = (EncounterEffectSpread *)grid->effectWork;
    int cell = column + row * grid->columns;

    if (!grid->cells[cell].visible && !EncounterEffectSpread_IsCellNext(cell, spread)) {
        spread->next[spread->nextCount] = cell;
        spread->nextCount++;
    }
}

// Adds the cells above, right of, below and left of a cell to the next wave
void EncounterEffectSpread_AddNeighbors(EncounterEffectGrid *grid, int cell) {
    int column = cell % grid->columns;
    int row = cell / grid->columns;

    if (row - 1 >= 0) {
        EncounterEffectSpread_AddCell(grid, column, row - 1);
    }
    if (column + 1 < grid->columns) {
        EncounterEffectSpread_AddCell(grid, column + 1, row);
    }
    if (row + 1 < grid->rows) {
        EncounterEffectSpread_AddCell(grid, column, row + 1);
    }
    if (column - 1 >= 0) {
        EncounterEffectSpread_AddCell(grid, column - 1, row);
    }
}

// Shows the next wave's cells and makes it the last wave
void EncounterEffectSpread_ShowNextWave(EncounterEffectGrid *grid) {
    int i;
    s32 *work = grid->work;
    EncounterEffectSpread *spread = (EncounterEffectSpread *)grid->effectWork;

    for (i = 0; i < spread->nextCount; i++) {
        EncounterEffectCell *cell = &grid->cells[spread->next[i]];

        if (!cell->visible) {
            cell->visible = TRUE;
            work[0]++;
            cell->speed = FX32_ONE;
            spread->wave[i] = spread->next[i];
        }
    }
    spread->waveCount = spread->nextCount;
    spread->nextCount = 0;
}
