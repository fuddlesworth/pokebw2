// The ROM names this file sta_act_effect.c.
#include "types.h"
#include "constants/arc.h"
#include "gfl/g3d/g3d_particle.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "musical/musical_stage_effect.h"

// Overlay 209's sta_act_effect.c: the stage's particle effects

StageEffectSystem *StageEffect_InitSystem(HeapID heapId) {
    u8 i;
    StageEffectSystem *sys = GFL_HeapAllocate(heapId, sizeof(StageEffectSystem), FALSE, "sta_act_effect.c", 76);

    sys->heapId = heapId;
    Particle_Init(heapId);
    for (i = 0; i < STAGE_EFFECT_MAX; i++) {
        sys->effects[i].active = FALSE;
    }
    return sys;
}

void StageEffect_TermSystem(StageEffectSystem *sys) {
    u8 i;

    for (i = 0; i < STAGE_EFFECT_MAX; i++) {
        if (sys->effects[i].active == TRUE) {
            StageEffect_DelEffect(sys, &sys->effects[i]);
        }
    }
    Particle_Free();
    GFL_HeapFree(sys);
}

void StageEffect_UpdateSystem(StageEffectSystem *sys) {
    Particle_UpdateAll();
}

void StageEffect_DrawSystem(StageEffectSystem *sys) {
    Particle_DrawAll();
}

StageEffect *StageEffect_AddEffect(StageEffectSystem *sys, u32 fileId) {
    u8 i;
    StageEffect *effect = NULL;
    void *res;

    for (i = 0; i < STAGE_EFFECT_MAX; i++) {
        if (sys->effects[i].active == FALSE) {
            effect = &sys->effects[i];
        }
    }
    effect->ptc = Particle_CreateSystem(effect->ptcWork, sizeof(effect->ptcWork), FALSE, sys->heapId);
    res = Particle_ReadResource(ARCID_MUSICAL, fileId, sys->heapId);
    Particle_SetResource(effect->ptc, res, FALSE, GFL_VBlankGetTCBManager());
    for (i = 0; i < STAGE_EFFECT_EMITTER_MAX; i++) {
        effect->emitters[i].emitter = NULL;
    }
    effect->active = TRUE;
    return effect;
}

void StageEffect_DelEffect(StageEffectSystem *sys, StageEffect *effect) {
    effect->active = FALSE;
    Particle_DeleteAllEmitters(effect->ptc);
    Particle_DeleteSystem(effect->ptc);
}

void StageEffect_CreateEmitter(StageEffect *effect, u16 emitterNumber, VecFx32 *pos) {
    SPLEmitter *emitter = Particle_CreateEmitter(effect->ptc, emitterNumber, pos);

    if (emitter == NULL || emitterNumber < STAGE_EFFECT_EMITTER_MAX) {
        effect->emitters[emitterNumber].emitter = emitter;
        VEC_Set(&effect->emitters[emitterNumber].pos, pos->x, pos->y, pos->z);
    }
}

void StageEffect_DeleteEmitter(StageEffect *effect, u16 emitterNumber) {
    if (effect->emitters[emitterNumber].emitter != NULL) {
        Particle_DeleteEmitter(effect->ptc, effect->emitters[emitterNumber].emitter);
    }
}

void StageEffect_SetPosition(StageEffect *effect, u16 emitterNumber, VecFx32 *pos) {
    if (effect->emitters[emitterNumber].emitter != NULL) {
        ParticleEmitter_SetPosition(effect->emitters[emitterNumber].emitter, pos);
    }
}
