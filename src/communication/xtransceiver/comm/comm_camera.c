// The ROM names this file ctvt_camera.c.
#include "communication/xtransceiver/comm/comm_camera.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/xtransceiver_camera_system.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/os.h"
#include "system/game/game_dsi.h"
#include "system/sound/sound_system.h"
#include "twl/camera.h"

// The Xtransceiver's video. Each member of the call has a window on the top screen, BG 3 of the main engine, a
// direct-color bitmap. The own camera's frames are cropped into a buffer and sent to the others, and each member's
// picture is copied into its window once it changes. Without a camera, a picture from the archive stands in. The
// windows slide into place when the layout changes, and the screen opens from the top when the video starts

#define XTRANSCEIVER_COMM_CAMERA_HEAP_SIZE 0x80000
// The bitmap of the top screen, 256 x 192 direct colors
#define XTRANSCEIVER_COMM_SCREEN_SIZE 0x18000
// A copy of the middle of a camera frame, 128 x 192 direct colors
#define XTRANSCEIVER_COMM_FRAME_COPY_SIZE 0xc000

#define XTRANSCEIVER_COMM_CAMERA_MEMBERS 4

// The places of the members' windows on the screen, which are also their pictures' slots in the screen buffer. With
// two members, the second one's window is the right half
enum {
    XTRANSCEIVER_COMM_WINDOW_TOP_LEFT,
    XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT,
    XTRANSCEIVER_COMM_WINDOW_BOTTOM_LEFT,
    XTRANSCEIVER_COMM_WINDOW_BOTTOM_RIGHT,
};

// The opening of the screen grows by this many lines each frame, up to the screen's height
#define XTRANSCEIVER_COMM_OPEN_SPEED 8
#define XTRANSCEIVER_COMM_OPEN_END 192

typedef struct {
    u16 x;
    u16 y;
    u16 width;
    u16 height;
} XtransceiverCommRect;

typedef struct {
    BOOL moving;
    BOOL slide;
    BOOL playSE;
    XtransceiverCommRect cur;
    XtransceiverCommRect target;
} XtransceiverCommCameraWindow;

struct XtransceiverCommCamera {
    HeapID heapId;
    u8 *screen;
    // The pictures for a member without a camera, for the normal and the zoomed screen
    void *noCameraPicture;
    void *noCameraPictureZoomed;
    // The windows to draw again
    u8 dirtyMask;
    BOOL redrawAll;
    BOOL startOpening;
    BOOL updateDisplay;
    BOOL zoomed;
    BOOL recording;
    BOOL recordingEnded;
    u8 redrawFrames;
    u8 openLines;
    BOOL opening;
    XtransceiverCommCameraWindow windows[XTRANSCEIVER_COMM_CAMERA_MEMBERS];
    CameraSystem *camera;
    void *frameBuffers[2];
    u16 *frameCopy;
};

static void XtransceiverCommCamera_OnFrame(void *frame, void *data);
static void XtransceiverCommCamera_SetWindowRect(XtransceiverCommCameraWindow *window, u16 x, u16 y, u16 width,
                                                 u16 height);
static void XtransceiverCommCamera_SetWindowTarget(XtransceiverCommCameraWindow *window, u16 x, u16 y, u16 width,
                                                   u16 height);
static BOOL XtransceiverCommCamera_MoveWindow(XtransceiverCommCamera *work, XtransceiverCommCameraWindow *window);
static BOOL XtransceiverCommCamera_MoveCoord(XtransceiverCommCamera *work, u16 *cur, u16 *target);

const u16 sCameraRotations[4] = { 0, 0x80, 0x40, 0xc0 };

static const u32 sPictureWidths[] = {
    [CTDM_SINGLE] = 256,
    [CTDM_DOUBLE] = 128,
    [CTDM_QUAD] = 128,
};

static const u32 sPictureHeights[] = {
    [CTDM_SINGLE] = 192,
    [CTDM_DOUBLE] = 192,
    [CTDM_QUAD] = 96,
};

static const u32 sPictureSizes[] = {
    [CTDM_SINGLE] = 256 * 192 * 2,
    [CTDM_DOUBLE] = 128 * 192 * 2,
    [CTDM_QUAD] = 128 * 96 * 2,
};

XtransceiverCommCamera *XtransceiverCommCamera_Create(CommXtransceiverWork *sys, HeapID heapId) {
    u8 i;
    XtransceiverCommCamera *work = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommCamera), TRUE, "ctvt_camera.c", 103);
    ArcTool *arc = CommXtransceiver_GetArc(sys);

    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        work->heapId = HEAPID_XTRANSCEIVER_COMM_CAMERA;
        GFL_HeapCreateChild(HEAPID_USER, HEAPID_XTRANSCEIVER_COMM_CAMERA, XTRANSCEIVER_COMM_CAMERA_HEAP_SIZE);
        work->camera = CameraSystem_Create(work->heapId);
        CameraSystem_SetSize(work->camera, CAMERA_SIZE_DS_LCD);
        CameraSystem_SwitchCamera(work->camera, CAMERA_SELECT_IN);
        CameraSystem_AllocBuffers(work->camera, 2, HEAPID_TAIL(work->heapId));
        CameraSystem_SetFrameCallback(work->camera, XtransceiverCommCamera_OnFrame, sys);
        CameraSystem_Start(work->camera);
        work->frameBuffers[0] =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), XTRANSCEIVER_COMM_FRAME_COPY_SIZE, TRUE, "ctvt_camera.c", 118);
        work->frameBuffers[1] =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), XTRANSCEIVER_COMM_FRAME_COPY_SIZE, TRUE, "ctvt_camera.c", 119);
        work->frameCopy =
            GFL_HeapAllocate(HEAPID_TAIL(work->heapId), XTRANSCEIVER_COMM_FRAME_COPY_SIZE, TRUE, "ctvt_camera.c", 120);
        work->noCameraPicture = GFL_ArcToolReadHeapNewLZ(arc, 28, FALSE, work->heapId);
        work->noCameraPictureZoomed = GFL_ArcToolReadHeapNewLZ(arc, 29, FALSE, work->heapId);
    } else {
        work->noCameraPicture = GFL_ArcToolReadHeapNewLZ(arc, 28, FALSE, heapId);
        work->noCameraPictureZoomed = GFL_ArcToolReadHeapNewLZ(arc, 29, FALSE, heapId);
    }

    work->dirtyMask = 0;
    work->redrawFrames = 0;
    work->redrawAll = TRUE;
    work->openLines = XTRANSCEIVER_COMM_OPEN_END;
    work->startOpening = FALSE;
    work->updateDisplay = FALSE;
    work->zoomed = FALSE;
    work->opening = FALSE;
    work->recording = FALSE;
    work->recordingEnded = FALSE;
    work->screen = GFL_HeapAllocate(HEAPID_TAIL(heapId), XTRANSCEIVER_COMM_SCREEN_SIZE, TRUE, "ctvt_camera.c", 140);
    for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
        XtransceiverCommCamera_SetWindowRect(&work->windows[i], 0, 0, 0, 0);
        XtransceiverCommCamera_SetWindowTarget(&work->windows[i], 0, 0, 0, 0);
        work->windows[i].moving = FALSE;
        work->windows[i].slide = TRUE;
        work->windows[i].playSE = TRUE;
    }
    return work;
}

void XtransceiverCommCamera_Delete(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    MtxFx22 mtx;

    mtx._00 = FX_Inv(FX32_ONE);
    mtx._11 = FX_Inv(FX32_ONE);
    mtx._01 = 0;
    mtx._10 = 0;
    G2_SetBG3Affine(&mtx, 0, 0, 0, 0);
    GFL_HeapFree(work->screen);
    GFL_HeapFree(work->noCameraPictureZoomed);
    GFL_HeapFree(work->noCameraPicture);
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        GFL_HeapFree(work->frameCopy);
        GFL_HeapFree(work->frameBuffers[0]);
        GFL_HeapFree(work->frameBuffers[1]);
        CameraSystem_Delete(work->camera);
        GFL_HeapDelete(HEAPID_XTRANSCEIVER_COMM_CAMERA);
    }
    GFL_HeapFree(work);
}

void XtransceiverCommCamera_Update(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    u8 i;

    if (work->redrawAll == FALSE) {
        for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
            if (XtransceiverCommCamera_MoveWindow(work, &work->windows[i]) == TRUE) {
                work->dirtyMask |= 1 << i;
                break;
            }
        }
    }
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        CameraSystem_UpdateSound(work->camera);
    }
    if (work->openLines < XTRANSCEIVER_COMM_OPEN_END && work->opening == FALSE) {
        work->openLines += XTRANSCEIVER_COMM_OPEN_SPEED;
        G2_SetWnd0Position(0, 0, 255, work->openLines);
        G2_SetWnd1Position(128, 0, 256, work->openLines);
    }
}

void XtransceiverCommCamera_Draw(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    MtxFx22 mtx;
    int displayMode = CommXtransceiver_GetDisplayMode(sys);
    BOOL zoomed = CommXtransceiver_IsZoomed(sys);
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 i;
    u8 count;
    int pos;
    int width;
    u32 size;
    int row;
    u32 src;
    u16 height;

    CommXtransceiver_GetMode(sys);
    if (CommXtransceiver_GetMemberCount(sys) < 2) {
        return;
    }

    if (displayMode == CTDM_SINGLE) {
        if (work->dirtyMask != 0) {
            DC_FlushRange(work->screen, XTRANSCEIVER_COMM_SCREEN_SIZE);
            GX_LoadBG3Scr(work->screen, 0, XTRANSCEIVER_COMM_SCREEN_SIZE);
            work->dirtyMask = 0;
        }
    } else {
        if (work->redrawAll == TRUE) {
            count = 0;
            for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
                if (work->dirtyMask & (1 << i)) {
                    count++;
                }
            }
            if (count != CommXtransceiver_GetMemberCount(sys)) {
                return;
            }
            if (work->redrawFrames < 2) {
                work->dirtyMask = 0;
                work->redrawFrames++;
                for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
                    if (XtransceiverCommComm_IsMemberInfoReceived(sys, comm, i) == TRUE &&
                        XtransceiverCommComm_HasMemberCamera(sys, comm, i) == FALSE) {
                        work->dirtyMask |= 1 << i;
                    }
                }
                return;
            }
            if (work->openLines < XTRANSCEIVER_COMM_OPEN_END) {
                return;
            }
            if (work->startOpening == TRUE) {
                work->openLines = 0;
                work->opening = TRUE;
                work->startOpening = FALSE;
                G2_SetWnd0Position(0, 0, 255, 0);
                G2_SetWnd1Position(128, 0, 256, 0);
            }
            if (work->updateDisplay == TRUE) {
                work->updateDisplay = FALSE;
                CommXtransceiver_ClearAndTransferNameWindows(sys);
            }
            MIi_CpuClear32(0, G2_GetBG3ScrPtr(), XTRANSCEIVER_COMM_SCREEN_SIZE);
            work->redrawAll = FALSE;
            if (work->zoomed != CommXtransceiver_IsZoomed(sys)) {
                work->zoomed = CommXtransceiver_IsZoomed(sys);
                if (work->zoomed == TRUE) {
                    mtx._00 = FX_Inv(FX32_ONE * 2);
                    mtx._11 = FX_Inv(FX32_ONE * 2);
                } else {
                    mtx._00 = FX_Inv(FX32_ONE);
                    mtx._11 = FX_Inv(FX32_ONE);
                }
                mtx._01 = 0;
                mtx._10 = 0;
                G2_SetBG3Affine(&mtx, 0, 0, 0, 0);
                for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
                    if (work->zoomed == TRUE) {
                        work->windows[i].target.x /= 2;
                        work->windows[i].target.y /= 2;
                        work->windows[i].target.width /= 2;
                        work->windows[i].target.height /= 2;
                        work->windows[i].cur.x /= 2;
                        work->windows[i].cur.y /= 2;
                        work->windows[i].cur.width /= 2;
                        work->windows[i].cur.height /= 2;
                    } else {
                        work->windows[i].target.x *= 2;
                        work->windows[i].target.y *= 2;
                        work->windows[i].target.width *= 2;
                        work->windows[i].target.height *= 2;
                        work->windows[i].cur.x *= 2;
                        work->windows[i].cur.y *= 2;
                        work->windows[i].cur.width *= 2;
                        work->windows[i].cur.height *= 2;
                    }
                }
            }
            work->opening = FALSE;
        }

        for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
            if (!(work->dirtyMask & (1 << i))) {
                continue;
            }
            if (XtransceiverCommComm_IsMemberInfoReceived(sys, comm, i) == TRUE) {
                pos = i;
                if (displayMode == CTDM_DOUBLE && i != 0) {
                    pos = XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT;
                }
                if (zoomed == FALSE) {
                    width = 128;
                    height = displayMode == CTDM_DOUBLE ? 192 : 96;
                } else {
                    width = 64;
                    height = displayMode == CTDM_DOUBLE ? 96 : 48;
                }
                if (XtransceiverCommComm_HasMemberCamera(sys, comm, i) == TRUE && !canPlayerExchangePhotos()) {
                    size = width * height * 2;
                    src = (u32)work->screen + pos * size;
                    DC_FlushRange((void *)src, size);
                } else if (zoomed == FALSE) {
                    if (displayMode == CTDM_DOUBLE) {
                        src = (u32)work->noCameraPicture;
                        DC_FlushRange((void *)src, 0xc000);
                    } else {
                        src = (u32)work->noCameraPicture + 0x3000;
                        DC_FlushRange((void *)src, 0x6000);
                    }
                } else {
                    if (displayMode == CTDM_DOUBLE) {
                        src = (u32)work->noCameraPictureZoomed;
                        DC_FlushRange((void *)src, 0x3000);
                    } else {
                        src = (u32)work->noCameraPictureZoomed + 0xc00;
                        DC_FlushRange((void *)src, 0x1800);
                    }
                }
                for (row = 0; row < work->windows[i].cur.height; row++) {
                    int y = height - work->windows[i].cur.height + row;

                    GX_LoadBG3Scr((void *)(src + y * width * 2 + (width - work->windows[i].cur.width) * 2),
                                  work->windows[i].cur.x * 2 + (work->windows[i].cur.y + row) * 512,
                                  work->windows[i].cur.width * 2);
                }
            }
            work->dirtyMask -= 1 << i;
        }
    }
}

void XtransceiverCommCamera_StopCamera(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        CameraSystem_Stop(work->camera);
    }
}

BOOL XtransceiverCommCamera_IsSoundDone(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        return CameraSystem_IsSoundDone(work->camera);
    }
    return TRUE;
}

static void XtransceiverCommCamera_OnFrame(void *frame, void *data) {
    CommXtransceiverWork *sys = data;
    XtransceiverCommCamera *work = CommXtransceiver_GetCamera(sys);
    int displayMode = CommXtransceiver_GetDisplayMode(sys);
    BOOL zoomed = CommXtransceiver_IsZoomed(sys);
    int left;
    u8 self = CommXtransceiver_GetSelfIndex(sys);
    int y;
    u8 pos;
    u16 top;
    int width;
    u16 height;

    if (CommXtransceiver_IsEnding(sys) == TRUE || CommXtransceiver_GetMemberCount(sys) < 2) {
        return;
    }
    if (work->dirtyMask & (1 << self)) {
        return;
    }

    if (CommXtransceiver_GetViewSwapped(sys) == FALSE) {
        for (y = 0; y < 192; y++) {
            MIi_CpuCopy32((u16 *)frame + y * 256 + 64, work->frameCopy + y * 128, 256);
        }
    }
    if (displayMode == CTDM_SINGLE) {
        GFL_ASSERT_MESSAGE(FALSE, "mode CTDM_SINGLE is no support!\n");
        return;
    }
    pos = self;
    if (displayMode == CTDM_DOUBLE && self > 1) {
        pos = XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT;
    }
    if (zoomed == FALSE) {
        left = 0;
        top = displayMode == CTDM_DOUBLE ? 0 : 48;
        width = 128;
        height = displayMode == CTDM_DOUBLE ? 192 : 96;
    } else {
        left = 32;
        top = displayMode == CTDM_DOUBLE ? 48 : 80;
        width = 64;
        height = displayMode == CTDM_DOUBLE ? 96 : 48;
    }

    if (CommXtransceiver_IsPictureLocked(sys) == FALSE) {
        CommXtransceiver_SetPictureLocked(sys, TRUE);
        for (y = 0; y < height; y++) {
            MIi_CpuCopy32((void *)((u32)work->frameCopy + (top + y) * 256 + left * 2),
                          (void *)((u32)work->screen + pos * (width * height * 2) + width * y * 2), width * 2);
        }
        CommXtransceiver_SetPictureLocked(sys, FALSE);
        work->dirtyMask |= 1 << self;
    }
}

void XtransceiverCommCamera_SetDirty(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    work->dirtyMask |= 1 << member;
}

void XtransceiverCommCamera_ClearDirty(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    if (work->redrawAll == FALSE) {
        u32 bit = 1 << member;

        if (work->dirtyMask & bit) {
            work->dirtyMask -= bit;
        }
    }
}

void XtransceiverCommCamera_Redraw(CommXtransceiverWork *sys, XtransceiverCommCamera *work, BOOL startOpening,
                                   BOOL updateDisplay) {
    XtransceiverCommComm *comm = CommXtransceiver_GetComm(sys);
    u8 i;

    work->redrawAll = TRUE;
    if (work->startOpening == FALSE) {
        work->startOpening = startOpening;
    }
    if (work->updateDisplay == FALSE) {
        work->updateDisplay = updateDisplay;
    }
    work->dirtyMask = 0;
    work->redrawFrames = 0;
    if (CommXtransceiver_IsCameraEnabled() == FALSE) {
        work->dirtyMask |= 1 << CommXtransceiver_GetSelfIndex(sys);
    }
    for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
        if (XtransceiverCommComm_IsMemberActive(sys, comm, i) == TRUE) {
            XtransceiverCommCamera_SetWindow(sys, work, i);
        }
    }
}

BOOL XtransceiverCommCamera_IsRedrawing(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    return work->redrawAll;
}

u16 XtransceiverCommCamera_GetWidth(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    int displayMode = CommXtransceiver_GetDisplayMode(sys);

    if (CommXtransceiver_IsZoomed(sys) == FALSE) {
        return sPictureWidths[displayMode];
    }
    return sPictureWidths[displayMode] / 2;
}

u16 XtransceiverCommCamera_GetHeight(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    int displayMode = CommXtransceiver_GetDisplayMode(sys);

    if (CommXtransceiver_IsZoomed(sys) == FALSE) {
        return sPictureHeights[displayMode];
    }
    return sPictureHeights[displayMode] / 2;
}

void *XtransceiverCommCamera_GetOwnPicture(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    return XtransceiverCommCamera_GetPicture(sys, work, CommXtransceiver_GetSelfIndex(sys));
}

void *XtransceiverCommCamera_GetPicture(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    u32 size = XtransceiverCommCamera_GetPictureSize(sys, work);

    if (CommXtransceiver_GetDisplayMode(sys) == CTDM_DOUBLE && member != 0) {
        return work->screen + size;
    }
    return work->screen + size * member;
}

u32 XtransceiverCommCamera_GetPictureSize(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    int displayMode = CommXtransceiver_GetDisplayMode(sys);

    if (CommXtransceiver_IsZoomed(sys) == FALSE) {
        return sPictureSizes[displayMode];
    }
    return sPictureSizes[displayMode] / 4;
}

static void XtransceiverCommCamera_SetWindowRect(XtransceiverCommCameraWindow *window, u16 x, u16 y, u16 width,
                                                 u16 height) {
    window->moving = TRUE;
    window->cur.x = x;
    window->cur.y = y;
    window->cur.width = width;
    window->cur.height = height;
}

static void XtransceiverCommCamera_SetWindowTarget(XtransceiverCommCameraWindow *window, u16 x, u16 y, u16 width,
                                                   u16 height) {
    window->moving = TRUE;
    window->target.x = x;
    window->target.y = y;
    window->target.width = width;
    window->target.height = height;
}

static BOOL XtransceiverCommCamera_MoveWindow(XtransceiverCommCamera *work, XtransceiverCommCameraWindow *window) {
    u32 moved;

    if (window->moving == TRUE) {
        moved = 0;
        moved |= XtransceiverCommCamera_MoveCoord(work, &window->cur.x, &window->target.x);
        moved |= XtransceiverCommCamera_MoveCoord(work, &window->cur.y, &window->target.y);
        moved |= XtransceiverCommCamera_MoveCoord(work, &window->cur.width, &window->target.width);
        moved |= XtransceiverCommCamera_MoveCoord(work, &window->cur.height, &window->target.height);
        if (!moved) {
            window->moving = FALSE;
        }
        if (window->playSE == TRUE) {
            window->playSE = FALSE;
            GFL_SoundSEPlay(SEQ_SE_SYS_47);
        }
        window->slide = FALSE;
        return TRUE;
    }
    return FALSE;
}

static BOOL XtransceiverCommCamera_MoveCoord(XtransceiverCommCamera *work, u16 *cur, u16 *target) {
    u8 speed = work->zoomed == TRUE ? 4 : 8;

    if (*cur < *target) {
        if (*cur + speed < *target) {
            *cur += speed;
        } else {
            *cur = *target;
        }
        return TRUE;
    }
    if (*cur > *target) {
        if (*cur - speed > *target) {
            *cur -= speed;
        } else {
            *cur = *target;
        }
        return TRUE;
    }
    return FALSE;
}

void XtransceiverCommCamera_SetWindow(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    int displayMode = CommXtransceiver_GetDisplayMode(sys);
    int pos = member;

    if (displayMode == CTDM_DOUBLE && member != 0) {
        pos = XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT;
    }
    if (work->zoomed == FALSE) {
        work->windows[member].target.x =
            (pos == XTRANSCEIVER_COMM_WINDOW_TOP_LEFT || pos == XTRANSCEIVER_COMM_WINDOW_BOTTOM_LEFT) ? 0 : 128;
        work->windows[member].target.y =
            (pos == XTRANSCEIVER_COMM_WINDOW_TOP_LEFT || pos == XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT) ? 0 : 96;
        work->windows[member].target.width = 128;
        work->windows[member].target.height = displayMode == CTDM_DOUBLE ? 192 : 96;
    } else {
        work->windows[member].target.x =
            (pos == XTRANSCEIVER_COMM_WINDOW_TOP_LEFT || pos == XTRANSCEIVER_COMM_WINDOW_BOTTOM_LEFT) ? 0 : 64;
        work->windows[member].target.y =
            (pos == XTRANSCEIVER_COMM_WINDOW_TOP_LEFT || pos == XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT) ? 0 : 48;
        work->windows[member].target.width = 64;
        work->windows[member].target.height = displayMode == CTDM_DOUBLE ? 96 : 48;
    }

    if (work->windows[member].slide == FALSE) {
        work->windows[member].cur.x = work->windows[member].target.x;
        work->windows[member].cur.y = work->windows[member].target.y;
        work->windows[member].cur.width = work->windows[member].target.width;
        work->windows[member].cur.height = work->windows[member].target.height;
    } else {
        // The window grows from the screen's corner or edge nearest to it
        work->windows[member].playSE = TRUE;
        switch (pos) {
        case XTRANSCEIVER_COMM_WINDOW_TOP_LEFT:
            if (work->zoomed == FALSE) {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 0, 0, 128, 0);
            } else {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 0, 0, 64, 0);
            }
            break;
        case XTRANSCEIVER_COMM_WINDOW_TOP_RIGHT:
            if (work->zoomed == FALSE) {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 128, 0, 0,
                                                     displayMode == CTDM_DOUBLE ? 192 : 96);
            } else {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 64, 0, 0,
                                                     displayMode == CTDM_DOUBLE ? 96 : 48);
            }
            break;
        case XTRANSCEIVER_COMM_WINDOW_BOTTOM_LEFT:
            if (work->zoomed == FALSE) {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 0, 96, 128, 0);
            } else {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 0, 48, 64, 0);
            }
            break;
        case XTRANSCEIVER_COMM_WINDOW_BOTTOM_RIGHT:
            if (work->zoomed == FALSE) {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 128, 96, 0, 96);
            } else {
                XtransceiverCommCamera_SetWindowRect(&work->windows[member], 64, 48, 0, 48);
            }
            break;
        }
    }
    work->windows[member].moving = TRUE;
}

void XtransceiverCommCamera_MarkWindow(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    work->windows[member].slide = TRUE;
    work->windows[member].playSE = TRUE;
}

BOOL XtransceiverCommCamera_IsWindowMoving(CommXtransceiverWork *sys, XtransceiverCommCamera *work, u8 member) {
    return work->windows[member].moving;
}

void XtransceiverCommCamera_SetEffect(CommXtransceiverWork *sys, XtransceiverCommCamera *work, CAMERAEffect effect) {
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        CAMERA_I2CEffectEx(CAMERA_SELECT_BOTH, CAMERA_CONTEXT_BOTH, effect);
    }
}

void XtransceiverCommCamera_StartRecording(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        CameraSystem_PlayVideoStartSound(work->camera);
        work->recording = TRUE;
    }
}

void XtransceiverCommCamera_EndRecording(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    if (CommXtransceiver_IsCameraEnabled() == TRUE && work->recording == TRUE && work->recordingEnded == FALSE) {
        CameraSystem_PlayVideoEndSound(work->camera);
        work->recordingEnded = TRUE;
    }
}

CameraSystem *XtransceiverCommCamera_GetCameraSystem(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    return work->camera;
}

void XtransceiverCommCamera_Restart(CommXtransceiverWork *sys, XtransceiverCommCamera *work) {
    u8 i;

    if (CommXtransceiver_IsCameraEnabled() == TRUE) {
        CameraSystem_SetFrameCallback(work->camera, XtransceiverCommCamera_OnFrame, sys);
        CameraSystem_Start(work->camera);
    }
    work->redrawFrames = 0;
    work->openLines = XTRANSCEIVER_COMM_OPEN_END;
    work->dirtyMask = 0;
    work->redrawAll = FALSE;
    work->startOpening = TRUE;
    work->updateDisplay = TRUE;
    work->zoomed = FALSE;
    work->opening = FALSE;
    for (i = 0; i < XTRANSCEIVER_COMM_CAMERA_MEMBERS; i++) {
        XtransceiverCommCamera_SetWindowRect(&work->windows[i], 0, 0, 0, 0);
        XtransceiverCommCamera_SetWindowTarget(&work->windows[i], 0, 0, 0, 0);
        work->windows[i].moving = FALSE;
        work->windows[i].slide = TRUE;
        work->windows[i].playSE = TRUE;
    }
}
