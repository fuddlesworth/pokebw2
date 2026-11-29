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

struct StageEffect {
    BOOL active;
    u8 ptcWork[0x4800];
    ParticleSystem *ptc;
    StageEffectEmitter emitters[STAGE_EFFECT_EMITTER_MAX];
};

struct StageEffectSystem {
    HeapID heapId;
    StageEffect effects[STAGE_EFFECT_MAX];
};

StageEffectSystem *StageEffect_InitSystem(HeapID heapId);
void StageEffect_TermSystem(StageEffectSystem *sys);
void StageEffect_UpdateSystem(StageEffectSystem *sys);
void StageEffect_DrawSystem(StageEffectSystem *sys);
// Adds an effect with the particle resource of ARCID_MUSICAL's file fileId
StageEffect *StageEffect_AddEffect(StageEffectSystem *sys, u32 fileId);
void StageEffect_DelEffect(StageEffectSystem *sys, StageEffect *effect);
void StageEffect_CreateEmitter(StageEffect *effect, u16 emitterNumber, VecFx32 *pos);
void StageEffect_DeleteEmitter(StageEffect *effect, u16 emitterNumber);
void StageEffect_SetPosition(StageEffect *effect, u16 emitterNumber, VecFx32 *pos);

#endif // POKEBW2_MUSICAL_MUSICAL_STAGE_EFFECT_H
