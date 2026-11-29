#include "types.h"
#include "constants/sound.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/input/input_ui.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_print_system_common.h"
#include "system/ui/ui_print_system.h"

// The menus' handling of a message printed a character at a time. The file's name is a guess: the ROM has no string
// for it

static BOOL AppPrintSystemCommon_IsHeld(u32 flags);
static BOOL AppPrintSystemCommon_IsReleased(u32 flags);

void AppPrintSystemCommon_Init(AppPrintSystemCommon *work, u32 flags) {
    MI_CpuFill8(work, 0, sizeof(AppPrintSystemCommon));
    work->flags = flags;
}

BOOL AppPrintSystemCommon_Update(AppPrintSystemCommon *work, PrintStream *stream) {
    if (stream != NULL) {
        switch (PrintStream_GetState(stream)) {
        case PRINT_STREAM_DONE:
            return TRUE;
        case PRINT_STREAM_PAUSED:
            if (AppPrintSystemCommon_IsPressed(work->flags)) {
                GFL_SoundSEPlay(SEQ_SE_MESSAGE);
                PrintStream_Continue(stream);
            }
            break;
        case PRINT_STREAM_RUNNING:
            if ((work->flags & APP_PRINT_SYSTEM_COMMON_NO_SKIP) == 0) {
                // Only a press after everything was released speeds the message up
                if (work->released == FALSE) {
                    if (AppPrintSystemCommon_IsReleased(work->flags)) {
                        work->released = TRUE;
                    }
                } else if (AppPrintSystemCommon_IsHeld(work->flags)) {
                    PrintStream_SkipWait(stream, 0);
                }
            }
            break;
        }
        return FALSE;
    }
    return TRUE;
}

BOOL AppPrintSystemCommon_IsPressed(u32 flags) {
    BOOL pressed = FALSE;

    if (flags == 0) {
        pressed = TRUE;
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_KEYS) {
        if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            GCTX_HIDSetUsingTouch(FALSE);
            pressed = TRUE;
        }
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_TOUCH) {
        if (GFL_HIDIsTouchPressed()) {
            pressed = TRUE;
            GCTX_HIDSetUsingTouch(TRUE);
        }
    }
    return pressed;
}

static BOOL AppPrintSystemCommon_IsHeld(u32 flags) {
    BOOL held = FALSE;

    if (flags == 0) {
        held = TRUE;
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_KEYS) {
        if (GCTX_HIDGetHeldKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) {
            held = TRUE;
        }
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_TOUCH) {
        if (GFL_HIDIsTouchHeld()) {
            held = TRUE;
        }
    }
    return held;
}

static BOOL AppPrintSystemCommon_IsReleased(u32 flags) {
    BOOL released = FALSE;

    if (flags == 0) {
        released = TRUE;
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_KEYS) {
        if (GCTX_HIDGetHeldKeys() == 0) {
            released = TRUE;
        }
    }
    if (flags & APP_PRINT_SYSTEM_COMMON_TOUCH) {
        if (GFL_HIDIsTouchHeld() == FALSE) {
            released = TRUE;
        }
    }
    return released;
}
