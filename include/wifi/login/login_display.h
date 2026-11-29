#ifndef POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H
#define POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H

#include "types.h"
#include "gfl/heap/heap.h"
#include "struct_decls.h"

// The Wi-Fi login's display (wifilogin_disp.c, overlay 190): its BGs, with a palette cycle and a scrolling top screen
// in the style of the Dream World account screens, or a waving one in the style of Game Sync

// The graphics the display is made of
enum {
    WIFILOGIN_DISP_STYLE_PDWACC = 0,
    WIFILOGIN_DISP_STYLE_GSYNC = 1,
};

typedef struct WifiLoginDisp WifiLoginDisp;

WifiLoginDisp *WifiLoginDisp_Create(HeapID heapId, u32 style, u32 unused);
void WifiLoginDisp_Main(WifiLoginDisp *disp);
void WifiLoginDisp_Free(WifiLoginDisp *disp);
void WifiLoginDisp_SetPaletteFlag(WifiLoginDisp *disp);
void WifiLoginDisp_ResetBlend(WifiLoginDisp *disp);

#endif // POKEBW2_WIFI_LOGIN_LOGIN_DISPLAY_H
