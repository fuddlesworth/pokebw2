// The ROM names this file fldeff_encount.c.
// The phenomena of effect encounters: the rustling grass, dust clouds, rippling water and shadows of flying Pokémon
// that mark a rare encounter, as 3D models with their sound. The name is the ROM's own, from GFL_HeapAllocate's file
// argument. Function names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "constants/sound.h"
#include "field/effect/effect.h"
#include "field/encounter/encounter.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_controller.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/sound/sound_field_sound.h"

// The effects of the phenomena, the slots of ENCOUNTER_EFFECT_SPECS, in the order of field_effect.h's FLDEFF_ENCOUNT_*
enum {
    ENCOUNTER_SPEC_GRASS,
    ENCOUNTER_SPEC_REALLY_TALL_GRASS,
    ENCOUNTER_SPEC_DUST_CLOUD,
    ENCOUNTER_SPEC_WATER_0,
    ENCOUNTER_SPEC_WATER_1,
    ENCOUNTER_SPEC_FLYING_SHADOW,
    ENCOUNTER_SPEC_COUNT,
};

// The models and animations of one kind of phenomenon. A kind can have variants, such as one per season, whose files
// follow the first at variantStep apart
typedef struct {
    u8 animCount;
    u8 variantCount : 3;
    u8 variantStep : 3;
    u8 bySeason : 1;
    u8 byExterior : 1;
    u16 se;
    u16 mdlId;
    u16 animIds[4];
} EncounterEffectSpec;

typedef struct {
    G3DActor *actor;
    G3DAnimation *anms[4];
    G3DModel *mdl;
} EncounterEffectObj;

typedef struct {
    FieldEffects *effects;
    u32 unk04;
    G3DResource *mdlResource[4];
    G3DResource *animResource[4];
    EncounterEffectObj objs[4];
    EncounterEffectSpec spec;
} FieldEffectEncounter;

// What a phenomenon starts from
typedef struct {
    EncounterSystem *system;
    FieldEffectEncounter *effect;
    MMSystem *actorSystem;
    u32 unk0C;
    u16 x;
    u16 z;
    u32 effectIndex;
    u8 variant;
    VecFx32 pos;
} EncounterTaskParams;

typedef struct {
    u16 unk00;
    // Set while the phenomenon is still, and while it is hidden
    u8 paused;
    u8 hidden;
    EncounterTaskParams params;
    u8 unk2C[8];
    EncounterSystem *system;
} EncounterTask;

static FieldEffectEncounter *EncounterTask_Create(FieldEffects *effects, HeapID heapId, u32 kind);
static void EncounterTask_LoadKind(FieldEffectEncounter *effect, u32 kind);
static void EncounterEffectObj_Create(EncounterEffectObj *obj, FieldEffectEncounter *effect, u8 variant);
static void EncounterEffectObj_Free(EncounterEffectObj *obj, FieldEffectEncounter *effect);
static void EncounterTask_LoadKind0Models(FieldEffectEncounter *effect, EncounterEffectSpec *spec, ArcTool *arc);
static void EncounterTask_LoadModels(FieldEffectEncounter *effect, EncounterEffectSpec *spec, ArcTool *arc);
static void EncounterEffect_FreeResources(FieldEffectEncounter *effect);
static void EncounterTask_Init(FieldEffectTask *task, void *work);
static void EncounterTask_Exit(FieldEffectTask *task, void *work);
static void EncounterTask_Update(FieldEffectTask *task, void *work);
static void EncounterTask_PlaySound(EncounterTask *encounterTask, FieldEffectEncounter *effect);
static void EncounterTask_Draw(FieldEffectTask *task, void *work);

// The volume of the phenomenon's sound by the player's distance, in steps of 5 tiles
static const u8 ENCOUNTER_EFFECT_VOLUMES[4] = { 127, 90, 60, 40 };

// The effect of each kind of phenomenon; the first three are variants of the first effect
static const u8 ENCOUNTER_EFFECT_INDICES[ENCOUNTER_EFFECT_NONE] = {
    ENCOUNTER_SPEC_GRASS,      ENCOUNTER_SPEC_GRASS,   ENCOUNTER_SPEC_GRASS,   ENCOUNTER_SPEC_REALLY_TALL_GRASS,
    ENCOUNTER_SPEC_DUST_CLOUD, ENCOUNTER_SPEC_WATER_0, ENCOUNTER_SPEC_WATER_1, ENCOUNTER_SPEC_FLYING_SHADOW,
};

// clang-format off
static const FieldEffectTaskVTable ENCOUNTER_TASK_VTABLE = {
    sizeof(EncounterTask),
    EncounterTask_Init,
    EncounterTask_Exit,
    EncounterTask_Update,
    EncounterTask_Draw,
};

// clang-format on

// clang-format off
static EncounterEffectSpec ENCOUNTER_EFFECT_SPECS[ENCOUNTER_SPEC_COUNT] = {
    { 1, 3, 4, TRUE, FALSE, SEQ_SE_FLD_70, 60, { 141, 0, 0, 0 } },
    { 1, 1, 4, TRUE, FALSE, SEQ_SE_FLD_70, 68, { 149, 0, 0, 0 } },
    { 2, 1, 1, FALSE, FALSE, SEQ_SE_FLD_73, 76, { 154, 123, 0, 0 } },
    { 1, 1, 2, FALSE, TRUE, SEQ_SE_FLD_71, 72, { 119, 0, 0, 0 } },
    { 1, 1, 1, FALSE, FALSE, SEQ_SE_FLD_71, 74, { 121, 0, 0, 0 } },
    { 3, 1, 1, FALSE, FALSE, SEQ_SE_FLD_72, 75, { 153, 139, 122, 0 } },
};

// clang-format on

void *EncounterTask_CreateGrass(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_GRASS);
}

void *EncounterTask_CreateReallyTallGrass(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_REALLY_TALL_GRASS);
}

void *EncounterTask_CreateDustCloud(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_DUST_CLOUD);
}

void *EncounterTask_CreateWater0(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_WATER_0);
}

void *EncounterTask_CreateWater1(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_WATER_1);
}

void *EncounterTask_CreateFlyingShadow(FieldEffects *effects, HeapID heapId) {
    return EncounterTask_Create(effects, heapId, ENCOUNTER_SPEC_FLYING_SHADOW);
}

void EncounterTask_Delete(FieldEffects *effects, void *data) {
    EncounterEffect_FreeResources(data);
    GFL_HeapFree(data);
}

static FieldEffectEncounter *EncounterTask_Create(FieldEffects *effects, HeapID heapId, u32 kind) {
    FieldEffectEncounter *effect =
        GFL_HeapAllocate(heapId, sizeof(FieldEffectEncounter), TRUE, "fldeff_encount.c", 286);

    effect->effects = effects;
    EncounterTask_LoadKind(effect, kind);
    return effect;
}

static void EncounterTask_LoadKind(FieldEffectEncounter *effect, u32 kind) {
    ArcTool *arc;

    effect->spec = ENCOUNTER_EFFECT_SPECS[kind];
    arc = FieldEffects_GetArc(effect->effects);
    if (kind == ENCOUNTER_SPEC_GRASS) {
        EncounterTask_LoadKind0Models(effect, &effect->spec, arc);
    } else {
        EncounterTask_LoadModels(effect, &effect->spec, arc);
    }
}

static void EncounterEffectObj_Create(EncounterEffectObj *obj, FieldEffectEncounter *effect, u8 variant) {
    int i;

    obj->mdl = GFL_G3DMdlCreate(effect->mdlResource[variant], 0, effect->mdlResource[variant]);
    for (i = 0; i < effect->spec.animCount; i++) {
        obj->anms[i] = GFL_G3DAnimCreate(obj->mdl, effect->animResource[variant * effect->spec.animCount + i], 0);
    }
    obj->actor = GFL_G3DActorCreate(obj->mdl, obj->anms, effect->spec.animCount);
    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DActorBindAnim(obj->actor, i);
    }
}

static void EncounterEffectObj_Free(EncounterEffectObj *obj, FieldEffectEncounter *effect) {
    int i;

    for (i = 0; i < effect->spec.animCount; i++) {
        GFL_G3DAnimFree(obj->anms[i]);
    }
    GFL_G3DActorFree(obj->actor);
    GFL_G3DMdlFree(obj->mdl);
}

// The grass of the first kind: this season's, the next variant's, and the first
static void EncounterTask_LoadKind0Models(FieldEffectEncounter *effect, EncounterEffectSpec *spec, ArcTool *arc) {
    u32 season = FieldEffects_GetSeason(effect->effects);

    effect->mdlResource[0] = GFL_G3DSystemReadArcToolResource(arc, spec->mdlId + season);
    GFL_G3DResourceUploadTexData(effect->mdlResource[0]);
    effect->animResource[0] = GFL_G3DSystemReadArcToolResource(arc, spec->animIds[0] + season);
    EncounterEffectObj_Create(&effect->objs[0], effect, 0);
    season += spec->variantStep;
    effect->mdlResource[1] = GFL_G3DSystemReadArcToolResource(arc, spec->mdlId + season);
    GFL_G3DResourceUploadTexData(effect->mdlResource[1]);
    effect->animResource[1] = GFL_G3DSystemReadArcToolResource(arc, spec->animIds[0] + season);
    EncounterEffectObj_Create(&effect->objs[1], effect, 1);
    effect->mdlResource[2] = GFL_G3DSystemReadArcToolResource(arc, spec->mdlId);
    GFL_G3DResourceUploadTexData(effect->mdlResource[2]);
    effect->animResource[2] = GFL_G3DSystemReadArcToolResource(arc, spec->animIds[0]);
    EncounterEffectObj_Create(&effect->objs[2], effect, 2);
}

static void EncounterTask_LoadModels(FieldEffectEncounter *effect, EncounterEffectSpec *spec, ArcTool *arc) {
    int i;
    int j;
    u32 offset = 0;
    u32 fileOffset;

    if (spec->bySeason) {
        offset = FieldEffects_GetSeason(effect->effects);
    } else if (spec->byExterior) {
        offset = FieldEffects_GetAreaIsExterior(effect->effects);
    }
    for (i = 0; i < spec->variantCount; i++) {
        fileOffset = offset + i * spec->variantStep;
        effect->mdlResource[i] = GFL_G3DSystemReadArcToolResource(arc, spec->mdlId + fileOffset);
        GFL_G3DResourceUploadTexData(effect->mdlResource[i]);
        for (j = 0; j < spec->animCount; j++) {
            effect->animResource[i * spec->animCount + j] =
                GFL_G3DSystemReadArcToolResource(arc, fileOffset + spec->animIds[j]);
        }
        EncounterEffectObj_Create(&effect->objs[i], effect, i);
    }
}

static void EncounterEffect_FreeResources(FieldEffectEncounter *effect) {
    int i;

    for (i = 0; i < effect->spec.variantCount; i++) {
        EncounterEffectObj_Free(&effect->objs[i], effect);
    }
    for (i = 0; i < effect->spec.animCount * effect->spec.variantCount; i++) {
        GFL_G3DResourceFree(effect->animResource[i]);
    }
    for (i = 0; i < effect->spec.variantCount; i++) {
        GFL_G3DResourceFreeTexData(effect->mdlResource[i]);
        GFL_G3DResourceFree(effect->mdlResource[i]);
    }
}

// Start the phenomenon of the given kind on the tile, only on the grid
FieldEffectTask *EncounterTask_Start(EncounterSystem *system, FieldEffects *effects, u16 x, u16 z, fx32 height,
                                     u32 kind) {
    Field *field = FieldEffects_GetField(effects);
    u32 effectIndex;
    FieldEffectEncounter *effect;
    EncounterTaskParams params;

    if (Field_GetResolvedControllerTypeID(field) != FIELD_MAP_CONTROL_TYPE_GRID) {
        return NULL;
    }
    effectIndex = ENCOUNTER_EFFECT_INDICES[kind];
    effect = FieldEffects_GetHandleData(effects, FIELD_EFFECT_ENCOUNTER_GRASS + effectIndex);
    if (effect == NULL) {
        return NULL;
    }
    MI_CpuFill8(&params, 0, sizeof(EncounterTaskParams));
    params.system = system;
    params.effect = effect;
    params.actorSystem = Field_GetActorSystem(field);
    params.x = x;
    params.z = z;
    params.effectIndex = effectIndex;
    if (effectIndex == ENCOUNTER_SPEC_GRASS) {
        params.variant = kind;
    } else {
        params.variant = 0;
    }
    params.pos.x = (x << 16) + FX32_CONST(8);
    params.pos.z = (z << 16) + FX32_CONST(8);
    params.pos.y = height;
    return FieldEffects_TCBCreate(effects, &ENCOUNTER_TASK_VTABLE, NULL, TRUE, &params, 0);
}

void EncounterTask_SetPaused(FieldEffectTask *task, BOOL paused) {
    if (task != NULL) {
        EncounterTask *encounterTask = FieldEffects_GetObjectWork(task);

        encounterTask->paused = paused;
    }
}

void EncounterTask_SetDrawHidden(FieldEffectTask *task, BOOL hidden) {
    if (task != NULL) {
        EncounterTask *encounterTask = FieldEffects_GetObjectWork(task);

        encounterTask->hidden = hidden;
    }
}

static void EncounterTask_Init(FieldEffectTask *task, void *work) {
    EncounterTask *encounterTask = work;
    EncounterTaskParams *params = FieldEffects_GetObjectParam(task);

    encounterTask->system = params->system;
    encounterTask->params = *params;
    FieldEffects_SetObjectPosition(task, &params->pos);
    if (FieldEffects_GetObjectMode(task) == FALSE) {
        encounterTask->unk00 = 1;
    }
    FieldEffects_UpdateObject(task);
}

static void EncounterTask_Exit(FieldEffectTask *task, void *work) {
}

static void EncounterTask_Update(FieldEffectTask *task, void *work) {
    int i;
    EncounterTask *encounterTask = work;
    FieldEffectEncounter *effect = encounterTask->params.effect;

    if (Field_CheckMapLoadFinished(FieldEffects_GetField(effect->effects)) && !encounterTask->paused) {
        EncounterTask_PlaySound(encounterTask, effect);
        for (i = 0; i < effect->spec.animCount; i++) {
            GFL_G3DActorStepAnimFrameLoop(effect->objs[encounterTask->params.variant].actor, i, FX32_ONE);
        }
    }
}

// Play the sound at the start of each loop, quieter the further away the player is
static void EncounterTask_PlaySound(EncounterTask *encounterTask, FieldEffectEncounter *effect) {
    u16 distance = 0;
    fx32 frame;

    GFL_G3DActorGetAnimFrame(effect->objs[encounterTask->params.variant].actor, 0, &frame);
    if (frame == 0 && EffectEncounter_GetSpotDistance(encounterTask->system, &distance)) {
        u8 volume;
        u16 se;
        FieldSound *sound;

        distance /= 5;
        if (distance > 3) {
            distance = 3;
        }
        volume = ENCOUNTER_EFFECT_VOLUMES[distance];
        se = effect->spec.se;
        sound = GameData_GetFieldSoundSystem(encounterTask->system->gameData);
        FieldSound_PlayAmbienceEx(sound, se, volume);
    }
}

static void EncounterTask_Draw(FieldEffectTask *task, void *work) {
    SRTMatrix srt = { { 0, 0, 0 }, { FX32_ONE, FX32_ONE, FX32_ONE } };
    EncounterTask *encounterTask = work;
    FieldEffectEncounter *effect = encounterTask->params.effect;

    if (!encounterTask->hidden) {
        MTX_Identity33_(&srt.rotation);
        FieldEffects_GetObjectPosition(task, &srt.translation);
        GFL_G3DSystemDrawObjBBoxCull(effect->objs[encounterTask->params.variant].actor, &srt);
    }
}
