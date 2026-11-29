#ifndef POKEBW2_FIELD_FIELD_GRID_H
#define POKEBW2_FIELD_FIELD_GRID_H

// The field's grid: a tile is 16 units wide, and positions are fx32. Each conversion is spelled as the code that uses
// it was compiled from, so the casts and the order of the operations are part of it

#include "nitro/fx.h"

// The units of a grid tile, and its size in fx32
#define FIELD_GRID_UNITS 16
#define FIELD_GRID_SIZE FX32_CONST(FIELD_GRID_UNITS)

// The fx32 position of a grid coordinate's edge, and of its center
#define FIELD_GRID_TO_FX32(n) ((n) * FX32_CONST(16))
#define FIELD_GRID_CENTER(n) ((n) * FX32_CONST(16) + FX32_CONST(8))

// The grid coordinate of an fx32 position or height, as an s16, and without the cast
#define FIELD_POSITION_TO_GRID(pos) ((s16)(((pos) >> 4) / FX32_ONE))
#define FIELD_POSITION_TO_GRID_RAW(pos) (((pos) >> 4) / FX32_ONE)

#endif // POKEBW2_FIELD_FIELD_GRID_H
