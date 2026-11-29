#include "types.h"
#include "app/box/box.h"
#include "app/box/box_bg_window_frame.h"
#include "app/box/box_bmp.h"
#include "app/box/box_main.h"
#include "app/box/box_obj.h"
#include "constants/arc.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/graphics/graphics_bmp_window.h"
#include "gfl/heap/heap.h"
#include "system/ui/ui_bg_window_frame.h"

// The PC box's frames of BG screen data that slide in and out (bgwinfrm.c): the party, the box menu and the
// marking frame. The ROM doesn't name this file; box2_bgwfrm.c is a guess after box2_main.c. None of these functions
// has a name yet

static void LoadFrameScreen(BGWindowFrame *frames, u32 index, u32 dataId);
static void PutMenuOffscreen(BGWindowFrame *frames);
static void InitMessageFrame(Box2SystemWork *syswk);

void Box2Frame_Init(Box2SystemWork *syswk) {
    Box2AppWork *app = syswk->app;

    app->bgWindowFrame = BGWindowFrame_Create(BGWINFRAME_TRANSFER_VBLANK, BOX2_FRAME_COUNT, HEAPID_BOX2_APP);
    Box2Bmp_InitMenuFrames(app);
    InitMessageFrame(syswk);
    Box2Bmp_InitPartyButton(syswk);
    Box2Bmp_InitBoxListButton(syswk);

    BGWindowFrame_InitFrame(app->bgWindowFrame, BOX2_FRAME_PARTY, 1, 11, 15);
    if (syswk->param->mode == BOX2_MODE_BATTLE_BOX) {
        LoadFrameScreen(app->bgWindowFrame, BOX2_FRAME_PARTY, 8);
    } else {
        LoadFrameScreen(app->bgWindowFrame, BOX2_FRAME_PARTY, 9);
    }

    BGWindowFrame_InitFrame(app->bgWindowFrame, BOX2_FRAME_MARKINGS, 1, 11, 15);
    LoadFrameScreen(app->bgWindowFrame, BOX2_FRAME_MARKINGS, 10);
    Box2Bmp_InitMarkingFrame(syswk);

    BGWindowFrame_InitFrame(app->bgWindowFrame, BOX2_FRAME_BOX_LIST, 1, 11, 21);
    LoadFrameScreen(app->bgWindowFrame, BOX2_FRAME_BOX_LIST, 11);

    PutMenuOffscreen(app->bgWindowFrame);
}

void Box2Frame_Delete(Box2AppWork *app) {
    BGWindowFrame_Delete(app->bgWindowFrame);
}

static void LoadFrameScreen(BGWindowFrame *frames, u32 index, u32 dataId) {
    BGWindowFrame_LoadScreen(frames, index, ARCID_BOX2, dataId, TRUE);
}

void Box2Frame_PutPartyLeft(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_PARTY, 2, 6);
}

void Box2Frame_PutPartyRight(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_PARTY, 21, 6);
}

void Box2Frame_PutPartyLeftBelow(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_PARTY, 2, 24);
}

void Box2Frame_PutPartyRightBelow(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_PARTY, 21, 24);
}

void Box2Frame_SlidePartyUp(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_PARTY, &x, &y);
    if (y != 6) {
        BGWindowFrame_StartMove(frames, BOX2_FRAME_PARTY, 0, -1, y - 6);
    }
}

void Box2Frame_SlidePartyDown(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_PARTY, &x, &y);
    if (y != 24) {
        BGWindowFrame_StartMove(frames, BOX2_FRAME_PARTY, 0, 1, 24 - y);
    }
}

void Box2Frame_SlidePartyRight(BGWindowFrame *frames) {
    BGWindowFrame_StartMove(frames, BOX2_FRAME_PARTY, 1, 0, 19);
}

void Box2Frame_SlidePartyLeft(BGWindowFrame *frames) {
    BGWindowFrame_StartMove(frames, BOX2_FRAME_PARTY, -1, 0, 19);
}

BOOL Box2Frame_PartyMoveStep(Box2SystemWork *syswk) {
    s8 previousX, previousY, x, y;
    BOOL moving;
    BOOL ret;

    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY, &previousX, &previousY);
    moving = BGWindowFrame_MoveStep(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY);
    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_PARTY, &x, &y);
    if (previousX != x || previousY != y) {
        Box2Obj_MovePartyIconsWithFrame(syswk);
    }
    ret = FALSE;
    if (moving) {
        ret = TRUE;
    }
    return ret;
}

BOOL Box2Frame_IsPartyAtRight(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_PARTY, &x, &y);
    if (x == 21 && y == 6) {
        return TRUE;
    }
    return FALSE;
}

BOOL Box2Frame_IsPartyAtLeft(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_PARTY, &x, &y);
    if (x == 2 && y == 6) {
        return TRUE;
    }
    return FALSE;
}

BOOL Box2Frame_IsPartyUp(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_PARTY, &x, &y);
    if (y == 6) {
        return TRUE;
    }
    return FALSE;
}

static void PutMenuOffscreen(BGWindowFrame *frames) {
    u32 i;

    for (i = 0; i < 6; i++) {
        BGWindowFrame_Put(frames, i, 32, i * 3 + 2);
    }
}

void Box2Frame_ShowMenu(BGWindowFrame *frames) {
    u32 i;

    for (i = 0; i < 6; i++) {
        BGWindowFrame_Put(frames, i, 21, i * 3 + 2);
    }
}

void Box2Frame_HideMenu(BGWindowFrame *frames) {
    u32 i;

    for (i = 0; i < 6; i++) {
        BGWindowFrame_Hide(frames, i);
        BGWindowFrame_Put(frames, i, 32, i * 3 + 2);
    }
}

void Box2Frame_SlideMenuIn(BGWindowFrame *frames) {
    s8 x, y;
    u16 i = 0;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_MENU_FIRST, &x, &y);
    if (x != 21) {
        for (; i < 6; i++) {
            BGWindowFrame_StartMove(frames, i, -1, 0, x - 21);
        }
    }
}

void Box2Frame_SlideMenuOut(BGWindowFrame *frames) {
    s8 x, y;
    u16 i = 0;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_MENU_FIRST, &x, &y);
    if (x != 32) {
        for (; i < 6; i++) {
            BGWindowFrame_StartMove(frames, i, 1, 0, 32 - x);
        }
    }
}

BOOL Box2Frame_MenuMoveStep(BGWindowFrame *frames) {
    BOOL moving = FALSE;
    u32 i;

    for (i = 0; i < 6; i++) {
        if (BGWindowFrame_MoveStep(frames, i) == TRUE) {
            moving = TRUE;
        }
    }
    return moving;
}

BOOL Box2Frame_IsMenuOnScreen(BGWindowFrame *frames) {
    s8 x, y;
    BOOL ret = FALSE;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_MENU_FIRST, &x, &y);
    if (x != 32) {
        ret = TRUE;
    }
    return ret;
}

BOOL Box2Frame_IsMenuIn(BGWindowFrame *frames) {
    s8 x, y;
    BOOL ret = FALSE;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_MENU_FIRST, &x, &y);
    if (x == 21) {
        ret = TRUE;
    }
    return ret;
}

static void InitMessageFrame(Box2SystemWork *syswk) {
    u16 *screen = GFL_BGSystemIsScriptHeapExists(0);

    BGWindowFrame_InitFrame(syswk->app->bgWindowFrame, BOX2_FRAME_MESSAGE, 0, 32, 3);
    BGWindowFrame_SetScreen(syswk->app->bgWindowFrame, BOX2_FRAME_MESSAGE, screen + 32 * 21);
}

void Box2Frame_PutMessage(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_MESSAGE, 0, 21);
}

void Box2Frame_ShowPartyButton(Box2AppWork *app) {
    BGWindowFrame_Put(app->bgWindowFrame, BOX2_FRAME_PARTY_BUTTON, 0, 21);
}

void Box2Frame_HidePartyButton(Box2AppWork *app) {
    BGWindowFrame_Hide(app->bgWindowFrame, BOX2_FRAME_PARTY_BUTTON);
}

void Box2Frame_ShowBoxListButton(Box2AppWork *app) {
    BGWindowFrame_Put(app->bgWindowFrame, BOX2_FRAME_BOX_LIST_BUTTON, 0, 21);
}

void Box2Frame_HideBoxListButton(Box2AppWork *app) {
    BGWindowFrame_Hide(app->bgWindowFrame, BOX2_FRAME_BOX_LIST_BUTTON);
}

void Box2Frame_SlideMarkingIn(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_MARKINGS, 21, 24);
    BGWindowFrame_StartMove(frames, BOX2_FRAME_MARKINGS, 0, -1, 19);
}

void Box2Frame_SlideMarkingOut(BGWindowFrame *frames) {
    BGWindowFrame_StartMove(frames, BOX2_FRAME_MARKINGS, 0, 1, 19);
}

BOOL Box2Frame_MarkingMoveStep(Box2SystemWork *syswk) {
    s8 previousX, previousY, x, y;
    BOOL moving;

    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS, &previousX, &previousY);
    moving = BGWindowFrame_MoveStep(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS);
    BGWindowFrame_GetPosition(syswk->app->bgWindowFrame, BOX2_FRAME_MARKINGS, &x, &y);
    if (previousX != x || previousY != y) {
        Box2Obj_MoveMarkIcons(syswk);
    }
    return moving;
}

void Box2Frame_SlideBoxListIn(BGWindowFrame *frames) {
    BGWindowFrame_Put(frames, BOX2_FRAME_BOX_LIST, 32, 0);
    BGWindowFrame_StartMove(frames, BOX2_FRAME_BOX_LIST, -1, 0, 11);
}

void Box2Frame_SlideBoxListOut(BGWindowFrame *frames) {
    BGWindowFrame_StartMove(frames, BOX2_FRAME_BOX_LIST, 1, 0, 11);
}

BOOL Box2Frame_IsBoxListIn(BGWindowFrame *frames) {
    s8 x, y;

    BGWindowFrame_GetPosition(frames, BOX2_FRAME_BOX_LIST, &x, &y);
    if (x == 21) {
        return TRUE;
    }
    return FALSE;
}
