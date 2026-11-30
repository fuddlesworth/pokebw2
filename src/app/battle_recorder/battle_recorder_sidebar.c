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
    s16 endX;
    s16 endY;
    // The angle the sway starts at, and how far it turns each step, in degrees
    s16 theta;
    s16 thetaAdd;
    u32 display;
    // Which way it shakes and sways
    BOOL dir;
} BattleRecorderSidebarData;

typedef struct BattleRecorderSidebarWork BattleRecorderSidebarWork;

typedef void (*BattleRecorderSidebarMoveFunction)(BattleRecorderSidebarWork *work);

struct BattleRecorderSidebarWork {
    BOOL is_use;
    CellActor *cellActorWork;
    fx32 x;
    fx32 y;
    fx32 currentX;
    fx32 scale;
    BattleRecorderSidebarMoveFunction moveFunction;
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

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *work, CellActorUnit *unit,
                                           BattleRecorderResource *res, const BattleRecorderSidebarData *data,
                                           HeapID heapId);
static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *work);
static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *work);
static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *work);
static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *work, BOOL isVisible);
static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *work, u32 type);
static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *work);
static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *work);
static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *work);
static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *work);

static const BattleRecorderSidebarData sSidebarData[BATTLE_RECORDER_SIDEBAR_MAX] = {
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
    BattleRecorderSidebar *work;
    int i;

    work = GFL_HeapAllocate(heapId, sizeof(BattleRecorderSidebar), FALSE, "br_sidebar.c", 306);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderSidebar));
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M, heapId);
    BattleRecorderResource_LoadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S, heapId);
    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        BattleRecorderSidebarWork_Init(&work->work[i], unit, res, &sSidebarData[i], heapId);
    }
    return work;
}

void BattleRecorderSidebar_Exit(BattleRecorderSidebar *work, BattleRecorderResource *res) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_Exit(&work->work[i]);
        }
    }
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M);
    BattleRecorderResource_UnloadOBJ(res, BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S);
    GFL_HeapFree(work);
}

void BattleRecorderSidebar_Main(BattleRecorderSidebar *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_Main(&work->work[i]);
        }
    }
}

void BattleRecorderSidebar_StartOpen(BattleRecorderSidebar *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_OPEN);
        }
    }
}

void BattleRecorderSidebar_StartBound(BattleRecorderSidebar *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        }
    }
}

void BattleRecorderSidebar_StartClose(BattleRecorderSidebar *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_StartMove(&work->work[i], BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE);
        }
    }
}

void BattleRecorderSidebar_SetEndPosition(BattleRecorderSidebar *work) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (BattleRecorderSidebarWork_IsUse(&work->work[i])) {
            BattleRecorderSidebarWork_SetEndPosition(&work->work[i]);
        }
    }
}

void BattleRecorderSidebar_SetVisible(BattleRecorderSidebar *work, u32 display, BOOL isVisible) {
    int i;

    for (i = 0; i < BATTLE_RECORDER_SIDEBAR_MAX; i++) {
        if (display == sSidebarData[i].display) {
            BattleRecorderSidebarWork_SetVisible(&work->work[i], isVisible);
        }
    }
}

static void BattleRecorderSidebarWork_Init(BattleRecorderSidebarWork *work, CellActorUnit *unit,
                                           BattleRecorderResource *res, const BattleRecorderSidebarData *data,
                                           HeapID heapId) {
    CellActorSetup setup;
    BattleRecorderResourceObjData obj;
    BOOL ret;
    u32 objID;

    MI_CpuFill8(work, 0, sizeof(BattleRecorderSidebarWork));
    work->data = *data;
    objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_M;
    if (data->display) {
        objID = BATTLE_RECORDER_RESOURCE_OBJ_SIDEBAR_S;
    }
    ret = BattleRecorderResource_GetObjData(res, objID, &obj);
    GFL_ASSERT(ret);

    MI_CpuFill8(&setup, 0, sizeof(CellActorSetup));
    setup.x = data->x;
    setup.y = data->y;
    setup.bgPriority = 1;
    work->x = FX32_CONST(setup.x);
    work->y = FX32_CONST(setup.y);
    work->scale = data->scale;
    work->cellActorWork = CellActor_Create(unit, obj.character, obj.plt, obj.cell, &setup, work->data.display, heapId);
    CellActor_SetAffineMode(work->cellActorWork, 2);
    CellActor_SetScaleAxis(work->cellActorWork, work->scale, 0);
    CellActor_SetObjMode(work->cellActorWork, 0);
    CellActor_SetVisible(work->cellActorWork, FALSE);
    work->is_use = TRUE;
}

static void BattleRecorderSidebarWork_Exit(BattleRecorderSidebarWork *work) {
    CellActor_Delete(work->cellActorWork);
    MI_CpuFill8(work, 0, sizeof(BattleRecorderSidebarWork));
}

static void BattleRecorderSidebarWork_Main(BattleRecorderSidebarWork *work) {
    if (work->moveFunction != NULL) {
        work->moveFunction(work);
    }
}

static BOOL BattleRecorderSidebarWork_IsUse(const BattleRecorderSidebarWork *work) {
    return work->is_use;
}

static void BattleRecorderSidebarWork_SetVisible(BattleRecorderSidebarWork *work, BOOL isVisible) {
    CellActor_SetVisible(work->cellActorWork, isVisible);
}

static void BattleRecorderSidebarWork_StartMove(BattleRecorderSidebarWork *work, u32 type) {
    switch (type) {
    case BATTLE_RECORDER_SIDEBAR_MOVE_NONE:
        work->moveFunction = NULL;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_OPEN:
        work->moveFunction = BattleRecorderSidebarWork_Move_Open;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_BOUND:
        work->moveFunction = BattleRecorderSidebarWork_Move_Bound;
        break;
    case BATTLE_RECORDER_SIDEBAR_MOVE_CLOSE:
        work->moveFunction = BattleRecorderSidebarWork_Move_Close;
        break;
    }
    work->seq = 0;
}

static void BattleRecorderSidebarWork_SetEndPosition(BattleRecorderSidebarWork *work) {
    work->scale = BATTLE_RECORDER_SIDEBAR_SCALE_END;
    CellActor_SetSurfacePositionAxis(work->cellActorWork, work->data.endX, work->data.display, 0);
    CellActor_SetScaleAxis(work->cellActorWork, work->scale, 0);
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

static void BattleRecorderSidebarWork_Move_Open(BattleRecorderSidebarWork *work) {
    work->wait = (work->wait + 1) % 2;
    if (work->wait != 0) {
        return;
    }

    switch (work->seq) {
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_INIT:
        CellActor_SetVisible(work->cellActorWork, TRUE);
        work->cnt = 0;
        work->scale = work->data.scale;
        work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT;
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_WAIT:
        if (work->cnt == 3) {
            work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE;
            work->currentX = FX32_CONST(CellActor_GetSurfacePositionAxis(work->cellActorWork, work->data.display, 0));
            work->cnt = 0;
        } else {
            work->cnt++;
        }
        break;
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SHAKE: {
        s8 dir = BattleRecorderSidebar_GetDirection(work->data.dir);

        if (work->cnt == 4) {
            work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE;
            work->cnt = 0;
        } else {
            u16 rot = 0xffff * work->theta / 360;

            work->currentX += -dir * GFL_MathSinDegWrap(rot);
            work->theta += 32;
            work->theta %= 360;
            CellActor_SetSurfacePositionAxis(work->cellActorWork, work->currentX >> FX32_SHIFT, work->data.display, 0);
            work->cnt++;
        }
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE: {
        s16 x = CellActor_GetSurfacePositionAxis(work->cellActorWork, work->data.display, 0);

        if (work->cnt == 0) {
            work->dx = work->data.endX - x;
            work->dx /= work->data.sync;
            work->cnt++;
        } else if (work->cnt == work->data.sync + 1) {
            x = work->data.endX;
            work->seq = BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND;
        } else {
            x += (s16)work->dx;
            work->cnt++;
        }
        CellActor_SetSurfacePositionAxis(work->cellActorWork, x, work->data.display, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_OPEN_STEP_BOUND:
        BattleRecorderSidebarWork_StartMove(work, BATTLE_RECORDER_SIDEBAR_MOVE_BOUND);
        break;
    }

    if (work->seq == BATTLE_RECORDER_SIDEBAR_OPEN_STEP_SLIDE && work->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        work->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        CellActor_SetScaleAxis(work->cellActorWork, work->scale, 0);
    }
}

// Sways about its end
enum {
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY = 1,
};

static void BattleRecorderSidebarWork_Move_Bound(BattleRecorderSidebarWork *work) {
    work->wait = (work->wait + 1) % 2;
    if (work->wait != 0) {
        return;
    }

    switch (work->seq) {
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_INIT:
        CellActor_SetVisible(work->cellActorWork, TRUE);
        CellActor_SetSurfacePositionAxis(work->cellActorWork, work->data.endX, work->data.display, 0);
        work->currentX = FX32_CONST(work->data.endX);
        work->theta = work->data.theta;
        work->seq = BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY;
        break;
    case BATTLE_RECORDER_SIDEBAR_BOUND_STEP_SWAY: {
        s8 dir = BattleRecorderSidebar_GetDirection(work->data.dir);
        u16 rot;
        fx32 x;

        rot = 0xffff * work->theta / 360;
        x = work->currentX + -dir * (GFL_MathSinDegWrap(rot) * 3);
        work->theta += work->data.thetaAdd;
        work->theta %= 360;
        CellActor_SetSurfacePositionAxis(work->cellActorWork, x >> FX32_SHIFT, work->data.display, 0);
        break;
    }
    }

    if (work->scale > BATTLE_RECORDER_SIDEBAR_SCALE_END) {
        work->scale -= BATTLE_RECORDER_SIDEBAR_SCALE_END;
        CellActor_SetScaleAxis(work->cellActorWork, work->scale, 0);
    }
}

// Slides back to its start, growing back
enum {
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT = 0,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE = 1,
    BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP = 2,
};

static void BattleRecorderSidebarWork_Move_Close(BattleRecorderSidebarWork *work) {
    work->wait = (work->wait + 1) % 2;
    if (work->wait != 0) {
        return;
    }

    switch (work->seq) {
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_INIT:
        CellActor_SetVisible(work->cellActorWork, TRUE);
        work->cnt = 0;
        work->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE;
        break;
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_SLIDE: {
        s16 x = CellActor_GetSurfacePositionAxis(work->cellActorWork, work->data.display, 0);
        fx32 scale = CellActor_GetScaleAxis(work->cellActorWork, 0);

        if (work->cnt == 0) {
            work->dx = work->data.x - x;
            work->dx /= work->data.sync;
            work->cnt++;
            work->dscale = work->data.scale - scale;
            work->dscale /= work->data.sync;
        } else if (work->cnt == work->data.sync + 1) {
            x = work->data.x;
            scale = work->data.scale;
            work->seq = BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP;
        } else {
            x += (s16)work->dx;
            scale += work->dscale;
            work->cnt++;
        }
        CellActor_SetSurfacePositionAxis(work->cellActorWork, x, work->data.display, 0);
        CellActor_SetScaleAxis(work->cellActorWork, scale, 0);
        break;
    }
    case BATTLE_RECORDER_SIDEBAR_CLOSE_STEP_STOP:
        BattleRecorderSidebarWork_StartMove(work, BATTLE_RECORDER_SIDEBAR_MOVE_NONE);
        break;
    }
}
