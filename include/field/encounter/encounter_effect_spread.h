#ifndef POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EFFECT_SPREAD_H
#define POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EFFECT_SPREAD_H

// Overlay 154: the encounter effect whose cells fly off in waves that spread out from three cells. The file's name is
// a guess; the ROM has no string for it

#include "types.h"
#include "field/effect/effect_encounter_effect.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// The grid's work from 0x300c on. It runs 0x114 bytes past the end of the grid that overlay 150 allocates, over its
// update function and mode if the wave got long enough, and over whatever follows it on the heap
typedef struct EncounterEffectSpread {
    // The cells shown in the last wave
    u16 wave[96];
    // The cells to show in the next wave
    u16 next[96];
    u16 waveCount;
    u16 nextCount;
} EncounterEffectSpread;

GameEvent *EncounterEffectSpread_Create(GameSystem *gsys, Field *field);
GameEvent *EncounterEffectSpread_CreateGridEvent(GameSystem *gsys);
void EncounterEffectSpread_Init(EncounterEffectGrid *grid);
void EncounterEffectSpread_Update(EncounterEffectGrid *grid);
BOOL EncounterEffectSpread_UpdateCell(EncounterEffectCell *cell);
BOOL EncounterEffectSpread_IsCellNext(int cell, EncounterEffectSpread *spread);
void EncounterEffectSpread_AddCell(EncounterEffectGrid *grid, int column, int row);
void EncounterEffectSpread_AddNeighbors(EncounterEffectGrid *grid, int cell);
void EncounterEffectSpread_ShowNextWave(EncounterEffectGrid *grid);

#endif // POKEBW2_FIELD_ENCOUNTER_ENCOUNTER_EFFECT_SPREAD_H
