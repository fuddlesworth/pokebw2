#ifndef POKEBW2_SYSTEM_UI_UI_WIPE_WINDOW_H
#define POKEBW2_SYSTEM_UI_UI_WIPE_WINDOW_H

#include "types.h"
#include "nitro/gx.h"
#include "struct_decls.h"

// The windows the screen wipes draw with (wipe_wnd.c, a guessed name): window register writes, made at once or at the
// next VBlank

typedef struct {
    u32 visible;
    u32 screen;
} WipeWindowDisplay;

typedef struct {
    u32 planes;
    BOOL effect;
    u32 window;
    u32 screen;
} WipeWindowIn;

typedef struct {
    u32 planes;
    BOOL effect;
    u32 screen;
} WipeWindowOut;

typedef struct {
    s16 x1;
    s16 y1;
    s16 x2;
    s16 y2;
    u32 window;
    u32 screen;
} WipeWindowPosition;

// The window writes waiting for the VBlank, per screen and window
struct WipeWindow {
    WipeWindowDisplay disp[2];
    WipeWindowIn in[2][2];
    u8 padding50[0x18];
    WipeWindowOut out[2];
    WipeWindowPosition pos[2][2];
};

// Sets which windows a screen shows
void WipeWindow_SetVisible(u32 visible, u32 screen);
// The planes inside a window and outside the windows, and a window's rectangle, at once
void WipeWindow_SetInsidePlane(u32 planes, BOOL effect, u32 window, u32 screen);
void WipeWindow_SetOutsidePlane(u32 planes, BOOL effect, u32 screen);
void WipeWindow_SetPosition(int x1, int y1, int x2, int y2, u32 window, u32 screen);
// The same at the next VBlank
void WipeWindow_SetVisibleAtVBlank(WipeWindow *wnd, u32 visible, u32 screen);
void WipeWindow_SetInsidePlaneAtVBlank(WipeWindow *wnd, u32 planes, BOOL effect, u32 window, u32 screen);
void WipeWindow_SetOutsidePlaneAtVBlank(WipeWindow *wnd, u32 planes, BOOL effect, u32 screen);
void WipeWindow_SetPositionAtVBlank(WipeWindow *wnd, int x1, int y1, int x2, int y2, u32 window, u32 screen);

// The planes inside a window and outside the windows, read back from the window registers. The original link dropped
// both from wipe_wnd.c, since only wipe_sub.c's dead-stripped plane swap called them; wipe_wnd.c has them back as
// dead-stripped reconstructions (config/deadstrip.toml), and tools/build/check_deadstrip.py fails on a call from
// anything that stays
GXWndPlane WipeWindow_GetInsidePlane(u32 window, u32 screen);
GXWndPlane WipeWindow_GetOutsidePlane(u32 screen);

#endif // POKEBW2_SYSTEM_UI_UI_WIPE_WINDOW_H
