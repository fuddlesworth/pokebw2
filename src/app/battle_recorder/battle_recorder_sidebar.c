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

typedef void (*BattleRecorderSidebarMoveFunction)(BattleRecorderSidebarWork *p_work);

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

struct BattleRecorderSidebar {
    BattleRecorderSidebarWork work[BATTLE_RECORDER_SIDEBAR_MAX];
};

// How a sidebar moves
enum {
    BATTLE_RECORDER_SIDEBAR_MOVE_NONE,
    BATTLE_RECORDER_SIDEBAR_MOVE_OPEN,
    BATTLE_RECORDER_SIDEBAR_MOVE_BOUND,
    BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE,
};

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *p_work, CellActorUnit *unit,
                                           BattleRecorderResource *res, const BattleRecorderSidebarData *cp_data,
                                           HeapID heapId);
static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *p_work);
static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *p_work);
static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *cp_work);
static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *p_work, BOOL isVisible);
static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *p_work, u32 type);
static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *p_work);
static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *p_work);
static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *p_work);
static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *p_work);

static const BattleRecorderSidebarData sc_sidebar_data[BATTLE_RECORDER_SIDEBAR_MAX] = {
    { 82, 96, 0x1666, 6, 6, 96, 90, 4, CELL_ACTOR_SURFACE_MAIN, FALSE },
    { 178, 96, 0x1ccd, 4, 5, 96, 135, -4, CELL_ACTOR_SURFACE_MAIN, FALSE },
    { 118, 96, 0x2000, 14, 10, 96, 270, 4, CELL_ACTOR_SURFACE_MAIN, FALSE },
    { 42, 96, 0x199a, 8, 246, 96, 90, 4, CELL_ACTOR_SURFACE_MAIN, TRUE },
    { 150, 96, 0x1666, 4, 244, 96, 135, -4, CELL_ACTOR_SURFACE_MAIN, TRUE },
    { 210, 96, 0x199a, 14, 249, 96, 270, 4, CELL_ACTOR_SURFACE_MAIN, TRUE },
    { 82, 96, 0x1666, 6, 6, 96, 90, 4, CELL_ACTOR_SURFACE_SUB, FALSE },
    { 178, 96, 0x1ccd, 4, 5, 96, 135, -4, CELL_ACTOR_SURFACE_SUB, FALSE },
    { 118, 96, 0x2000, 14, 10, 96, 270, 4, CELL_ACTOR_SURFACE_SUB, FALSE },
    { 42, 96, 0x199a, 8, 246, 96, 90, 4, CELL_ACTOR_SURFACE_SUB, TRUE },
    { 150, 96, 0x1666, 4, 244, 96, 135, -4, CELL_ACTOR_SURFACE_SUB, TRUE },
    { 210, 96, 0x199a, 14, 249, 96, 270, 4, CELL_ACTOR_SURFACE_SUB, TRUE },
};

BattleRecorderSidebar *BattleRecorderSidebar_Init(CellActorUnit *unit, BattleRecorderFade *fade,
                                                  BattleRecorderResource *res, HeapID heapId) {
    BattleRecorderSidebar *p_work;
    int i;

    p_work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderSidebar), FALSE, "br_sidebar.c", 306);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderSidebar));
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M, heapId);
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S, heapId);
    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        BattleRecorderSidebarWork_Init(&p_work->work[i], unit, res, &sc_sidebar_data[i], heapId);
    }
    return p_work;
}

void BattleRecorderSidebar_Exit(BattleRecorderSidebar *p_work, BattleRecorderResource *res) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_Exit(&p_work->work[i]);
        }
    }
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M);
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S);
    GFL_HeapFree(p_work);
}

void BattleRecorderSidebar_Main(BattleRecorderSidebar *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_Main(&p_work->work[i]);
        }
    }
}

void BattleRecorderSidebar_StartOpen(BattleRecorderSidebar *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&p_work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_OPEN);
        }
    }
}

void BattleRecorderSidebar_StartBound(BattleRecorderSidebar *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&p_work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        }
    }
}

void BattleRecorderSidebar_StartClose(BattleRecorderSidebar *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&p_work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE);
        }
    }
}

void BattleRecorderSidebar_SetEndPosition(BattleRecorderSidebar *p_work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&p_work->work[i])) {
            BattleRecorderSidebarWork_SetEndPosition(&p_work->work[i]);
        }
    }
}

void BattleRecorderSidebar_SetVisible(BattleRecorderSidebar *p_work, u32 display, BOOL isVisible) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (display == sc_sidebar_data[i].display) {
            BattleRecorderSidebarWork_SetVisible(&p_work->work[i], isVisible);
        }
    }
}

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *p_work, CellActorUnit *unit,
                                           BattleRecorderResource *res, const BattleRecorderSidebarData *cp_data,
                                           HeapID heapId) {
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;
    u32 objID;

    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderSidebarWork));
    p_work->data = *cp_data;
    objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M;
    if (cp_data->display) {
        objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S;
    }
    ret = BattleRecorderResource_GetObjData(res, objID, &obj);
    GFL_ASSERT(ret);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = cp_data->x;
    setup.y = cp_data->y;
    setup.bgPriority = 1;
    p_work->x = FX32_CONST(setup.x);
    p_work->y = FX32_CONST(setup.y);
    p_work->scale = cp_data->scale;
    p_work->cellActorWork =
        CellActor_Create(unit, obj.character, obj.plt, obj.cell, &setup, p_work->data.display, heapId);
    CellActor_SetAffineMode(p_work->cellActorWork, 2);
    CellActor_SetScaleAxis(p_work->cellActorWork, p_work->scale, 0);
    CellActor_SetObjMode(p_work->cellActorWork, 0);
    CellActor_SetVisible(p_work->cellActorWork, FALSE);
    p_work->is_use = TRUE;
}

static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *p_work) {
    CellActor_Delete(p_work->cellActorWork);
    MI_CpuFill8(p_work, 0, sizeof(BattleRecorderSidebarWork));
}

static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *p_work) {
    if (p_work->move_function != NULL) {
        p_work->move_function(p_work);
    }
}

static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *cp_work) {
    return cp_work->is_use;
}

static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *p_work, BOOL isVisible) {
    CellActor_SetVisible(p_work->cellActorWork, isVisible);
}

static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *p_work, u32 type) {
    switch (type) {
    case BATTLE_RECORDER_SIDEBAR_MOVE_NONE:
        p_work->move_function = NULL;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_OPEN:
        p_work->move_function = BattleRecorderSidebarWork_Move_Open;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_BOUND:
        p_work->move_function = BattleRecorderSidebarWork_Move_Bound;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE:
        p_work->move_function = BattleRecorderSidebarWork_Move_Close;
        break;
    }
    p_work->seq = 0;
}

static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *p_work) {
    p_work->scale = BATTLE_RECORDER_SIDEBAR_SCALE_END;
    CellActor_SetSurfacePositionAxis(p_work->cellActorWork, p_work->data.end_x, p_work->data.display, 0);
    CellActor_SetScaleAxis(p_work->cellActorWork, p_work->scale, 0);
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

static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *p_work) {
    p_work->wait = (p_work->wait + 1) % 2;
    if (p_work->wait != 0) {
        return;
    }

    switch (p_work->seq) {
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_INIT:
        CellActor_SetVisible(p_work->cellActorWork, TRUE);
        p_work->cnt = 0;
        p_work->scale = p_work->data.scale;
        p_work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT;
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT:
        if (p_work->cnt == 3) {
            p_work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE;
            p_work->now_x =
                FX32_CONST(CellActor_GetSurfacePositionAxis(p_work->cellActorWork, p_work->data.display, 0));
            p_work->cnt = 0;
        } else {
            p_work->cnt++;
        }
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE: {
        s8 dir = BattleRecorderSidebar_GetDirection(p_work->data.dir);

        if (p_work->cnt == 4) {
            p_work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE;
            p_work->cnt = 0;
        } else {
            u16 rot = 0xffff * p_work->theta / 360;

            p_work->now_x += -dir * GFL_MathSinDegWrap(rot);
            p_work->theta += 32;
            p_work->theta %= 360;
            CellActor_SetSurfacePositionAxis(p_work->cellActorWork, p_work->now_x >> FX32_SHIFT, p_work->data.display,
                                             0);
            p_work->cnt++;
        }
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE: {
        s16 x = CellActor_GetSurfacePositionAxis(p_work->cellActorWork, p_work->data.display, 0);

        if (p_work->cnt == 0) {
            p_work->dx = p_work->data.end_x - x;
            p_work->dx /= p_work->data.sync;
            p_work->cnt++;
        } else if (p_work->cnt == p_work->data.sync + 1) {
            x = p_work->data.end_x;
            p_work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND;
        } else {
            x += (s16)p_work->dx;
            p_work->cnt++;
        }
        CellActor_SetSurfacePositionAxis(p_work->cellActorWork, x, p_work->data.display, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND:
        BattleRecorderSidebarWork_StartMove(p_work, BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        break;
    }

    if (p_work->seq == BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE && p_work->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        p_work->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        CellActor_SetScaleAxis(p_work->cellActorWork, p_work->scale, 0);
    }
}

// Sways about its end
enum {
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY = 1,
};

static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *p_work) {
    p_work->wait = (p_work->wait + 1) % 2;
    if (p_work->wait != 0) {
        return;
    }

    switch (p_work->seq) {
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT:
        CellActor_SetVisible(p_work->cellActorWork, TRUE);
        CellActor_SetSurfacePositionAxis(p_work->cellActorWork, p_work->data.end_x, p_work->data.display, 0);
        p_work->now_x = FX32_CONST(p_work->data.end_x);
        p_work->theta = p_work->data.theta;
        p_work->seq = BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY;
        break;
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY: {
        s8 dir = BattleRecorderSidebar_GetDirection(p_work->data.dir);
        u16 rot;
        fx32 x;

        rot = 0xffff * p_work->theta / 360;
        x = p_work->now_x + -dir * (GFL_MathSinDegWrap(rot) * 3);
        p_work->theta += p_work->data.theta_add;
        p_work->theta %= 360;
        CellActor_SetSurfacePositionAxis(p_work->cellActorWork, x >> FX32_SHIFT, p_work->data.display, 0);
        break;
    }
    }

    if (p_work->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        p_work->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        CellActor_SetScaleAxis(p_work->cellActorWork, p_work->scale, 0);
    }
}

// Slides back to its start, growing back
enum {
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE = 1,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP = 2,
};

static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *p_work) {
    p_work->wait = (p_work->wait + 1) % 2;
    if (p_work->wait != 0) {
        return;
    }

    switch (p_work->seq) {
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT:
        CellActor_SetVisible(p_work->cellActorWork, TRUE);
        p_work->cnt = 0;
        p_work->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE;
        break;
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE: {
        s16 x = CellActor_GetSurfacePositionAxis(p_work->cellActorWork, p_work->data.display, 0);
        fx32 scale = CellActor_GetScaleAxis(p_work->cellActorWork, 0);

        if (p_work->cnt == 0) {
            p_work->dx = p_work->data.x - x;
            p_work->dx /= p_work->data.sync;
            p_work->cnt++;
            p_work->dscale = p_work->data.scale - scale;
            p_work->dscale /= p_work->data.sync;
        } else if (p_work->cnt == p_work->data.sync + 1) {
            x = p_work->data.x;
            scale = p_work->data.scale;
            p_work->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP;
        } else {
            x += (s16)p_work->dx;
            scale += p_work->dscale;
            p_work->cnt++;
        }
        CellActor_SetSurfacePositionAxis(p_work->cellActorWork, x, p_work->data.display, 0);
        CellActor_SetScaleAxis(p_work->cellActorWork, scale, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP:
        BattleRecorderSidebarWork_StartMove(p_work, BATTLE_RECORDER_SIDEBAR_MOVE_NONE);
        break;
    }
}
