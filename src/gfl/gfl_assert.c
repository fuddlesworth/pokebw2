#include "types.h"
#include "gfl/gfl_gf_standard.h"

// The handlers, and the callback a failed assertion calls
static AssertFailCallback sAssertFailCallback;
static AssertFinishFunction sAssertFinish;
static AssertPrintFunction sAssertPrint;
static AssertInitFunction sAssertInit;

void GFL_DebugSetAssertHandlers(AssertInitFunction init, AssertPrintFunction print, AssertFinishFunction finish) {
    sAssertInit = init;
    sAssertPrint = print;
    sAssertFinish = finish;
}

void GFL_DebugSetAssertFailCallback(AssertFailCallback callback) {
    sAssertFailCallback = callback;
}

void GFL_DebugAssertFail(const char *file, u32 line, const char *expression) {
    if (sAssertFailCallback != NULL) {
        sAssertFailCallback();
    }
}

void GFL_DebugAssertFailEx(const char *file, u32 line, const char *format, ...) {
    if (sAssertFailCallback != NULL) {
        sAssertFailCallback();
    }
}
