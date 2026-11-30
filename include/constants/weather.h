#ifndef POKEBW2_CONSTANTS_WEATHER_H
#define POKEBW2_CONSTANTS_WEATHER_H

// The weathers, which a zone's header gives (its "weather") and the field runs, in the order of weather.c's
// WEATHER_OVERLAYS, by their effects (field/weather_*.h). Names from swan (https://github.com/ds-pokemon-hacking/swan,
// GPL-3.0), except WEATHER_NONE. The specks of weather 8 are diamond dust, which gives its medal
#define WEATHER_SUNNY 0
#define WEATHER_FLAKE 1
#define WEATHER_RAIN 2
#define WEATHER_SANDSTORM 3
#define WEATHER_BLIZZARD 4
#define WEATHER_FLUTTER 5
#define WEATHER_THUNDERSTORM 6
#define WEATHER_GUSTY_RAIN 7
#define WEATHER_DIAMOND_DUST 8
#define WEATHER_TINT_9 9
#define WEATHER_ENTRALINK_WHITE 10
#define WEATHER_ENTRALINK_BLACK 11
#define WEATHER_SANDSTORM_2 12
// For an Entralink zone whose place flag (0x9aa to 0x9b5, the flags the Pokedex's habitat map lists places by) is
// unset; the four Entralink weathers differ only in their light
#define WEATHER_ENTRALINK_WHITE_UNVISITED 13
#define WEATHER_ENTRALINK_BLACK_UNVISITED 14
#define WEATHER_COUNT 15

// No weather chosen, so the next rule decides
#define WEATHER_NONE 0xffff

#endif // POKEBW2_CONSTANTS_WEATHER_H
