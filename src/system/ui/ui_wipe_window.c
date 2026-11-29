#include "types.h"
#include "gfl/task/task_tcb.h"
#include "nitro/gx.h"
#include "system/ui/ui_wipe_window.h"

// The windows the screen wipes draw with: each window register write, made at once or kept in the WipeWindow and made
// by a task at the next VBlank. The file's name is a guess: the ROM has no string for it

static void WipeWindow_SetVisibleTask(TCB *tcb, void *data);
static void WipeWindow_SetInsidePlaneTask(TCB *tcb, void *data);
static void WipeWindow_SetOutsidePlaneTask(TCB *tcb, void *data);
static void WipeWindow_SetPositionTask(TCB *tcb, void *data);

void WipeWindow_SetVisible(u32 visible, u32 screen) {
    if (screen == 0) {
        GX_SetVisibleWnd(visible);
    } else {
        GXS_SetVisibleWnd(visible);
    }
}

void WipeWindow_SetInsidePlane(u32 planes, BOOL effect, u32 window, u32 screen) {
    if (window == 0) {
        if (screen == 0) {
            G2_SetWnd0InsidePlane(planes, effect);
        } else {
            G2S_SetWnd0InsidePlane(planes, effect);
        }
    } else {
        if (screen == 0) {
            G2_SetWnd1InsidePlane(planes, effect);
        } else {
            G2S_SetWnd1InsidePlane(planes, effect);
        }
    }
}

void WipeWindow_SetOutsidePlane(u32 planes, BOOL effect, u32 screen) {
    if (screen == 0) {
        G2_SetWndOutsidePlane(planes, effect);
    } else {
        G2S_SetWndOutsidePlane(planes, effect);
    }
}

// Dead-stripped, as config/deadstrip.toml lists: the planes inside a window and outside the windows, read back from the
// registers. Only wipe_sub.c's dead-stripped plane swap reads them, so the original link dropped both, and the ROM
// has neither. They are reconstructed from HGSS's window module (pret's pokeheartgold, sub_020132E8 and sub_0201333C
// in asm/unk_02012DD8.s, between the counterparts of WipeWindow_SetOutsidePlane and WipeWindow_SetPosition), in the
// shape of this file's setters, and can't be checked against BW2's
GXWndPlane WipeWindow_GetInsidePlane(u32 window, u32 screen) {
    if (window == 0) {
        if (screen == 0) {
            return G2_GetWnd0InsidePlane();
        } else {
            return G2S_GetWnd0InsidePlane();
        }
    } else {
        if (screen == 0) {
            return G2_GetWnd1InsidePlane();
        } else {
            return G2S_GetWnd1InsidePlane();
        }
    }
}

GXWndPlane WipeWindow_GetOutsidePlane(u32 screen) {
    if (screen == 0) {
        return G2_GetWndOutsidePlane();
    } else {
        return G2S_GetWndOutsidePlane();
    }
}

void WipeWindow_SetPosition(int x1, int y1, int x2, int y2, u32 window, u32 screen) {
    if (window == 0) {
        if (screen == 0) {
            G2_SetWnd0Position(x1, y1, x2, y2);
        } else {
            G2S_SetWnd0Position(x1, y1, x2, y2);
        }
    } else {
        if (screen == 0) {
            G2_SetWnd1Position(x1, y1, x2, y2);
        } else {
            G2S_SetWnd1Position(x1, y1, x2, y2);
        }
    }
}

void WipeWindow_SetVisibleAtVBlank(WipeWindow *wnd, u32 visible, u32 screen) {
    WipeWindowDisplay *disp = &wnd->disp[screen];

    disp->visible = visible;
    disp->screen = screen;
    GFL_VBlankTCBAdd(WipeWindow_SetVisibleTask, disp, 1);
}

void WipeWindow_SetInsidePlaneAtVBlank(WipeWindow *wnd, u32 planes, BOOL effect, u32 window, u32 screen) {
    WipeWindowIn *in = &wnd->in[screen][window];

    in->planes = planes;
    in->effect = effect;
    in->window = window;
    in->screen = screen;
    GFL_VBlankTCBAdd(WipeWindow_SetInsidePlaneTask, in, 1);
}

void WipeWindow_SetOutsidePlaneAtVBlank(WipeWindow *wnd, u32 planes, BOOL effect, u32 screen) {
    WipeWindowOut *out = &wnd->out[screen];

    out->planes = planes;
    out->effect = effect;
    out->screen = screen;
    GFL_VBlankTCBAdd(WipeWindow_SetOutsidePlaneTask, out, 1);
}

void WipeWindow_SetPositionAtVBlank(WipeWindow *wnd, int x1, int y1, int x2, int y2, u32 window, u32 screen) {
    WipeWindowPosition *pos = &wnd->pos[screen][window];

    pos->x1 = x1;
    pos->y1 = y1;
    pos->x2 = x2;
    pos->y2 = y2;
    pos->window = window;
    pos->screen = screen;
    GFL_VBlankTCBAdd(WipeWindow_SetPositionTask, pos, 1);
}

static void WipeWindow_SetVisibleTask(TCB *tcb, void *data) {
    WipeWindowDisplay *disp = data;

    WipeWindow_SetVisible(disp->visible, disp->screen);
    GFL_TCBRemove(tcb);
}

static void WipeWindow_SetInsidePlaneTask(TCB *tcb, void *data) {
    WipeWindowIn *in = data;

    WipeWindow_SetInsidePlane(in->planes, in->effect, in->window, in->screen);
    GFL_TCBRemove(tcb);
}

static void WipeWindow_SetOutsidePlaneTask(TCB *tcb, void *data) {
    WipeWindowOut *out = data;

    WipeWindow_SetOutsidePlane(out->planes, out->effect, out->screen);
    GFL_TCBRemove(tcb);
}

static void WipeWindow_SetPositionTask(TCB *tcb, void *data) {
    WipeWindowPosition *pos = data;

    WipeWindow_SetPosition(pos->x1, pos->y1, pos->x2, pos->y2, pos->window, pos->screen);
    GFL_TCBRemove(tcb);
}
