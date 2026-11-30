#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H

// The grid of the Wi-Fi Club's 2D map (overlay 203), named after the ROM's "wf2dmap_map.c"

#include "types.h"

// What a square without data reads as: a wall
#define WIFI_2D_MAP_MAP_DATA_NONE 0xffffffff

// A square of the map
typedef union {
    u32 data;
    struct {
        // Whether objects cannot enter it
        u32 hit : 1;
        u32 param : 31;
    } val;
} Wifi2DMapMap;

typedef struct Wifi2DMapMapSystem Wifi2DMapMapSystem;

Wifi2DMapMapSystem *Wifi2DMap_MAPSystemInit(u16 gridX, u16 gridY, u32 heapId);
void Wifi2DMap_MAPSystemExit(Wifi2DMapMapSystem *sys);
u16 Wifi2DMap_MAPSystemGridXGet(const Wifi2DMapMapSystem *sys);
u16 Wifi2DMap_MAPSystemGridYGet(const Wifi2DMapMapSystem *sys);
// Copies gridX * gridY squares
void Wifi2DMap_MAPSystemDataSet(Wifi2DMapMapSystem *sys, const Wifi2DMapMap *buff);
Wifi2DMapMap Wifi2DMap_MAPSystemDataGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y);
BOOL Wifi2DMap_MAPSystemHitGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y);
u32 Wifi2DMap_MAPSystemParamGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_MAP_H
