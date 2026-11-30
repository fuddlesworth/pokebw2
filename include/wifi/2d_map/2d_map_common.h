#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_COMMON_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_COMMON_H

// What the files of the Wi-Fi Club's 2D map library (overlay 203) share. The library is the one pokeplatinum and
// pokeheartgold have as wf2dmap_*.c: its files' names are in the ROM, and the names of its functions and types follow
// that library's style (ours, not swan's)

#include "types.h"
#include "constants/directions.h"

// The side of a grid square, in pixels
#define WIFI_2D_MAP_GRID_SIZE 16

// A position in pixels
typedef struct {
    s16 x;
    s16 y;
} Wifi2DMapPosition;

// What an object is doing. A command (Wifi2DMapRequestCommand, Wifi2DMapActionCommand) asks for one of them by the same
// number. The number in a name is how many frames it lasts
enum {
    WIFI_2D_MAP_OBJST_NONE,
    // Face another way, 2 frames
    WIFI_2D_MAP_OBJST_TURN,
    // Move one square, in 8, 4 and 16 frames
    WIFI_2D_MAP_OBJST_WALK,
    WIFI_2D_MAP_OBJST_RUN,
    // Stand and take no requests but WIFI_2D_MAP_OBJST_NONE
    WIFI_2D_MAP_OBJST_BUSY,
    // Walk on the spot against a wall or another object, 16 frames
    WIFI_2D_MAP_OBJST_WALLWALK,
    WIFI_2D_MAP_OBJST_SLOWWALK,
    // Move one square in 4 frames, drawn as WIFI_2D_MAP_OBJST_STAYWALK4
    WIFI_2D_MAP_OBJST_WALK4,
    // Walk on the spot
    WIFI_2D_MAP_OBJST_STAYWALK2,
    WIFI_2D_MAP_OBJST_STAYWALK4,
    WIFI_2D_MAP_OBJST_STAYWALK8,
    WIFI_2D_MAP_OBJST_STAYWALK16,
    WIFI_2D_MAP_OBJST_NUMBER,
};

// A player's request, which wf2dmap_judge.c turns into an action
typedef struct {
    u16 cmd;
    u8 way;
    u8 playId;
} Wifi2DMapRequestCommand;

// An action for an object, which starts from pos
typedef struct {
    Wifi2DMapPosition pos;
    u16 cmd;
    u8 way;
    u8 playId;
} Wifi2DMapActionCommand;

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_COMMON_H
