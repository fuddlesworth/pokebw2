#include "types.h"
#include "constants/arc.h"
#include "constants/weather_lights.h"
#include "field/weather/weather.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_rtc.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"
#include "system/zone/zone_field_light_status.h"

// The field's light colors at a time of day, read from the light files without a field, which the battle uses to
// light its stage. The name is a guess, since the ROM has no string of this file.

// ARCID_ZONE_LIGHT_TABLE has the lights that a zone has instead of its area's, by GetZoneStaticLightDataIndex
#define ZONE_LIGHT_NONE 0x0fffffff

// One of a light file's settings, which holds from the one before it until its own time of day
typedef struct {
    // The day period whose first hour the setting ends in, and the minutes after it
    u16 period;
    s16 minute;
    u8 padding4[4];
    GXRgb lightColors[4];
    VecFx16 lightDirs[4];
    GXRgb diffuse;
    GXRgb ambient;
    GXRgb specular;
    GXRgb emission;
    u8 padding30[4];
} FieldLightData;

static FieldLightData *FieldLightStatus_LoadData(u32 arcId, u32 fileId, u32 *count, HeapID heapId);
static void FieldLightStatus_GetColors(FieldLightData *data, u32 count, int seconds, u32 season, GXRgb *colors);

// The weather's lights of ARCID_LIGHTS_BATTLE
static const u32 sWeatherLightIds[] = {
    WEATHER_LIGHTS_NONE,                      // WEATHER_SUNNY
    WEATHER_LIGHTS_FLAKE,                     // WEATHER_FLAKE
    WEATHER_LIGHTS_RAIN,                      // WEATHER_RAIN
    WEATHER_LIGHTS_SANDSTORM,                 // WEATHER_SANDSTORM
    WEATHER_LIGHTS_FLAKE,                     // WEATHER_BLIZZARD
    WEATHER_LIGHTS_FLAKE,                     // WEATHER_FLUTTER
    WEATHER_LIGHTS_THUNDERSTORM,              // WEATHER_THUNDERSTORM
    WEATHER_LIGHTS_GUSTY_RAIN,                // WEATHER_GUSTY_RAIN
    WEATHER_LIGHTS_FLAKE,                     // WEATHER_DIAMOND_DUST
    WEATHER_LIGHTS_TINT_9,                    // WEATHER_TINT_9
    WEATHER_LIGHTS_ENTRALINK_WHITE,           // WEATHER_ENTRALINK_WHITE
    WEATHER_LIGHTS_ENTRALINK_BLACK,           // WEATHER_ENTRALINK_BLACK
    WEATHER_LIGHTS_SANDSTORM,                 // WEATHER_SANDSTORM_2
    WEATHER_LIGHTS_ENTRALINK_WHITE_UNVISITED, // WEATHER_ENTRALINK_WHITE_UNVISITED
    WEATHER_LIGHTS_ENTRALINK_BLACK_UNVISITED, // WEATHER_ENTRALINK_BLACK_UNVISITED
};

void FieldLightStatus_Get(u32 zoneId, u32 hour, u32 minute, u32 weather, u32 season, GXRgb *colors, HeapID heapId) {
    FieldLightData *data = NULL;
    u32 count;
    int seconds = minute * 60 + hour * 3600;

    if (weather != WEATHER_SUNNY) {
        data = FieldLightStatus_LoadData(ARCID_LIGHTS_BATTLE, FieldLightStatus_GetWeatherLight(weather), &count,
                                         HEAPID_TAIL(heapId));
    }
    if (data == NULL) {
        u32 index = GetZoneStaticLightDataIndex(zoneId);

        if (index != ZONE_LIGHT_NONE) {
            data = FieldLightStatus_LoadData(ARCID_ZONE_LIGHT_TABLE, index, &count, HEAPID_TAIL(heapId));
        }
    }
    if (data == NULL) {
        u16 areaSeason = 0;
        AreaData *areaData;

        if (AreaData_HasSeasons(ZoneData_GetAreaID(zoneId))) {
            areaSeason = season;
        }
        areaData = AreaData_Create(HEAPID_TAIL(heapId), ZoneData_GetAreaID(zoneId), areaSeason);
        data =
            FieldLightStatus_LoadData(ARCID_LIGHTS_FIELD, AreaData_GetLightsID(areaData), &count, HEAPID_TAIL(heapId));
        AreaData_Free(areaData);
    }
    FieldLightStatus_GetColors(data, count, seconds, season, colors);
    GFL_HeapFree(data);
}

u16 FieldLightStatus_GetWeatherLight(u32 weather) {
    return sWeatherLightIds[weather];
}

// Reads a light file and normalizes the directions of its lights
static FieldLightData *FieldLightStatus_LoadData(u32 arcId, u32 fileId, u32 *count, HeapID heapId) {
    u32 num = GFL_ArcSystemGetDataLength(arcId, fileId) / sizeof(FieldLightData);
    FieldLightData *data;
    u32 i;
    int j;

    *count = num;
    data = GFL_ArcSystemReadHeapNew(arcId, fileId, heapId);
    for (i = 0; i < num; i++) {
        for (j = 0; j < 4; j++) {
            VEC_Fx16Normalize(&data[i].lightDirs[j], &data[i].lightDirs[j]);
        }
    }
    return data;
}

// The colors of the setting that holds at the time of day
static void FieldLightStatus_GetColors(FieldLightData *data, u32 count, int seconds, u32 season, GXRgb *colors) {
    int prev = 0;
    u32 i;
    FieldLightData *entry;

    for (i = 0; i < count; i++) {
        int hour = GetLightChangeHoursForSeasons(season, data[i].period);
        int end = hour * 3600 + data[i].minute * 60;

        if (prev <= seconds && end > seconds) {
            break;
        }
        prev = end;
    }
    entry = &data[i % count];
    colors[0] = entry->lightColors[0];
    colors[1] = entry->lightColors[1];
    colors[2] = entry->lightColors[2];
    colors[3] = entry->lightColors[3];
    colors[4] = entry->diffuse;
    colors[5] = entry->ambient;
    colors[6] = entry->specular;
    colors[7] = entry->emission;
}
