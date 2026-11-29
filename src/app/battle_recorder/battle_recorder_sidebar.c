// The ROM names this file br_sidebar.c.
// The Battle Recorder's sidebars: the twelve strips along the edges of the two screens, which slide in shaking,
// sway in place and slide back out between its screens. The name is the ROM's string, which GFL_HeapAllocate is
// given.

#include "types.h"
#include "app/battle_recorder/battle_recorder_sidebar.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/gfl_math_util.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"

#define BATTLE_RECORDER_SIDEBAR_MAX 12
// The scale the sidebars shrink to, and the step they shrink by
#define BATTLE_RECORDER_SIDEBAR_SCALE_END 0x19a

// Where a sidebar starts and how it moves
typedef struct {
    s16 x;
    s16 y;
    s16 scale;
    // The steps of a slide
    s16 sync;
    s16 end_x;
    s16 end_y;
    // The angle the sway starts at, and how far it turns each step, in degrees
    s16 theta;
    s16 theta_add;
    u32 display;
    // Which way it shakes and sways
    BOOL dir;
} BattleRecorderSidebarData;

typedef struct BattleRecorderSidebarWork BattleRecorderSidebarWork;

typedef void (*BattleRecorderSidebarMoveFunction)(BattleRecorderSidebarWork *p_wk);

struct BattleRecorderSidebarWork {
    BOOL is_use;
    CellActor *cellActorWork;
    fx32 x;
    fx32 y;
    fx32 now_x;
    fx32 scale;
    BattleRecorderSidebarMoveFunction move_function;
    u32 seq;
    s32 theta;
    s32 cnt;
    s32 wait;
    s32 dx;
    fx32 dscale;
    BattleRecorderSidebarData data;
};

struct BrSidebar {
    BattleRecorderSidebarWork wk[BATTLE_RECORDER_SIDEBAR_MAX];
};

// How a sidebar moves
enum {
    BATTLE_RECORDER_SIDEBAR_MOVE_NONE,
    BATTLE_RECORDER_SIDEBAR_MOVE_OPEN,
    BATTLE_RECORDER_SIDEBAR_MOVE_BOUND,
    BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE,
};

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *p_wk, CellActorUnit *unit, BrRes *res,
                                           const BattleRecorderSidebarData *cp_data, HeapID heapId);
static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *p_wk);
static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *p_wk);
static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *cp_work);
static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *p_wk, BOOL isVisible);
static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *p_wk, u32 type);
static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *p_wk);
static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *p_wk);
static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *p_wk);
static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *p_wk);

static const BattleRecorderSidebarData sc_sidebar_data[BATTLE_RECORDER_SIDEBAR_MAX] = {
    { 82, 96, 0x1666, 6, 6, 96, 90, 4, CLACT_SURFACE_MAIN, FALSE },
    { 178, 96, 0x1ccd, 4, 5, 96, 135, -4, CLACT_SURFACE_MAIN, FALSE },
    { 118, 96, 0x2000, 14, 10, 96, 270, 4, CLACT_SURFACE_MAIN, FALSE },
    { 42, 96, 0x199a, 8, 246, 96, 90, 4, CLACT_SURFACE_MAIN, TRUE },
    { 150, 96, 0x1666, 4, 244, 96, 135, -4, CLACT_SURFACE_MAIN, TRUE },
    { 210, 96, 0x199a, 14, 249, 96, 270, 4, CLACT_SURFACE_MAIN, TRUE },
    { 82, 96, 0x1666, 6, 6, 96, 90, 4, CLACT_SURFACE_SUB, FALSE },
    { 178, 96, 0x1ccd, 4, 5, 96, 135, -4, CLACT_SURFACE_SUB, FALSE },
    { 118, 96, 0x2000, 14, 10, 96, 270, 4, CLACT_SURFACE_SUB, FALSE },
    { 42, 96, 0x199a, 8, 246, 96, 90, 4, CLACT_SURFACE_SUB, TRUE },
    { 150, 96, 0x1666, 4, 244, 96, 135, -4, CLACT_SURFACE_SUB, TRUE },
    { 210, 96, 0x199a, 14, 249, 96, 270, 4, CLACT_SURFACE_SUB, TRUE },
};

BrSidebar *BattleRecorderSidebar_Init(CellActorUnit *unit, BrFade *fade, BrRes *res, HeapID heapId) {
    BrSidebar *p_wk;
    int i;

    p_wk = GFL_HeapAllocate(heapId, sizeof(BrSidebar), FALSE, "br_sidebar.c", 306);
    MI_CpuFill8(p_wk, 0, sizeof(BrSidebar));
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M, heapId);
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S, heapId);
    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        BattleRecorderSidebarWork_Init(&p_wk->wk[i], unit, res, &sc_sidebar_data[i], heapId);
    }
    return p_wk;
}

void BattleRecorderSidebar_Exit(BrSidebar *p_wk, BrRes *res) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_Exit(&p_wk->wk[i]);
        }
    }
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M);
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S);
    GFL_HeapFree(p_wk);
}

void BattleRecorderSidebar_Main(BrSidebar *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_Main(&p_wk->wk[i]);
        }
    }
}

void BattleRecorderSidebar_StartOpen(BrSidebar *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_StartMove(&p_wk->wk[i], BATTLE_RECORDER_SIDEBAR_MOVE_OPEN);
        }
    }
}

void BattleRecorderSidebar_StartBound(BrSidebar *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_StartMove(&p_wk->wk[i], BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        }
    }
}

void BattleRecorderSidebar_StartClose(BrSidebar *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_StartMove(&p_wk->wk[i], BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE);
        }
    }
}

void BattleRecorderSidebar_SetEndPosition(BrSidebar *p_wk) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_wk->wk[i])) {
            BattleRecorderSidebarWork_SetEndPosition(&p_wk->wk[i]);
        }
    }
}

void BattleRecorderSidebar_SetVisible(BrSidebar *p_wk, u32 display, BOOL isVisible) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (display == sc_sidebar_data[i].display) {
            BattleRecorderSidebarWork_SetVisible(&p_wk->wk[i], isVisible);
        }
    }
}

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *p_wk, CellActorUnit *unit, BrRes *res,
                                           const BattleRecorderSidebarData *cp_data, HeapID heapId) {
    ClActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;
    u32 objID;

    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderSidebarWork));
    p_wk->data = *cp_data;
    objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M;
    if (cp_data->display) {
        objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S;
    }
    ret = BattleRecorderResource_GetObjData(res, objID, &obj);
    GFL_ASSERT(ret);

    MI_CpuFill8(&setup, 0, sizeof(ClActorSetup));
    setup.x = cp_data->x;
    setup.y = cp_data->y;
    setup.bgPriority = 1;
    p_wk->x = FX32_CONST(setup.x);
    p_wk->y = FX32_CONST(setup.y);
    p_wk->scale = cp_data->scale;
    p_wk->cellActorWork = ClActor_Create(unit, obj.chr, obj.plt, obj.cell, &setup, p_wk->data.display, heapId);
    ClActor_SetAffineMode(p_wk->cellActorWork, 2);
    ClActor_SetScaleAxis(p_wk->cellActorWork, p_wk->scale, 0);
    ClActor_SetObjMode(p_wk->cellActorWork, 0);
    ClActor_SetVisible(p_wk->cellActorWork, FALSE);
    p_wk->is_use = TRUE;
}

static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *p_wk) {
    ClActor_Delete(p_wk->cellActorWork);
    MI_CpuFill8(p_wk, 0, sizeof(BattleRecorderSidebarWork));
}

static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *p_wk) {
    if (p_wk->move_function != NULL) {
        p_wk->move_function(p_wk);
    }
}

static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *cp_work) {
    return cp_work->is_use;
}

static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *p_wk, BOOL isVisible) {
    ClActor_SetVisible(p_wk->cellActorWork, isVisible);
}

static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *p_wk, u32 type) {
    switch (type) {
    case BATTLE_RECORDER_SIDEBAR_MOVE_NONE:
        p_wk->move_function = NULL;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_OPEN:
        p_wk->move_function = BattleRecorderSidebarWork_Move_Open;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_BOUND:
        p_wk->move_function = BattleRecorderSidebarWork_Move_Bound;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE:
        p_wk->move_function = BattleRecorderSidebarWork_Move_Close;
        break;
    }
    p_wk->seq = 0;
}

static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *p_wk) {
    p_wk->scale = BATTLE_RECORDER_SIDEBAR_SCALE_END;
    ClActor_SetSurfacePosAxis(p_wk->cellActorWork, p_wk->data.end_x, p_wk->data.display, 0);
    ClActor_SetScaleAxis(p_wk->cellActorWork, p_wk->scale, 0);
}

// The sign of a sidebar's sway: 1 when its data's dir is set, otherwise -1
static inline int BattleRecorderSidebar_GetDirection(BOOL dir) {
    int ret = -1;

    if (dir) {
        ret = 1;
    }
    return ret;
}

// Shakes in place, then slides to its end and shrinks
enum {
    BATTLE_RECORDER_SIDEBAR_OPEN_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT = 1,
    BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE = 2,
    BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE = 3,
    BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND = 4,
};

static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *p_wk) {
    p_wk->wait = (p_wk->wait + 1) % 2;
    if (p_wk->wait != 0) {
        return;
    }

    switch (p_wk->seq) {
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_INIT:
        ClActor_SetVisible(p_wk->cellActorWork, TRUE);
        p_wk->cnt = 0;
        p_wk->scale = p_wk->data.scale;
        p_wk->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT;
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT:
        if (p_wk->cnt == 3) {
            p_wk->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE;
            p_wk->now_x = FX32_CONST(ClActor_GetSurfacePosAxis(p_wk->cellActorWork, p_wk->data.display, 0));
            p_wk->cnt = 0;
        } else {
            p_wk->cnt++;
        }
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE: {
        s8 dir = BattleRecorderSidebar_GetDirection(p_wk->data.dir);

        if (p_wk->cnt == 4) {
            p_wk->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE;
            p_wk->cnt = 0;
        } else {
            u16 rot = 0xffff * p_wk->theta / 360;

            p_wk->now_x += -dir * GFL_MathSinDegWrap(rot);
            p_wk->theta += 32;
            p_wk->theta %= 360;
            ClActor_SetSurfacePosAxis(p_wk->cellActorWork, p_wk->now_x >> FX32_SHIFT, p_wk->data.display, 0);
            p_wk->cnt++;
        }
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE: {
        s16 x = ClActor_GetSurfacePosAxis(p_wk->cellActorWork, p_wk->data.display, 0);

        if (p_wk->cnt == 0) {
            p_wk->dx = p_wk->data.end_x - x;
            p_wk->dx /= p_wk->data.sync;
            p_wk->cnt++;
        } else if (p_wk->cnt == p_wk->data.sync + 1) {
            x = p_wk->data.end_x;
            p_wk->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND;
        } else {
            x += (s16)p_wk->dx;
            p_wk->cnt++;
        }
        ClActor_SetSurfacePosAxis(p_wk->cellActorWork, x, p_wk->data.display, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND:
        BattleRecorderSidebarWork_StartMove(p_wk, BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        break;
    }

    if (p_wk->seq == BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE && p_wk->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        p_wk->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        ClActor_SetScaleAxis(p_wk->cellActorWork, p_wk->scale, 0);
    }
}

// Sways about its end
enum {
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY = 1,
};

static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *p_wk) {
    p_wk->wait = (p_wk->wait + 1) % 2;
    if (p_wk->wait != 0) {
        return;
    }

    switch (p_wk->seq) {
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT:
        ClActor_SetVisible(p_wk->cellActorWork, TRUE);
        ClActor_SetSurfacePosAxis(p_wk->cellActorWork, p_wk->data.end_x, p_wk->data.display, 0);
        p_wk->now_x = FX32_CONST(p_wk->data.end_x);
        p_wk->theta = p_wk->data.theta;
        p_wk->seq = BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY;
        break;
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY: {
        s8 dir = BattleRecorderSidebar_GetDirection(p_wk->data.dir);
        u16 rot;
        fx32 x;

        rot = 0xffff * p_wk->theta / 360;
        x = p_wk->now_x + -dir * (GFL_MathSinDegWrap(rot) * 3);
        p_wk->theta += p_wk->data.theta_add;
        p_wk->theta %= 360;
        ClActor_SetSurfacePosAxis(p_wk->cellActorWork, x >> FX32_SHIFT, p_wk->data.display, 0);
        break;
    }
    }

    if (p_wk->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        p_wk->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        ClActor_SetScaleAxis(p_wk->cellActorWork, p_wk->scale, 0);
    }
}

// Slides back to its start, growing back
enum {
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE = 1,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP = 2,
};

static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *p_wk) {
    p_wk->wait = (p_wk->wait + 1) % 2;
    if (p_wk->wait != 0) {
        return;
    }

    switch (p_wk->seq) {
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT:
        ClActor_SetVisible(p_wk->cellActorWork, TRUE);
        p_wk->cnt = 0;
        p_wk->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE;
        break;
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE: {
        s16 x = ClActor_GetSurfacePosAxis(p_wk->cellActorWork, p_wk->data.display, 0);
        fx32 scale = ClActor_GetScaleAxis(p_wk->cellActorWork, 0);

        if (p_wk->cnt == 0) {
            p_wk->dx = p_wk->data.x - x;
            p_wk->dx /= p_wk->data.sync;
            p_wk->cnt++;
            p_wk->dscale = p_wk->data.scale - scale;
            p_wk->dscale /= p_wk->data.sync;
        } else if (p_wk->cnt == p_wk->data.sync + 1) {
            x = p_wk->data.x;
            scale = p_wk->data.scale;
            p_wk->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP;
        } else {
            x += (s16)p_wk->dx;
            scale += p_wk->dscale;
            p_wk->cnt++;
        }
        ClActor_SetSurfacePosAxis(p_wk->cellActorWork, x, p_wk->data.display, 0);
        ClActor_SetScaleAxis(p_wk->cellActorWork, scale, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP:
        BattleRecorderSidebarWork_StartMove(p_wk, BATTLE_RECORDER_SIDEBAR_MOVE_NONE);
        break;
    }
}
