#ifndef POKEBW2_WIFI_2D_MAP_2D_MAP_SCREEN_DRAW_H
#define POKEBW2_WIFI_2D_MAP_2D_MAP_SCREEN_DRAW_H

// Draws the Wi-Fi Club's 2D map (overlay 203) on a BG and scrolls it and a cell actor renderer's surface, named after
// the ROM's "wf2dmap_scrdraw.c"

#include "types.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "wifi/2d_map/2d_map_scroll.h"

typedef struct {
    // 0 for the main screen's surface of the renderer, or else the sub screen's
    u8 surface;
    u8 bg;
    // The BG's BGSetup values
    u8 colorMode;
    u8 screenBase;
    u8 charBase;
    u8 extPaletteSlot;
    u8 priority;
    u8 mosaic;
    // The map's screen (NSCR)
    u8 arcId;
    u8 fileId;
    u8 compressed;
} Wifi2DMapScreenDrawInit;

typedef struct Wifi2DMapScreenDraw Wifi2DMapScreenDraw;

// unused is never read
Wifi2DMapScreenDraw *Wifi2DMap_ScreenDrawSystemInit(CellActorRenderer *renderer, void *unused,
                                                    const Wifi2DMapScreenDrawInit *init, u32 heapId);
void Wifi2DMap_ScreenDrawSystemExit(Wifi2DMapScreenDraw *sys);
void Wifi2DMap_ScreenDrawSystemMain(Wifi2DMapScreenDraw *sys, const Wifi2DMapScroll *scroll);

#endif // POKEBW2_WIFI_2D_MAP_2D_MAP_SCREEN_DRAW_H
