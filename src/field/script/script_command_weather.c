#include "types.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/script/script.h"
#include "field/weather/weather.h"
#include "field/weather/weather_light.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/game/game_vm.h"
#include "system/zone/zone_weather.h"

// The script command that sets the field's weather (a descriptive name). ScriptCommand_Weather_FieldSetWeather is
// swan's name

// The zone's own weather
#define WEATHER_OF_ZONE 0xffff

BOOL ScriptCommand_Weather_FieldSetWeather(VM *vm, FieldScriptEnv *env) {
    GameSystem *gsys;
    GameData *gameData;
    Field *field;
    FieldWeather *weather;
    u32 weatherId;
    u16 immediate;

    FieldScriptEnv_GetScriptWork(env);
    gsys = FieldScriptEnv_GetGameSystem(env);
    gameData = FieldScriptEnv_GetGameData(env);
    field = GSYS_GetField(gsys);
    weather = Field_GetWeatherSystem(field);
    weatherId = ScriptReadAny(vm, env);
    immediate = ScriptReadAny(vm, env);
    if (weatherId == WEATHER_OF_ZONE) {
        weatherId = GetWeatherAll(gsys, Field_GetPlayerStateZoneID(field));
    }
    if (immediate) {
        FieldWeather_RequestChangeNoFade(weather, weatherId);
    } else {
        FieldWeather_RequestChange(weather, weatherId);
    }
    SetNowWeather(gameData, weatherId);
    return FALSE;
}
