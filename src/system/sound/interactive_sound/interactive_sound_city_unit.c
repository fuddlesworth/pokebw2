// The ROM names this file iss_city_unit.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/math.h"
#include "system/sound/interactive_sound/interactive_sound_city_unit.h"
#include "system/sound/sound_system.h"

// A city sound unit of the interactive sound system. Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0), except InteractiveSoundCityUnit_Free

// The number of distances each axis sets a volume at
#define INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT 6
// The size of a map cell, in whole units
#define INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE 16

// A unit as ARCID_ISS_CITY stores it
typedef struct {
    u16 zoneId;
    // The center's cell
    s32 x;
    s32 y;
    s32 z;
    // The volume at each distance, from the farthest
    u8 volume[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    // The distances from the center along each axis, in cells, from the farthest
    u8 rangeX[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    u8 rangeY[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    u8 rangeZ[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
} InteractiveSoundCityUnitData;

struct InteractiveSoundCityUnit {
    u16 zoneId;
    s32 x;
    s32 y;
    s32 z;
    u8 volume[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    u8 rangeX[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    u8 rangeY[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
    u8 rangeZ[INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT];
};

static void InteractiveSoundCityUnit_LoadArcData(const InteractiveSoundCityUnitData *data,
                                                 InteractiveSoundCityUnit *unit);
static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeCore(const InteractiveSoundCityUnit *unit,
                                                                const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeX(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeY(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeZ(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_GetKeyIndexX(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_GetKeyIndexY(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static u8 InteractiveSoundCityUnit_GetKeyIndexZ(const InteractiveSoundCityUnit *unit, const VecFx32 *pos);
static int InteractiveSoundCityUnit_GetOriginX(const InteractiveSoundCityUnit *unit);
static int InteractiveSoundCityUnit_GetOriginY(const InteractiveSoundCityUnit *unit);
static int InteractiveSoundCityUnit_GetOriginZ(const InteractiveSoundCityUnit *unit);
static int InteractiveSoundCityUnit_Lerp(int x0, int y0, int x1, int y1, int x);

InteractiveSoundCityUnit *InteractiveSoundCityUnit_Create(HeapID heapId, u32 index) {
    InteractiveSoundCityUnit *unit =
        GFL_HeapAllocate(heapId, sizeof(InteractiveSoundCityUnit), FALSE, "iss_city_unit.c", 108);
    InteractiveSoundCityUnitData *data =
        GFL_ArcSystemReadHeapNewRange(ARCID_ISS_CITY, index, heapId, 0, sizeof(InteractiveSoundCityUnitData));

    InteractiveSoundCityUnit_LoadArcData(data, unit);
    GFL_HeapFree(data);
    return unit;
}

void InteractiveSoundCityUnit_Free(InteractiveSoundCityUnit *unit) {
    GFL_HeapFree(unit);
}

u16 InteractiveSoundCityUnit_GetZoneID(const InteractiveSoundCityUnit *unit) {
    return unit->zoneId;
}

u8 InteractiveSoundCityUnit_CalculationEmitterVolume(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    return InteractiveSoundCityUnit_CalculationEmitterVolumeCore(unit, pos);
}

static void InteractiveSoundCityUnit_LoadArcData(const InteractiveSoundCityUnitData *data,
                                                 InteractiveSoundCityUnit *unit) {
    int i;

    unit->zoneId = data->zoneId;
    unit->x = data->x;
    unit->y = data->y;
    unit->z = data->z;
    for (i = 0; i < INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT; i++) {
        unit->volume[i] = data->volume[i];
        unit->rangeX[i] = data->rangeX[i];
        unit->rangeY[i] = data->rangeY[i];
        unit->rangeZ[i] = data->rangeZ[i];
    }
}

// The product of the three axes' volumes
static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeCore(const InteractiveSoundCityUnit *unit,
                                                                const VecFx32 *pos) {
    int volumeX = InteractiveSoundCityUnit_CalculationEmitterVolumeX(unit, pos);
    int volumeY = InteractiveSoundCityUnit_CalculationEmitterVolumeY(unit, pos);
    int volumeZ = InteractiveSoundCityUnit_CalculationEmitterVolumeZ(unit, pos);

    return volumeX * volumeY * volumeZ / (SND_VOLUME_MAX * SND_VOLUME_MAX);
}

static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeX(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    u8 key = InteractiveSoundCityUnit_GetKeyIndexX(unit, pos);
    u8 previousKey;
    int position;
    int origin;
    int distance;

    if (key == 0) {
        previousKey = 0;
    } else {
        previousKey = key - 1;
    }
    if (key == previousKey) {
        return unit->volume[key];
    }
    position = FX_Whole(pos->x);
    origin = InteractiveSoundCityUnit_GetOriginX(unit);
    distance = MATH_ABS(position - origin);
    return InteractiveSoundCityUnit_Lerp(unit->rangeX[key] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE, unit->volume[key],
                                         unit->rangeX[previousKey] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE,
                                         unit->volume[previousKey], distance);
}

static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeY(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    u8 key = InteractiveSoundCityUnit_GetKeyIndexY(unit, pos);
    u8 previousKey;
    int position;
    int origin;
    int distance;

    if (key == 0) {
        previousKey = 0;
    } else {
        previousKey = key - 1;
    }
    if (key == previousKey) {
        return unit->volume[key];
    }
    position = FX_Whole(pos->y);
    origin = InteractiveSoundCityUnit_GetOriginY(unit);
    distance = MATH_ABS(position - origin);
    return InteractiveSoundCityUnit_Lerp(unit->rangeY[key] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE, unit->volume[key],
                                         unit->rangeY[previousKey] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE,
                                         unit->volume[previousKey], distance);
}

static u8 InteractiveSoundCityUnit_CalculationEmitterVolumeZ(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    u8 key = InteractiveSoundCityUnit_GetKeyIndexZ(unit, pos);
    u8 previousKey;
    int position;
    int origin;
    int distance;

    if (key == 0) {
        previousKey = 0;
    } else {
        previousKey = key - 1;
    }
    if (key == previousKey) {
        return unit->volume[key];
    }
    position = FX_Whole(pos->z);
    origin = InteractiveSoundCityUnit_GetOriginZ(unit);
    distance = MATH_ABS(position - origin);
    return InteractiveSoundCityUnit_Lerp(unit->rangeZ[key] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE, unit->volume[key],
                                         unit->rangeZ[previousKey] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE,
                                         unit->volume[previousKey], distance);
}

// The first key at or inside the distance, or 0 past the farthest
static u8 InteractiveSoundCityUnit_GetKeyIndexX(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    int i;
    int position = FX_Whole(pos->x);
    int origin = InteractiveSoundCityUnit_GetOriginX(unit);
    int distance = MATH_ABS(position - origin);

    for (i = 0; i < INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT; i++) {
        if (unit->rangeX[i] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE <= distance) {
            return i;
        }
    }
    return 0;
}

static u8 InteractiveSoundCityUnit_GetKeyIndexY(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    int i;
    int position = FX_Whole(pos->y);
    int origin = InteractiveSoundCityUnit_GetOriginY(unit);
    int distance = MATH_ABS(position - origin);

    for (i = 0; i < INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT; i++) {
        if (unit->rangeY[i] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE <= distance) {
            return i;
        }
    }
    return 0;
}

static u8 InteractiveSoundCityUnit_GetKeyIndexZ(const InteractiveSoundCityUnit *unit, const VecFx32 *pos) {
    int i;
    int position = FX_Whole(pos->z);
    int origin = InteractiveSoundCityUnit_GetOriginZ(unit);
    int distance = MATH_ABS(position - origin);

    for (i = 0; i < INTERACTIVE_SOUND_CITY_UNIT_KEY_COUNT; i++) {
        if (unit->rangeZ[i] * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE <= distance) {
            return i;
        }
    }
    return 0;
}

// The center of the unit's cell, in whole units
static int InteractiveSoundCityUnit_GetOriginX(const InteractiveSoundCityUnit *unit) {
    return unit->x * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE + INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE / 2.0;
}

static int InteractiveSoundCityUnit_GetOriginY(const InteractiveSoundCityUnit *unit) {
    return unit->y * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE + INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE / 2.0;
}

static int InteractiveSoundCityUnit_GetOriginZ(const InteractiveSoundCityUnit *unit) {
    return unit->z * INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE + INTERACTIVE_SOUND_CITY_UNIT_CELL_SIZE / 2.0;
}

// The y at x on the line through (x0, y0) and (x1, y1)
static int InteractiveSoundCityUnit_Lerp(int x0, int y0, int x1, int y1, int x) {
    return y0 + (y1 - y0) * (x - x0) / (x1 - x0);
}
