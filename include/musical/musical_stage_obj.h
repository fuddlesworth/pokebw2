#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_OBJ_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_OBJ_H

// Overlay 209's sta_act_obj.c: the stage's objects, billboard actors that scroll with the stage

#include "types.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

typedef struct {
    BOOL active;
    // Whether its actor needs its position again
    BOOL update;
    VecFx32 pos;
    u32 material;
    u32 actor;
} StageObj;

struct StageObjSystem {
    HeapID heapId;
    // How far the stage has scrolled, in pixels
    u16 scroll;
    BillboardActorScene *billboardActor;
    StageObj objs[5];
};

StageObjSystem *StageObj_InitSystem(HeapID heapId, BillboardActorScene *billboardActor);
void StageObj_TermSystem(StageObjSystem *sys);
void StageObj_UpdateSystem(StageObjSystem *sys);
void StageObj_SetScrollOffset(StageObjSystem *sys, u16 scroll);
// The id is not used, and the actor is made with the slot's material, which nothing in this file sets
StageObj *StageObj_AddObj(StageObjSystem *sys, u16 objId);
void StageObj_DelObj(StageObjSystem *sys, StageObj *obj);
void StageObj_SetPosition(StageObjSystem *sys, StageObj *obj, VecFx32 *pos);
void StageObj_GetPosition(StageObjSystem *sys, StageObj *obj, VecFx32 *pos);
void StageObj_SetShowFlag(StageObjSystem *sys, StageObj *obj, BOOL show);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_OBJ_H
