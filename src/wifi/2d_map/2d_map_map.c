// The ROM names this file wf2dmap_map.c.
#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "wifi/2d_map/2d_map_map.h"

// The grid of the Wi-Fi Club's 2D map, named after the ROM's "wf2dmap_map.c"

struct WIFI_2D_MAP_MAPSYS {
    u16 gridX;
    u16 gridY;
    WIFI_2D_MAP_MAP *buff;
};

WIFI_2D_MAP_MAPSYS *Wifi2DMap_MAPSystemInit(u16 gridX, u16 gridY, u32 heapId) {
    WIFI_2D_MAP_MAPSYS *sys;

    sys = GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_MAPSYS), TRUE, "wf2dmap_map.c", 76);
    sys->gridX = gridX;
    sys->gridY = gridY;
    sys->buff =
        GFL_HeapAllocate(heapId, sizeof(WIFI_2D_MAP_MAP) * (sys->gridX * sys->gridY), TRUE, "wf2dmap_map.c", 83);
    return sys;
}

void Wifi2DMap_MAPSystemExit(WIFI_2D_MAP_MAPSYS *sys) {
    GFL_HeapFree(sys->buff);
    GFL_HeapFree(sys);
}

u16 Wifi2DMap_MAPSystemGridXGet(const WIFI_2D_MAP_MAPSYS *sys) {
    return sys->gridX;
}

u16 Wifi2DMap_MAPSystemGridYGet(const WIFI_2D_MAP_MAPSYS *sys) {
    return sys->gridY;
}

void Wifi2DMap_MAPSystemDataSet(WIFI_2D_MAP_MAPSYS *sys, const WIFI_2D_MAP_MAP *buff) {
    MI_CpuCopy8(buff, sys->buff, sizeof(WIFI_2D_MAP_MAP) * (sys->gridX * sys->gridY));
}

WIFI_2D_MAP_MAP Wifi2DMap_MAPSystemDataGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y) {
    WIFI_2D_MAP_MAP map = { WIFI_2D_MAP_MAPDATA_NONE };

    if (sys->gridX > x && sys->gridY > y) {
        map = sys->buff[sys->gridX * y + x];
    }
    return map;
}

BOOL Wifi2DMap_MAPSystemHitGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y) {
    WIFI_2D_MAP_MAP map;

    map = Wifi2DMap_MAPSystemDataGet(sys, x, y);
    if (map.data == WIFI_2D_MAP_MAPDATA_NONE) {
        return TRUE;
    }
    return map.val.hit;
}

u32 Wifi2DMap_MAPSystemParamGet(const WIFI_2D_MAP_MAPSYS *sys, u16 x, u16 y) {
    WIFI_2D_MAP_MAP map;

    map = Wifi2DMap_MAPSystemDataGet(sys, x, y);
    if (map.data == WIFI_2D_MAP_MAPDATA_NONE) {
        return 0;
    }
    return map.val.param;
}
