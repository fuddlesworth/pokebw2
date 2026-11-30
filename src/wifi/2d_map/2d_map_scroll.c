#include "types.h"
#include "gfl/gfl_gf_standard.h"
#include "wifi/2d_map/2d_map_common.h"
#include "wifi/2d_map/2d_map_obj.h"
#include "wifi/2d_map/2d_map_scroll.h"

// Where the Wi-Fi Club's 2D map is scrolled to. The ROM has no name for this file: it is named after the older games'
// wf2dmap_scroll.c, and its first function is their wf2dmap_scrcont.c's

// Where on the screen the object that the map follows is drawn
#define WIFI_2D_MAP_SCRCONT_CENTER_X 112
#define WIFI_2D_MAP_SCRCONT_CENTER_Y 96

void Wifi2DMap_ScriptContSystemMain(Wifi2DMapScroll *scroll, const Wifi2DMapOBJWork *work) {
    Wifi2DMapPosition pos;

    pos = Wifi2DMap_OBJWorkFrameMatrixGet(work);
    Wifi2DMap_SCROLLSystemDataSet(scroll, pos.y - WIFI_2D_MAP_SCRCONT_CENTER_Y, pos.x - WIFI_2D_MAP_SCRCONT_CENTER_X);
}

void Wifi2DMap_SCROLLSystemDataInit(Wifi2DMapScroll *scroll) {
    MI_CpuFill8(scroll, 0, sizeof(Wifi2DMapScroll));
}

void Wifi2DMap_SCROLLSystemDataSet(Wifi2DMapScroll *scroll, s16 top, s16 left) {
    scroll->top = top;
    scroll->left = left;
}

s16 Wifi2DMap_SCROLLSystemTopGet(const Wifi2DMapScroll *scroll) {
    return scroll->top;
}

s16 Wifi2DMap_SCROLLSystemLeftGet(const Wifi2DMapScroll *scroll) {
    return scroll->left;
}
