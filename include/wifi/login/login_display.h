#ifndef POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H
#define POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Wi-Fi login's display (wifilogin_disp.c, overlay 190): its BGs, with a palette cycle and a scrolling top screen
// in the style of the Dream World account screens, or a waving one in the style of Game Sync

// The graphics the display is made of
enum {
    WIFILOGIN_DISPLAY_STYLE_PDW_ACCOUNT = 0,
    WIFILOGIN_DISPLAY_STYLE_GAME_SYNC = 1,
};

typedef struct WifiLoginDisplay WifiLoginDisplay;

WifiLoginDisplay *WifiLoginDisplay_Create(HeapID heapId, u32 style, u32 unused);
void WifiLoginDisplay_Main(WifiLoginDisplay *disp);
void WifiLoginDisplay_Free(WifiLoginDisplay *disp);
void WifiLoginDisplay_SetPaletteFlag(WifiLoginDisplay *disp);
void WifiLoginDisplay_ResetBlend(WifiLoginDisplay *disp);

#endif // POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H
