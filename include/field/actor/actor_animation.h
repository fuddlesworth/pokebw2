#ifndef POKEBW2_FIELD_ACTOR_ACTOR_ANIMATION_H
#define POKEBW2_FIELD_ACTOR_ACTOR_ANIMATION_H

#include "types.h"
#include "field/map/map_function.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"
#include "system/game/game_event.h"

// Function names from swan.
// Only the fields needed by the current C accessors are known.
struct FieldActorAnimProc {
    FieldActor *actor;
    u8 curveBuffer[0x180]; // where the animation's curve is loaded
    G3DCurve *curve;
    FieldAsyncProc *asyncProc;
    VecFx32 pos;
    u8 unk198;
    u8 animation;
    u8 isPlaying;
    u8 unk19b;
    HeapID heapId;
};

FieldActorAnimProc *FieldActorAnimProc_Create(Field *field, u16 actorId, const VecFx32 *pos, HeapID heapId);
void FieldActorAnimProc_Free(FieldActorAnimProc *proc);
void FieldActorAnimProc_Play(FieldActorAnimProc *proc, u16 animation);
BOOL FieldActorAnimProc_IsFinished(FieldActorAnimProc *proc);
void FieldActorAnimProc_Update(FieldAsyncProc *asyncProc, Field *field, void *data);
void FieldActorAnimProc_Draw(FieldAsyncProc *asyncProc, Field *field, void *data);
void FieldActorAnimProc_CommitTransform(G3DCurve *curve, FieldActor *actor, VecFx32 *pos);
BOOL ScriptCommand_FieldActorAnimation_ActorAnimationInit(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActorAnimation_ActorAnimationFree(VM *vm, FieldScriptEnv *env);
BOOL ScriptCommand_FieldActorAnimation_ActorAnimationPlay(VM *vm, FieldScriptEnv *env);
GameEventReturnCode EventActorAnimProcWait_Callback(GameEvent *event, u32 *state, void *data);
BOOL ScriptCommand_FieldActorAnimation_ActorAnimationWait(VM *vm, FieldScriptEnv *env);

#endif // POKEBW2_FIELD_ACTOR_ACTOR_ANIMATION_H
