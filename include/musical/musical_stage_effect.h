#ifndef POKEBW2_MUSICAL_MUSICAL_STAGE_EFFECT_H
#define POKEBW2_MUSICAL_MUSICAL_STAGE_EFFECT_H

// Overlay 209's sta_act_effect.c: the stage's particle effects, each a particle system with up to four emitters

#include "types.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

#define STAGE_EFFECT_MAX 8
#define STAGE_EFFECT_EMITTER_MAX 4

typedef struct {
    SPLEmitter *emitter;
    VecFx32 pos;
} StageEffectEmitter;

struct StaActEffect {
    BOOL active;
    u8 ptcWork[0x4800];
    ParticleSystem *ptc;
    StageEffectEmitter emitters[STAGE_EFFECT_EMITTER_MAX];
};

struct StaActEffectSys {
    HeapID heapId;
    StaActEffect effects[STAGE_EFFECT_MAX];
};

StaActEffectSys *StageEffect_InitSystem(HeapID heapId);
void StageEffect_TermSystem(StaActEffectSys *sys);
void StageEffect_UpdateSystem(StaActEffectSys *sys);
void StageEffect_DrawSystem(StaActEffectSys *sys);
// Adds an effect with the particle resource of ARCID_MUSICAL's file fileId
StaActEffect *StageEffect_AddEffect(StaActEffectSys *sys, u32 fileId);
void StageEffect_DelEffect(StaActEffectSys *sys, StaActEffect *effect);
void StageEffect_CreateEmitter(StaActEffect *effect, u16 emitterNumber, VecFx32 *pos);
void StageEffect_DeleteEmitter(StaActEffect *effect, u16 emitterNumber);
void StageEffect_SetPosition(StaActEffect *effect, u16 emitterNumber, VecFx32 *pos);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_EFFECT_H
