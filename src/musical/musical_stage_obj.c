// The ROM names this file sta_act_obj.c.
#include "types.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "musical/musical_stage_obj.h"
#include "nitro/fx.h"

// Overlay 209's sta_act_obj.c: the stage's objects, billboard actors placed in pixels and scrolled with the stage

static void StageObj_UpdateObj(StaActObjSys *sys, StageObj *obj);

static const BOOL STAGE_OBJ_SHOW = TRUE;

StaActObjSys *StageObj_InitSystem(HeapID heapId, BillboardActorScene *billboardActor) {
    u8 i;
    StaActObjSys *sys = GFL_HeapAllocate(heapId, sizeof(StaActObjSys), FALSE, "sta_act_obj.c", 79);

    sys->heapId = heapId;
    sys->billboardActor = billboardActor;
    sys->scroll = 0;
    for (i = 0; i < 5; i++) {
        sys->objs[i].active = FALSE;
        sys->objs[i].update = FALSE;
    }
    return sys;
}

void StageObj_TermSystem(StaActObjSys *sys) {
    u8 i;

    for (i = 0; i < 5; i++) {
        if (sys->objs[i].active == TRUE) {
            StageObj_DelObj(sys, &sys->objs[i]);
        }
    }
    GFL_HeapFree(sys);
}

void StageObj_UpdateSystem(StaActObjSys *sys) {
    int i;

    for (i = 0; i < 5; i++) {
        if (sys->objs[i].active == TRUE) {
            StageObj_UpdateObj(sys, &sys->objs[i]);
        }
    }
}

static void StageObj_UpdateObj(StaActObjSys *sys, StageObj *obj) {
    if (obj->update == TRUE) {
        VecFx32 pos;
        fx32 scroll = FX32_CONST(sys->scroll);

        pos.x = (obj->pos.x - scroll) / 16;
        pos.y = (FX32_CONST(192) - obj->pos.y) / 16;
        pos.z = obj->pos.z;
        BillboardActorScene_SetActorPosition(sys->billboardActor, obj->actor, &pos);
        obj->update = FALSE;
    }
}

void StageObj_SetScrollOffset(StaActObjSys *sys, u16 scroll) {
    u8 i;

    sys->scroll = scroll;
    for (i = 0; i < 5; i++) {
        if (sys->objs[i].active == TRUE) {
            sys->objs[i].update = TRUE;
        }
    }
}

StageObj *StageObj_AddObj(StaActObjSys *sys, u16 objId) {
    u8 i;
    StageObj *obj;

    for (i = 0; i < 5; i++) {
        if (sys->objs[i].active == FALSE) {
            break;
        }
    }
    obj = &sys->objs[i];
    sys->objs[i].active = TRUE;
    obj->update = TRUE;
    obj->pos.x = 0;
    obj->pos.y = 0;
    obj->pos.z = 0;
    obj->actor =
        BillboardActorScene_AddNewActor(sys->billboardActor, obj->material, FX32_ONE, FX32_ONE, &obj->pos, 31, 0, 0);
    BillboardActorScene_SetActorHidden(sys->billboardActor, obj->actor, &STAGE_OBJ_SHOW);
    return obj;
}

void StageObj_DelObj(StaActObjSys *sys, StageObj *obj) {
    BillboardActorScene_ClearActorMaterial(sys->billboardActor, obj->actor);
    BillboardActorScene_FreeMaterial(sys->billboardActor, obj->material);
    obj->active = FALSE;
}

void StageObj_SetPosition(StaActObjSys *sys, StageObj *obj, VecFx32 *pos) {
    obj->pos.x = pos->x;
    obj->pos.y = pos->y;
    obj->pos.z = pos->z;
    obj->update = TRUE;
}

void StageObj_GetPosition(StaActObjSys *sys, StageObj *obj, VecFx32 *pos) {
    pos->x = obj->pos.x;
    pos->y = obj->pos.y;
    pos->z = obj->pos.z;
}

void StageObj_SetShowFlag(StaActObjSys *sys, StageObj *obj, BOOL show) {
    BillboardActorScene_SetActorHidden(sys->billboardActor, obj->actor, &show);
}
