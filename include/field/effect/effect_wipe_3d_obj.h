#ifndef POKEBW2_FIELD_EFFECT_EFFECT_WIPE_3D_OBJ_H
#define POKEBW2_FIELD_EFFECT_EFFECT_WIPE_3D_OBJ_H

// Overlay 36's fld_wipe_3dobj.c: the sphere model of field_flash.c's darkness, and the script commands that play a
// field effect

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The sphere, drawn around the camera at a scale, with an alpha from 0 to 31
FieldFlashG3D *FieldFlashG3D_Create(HeapID heapId);
void FieldFlashG3D_Free(FieldFlashG3D *flash);
void FieldFlashG3D_Draw(FieldFlashG3D *flash, fx32 scale, u32 alpha);
BOOL ScriptCommand_FieldWipe3dobj_PlayFieldEffect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldWipe3dobj_PlayHMCutInEffect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldWipe3dobj_PlayAlderFlyEffect(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldWipe3dobj_FieldEffect(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_EFFECT_EFFECT_WIPE_3D_OBJ_H
