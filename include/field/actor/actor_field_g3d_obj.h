#ifndef POKEBW2_FIELD_ACTOR_ACTOR_FIELD_G3D_OBJ_H
#define POKEBW2_FIELD_ACTOR_ACTOR_FIELD_G3D_OBJ_H

// The field's 3D objects: groups of resources and objects made from them. Names and layouts from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The archives and files of a resource group
typedef struct {
    ArcTool *mdlArc;
    ArcTool *texArc;
    ArcTool *animArc;
    u16 mdlDataID;
    u16 texDataID;
    u16 animDataIDs[8];
    u8 animCount;
} FieldG3DObjResourceRequest;

u16 FieldG3DObjSystem_AddResourceGroup(FieldG3DObjSystem *sys, FieldG3DObjResourceRequest *req, BOOL preloadTextures);
u16 FieldG3DObjSystem_AddResourceGroupCore(FieldG3DObjSystem *sys, FieldG3DObjResourceRequest *req,
                                           BOOL preloadTextures, FieldColorPostFX *postFx);
void FieldG3DObjSystem_FreeResourceGroup(FieldG3DObjSystem *sys, u16 resourceGroupIdx);
u16 FieldG3DObjSystem_AddObj(FieldG3DObjSystem *sys, u16 resourceGroupIdx, u16 modelIdxInResource, const VecFx32 *pos);
void FieldG3DObjSystem_FreeObj(FieldG3DObjSystem *sys, u16 objIdx);
SRTMatrix *FieldG3DObjSystem_GetObjTransform(FieldG3DObjSystem *sys, u16 objIdx);
void FieldG3DObjSystem_SetObjPosition(FieldG3DObjSystem *sys, u16 objIdx, const VecFx32 *pos);
// The frame of one of the object's animations
void FieldG3DObjSystem_SetAnimFrame(FieldG3DObjSystem *sys, u16 objIdx, int animIdx, fx32 frame);
fx32 FieldG3DObjSystem_GetAnimFrame(FieldG3DObjSystem *sys, u16 objIdx, u32 animIdx);
// Hide the object, or not
void FieldG3DObjSystem_SetObjectHidden(FieldG3DObjSystem *sys, u16 objIdx, BOOL hidden);
// TRUE until the object's animation ends
BOOL FieldG3DObjSystem_StepObjAnim(FieldG3DObjSystem *sys, u16 objIdx, fx32 addend);
BOOL FieldG3DObjSystem_StepObjAnimLoop(FieldG3DObjSystem *sys, u16 objIdx, fx32 addend);
// Leave the object out of FieldG3DObjSystem_Draw, for its owner to draw with FieldG3DObjSystem_DrawObj, or not
void FieldG3DObjSystem_SetObjectManualDraw(FieldG3DObjSystem *sys, u16 objIdx, BOOL flag);
void FieldG3DObjSystem_DrawObj(FieldG3DObjSystem *sys, u16 objIdx);
// A flag of the object that its owner sets, and its value
void FieldG3DObjSystem_SetObjectRedrawFlag(FieldG3DObjSystem *sys, u16 objIdx, BOOL value);
u32 FieldG3DObjSystem_GetObjectRedrawFlag(FieldG3DObjSystem *sys, u16 objIdx);
void FieldG3DObjResourceRequest_Clear(FieldG3DObjResourceRequest *req);
void FieldG3DObjResourceRequest_SetModel(FieldG3DObjResourceRequest *req, ArcTool *arc, u16 dataId);
void FieldG3DObjResourceRequest_SetAnimArc(FieldG3DObjResourceRequest *req, ArcTool *arc);
void FieldG3DObjResourceRequest_AddAnim(FieldG3DObjResourceRequest *req, u16 dataId);
FieldG3DObjSystem *FieldG3DObjSystem_Create(HeapID heapId, u16 resourceGroupCount, u16 objCount);
void FieldG3DObjSystem_Free(FieldG3DObjSystem *sys);
void FieldG3DObjSystem_SetupResources(FieldG3DObjSystem *sys);
void FieldG3DObjSystem_Draw(FieldG3DObjSystem *sys);
void FieldG3DObjSystem_SetColorPostFX(FieldG3DObjSystem *sys, FieldColorPostFX *postFx);

#endif // POKEBW2_FIELD_ACTOR_ACTOR_FIELD_G3D_OBJ_H
