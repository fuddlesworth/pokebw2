#ifndef POKEBW2_FIELD_MAP_MAP_EXPANSION_OBJ_H
#define POKEBW2_FIELD_MAP_MAP_EXPANSION_OBJ_H

#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The field's expansion objects: 3D models that zones such as gyms add, in scenes of actors with animations

void LoadFieldExpandObjData(FieldExpObjSystem *system, const G3DSceneSetup *setup, u16 scene);
void FieldExpObj_AddScene(FieldExpObjSystem *system, const G3DSceneSetup *setup, u16 scene);
void FieldExpObj_FreeScene(FieldExpObjSystem *system, u16 scene);
void FieldExpObj_StepAllAnimations(FieldExpObjSystem *system);
G3DActor *FieldExpObj_GetActor(FieldExpObjSystem *system, u16 scene, u16 actor);
SRTMatrix *FieldExpObj_GetActorMatrixPtr(FieldExpObjSystem *system, u16 scene, u16 actor);
void FieldExpObj_SetActorHidden(FieldExpObjSystem *system, u16 scene, u16 actor, BOOL hidden);
// Sets whether FieldExpObj_Draw culls an actor by its bounding box
void FieldExpObj_SetActorCulling(FieldExpObjSystem *system, u16 scene, u16 actor, BOOL cullByBBox);
// Sets the frame step of the animations of every actor of a scene
void FieldExpObj_SetSceneFrameStep(FieldExpObjSystem *system, u16 scene, fx32 frameStep);
BOOL FieldExpObj_IsActorHidden(FieldExpObjSystem *system, u16 scene, u16 actor);
FieldExpObjAnim *FieldExpObj_GetAnimInfo(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm);
// Binds an animation to its actor, or unbinds it
void FieldExpObj_SetAnim(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm, BOOL bind);
void FieldExpObj_SetAnimFrame(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm, fx32 frame);

// Sets the frames the animation advances per step (swan names the field FrameStep)
void FieldExpObjAnim_SetFrameStep(FieldExpObjAnim *anm, fx32 step);
void FieldExpObjAnim_SetPaused(FieldExpObjAnim *anm, u8 paused);
u8 FieldExpObjAnim_IsPaused(FieldExpObjAnim *anm);
void FieldExpObjAnim_SetLooped(FieldExpObjAnim *anm, u8 looped);
BOOL FieldExpObjAnim_IsPlaybackFinished(FieldExpObjAnim *anm);
fx32 FieldExpObj_GetAnimFrame(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm);
fx32 FieldExpObjAnim_GetLastFrame(FieldExpObjAnim *anm);
FieldExpObjSystem *FieldExpObj_Create(u32 resourceLimit, u32 actorLimit, u32 heapId);
void FieldExpObj_Free(FieldExpObjSystem *system);
void FieldExpObj_Draw(FieldExpObjSystem *system);

// The screen of the building entrance's effect, which shows the captured screen on the main screen's BG 2 in mode 5.
// Only field_transition.c refers to it
extern const BGSystemLCDConfig gEnterBuildingLCDConfig;

#endif // POKEBW2_FIELD_MAP_MAP_EXPANSION_OBJ_H
