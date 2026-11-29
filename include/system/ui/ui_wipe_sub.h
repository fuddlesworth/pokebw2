#ifndef POKEBW2_SYSTEM_UI_UI_WIPE_SUB_H
#define POKEBW2_SYSTEM_UI_UI_WIPE_SUB_H

#include "types.h"
#include "system/ui/ui_wipe.h"

// The wipe patterns (wipe_sub.c): each runs a frame of a screen's wipe and returns TRUE when it is done. The even ones
// cover the screen and the odd ones uncover it

// The steps of a pattern, in its WipeScreen's seq: setting up, running, freeing its work (where GFL_WipeForceEnd sends
// it) and done
enum {
    WIPE_SEQUENCE_INIT,
    WIPE_SEQUENCE_MAIN,
    WIPE_SEQUENCE_EXIT,
    WIPE_SEQUENCE_DONE,
};

// Master brightness fades
BOOL WipeFunction_BrightnessOut(WipeScreen *screen);
BOOL WipeFunction_BrightnessIn(WipeScreen *screen);
// Scanline wipes
BOOL WipeFunction_LinesDownOut(WipeScreen *screen);
BOOL WipeFunction_LinesDownIn(WipeScreen *screen);
BOOL WipeFunction_LinesUpOut(WipeScreen *screen);
BOOL WipeFunction_LinesUpIn(WipeScreen *screen);
// Window rectangles
BOOL WipeFunction_ShrinkLeftOut(WipeScreen *screen);
BOOL WipeFunction_GrowRightIn(WipeScreen *screen);
// H-blank circles
BOOL WipeFunction_CircleOut(WipeScreen *screen);
BOOL WipeFunction_CircleIn(WipeScreen *screen);
// Window rectangles
BOOL WipeFunction_GrowRightOut(WipeScreen *screen);
BOOL WipeFunction_ShrinkLeftIn(WipeScreen *screen);

#endif // POKEBW2_SYSTEM_UI_UI_WIPE_SUB_H
