#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H

// The grid of the Wi-Fi Club's 2D map (overlay 203), named after the ROM's "wf2dmap_map.c"

#include "types.h"

// What a square without data reads as: a wall
#define WIFI_2D_MAP_MAPDATA_NONE 0xffffffff

// A square of the map
typedef union {
    u32 data;
    struct {
        // Whether objects cannot enter it
        u32 hit : 1;
        u32 param : 31;
    } val;
} WIFI_2D_MAP_MAP;

typedef struct WIFI_2D_MAP_MAPSYS WIFI_2D_MAP_MAPSYS;

WIFI_2D_MAP_MAPSYS *Wifi2DMap_MAPSystemInit(u16 gridX, u16 gridY, u32 heapId);
void Wifi2DMap_MAPSystemExit(WIFI_2D_MAP_MAPSYS *sys);
u16 Wifi2DMap_MAPSystemGridXGet(const WIFI_2D_MAP_MAPSYS *sys);
u16 Wifi2DMap_MAPSystemGridYGet(const WIFI_2D_MAP_MAPSYS *sys);
// Copies gridX * gridY squares
void Wifi2DMap_MAPSystemDataSet(WIFI_2D_MAP_MAPSYS *sys, const WIFI_2D_MAP_MAP *buff);
WIFI_2D_MAP_MAP Wifi2DMap_MAPSystemDataGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y);
BOOL Wifi2DMap_MAPSystemHitGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y);
u32 Wifi2DMap_MAPSystemParamGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H
