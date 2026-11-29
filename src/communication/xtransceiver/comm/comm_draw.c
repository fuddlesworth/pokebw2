// The ROM names this file ctvt_draw.c.
#include "communication/xtransceiver/comm/comm_draw.h"
#include "types.h"
#include "communication/xtransceiver/comm/comm.h"
#include "communication/xtransceiver/comm/comm_camera.h"
#include "communication/xtransceiver/comm/comm_system.h"
#include "communication/xtransceiver/comm/comm_talk.h"
#include "communication/xtransceiver/xtransceiver_draw_system.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/archive/archive_arc_util.h"
#include "gfl/gfl_graphics.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "gfl/input/input_touch_panel.h"
#include "gfl/net/net_gfl_net.h"
#include "gfl/net/net_handle.h"
#include "gfl/text/text_message_data.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_app_menu_common.h"
#include "system/ui/ui_bmp_window_frame.h"
#include "system/ui/ui_print_system.h"
#include "system/ui/ui_wipe.h"

// The Xtransceiver's drawing mode: the members draw on the top screen over the video, with pens of eight shapes and
// a color picked from a palette or from the screen. The strokes are sent to the others through ctvt_comm.c

// The color a pen starts with: black in Black 2, white in White 2
#ifdef BLACK2
#define XTRANSCEIVER_COMM_DRAW_DEFAULT_COLOR 0x8000
#else
#define XTRANSCEIVER_COMM_DRAW_DEFAULT_COLOR 0xffff
#endif

#define XTRANSCEIVER_COMM_DRAW_TOOL_BUTTONS 4
#define XTRANSCEIVER_COMM_DRAW_BUTTONS 6
#define XTRANSCEIVER_COMM_DRAW_MENU_ITEMS 5
#define XTRANSCEIVER_COMM_DRAW_TOUCH_MAX 7

// How far the buttons of the bottom screen slide in, in pixels
#define XTRANSCEIVER_COMM_DRAW_SLIDE 24

// The direct color of the top screen's bitmap that is drawn, past the transparent ones
#define XTRANSCEIVER_COMM_DRAW_OPAQUE 0x8000

enum {
    DRAW_STATE_FADE_IN,
    DRAW_STATE_WAIT_FADE_IN,
    DRAW_STATE_FADE_OUT,
    DRAW_STATE_WAIT_FADE_OUT,
    DRAW_STATE_MENU,
    DRAW_STATE_DRAW,
    DRAW_STATE_DISCONNECTED,
    DRAW_STATE_WAIT_DISCONNECTED,
    DRAW_STATE_SEND_PARENT_EXIT,
    DRAW_STATE_PARENT_LEFT,
    DRAW_STATE_WAIT_PARENT_LEFT,
    DRAW_STATE_SYNC_EXIT,
    DRAW_STATE_WAIT_SYNC_EXIT,
    DRAW_STATE_ALONE,
    DRAW_STATE_WAIT_ALONE,
};

// The tools of the drawing mode
enum {
    DRAW_TOOL_PEN,
    DRAW_TOOL_PICK,
    DRAW_TOOL_ERASER,
    DRAW_TOOL_STAMP,
};

// The buttons of the bottom screen: one for each tool, at its DRAW_TOOL_* index, then these two. The menu button
// does what X does
enum {
    DRAW_BUTTON_SWAP_VIEW = XTRANSCEIVER_COMM_DRAW_TOOL_BUTTONS,
    DRAW_BUTTON_MENU,
};

// The steps of XtransceiverCommDraw_UpdateCancel's sync with the others
enum {
    CANCEL_SYNC_NONE,
    CANCEL_SYNC_SEND,
    CANCEL_SYNC_WAIT,
};

// The last point of a stroke before its first one
#define DRAW_NO_POINT 0xffff

struct XtransceiverCommDraw {
    int state;
    u8 slideTarget;
    u8 slide;
    BOOL inputHandled;
    BOOL stroking;
    BOOL penMenuOpen;
    BOOL stampMenuOpen;
    BOOL drawEnabled;
    BOOL exit;
    BOOL waitSound;
    BOOL stampChosen;
    int tool;
    u32 lastX;
    u32 lastY;
    u16 color;
    u8 pen;
    u8 stamp;
    BOOL menuWindowPending;
    BOOL menuExpanded;
    BOOL titleWindowPending;
    BOOL messageWindowPending;
    BmpWindow *menuWindow;
    BmpWindow *titleWindow;
    BmpWindow *messageWindow;
    u16 waitFrames;
    CellActor *buttons[XTRANSCEIVER_COMM_DRAW_BUTTONS];
    CellActor *menuItems[XTRANSCEIVER_COMM_DRAW_MENU_ITEMS];
    CellActor *penMenu;
    CellActor *stampMenu;
    CellActor *menuCursor;
    CellActor *selectFrame;
    u16 cursorColor;
    u16 cursorPhase;
    int syncState;
};

static void XtransceiverCommDraw_UpdateMenu(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_UpdateDraw(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_UpdateStroke(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_UpdateSlide(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_RefreshButtons(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_PrintMenu(CommXtransceiverWork *sys, XtransceiverCommDraw *draw, BOOL expanded);
static BOOL XtransceiverCommDraw_CheckDisconnect(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommDraw *draw, u32 messageId);
static void XtransceiverCommDraw_CloseMenus(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);
static void XtransceiverCommDraw_UpdateCancel(CommXtransceiverWork *sys, XtransceiverCommDraw *draw);

static const u16 sUnusedColors[] = { 0x1c13, 0x1313, 0x1c1c, 0x4e73, 0x739c };

XtransceiverCommDraw *XtransceiverCommDraw_Create(CommXtransceiverWork *sys, HeapID heapId) {
    XtransceiverCommDraw *draw = GFL_HeapAllocate(heapId, sizeof(XtransceiverCommDraw), TRUE, "ctvt_draw.c", 219);

    draw->pen = DRAW_PEN_DOT;
    draw->stamp = DRAW_PEN_HEART;
    draw->tool = DRAW_TOOL_PEN;
    draw->stampChosen = FALSE;
    draw->color = XTRANSCEIVER_COMM_DRAW_DEFAULT_COLOR;
    return draw;
}

void XtransceiverCommDraw_Delete(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    GFL_HeapFree(draw);
}

// The resources of the actors are the system's: characters, palette and cells
static inline CellActor *XtransceiverCommDraw_CreateActor(CommXtransceiverWork *sys, int chars, int palette, int cells,
                                                          const CellActorSetup *setup, u16 surface, HeapID heapId) {
    return CellActor_Create(CommXtransceiver_GetCellActorUnit(sys), CommXtransceiver_GetObjResource(sys, chars),
                            CommXtransceiver_GetObjResource(sys, palette), CommXtransceiver_GetObjResource(sys, cells),
                            setup, surface, heapId);
}

void XtransceiverCommDraw_Enter(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    ArcTool *arc = CommXtransceiver_GetArc(sys);
    CellActorSetup setup;
    Font *font;
    MessageData *messageData;
    PrintQueue *queue;
    StringBuf *str;
    u8 i;

    loadBGScreenToVramByFileNoReserveNegAlign(arc, 16, 7, 0, 0, FALSE, heapId);
    GFL_BGSystemLoadScript(7);
    GFL_BGSystemSetBGEnabled(5, FALSE);
    GX_SetDispSelect(0);
    arc = GFL_ArcSystemCreateFileHandle(getUINarcIdx(), heapId);
    GFL_BGSystemClearScript(0);
    GFL_G2DIOLoadNSCRSync(arc, AppMenuCommon_GetBarScreenFile(), 0, 0x60, 0, 0x600, FALSE, heapId);
    GFL_BGSystemSetScriptPaletteNumber(0, 0, 21, 32, 3, 0);
    GFL_BGSystemLoadScript(0);
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, 0);
    GFL_ArcToolFree(arc);

    setup.x = 16;
    setup.y = 204;
    setup.sequence = 1;
    setup.priority = 8;
    setup.bgPriority = 0;
    draw->buttons[0] = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    setup.x = 56;
    setup.sequence = 3;
    draw->buttons[1] = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    setup.x = 96;
    setup.sequence = 5;
    draw->buttons[2] = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    setup.x = 136;
    setup.sequence = 7;
    draw->buttons[3] = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    setup.x = 200;
    if (CommXtransceiver_GetViewSwapped(sys) == TRUE) {
        setup.sequence = 12;
    } else {
        setup.sequence = 10;
    }
    draw->buttons[DRAW_BUTTON_SWAP_VIEW] = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    setup.x = 224;
    setup.y = 192;
    setup.sequence = 1;
    draw->buttons[DRAW_BUTTON_MENU] = XtransceiverCommDraw_CreateActor(sys, 7, 3, 10, &setup, 0, heapId);
    CellActor_SetAutoAnim(draw->buttons[DRAW_BUTTON_MENU], TRUE);
    for (i = 0; i < XTRANSCEIVER_COMM_DRAW_BUTTONS; i++) {
        CellActor_SetVisible(draw->buttons[i], TRUE);
    }

    setup.x = 56;
    setup.y = 72;
    setup.sequence = 14;
    draw->menuItems[0] = XtransceiverCommDraw_CreateActor(sys, 5, 1, 9, &setup, 1, heapId);
    setup.y = 92;
    setup.sequence = 15;
    draw->menuItems[1] = XtransceiverCommDraw_CreateActor(sys, 5, 1, 9, &setup, 1, heapId);
    setup.y = 112;
    setup.sequence = 16;
    draw->menuItems[2] = XtransceiverCommDraw_CreateActor(sys, 5, 1, 9, &setup, 1, heapId);
    setup.y = 132;
    setup.sequence = 17;
    draw->menuItems[3] = XtransceiverCommDraw_CreateActor(sys, 5, 1, 9, &setup, 1, heapId);
    setup.x = 44;
    setup.y = 140;
    setup.sequence = 1;
    draw->menuItems[4] = XtransceiverCommDraw_CreateActor(sys, 6, 2, 10, &setup, 1, heapId);
    for (i = 0; i < XTRANSCEIVER_COMM_DRAW_MENU_ITEMS; i++) {
        CellActor_SetVisible(draw->menuItems[i], FALSE);
    }

    setup.x = 16;
    setup.y = 160;
    setup.sequence = 15;
    draw->penMenu = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    CellActor_SetVisible(draw->penMenu, FALSE);
    setup.x = 136;
    setup.y = 160;
    setup.sequence = 16;
    draw->stampMenu = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    CellActor_SetVisible(draw->stampMenu, FALSE);
    setup.priority = 0;
    draw->menuCursor = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    CellActor_SetVisible(draw->menuCursor, FALSE);
    setup.sequence = 25;
    setup.priority = 2;
    draw->selectFrame = XtransceiverCommDraw_CreateActor(sys, 4, 0, 8, &setup, 0, heapId);
    CellActor_SetVisible(draw->selectFrame, FALSE);
    XtransceiverCommDraw_RefreshButtons(sys, draw);
    draw->menuWindow = NULL;
    draw->messageWindow = NULL;

    font = CommXtransceiver_GetFont(sys);
    messageData = CommXtransceiver_GetMessageData(sys);
    queue = CommXtransceiver_GetPrintQueue(sys);
    draw->titleWindow = BmpWindow_CreateDynamic(4, 3, 1, 28, 2, 10, TRUE);
    GFL_BitmapFill(BmpWindow_GetBitmap(draw->titleWindow), 0);
    str = GFL_MessageDataLoadStringBufferNew(messageData, 11);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(draw->titleWindow), 1, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    draw->titleWindowPending = TRUE;
    draw->state = DRAW_STATE_FADE_IN;
    draw->slideTarget = XTRANSCEIVER_COMM_DRAW_SLIDE;
    draw->slide = XTRANSCEIVER_COMM_DRAW_SLIDE;
    draw->cursorPhase = 0;
    draw->syncState = CANCEL_SYNC_NONE;
    draw->stroking = FALSE;
    draw->inputHandled = FALSE;
    draw->penMenuOpen = FALSE;
    draw->stampMenuOpen = FALSE;
    draw->menuWindowPending = FALSE;
    draw->messageWindowPending = FALSE;
    draw->drawEnabled = FALSE;
    draw->exit = FALSE;
    draw->waitSound = FALSE;
    *(vu16 *)(HW_BG_PLTT + 0x21a) = draw->color & 0x7fff;
    XtransceiverCommDraw_PrintMenu(sys, draw, FALSE);
    GFL_NetSetIconScreen(TRUE, heapId);
    CommXtransceiver_HideSlotMarker(sys);
}

static inline void XtransceiverCommDraw_ClearWindow(BmpWindow *window) {
    BmpWindow_ClearScreen(window);
    GFL_BGSystemLoadScript(BmpWindow_GetBGIndex(window));
}

void XtransceiverCommDraw_Leave(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    u8 i;

    if (draw->tool == DRAW_TOOL_PICK) {
        if (draw->stampChosen == FALSE) {
            draw->tool = DRAW_TOOL_PEN;
        } else {
            draw->tool = DRAW_TOOL_STAMP;
        }
    }
    GFL_NetSetIconScreen(FALSE, heapId);
    BmpWindow_ClearFrame(draw->menuWindow, 0);
    XtransceiverCommDraw_ClearWindow(draw->menuWindow);
    BmpWindow_Free(draw->menuWindow);
    XtransceiverCommDraw_ClearWindow(draw->titleWindow);
    BmpWindow_Free(draw->titleWindow);
    if (draw->messageWindow != NULL) {
        XtransceiverCommDraw_ClearWindow(draw->messageWindow);
        BmpWindow_Free(draw->messageWindow);
        draw->messageWindow = NULL;
    }
    for (i = 0; i < XTRANSCEIVER_COMM_DRAW_MENU_ITEMS; i++) {
        CellActor_Delete(draw->menuItems[i]);
    }
    for (i = 0; i < XTRANSCEIVER_COMM_DRAW_BUTTONS; i++) {
        CellActor_Delete(draw->buttons[i]);
    }
    CellActor_Delete(draw->selectFrame);
    CellActor_Delete(draw->menuCursor);
    CellActor_SetVisible(draw->stampMenu, FALSE);
    CellActor_Delete(draw->stampMenu);
    CellActor_SetVisible(draw->penMenu, FALSE);
    CellActor_Delete(draw->penMenu);
    GFL_BGSystemClearScript(0);
    GFL_BGSystemLoadScript(0);
    GFL_BGSystemMoveBG(0, BG_MOVE_SET_Y, 0);
    GFL_BGSystemClearScript(6);
    GFL_BGSystemLoadScript(6);
    GFL_BGSystemSetBGEnabled(5, TRUE);
    GX_SetDispSelect(1);
    CommXtransceiver_ClearNameWindows(sys);
}

int XtransceiverCommDraw_Main(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    HeapID heapId = CommXtransceiver_GetHeapId(sys);
    BOOL done;
    u8 i;

    draw->inputHandled = FALSE;
    switch (draw->state) {
    case DRAW_STATE_FADE_IN:
        if (CommXtransceiver_GetFadeInBoth(sys) == TRUE) {
            GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, heapId);
        } else {
            GFL_WipeSet(WIPE_MODE_SUB, WIPE_TYPE_FADE_IN, WIPE_TYPE_FADE_IN, 0, 6, 1, heapId);
        }
        draw->state = DRAW_STATE_WAIT_FADE_IN;
        break;
    case DRAW_STATE_WAIT_FADE_IN:
        if (GFL_WipeIsFinished() == TRUE) {
            draw->drawEnabled = TRUE;
            draw->state = DRAW_STATE_MENU;
        }
        break;
    case DRAW_STATE_FADE_OUT: {
        XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

        if (draw->waitSound && XtransceiverCommCamera_IsSoundDone(sys, camera) != TRUE) {
            break;
        }
        GFL_WipeSet(WIPE_MODE_BOTH, WIPE_TYPE_FADE_OUT, WIPE_TYPE_FADE_OUT, 0, 6, 1, heapId);
        draw->state = DRAW_STATE_WAIT_FADE_OUT;
        draw->drawEnabled = FALSE;
        break;
    }
    case DRAW_STATE_WAIT_FADE_OUT:
        if (GFL_WipeIsFinished() == TRUE) {
            if (draw->exit == FALSE) {
                if (draw->syncState != CANCEL_SYNC_NONE) {
                    XtransceiverCommDraw_UpdateCancel(sys, draw);
                    break;
                }
                return COMM_XTRANSCEIVER_MODE_TALK;
            }
            return COMM_XTRANSCEIVER_MODE_EXIT;
        }
        break;
    case DRAW_STATE_MENU:
        if (XtransceiverCommDraw_CheckDisconnect(sys, draw)) {
            break;
        }
        XtransceiverCommDraw_UpdateCancel(sys, draw);
        XtransceiverCommDraw_UpdateMenu(sys, draw);
        break;
    case DRAW_STATE_DRAW:
        if (XtransceiverCommDraw_CheckDisconnect(sys, draw)) {
            break;
        }
        XtransceiverCommDraw_UpdateCancel(sys, draw);
        XtransceiverCommDraw_UpdateDraw(sys, draw);
        break;
    case DRAW_STATE_DISCONNECTED:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        XtransceiverCommDraw_PrintMessage(sys, draw, 36);
        CommXtransceiver_SetEnding(sys, TRUE);
        draw->state = DRAW_STATE_WAIT_DISCONNECTED;
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        draw->waitSound = TRUE;
        break;
    case DRAW_STATE_WAIT_DISCONNECTED:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            draw->exit = TRUE;
            draw->state = DRAW_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            draw->waitSound = TRUE;
        }
        break;
    case DRAW_STATE_SEND_PARENT_EXIT:
        if (XtransceiverCommComm_SendPacket(sys, CommXtransceiver_GetComm(sys), XTRANSCEIVER_COMM_PACKET_EXIT, 0) ==
            TRUE) {
            draw->state = DRAW_STATE_PARENT_LEFT;
        }
        break;
    case DRAW_STATE_PARENT_LEFT:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        XtransceiverCommDraw_PrintMessage(sys, draw, 37);
        CommXtransceiver_SetEnding(sys, TRUE);
        draw->state = DRAW_STATE_WAIT_PARENT_LEFT;
        draw->waitFrames = 0;
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        draw->waitSound = TRUE;
        break;
    case DRAW_STATE_WAIT_PARENT_LEFT:
        draw->waitFrames++;
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B)) ||
            draw->waitFrames >= 300) {
            draw->state = DRAW_STATE_SYNC_EXIT;
        }
        break;
    case DRAW_STATE_SYNC_EXIT:
        XtransceiverCommComm_StartSync(sys, CommXtransceiver_GetComm(sys), 47);
        draw->state = DRAW_STATE_WAIT_SYNC_EXIT;
        break;
    case DRAW_STATE_WAIT_SYNC_EXIT:
        if (XtransceiverCommComm_IsSynced(sys, CommXtransceiver_GetComm(sys), 47) == TRUE) {
            draw->exit = TRUE;
            draw->state = DRAW_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            draw->waitSound = TRUE;
        }
        break;
    case DRAW_STATE_ALONE:
        XtransceiverCommComm_Disconnect(sys, CommXtransceiver_GetComm(sys));
        XtransceiverCommDraw_PrintMessage(sys, draw, 38);
        CommXtransceiver_SetEnding(sys, TRUE);
        draw->state = DRAW_STATE_WAIT_ALONE;
        XtransceiverCommCamera_EndRecording(sys, CommXtransceiver_GetCamera(sys));
        draw->waitSound = TRUE;
        break;
    case DRAW_STATE_WAIT_ALONE:
        if (GFL_HIDIsTouchPressed() == TRUE || (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_A | PAD_BUTTON_B))) {
            draw->exit = TRUE;
            draw->state = DRAW_STATE_FADE_OUT;
            CommXtransceiver_SetEnding(sys, TRUE);
            XtransceiverCommCamera_StopCamera(sys, CommXtransceiver_GetCamera(sys));
            draw->waitSound = TRUE;
        }
        break;
    }

    XtransceiverCommDraw_UpdateSlide(sys, draw);
    if (draw->drawEnabled == TRUE) {
        XtransceiverCommDraw_UpdateStroke(sys, draw);
    }
    if (draw->menuWindowPending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(draw->menuWindow))) {
            BmpWindow_DrawFrame(draw->menuWindow, 2, 0x140, 9);
            BmpWindow_FlushChar(draw->menuWindow);
            BmpWindow_FlushMap(draw->menuWindow);
            GFL_BGSystemQueueScriptLoad(4);
            draw->menuWindowPending = FALSE;
            if (draw->menuExpanded == TRUE) {
                for (i = 0; i < XTRANSCEIVER_COMM_DRAW_MENU_ITEMS; i++) {
                    CellActor_SetVisible(draw->menuItems[i], TRUE);
                }
            } else {
                for (i = 0; i < XTRANSCEIVER_COMM_DRAW_MENU_ITEMS; i++) {
                    CellActor_SetVisible(draw->menuItems[i], FALSE);
                }
            }
        }
    }
    if (draw->titleWindowPending == TRUE) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(draw->titleWindow))) {
            BmpWindow_FlushChar(draw->titleWindow);
            BmpWindow_FlushMap(draw->titleWindow);
            GFL_BGSystemLoadScript(4);
            draw->titleWindowPending = FALSE;
        }
    }
    if (draw->messageWindowPending == TRUE && draw->messageWindow != NULL) {
        PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);

        if (!PrintQueue_IsBitmapPending(queue, BmpWindow_GetBitmap(draw->messageWindow))) {
            BmpWindow_FlushChar(draw->messageWindow);
            BmpWindow_FlushMap(draw->messageWindow);
            GFL_BGSystemLoadScript(0);
            draw->messageWindowPending = FALSE;
        }
    }
    if (draw->state <= DRAW_STATE_DRAW && CommXtransceiver_GetViewSwapped(sys) == FALSE) {
        XtransceiverCommCamera *camera = CommXtransceiver_GetCamera(sys);

        if (GCTX_HIDGetPressedKeys() & PAD_KEY_UP) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_NONE);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_RIGHT) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_SEPIA01);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_DOWN) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_MONO);
        } else if (GCTX_HIDGetPressedKeys() & PAD_KEY_LEFT) {
            XtransceiverCommCamera_SetEffect(sys, camera, CAMERA_EFFECT_NEGATIVE);
        }
    }
    if (CommXtransceiver_GetSelfIndex(sys) == 0 && (GCTX_HIDGetPressedKeys() & PAD_BUTTON_L) &&
        XtransceiverCommCamera_IsRedrawing(sys, CommXtransceiver_GetCamera(sys)) == FALSE) {
        CommXtransceiver_ToggleZoom(sys);
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }

    // The cursor of the color palette pulses between dark and light
    if (draw->cursorPhase + 0x400 >= 0x10000) {
        draw->cursorPhase = draw->cursorPhase + 0x400 - 0x10000;
    } else {
        draw->cursorPhase += 0x400;
    }
    {
        u8 level = ((s16)((FX_CosIdx(draw->cursorPhase) + FX32_ONE) / 2) * -9 >> FX32_SHIFT) + 28;

        draw->cursorColor = GX_RGB(level, level, level);
    }
    NNS_GfdRegisterNewVramTransferTask(NNS_GFD_DST_2D_OBJ_PLTT_MAIN, 0xde, &draw->cursorColor,
                                       sizeof(draw->cursorColor));
    return COMM_XTRANSCEIVER_MODE_DRAW;
}

static void XtransceiverCommDraw_UpdateMenu(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    if ((GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) && draw->menuWindowPending == FALSE) {
        if (CellActor_IsAnimActive(draw->buttons[DRAW_BUTTON_MENU]) == FALSE ||
            CellActor_GetSequence(draw->buttons[DRAW_BUTTON_MENU]) == 1) {
            draw->state = DRAW_STATE_DRAW;
            draw->slideTarget = 0;
            XtransceiverCommDraw_PrintMenu(sys, draw, TRUE);
            CellActor_SetSequence(draw->buttons[DRAW_BUTTON_MENU], 1);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
    } else if (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) {
        draw->state = DRAW_STATE_FADE_OUT;
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        CommXtransceiver_ToggleViewSwapped(sys);
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        GFL_SoundSEPlay(SEQ_SE_SYS_48);
    }
}

// The animations of each tool's button, when not chosen and when chosen
static const u8 sPenButtonAnims[] = { 1, 2 };
static const u8 sPickButtonAnims[] = { 3, 4 };
static const u8 sEraserButtonAnims[] = { 5, 6 };
static const u8 sStampButtonAnims[] = { 7, 8 };

static const int sPens[] = { DRAW_PEN_ROUND, DRAW_PEN_SMALL, DRAW_PEN_DOT };

static const int sStamps[] = { DRAW_PEN_HEART, DRAW_PEN_POKEMON_BALL, DRAW_PEN_FACE, DRAW_PEN_STAR, DRAW_PEN_DROP };

static const TouchRect sStampButtons[XTRANSCEIVER_COMM_DRAW_TOUCH_MAX] = {
    { 0x98, 0xa8, 0x60, 0x70 }, { 0x98, 0xa8, 0x70, 0x80 }, { 0x98, 0xa8, 0x80, 0x90 },
    { 0x98, 0xa8, 0x90, 0xa0 }, { 0x98, 0xa8, 0xa0, 0xb0 }, { TOUCH_RECT_END },
};

static const TouchRect sToolButtons[XTRANSCEIVER_COMM_DRAW_TOUCH_MAX] = {
    { 0xa8, 0xc0, 0x04, 0x1c }, { 0xa8, 0xc0, 0x2c, 0x44 }, { 0xa8, 0xc0, 0x54, 0x6c }, { 0xa8, 0xc0, 0x7c, 0x94 },
    { 0xa8, 0xc0, 0xbc, 0xd4 }, { 0xa8, 0xc0, 0xe0, 0xf8 }, { TOUCH_RECT_END },
};

static const TouchRect sPenButtons[XTRANSCEIVER_COMM_DRAW_TOUCH_MAX] = {
    { 0x98, 0xa8, 0x08, 0x18 },
    { 0x98, 0xa8, 0x18, 0x28 },
    { 0x98, 0xa8, 0x28, 0x38 },
    { TOUCH_RECT_END },
};

static void XtransceiverCommDraw_UpdateDraw(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    s32 hit = GFL_HIDGetTouchPressedRect(sToolButtons);

    if (hit == DRAW_TOOL_PEN && CellActor_IsVisible(draw->menuCursor) == FALSE) {
        draw->tool = DRAW_TOOL_PEN;
        draw->stampChosen = FALSE;
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        draw->inputHandled = TRUE;
        draw->penMenuOpen = TRUE;
        CellActor_SetVisible(draw->penMenu, TRUE);
        CellActor_SetAutoAnim(draw->penMenu, TRUE);
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }
    if (hit == DRAW_TOOL_PICK) {
        draw->tool = DRAW_TOOL_PICK;
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        draw->inputHandled = TRUE;
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }
    if (hit == DRAW_TOOL_ERASER) {
        draw->tool = DRAW_TOOL_ERASER;
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        draw->inputHandled = TRUE;
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }
    if (hit == DRAW_TOOL_STAMP && CellActor_IsVisible(draw->menuCursor) == FALSE) {
        draw->tool = DRAW_TOOL_STAMP;
        draw->stampChosen = TRUE;
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        draw->inputHandled = TRUE;
        draw->stampMenuOpen = TRUE;
        CellActor_SetVisible(draw->stampMenu, TRUE);
        CellActor_SetAutoAnim(draw->stampMenu, TRUE);
        GFL_SoundSEPlay(SEQ_SE_SYS_45);
    }
    if (hit == DRAW_BUTTON_SWAP_VIEW) {
        CommXtransceiver_ToggleViewSwapped(sys);
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        draw->inputHandled = TRUE;
        GFL_SoundSEPlay(SEQ_SE_SYS_48);
    }
    if (draw->penMenuOpen == TRUE) {
        s32 pen = GFL_HIDGetTouchPressedRect(sPenButtons);

        if (pen != TOUCH_RECT_NONE) {
            draw->pen = sPens[pen];
            draw->inputHandled = TRUE;
            {
                CellActorPosition pos = { 0x10, 0xa0 };

                CellActor_SetVisible(draw->menuCursor, TRUE);
                CellActor_RestartAnim(draw->menuCursor);
                CellActor_SetAutoAnim(draw->menuCursor, TRUE);
                CellActor_SetSequence(draw->menuCursor, pen + 17);
                CellActor_SetSurfacePosition(draw->menuCursor, &pos, 0);
            }
            CellActor_SetVisible(draw->selectFrame, FALSE);
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
        }
    }
    if (draw->stampMenuOpen == TRUE) {
        s32 stamp = GFL_HIDGetTouchPressedRect(sStampButtons);

        if (stamp != TOUCH_RECT_NONE) {
            draw->stamp = sStamps[stamp];
            draw->inputHandled = TRUE;
            GFL_SoundSEPlay(SEQ_SE_SYS_45);
            {
                CellActorPosition pos = { 0x88, 0xa0 };

                CellActor_SetVisible(draw->menuCursor, TRUE);
                CellActor_RestartAnim(draw->menuCursor);
                CellActor_SetAutoAnim(draw->menuCursor, TRUE);
                CellActor_SetSequence(draw->menuCursor, stamp + 20);
                CellActor_SetSurfacePosition(draw->menuCursor, &pos, 0);
            }
            CellActor_SetVisible(draw->selectFrame, FALSE);
        }
    }
    if (((GCTX_HIDGetPressedKeys() & PAD_BUTTON_X) || (GCTX_HIDGetPressedKeys() & PAD_BUTTON_B) ||
         hit == DRAW_BUTTON_MENU) &&
        draw->menuWindowPending == FALSE) {
        draw->state = DRAW_STATE_MENU;
        draw->slideTarget = XTRANSCEIVER_COMM_DRAW_SLIDE;
        draw->inputHandled = TRUE;
        if (GFL_HIDIsTouchHeld() == TRUE) {
            u32 x, y;

            GFL_HIDGetTouchHeldPoint(&x, &y);
            draw->stroking = TRUE;
            draw->lastX = x;
            draw->lastY = y;
        }
        XtransceiverCommDraw_PrintMenu(sys, draw, FALSE);
        XtransceiverCommDraw_CloseMenus(sys, draw);
        GFL_SoundSEPlay(SEQ_SE_CANCEL1);
        CellActor_SetSequence(draw->buttons[DRAW_BUTTON_MENU], 9);
    }
    if (GCTX_HIDGetPressedKeys() & (PAD_BUTTON_SELECT | PAD_BUTTON_START)) {
        CommXtransceiver_ToggleViewSwapped(sys);
        XtransceiverCommDraw_RefreshButtons(sys, draw);
        GFL_SoundSEPlay(SEQ_SE_SYS_48);
    }
    if (CellActor_IsVisible(draw->menuCursor) == TRUE && CellActor_IsAnimActive(draw->menuCursor) == FALSE) {
        XtransceiverCommDraw_CloseMenus(sys, draw);
    }
    if (draw->penMenuOpen == TRUE && CellActor_IsAnimActive(draw->penMenu) == FALSE &&
        CellActor_IsVisible(draw->selectFrame) == FALSE) {
        CellActorPosition pos = { 0x10, 0xa0 };

        switch (draw->pen) {
        case DRAW_PEN_SMALL:
            pos.x += 16;
            break;
        case DRAW_PEN_DOT:
            pos.x += 32;
            break;
        case DRAW_PEN_ROUND:
            break;
        }
        CellActor_SetSurfacePosition(draw->selectFrame, &pos, 0);
        CellActor_SetVisible(draw->selectFrame, TRUE);
    }
    if (draw->stampMenuOpen == TRUE && CellActor_IsAnimActive(draw->stampMenu) == FALSE &&
        CellActor_IsVisible(draw->selectFrame) == FALSE) {
        CellActorPosition pos = { 0x88, 0xa0 };

        switch (draw->stamp) {
        case DRAW_PEN_HEART:
            pos.x -= 32;
            break;
        case DRAW_PEN_POKEMON_BALL:
            pos.x -= 16;
            break;
        case DRAW_PEN_STAR:
            pos.x += 16;
            break;
        case DRAW_PEN_DROP:
            pos.x += 32;
            break;
        }
        CellActor_SetSurfacePosition(draw->selectFrame, &pos, 0);
        CellActor_SetVisible(draw->selectFrame, TRUE);
    }
}

static void XtransceiverCommDraw_UpdateStroke(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    u32 x, y;
    u8 memberCount;
    XtransceiverCommComm *comm;
    DrawSystem *drawSystem;
    DrawCommand *cmd;

    GFL_HIDGetTouchPressedPoint(&x, &y);
    if (CommXtransceiver_GetInputLocked(sys) == TRUE) {
        return;
    }
    if (GFL_HIDIsTouchHeld() == FALSE) {
        draw->stroking = FALSE;
    }
    if (GFL_HIDIsTouchPressed() == TRUE && draw->inputHandled == FALSE && draw->state == DRAW_STATE_DRAW && y >= 168) {
        if (draw->tool == DRAW_TOOL_PICK) {
            if (draw->stampChosen == FALSE) {
                draw->tool = DRAW_TOOL_PEN;
            } else {
                draw->tool = DRAW_TOOL_STAMP;
            }
            XtransceiverCommDraw_RefreshButtons(sys, draw);
        }
        XtransceiverCommDraw_CloseMenus(sys, draw);
        return;
    }
    if ((draw->state == DRAW_STATE_MENU || draw->state == DRAW_STATE_DRAW) && GFL_HIDIsTouchPressed() == TRUE &&
        draw->inputHandled == FALSE && draw->tool == DRAW_TOOL_STAMP) {
        BOOL full;

        memberCount = CommXtransceiver_GetMemberCount(sys);
        comm = CommXtransceiver_GetComm(sys);
        drawSystem = CommXtransceiver_GetDrawSystem(sys);
        cmd = XtransceiverCommComm_GetDrawSlot(sys, comm, &full);
        if (full == FALSE) {
            cmd->x0 = x;
            cmd->y0 = y;
            cmd->x1 = x;
            cmd->y1 = y;
            cmd->pen = draw->stamp;
            cmd->color = draw->color;
            if (memberCount == 1) {
                DrawSystem_AddCommand(drawSystem, cmd);
            } else {
                XtransceiverCommComm_CommitDrawSlot(sys, comm);
            }
        }
    }
    if (GFL_HIDIsTouchPressed() == TRUE && draw->inputHandled == FALSE) {
        if (draw->tool == DRAW_TOOL_PICK) {
            u16 *screen = (u16 *)((u32)G2_GetBG2ScrPtr() + x * 2 + y * 512);
            u16 *camera;

            G2_GetBG3ScrPtr();
            if (CommXtransceiver_IsZoomed(sys) == TRUE) {
                camera = (u16 *)((u32)G2_GetBG3ScrPtr() + (x / 2) * 2 + (y / 2) * 512);
            } else {
                camera = (u16 *)((u32)G2_GetBG3ScrPtr() + x * 2 + y * 512);
            }
            if (*screen & XTRANSCEIVER_COMM_DRAW_OPAQUE) {
                draw->color = *screen;
            } else if (*camera & XTRANSCEIVER_COMM_DRAW_OPAQUE) {
                draw->color = *camera;
            } else {
                draw->color = XTRANSCEIVER_COMM_DRAW_OPAQUE;
            }
            *(vu16 *)(HW_BG_PLTT + 0x21a) = draw->color & 0x7fff;
            if (draw->stampChosen == FALSE) {
                draw->tool = DRAW_TOOL_PEN;
            } else {
                draw->tool = DRAW_TOOL_STAMP;
            }
            XtransceiverCommDraw_RefreshButtons(sys, draw);
            GFL_SoundSEPlay(SEQ_SE_SYS_46);
        } else {
            draw->stroking = TRUE;
            draw->lastX = DRAW_NO_POINT;
            draw->lastY = DRAW_NO_POINT;
            XtransceiverCommDraw_CloseMenus(sys, draw);
        }
    }
    if ((draw->tool == DRAW_TOOL_PEN || draw->tool == DRAW_TOOL_ERASER) && draw->stroking == TRUE) {
        u32 touchX, touchY;

        GFL_HIDGetTouchHeldPoint(&touchX, &touchY);
        if (draw->stroking == TRUE) {
            if (draw->lastX != DRAW_NO_POINT && draw->lastY != DRAW_NO_POINT) {
                BOOL full;

                memberCount = CommXtransceiver_GetMemberCount(sys);
                comm = CommXtransceiver_GetComm(sys);
                drawSystem = CommXtransceiver_GetDrawSystem(sys);
                cmd = XtransceiverCommComm_GetDrawSlot(sys, comm, &full);
                if (full == FALSE) {
                    cmd->x0 = draw->lastX;
                    cmd->y0 = draw->lastY;
                    cmd->x1 = touchX;
                    cmd->y1 = touchY;
                    cmd->pen = draw->pen;
                    if (draw->tool == DRAW_TOOL_ERASER) {
                        cmd->color = 0;
                        cmd->pen = DRAW_PEN_ROUND;
                    } else {
                        cmd->color = draw->color;
                    }
                    if (memberCount == 1) {
                        DrawSystem_AddCommand(drawSystem, cmd);
                    } else {
                        XtransceiverCommComm_CommitDrawSlot(sys, comm);
                    }
                } else {
                    draw->stroking = FALSE;
                }
            }
            draw->lastX = touchX;
            draw->lastY = touchY;
        }
    }
}

static void XtransceiverCommDraw_UpdateSlide(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    BOOL moved = FALSE;
    u8 i;

    if (CellActor_IsAnimActive(draw->buttons[DRAW_BUTTON_MENU]) == FALSE ||
        CellActor_GetSequence(draw->buttons[DRAW_BUTTON_MENU]) == 1) {
        if (draw->slideTarget < draw->slide) {
            draw->slide -= XTRANSCEIVER_COMM_DRAW_SLIDE;
            moved = TRUE;
        } else if (draw->slideTarget > draw->slide) {
            draw->slide += XTRANSCEIVER_COMM_DRAW_SLIDE;
            moved = TRUE;
        }
    }
    if (moved == TRUE) {
        GFL_BGSystemMoveBGRequest(0, BG_MOVE_SET_Y, XTRANSCEIVER_COMM_DRAW_SLIDE - draw->slide);
        for (i = 0; i < XTRANSCEIVER_COMM_DRAW_BUTTONS; i++) {
            CellActorPosition pos;

            CellActor_GetSurfacePosition(draw->buttons[i], &pos, 0);
            pos.y = draw->slide + 180;
            if (i == DRAW_BUTTON_MENU) {
                pos.y -= 12;
            }
            CellActor_SetSurfacePosition(draw->buttons[i], &pos, 0);
        }
    }
}

static void XtransceiverCommDraw_RefreshButtons(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    CellActor_SetSequence(draw->buttons[0], sPenButtonAnims[draw->tool == DRAW_TOOL_PEN ? 1 : 0]);
    CellActor_SetSequence(draw->buttons[1], sPickButtonAnims[draw->tool == DRAW_TOOL_PICK ? 1 : 0]);
    CellActor_SetSequence(draw->buttons[2], sEraserButtonAnims[draw->tool == DRAW_TOOL_ERASER ? 1 : 0]);
    CellActor_SetSequence(draw->buttons[3], sStampButtonAnims[draw->tool == DRAW_TOOL_STAMP ? 1 : 0]);
    if (CommXtransceiver_GetViewSwapped(sys) == TRUE) {
        CellActor_SetSequence(draw->buttons[DRAW_BUTTON_SWAP_VIEW], 12);
    } else {
        CellActor_SetSequence(draw->buttons[DRAW_BUTTON_SWAP_VIEW], 10);
    }
    if (draw->tool != DRAW_TOOL_PEN && draw->penMenuOpen == TRUE) {
        draw->penMenuOpen = FALSE;
        CellActor_SetVisible(draw->penMenu, FALSE);
        CellActor_RestartAnim(draw->penMenu);
        CellActor_SetAnimTime(draw->penMenu, 0);
        CellActor_SetAutoAnim(draw->penMenu, FALSE);
        CellActor_SetVisible(draw->selectFrame, FALSE);
    }
    if (draw->tool != DRAW_TOOL_STAMP && draw->stampMenuOpen == TRUE) {
        draw->stampMenuOpen = FALSE;
        CellActor_SetVisible(draw->stampMenu, FALSE);
        CellActor_RestartAnim(draw->stampMenu);
        CellActor_SetAnimTime(draw->stampMenu, 0);
        CellActor_SetAutoAnim(draw->stampMenu, FALSE);
        CellActor_SetVisible(draw->selectFrame, FALSE);
    }
}

static inline void XtransceiverCommDraw_PrintMenuItem(PrintQueue *queue, XtransceiverCommDraw *draw,
                                                      MessageData *messageData, u32 messageId, int x, int y,
                                                      Font *font) {
    StringBuf *str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);

    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(draw->menuWindow), x, y, str, font, 0x440);
    GFL_StringBufFree(str);
}

static void XtransceiverCommDraw_PrintMenu(CommXtransceiverWork *sys, XtransceiverCommDraw *draw, BOOL expanded) {
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    BmpWindow *oldWindow = draw->menuWindow;

    if (oldWindow != NULL) {
        PrintQueue_Clear(queue);
        BmpWindow_ClearFrame(draw->menuWindow, 2);
        BmpWindow_ClearScreen(draw->menuWindow);
    }
    draw->menuExpanded = expanded;
    if (expanded == TRUE) {
        draw->menuWindow = BmpWindow_CreateDynamic(4, 2, 8, 28, 13, 10, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(draw->menuWindow), 15);
        BmpWindow_FlushChar(draw->menuWindow);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 6, 64, 4, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 7, 64, 24, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 8, 64, 44, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 10, 64, 64, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 9, 64, 84, font);
    } else {
        draw->menuWindow = BmpWindow_CreateDynamic(4, 2, 16, 28, 6, 10, TRUE);
        GFL_BitmapFill(BmpWindow_GetBitmap(draw->menuWindow), 15);
        BmpWindow_FlushChar(draw->menuWindow);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 0, 8, 0, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 1, 8, 16, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 2, 8, 32, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 3, 80, 0, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 4, 80, 16, font);
        XtransceiverCommDraw_PrintMenuItem(queue, draw, messageData, 5, 80, 32, font);
    }
    draw->menuWindowPending = TRUE;
    if (oldWindow != NULL) {
        BmpWindow_Free(oldWindow);
    }
}

static BOOL XtransceiverCommDraw_CheckDisconnect(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    if (CommXtransceiver_GetEndRequested(sys) == TRUE) {
        if (XtransceiverCommComm_GetConnectType(sys, CommXtransceiver_GetComm(sys)) ==
            XTRANSCEIVER_COMM_CONNECT_EXISTING) {
            draw->state = DRAW_STATE_PARENT_LEFT;
        } else {
            draw->state = DRAW_STATE_DISCONNECTED;
        }
        return TRUE;
    }
    if (CommXtransceiver_GetMemberCount(sys) <= 1) {
        draw->state = DRAW_STATE_ALONE;
        return TRUE;
    }
    return FALSE;
}

static void XtransceiverCommDraw_PrintMessage(CommXtransceiverWork *sys, XtransceiverCommDraw *draw, u32 messageId) {
    Font *font = CommXtransceiver_GetFont(sys);
    MessageData *messageData = CommXtransceiver_GetMessageData(sys);
    PrintQueue *queue = CommXtransceiver_GetPrintQueue(sys);
    StringBuf *str;
    u8 y;

    if (draw->messageWindow != NULL) {
        BmpWindow_Free(draw->messageWindow);
    }
    y = 4;
    if (draw->slideTarget != 0) {
        y = 1;
    }
    draw->messageWindow = BmpWindow_CreateDynamic(0, 1, y, 30, 4, 10, TRUE);
    PrintQueue_Clear(queue);
    GFL_BitmapFill(BmpWindow_GetBitmap(draw->messageWindow), 15);
    str = GFL_MessageDataLoadStringBufferNew(messageData, messageId);
    PrintQueue_PrintColor(queue, BmpWindow_GetBitmap(draw->messageWindow), 0, 0, str, font, 0x440);
    GFL_StringBufFree(str);
    BmpWindow_FlushChar(draw->messageWindow);
    BmpWindow_FlushMap(draw->messageWindow);
    BmpWindow_DrawFrame(draw->messageWindow, 1, 0x200, 9);
    draw->messageWindowPending = TRUE;
}

static void XtransceiverCommDraw_CloseMenus(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    draw->penMenuOpen = FALSE;
    draw->stampMenuOpen = FALSE;
    CellActor_RestartAnim(draw->penMenu);
    CellActor_RestartAnim(draw->stampMenu);
    CellActor_RestartAnim(draw->menuCursor);
    CellActor_SetAnimTime(draw->penMenu, 0);
    CellActor_SetAnimTime(draw->stampMenu, 0);
    CellActor_SetAutoAnim(draw->penMenu, FALSE);
    CellActor_SetAutoAnim(draw->stampMenu, FALSE);
    CellActor_SetVisible(draw->penMenu, FALSE);
    CellActor_SetVisible(draw->stampMenu, FALSE);
    CellActor_SetVisible(draw->menuCursor, FALSE);
    CellActor_SetVisible(draw->selectFrame, FALSE);
}

// A parent that leaves the drawing mode while a minigame is being cancelled waits for the others
static void XtransceiverCommDraw_UpdateCancel(CommXtransceiverWork *sys, XtransceiverCommDraw *draw) {
    XtransceiverCommTalk *talk = CommXtransceiver_GetTalk(sys);

    if (XtransceiverCommTalk_IsGameCancelled(talk) == TRUE && draw->syncState == CANCEL_SYNC_NONE) {
        draw->syncState = CANCEL_SYNC_SEND;
    }
    switch (draw->syncState) {
    case CANCEL_SYNC_NONE:
        break;
    case CANCEL_SYNC_SEND:
        NetHandle_SendTimingPair(NetHandle_GetOwn(), 10, 32);
        draw->syncState = CANCEL_SYNC_WAIT;
        break;
    case CANCEL_SYNC_WAIT:
        if (NetHandle_IsTimingPairRecv(NetHandle_GetOwn(), 10, 32) == TRUE) {
            XtransceiverCommTalk_SetGameCancelled(talk, FALSE);
            draw->syncState = CANCEL_SYNC_NONE;
        }
        break;
    }
}
