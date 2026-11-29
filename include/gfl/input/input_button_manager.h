#ifndef POKEBW2_GFL_INPUT_INPUT_BUTTON_MANAGER_H
#define POKEBW2_GFL_INPUT_INPUT_BUTTON_MANAGER_H

#include "types.h"
#include "gfl/input/input_touch_panel.h"
#include "struct_decls.h"

// Buttons of the touch screen (button_man.c): rectangles that report touches, holds and releases to a callback

enum {
    BMN_EVENT_TOUCH,
    BMN_EVENT_RELEASE,
    BMN_EVENT_HOLD,
    // Released after the touch slid off the button
    BMN_EVENT_SLIDEOUT,
};

#define BMN_EVENT_NONE (-1)

typedef void (*ButtonManagerCallback)(u32 button, u32 event, void *work);

// Creates a manager of a button for each rectangle of a table ending with TOUCH_RECT_END
ButtonManager *GFL_BMN_Create(const TouchRect *rects, ButtonManagerCallback callback, void *work, u32 heapId);
void GFL_BMN_Delete(ButtonManager *mgr);
// Reports the events of this frame to the callback, and returns whether a button was touched this frame
BOOL GFL_BMN_Main(ButtonManager *mgr);

#endif // POKEBW2_GFL_INPUT_INPUT_BUTTON_MANAGER_H
