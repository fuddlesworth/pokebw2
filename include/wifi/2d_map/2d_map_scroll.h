#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_SCROLL_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_SCROLL_H

// Where the Wi-Fi Club's 2D map (overlay 203) is scrolled to. The ROM has no name for this file: it is named after
// the older games' wf2dmap_scroll.c (the scroll data) and wf2dmap_scrcont.c (following an object), whose functions it
// holds

#include "types.h"
#include "wifi/2d_map/2d_map_obj.h"

// The screen's top left corner on the map, in pixels
typedef struct {
    s16 top;
    s16 left;
} WIFI_2D_MAP_SCROLL;

// Centers the screen on an object
void Wifi2DMap_ScriptContSystemMain(WIFI_2D_MAP_SCROLL *scroll, const WIFI_2D_MAP_OBJWK *work);
void Wifi2DMap_SCROLLSystemDataInit(WIFI_2D_MAP_SCROLL *scroll);
void Wifi2DMap_SCROLLSystemDataSet(WIFI_2D_MAP_SCROLL *scroll, s16 top, s16 left);
s16 Wifi2DMap_SCROLLSystemTopGet(const WIFI_2D_MAP_SCROLL *scroll);
s16 Wifi2DMap_SCROLLSystemLeftGet(const WIFI_2D_MAP_SCROLL *scroll);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_SCROLL_H
