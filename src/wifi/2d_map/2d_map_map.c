// The ROM names this file wf2dmap_map.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_map.h"

// The grid of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_map.c"

struct Wifi2DMapMapSystem {
    u16 gridX;
    u16 gridY;
    Wifi2DMapMap *buff;
};

Wifi2DMapMapSystem *Wifi2DMap_MAPSystemInit(u16 gridX, u16 gridY, u32 heapId) {
    Wifi2DMapMapSystem *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapMapSystem), TRUE, "wf2dmap_map.c", 76);
    sys->gridX = gridX;
    sys->gridY = gridY;
    sys->buff = GFL_HeapAllocate(heapId, sizeof(Wifi2DMapMap) * (sys->gridX * sys->gridY), TRUE, "wf2dmap_map.c", 83);
    return sys;
}

void Wifi2DMap_MAPSystemExit(Wifi2DMapMapSystem *sys) {
    GFL_HeapFree(sys->buff);
    GFL_HeapFree(sys);
}

u16 Wifi2DMap_MAPSystemGridXGet(const Wifi2DMapMapSystem *sys) {
    return sys->gridX;
}

u16 Wifi2DMap_MAPSystemGridYGet(const Wifi2DMapMapSystem *sys) {
    return sys->gridY;
}

void Wifi2DMap_MAPSystemDataSet(Wifi2DMapMapSystem *sys, const Wifi2DMapMap *buff) {
    MI_CpuCopy8(buff, sys->buff, sizeof(Wifi2DMapMap) * (sys->gridX * sys->gridY));
}

Wifi2DMapMap Wifi2DMap_MAPSystemDataGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y) {
    Wifi2DMapMap map = { WIFI_2D_MAP_MAP_DATA_NONE };

    if (sys->gridX > x && sys->gridY > y) {
        map = sys->buff[sys->gridX * y + x];
    }
    return map;
}

BOOL Wifi2DMap_MAPSystemHitGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y) {
    Wifi2DMapMap map;

    map = Wifi2DMap_MAPSystemDataGet(sys, x, y);
    if (map.data == WIFI_2D_MAP_MAP_DATA_NONE) {
        return TRUE;
    }
    return map.val.hit;
}

u32 Wifi2DMap_MAPSystemParamGet(const Wifi2DMapMapSystem *sys, u16 x, u16 y) {
    Wifi2DMapMap map;

    map = Wifi2DMap_MAPSystemDataGet(sys, x, y);
    if (map.data == WIFI_2D_MAP_MAP_DATA_NONE) {
        return 0;
    }
    return map.val.param;
}
