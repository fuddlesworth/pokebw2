// The ROM names this file fld_exp_obj.c.
// The field's expansion objects: up to four scenes of 3D actors that zones such as gyms add, each actor with a
// matrix, a flag that hides it and its animations' playback. The name is the ROM's own, from GFL_HeapAllocate's file
// argument. The functions' names are swan's (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), except
// FieldExpObjAnim_SetFrameStep, FieldExpObj_SetActorCulling, FieldExpObj_IsActorHidden, FieldExpObj_SetSceneFrameStep,
// FieldExpObjAnim_IsPaused, FieldExpObj_GetAnimFrame and FieldExpObjAnim_GetLastFrame, which are ours, guessed from
// what they do, as is gEnterBuildingLCDConfig. The code was first written by mariano54 on their parallel-decomp branch.
#include "types.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nnsys/g3d.h"
#include "struct_decls.h"

#define FIELD_EXP_OBJ_SCENE_MAX 4

// The playback of one of an actor's animations
struct FieldExpObjAnim {
    u8 paused;
    u8 looped;
    // Whether the animation is bound to the actor
    u8 active;
    fx32 frameStep;
    // What the last step returned: FALSE once an animation that doesn't loop has reached its end
    BOOL playing;
    // The actor's animation, from GFL_G3DActorGetAnim
    G3DAnimation *anm;
};

typedef struct {
    int count;
    FieldExpObjAnim *anms;
} FieldExpObjAnimSet;

typedef struct {
    // Whether FieldExpObj_Draw culls the actor by its bounding box
    BOOL cullByBBox;
    BOOL hidden;
    SRTMatrix matrix;
} FieldExpObjActor;

typedef struct {
    BOOL active;
    FieldExpObjActor *actors;
    FieldExpObjAnimSet *animSets;
    // The scene's index in the G3D manager
    u16 scene;
    u16 actorCount;
} FieldExpObjScene;

struct FieldExpObjSystem {
    u32 heapId;
    G3DManager *g3d;
    FieldExpObjScene scenes[FIELD_EXP_OBJ_SCENE_MAX];
};

static void FieldExpObj_AllocAnimSet(FieldExpObjAnimSet *set, int count, u32 heapId);

// The LCD setup of field_transition.c's building entrance effect, which the ROM has in this file's .rodata
const BGSystemLCDConfig gEnterBuildingLCDConfig = { GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BGMODE_0, GX_BG0_AS_3D };

FieldExpObjSystem *FieldExpObj_Create(u32 resourceLimit, u32 actorLimit, u32 heapId) {
    FieldExpObjSystem *system = GFL_HeapAllocate(heapId, sizeof(FieldExpObjSystem), TRUE, "fld_exp_obj.c", 76);

    system->g3d = GFL_G3DManagerCreate(resourceLimit, actorLimit, heapId);
    system->heapId = heapId;
    return system;
}

void FieldExpObj_Free(FieldExpObjSystem *system) {
    u16 i;

    for (i = 0; i < FIELD_EXP_OBJ_SCENE_MAX; i++) {
        if (system->scenes[i].active) {
            FieldExpObj_FreeScene(system, i);
        }
    }
    GFL_G3DManagerFree(system->g3d);
    GFL_HeapFree(system);
}

void FieldExpObj_AddScene(FieldExpObjSystem *system, const G3DSceneSetup *setup, u16 scene) {
    u16 sceneId = GFL_G3DManagerNewSceneFast(system->g3d, setup);
    FieldExpObjActor *actors;
    u16 actorCount;
    u16 i;
    int j;
    FieldExpObjAnimSet *set;
    G3DActor *g3dActor;

    actorCount = setup->actorCount;
    system->scenes[scene].actorCount = actorCount;
    system->scenes[scene].active = TRUE;
    system->scenes[scene].scene = sceneId;
    actors = GFL_HeapAllocate(system->heapId, actorCount * sizeof(FieldExpObjActor), TRUE, "fld_exp_obj.c", 139);
    system->scenes[scene].actors = actors;
    system->scenes[scene].animSets =
        GFL_HeapAllocate(system->heapId, actorCount * sizeof(FieldExpObjAnimSet), TRUE, "fld_exp_obj.c", 142);
    for (i = 0; i < actorCount; i++) {
        FieldExpObj_AllocAnimSet(&system->scenes[scene].animSets[i], setup->actors[i].animationCount, system->heapId);
        actors[i].matrix.scale.x = FX32_ONE;
        actors[i].matrix.scale.y = FX32_ONE;
        actors[i].matrix.scale.z = FX32_ONE;
        MTX_Identity33_(&actors[i].matrix.rotation);
        actors[i].matrix.translation.x = 0;
        actors[i].matrix.translation.y = 0;
        actors[i].matrix.translation.z = 0;
        actors[i].cullByBBox = FALSE;
        actors[i].hidden = FALSE;
        g3dActor = FieldExpObj_GetActor(system, scene, i);
        set = &system->scenes[scene].animSets[i];
        for (j = 0; j < set->count; j++) {
            set->anms[j].anm = GFL_G3DActorGetAnim(g3dActor, j);
        }
    }
}

void FieldExpObj_FreeScene(FieldExpObjSystem *system, u16 scene) {
    u16 i;

    // BUG: The scene's flag is read before the scene is checked against the size of the array
#ifdef BUGFIX
    if (scene < FIELD_EXP_OBJ_SCENE_MAX && system->scenes[scene].active) {
#else
    if (system->scenes[scene].active && scene < FIELD_EXP_OBJ_SCENE_MAX) {
#endif
        for (i = 0; i < system->scenes[scene].actorCount; i++) {
            GFL_HeapFree(system->scenes[scene].animSets[i].anms);
        }
        GFL_HeapFree(system->scenes[scene].animSets);
        GFL_HeapFree(system->scenes[scene].actors);
        GFL_G3DManagerDeleteScene(system->g3d, system->scenes[scene].scene);
        system->scenes[scene].active = FALSE;
    }
}

SRTMatrix *FieldExpObj_GetActorMatrixPtr(FieldExpObjSystem *system, u16 scene, u16 actor) {
    // BUG: The scene's flag is read before the scene is checked against the size of the array
#ifdef BUGFIX
    if (scene >= FIELD_EXP_OBJ_SCENE_MAX) {
        return NULL;
    }
    if (!system->scenes[scene].active) {
        return NULL;
    }
#else
    if (!system->scenes[scene].active) {
        return NULL;
    }
    if (scene >= FIELD_EXP_OBJ_SCENE_MAX) {
        return NULL;
    }
#endif
    return &system->scenes[scene].actors[actor].matrix;
}

void FieldExpObj_SetActorCulling(FieldExpObjSystem *system, u16 scene, u16 actor, BOOL cullByBBox) {
    system->scenes[scene].actors[actor].cullByBBox = cullByBBox;
}

void FieldExpObj_SetActorHidden(FieldExpObjSystem *system, u16 scene, u16 actor, BOOL hidden) {
    system->scenes[scene].actors[actor].hidden = hidden;
}

BOOL FieldExpObj_IsActorHidden(FieldExpObjSystem *system, u16 scene, u16 actor) {
    return system->scenes[scene].actors[actor].hidden;
}

G3DActor *FieldExpObj_GetActor(FieldExpObjSystem *system, u16 scene, u16 actor) {
    u16 first;

    // BUG: The scene's flag is read before the scene is checked against the size of the array
#ifdef BUGFIX
    if (scene >= FIELD_EXP_OBJ_SCENE_MAX) {
        return NULL;
    }
    if (!system->scenes[scene].active) {
        return NULL;
    }
#else
    if (!system->scenes[scene].active) {
        return NULL;
    }
    if (scene >= FIELD_EXP_OBJ_SCENE_MAX) {
        return NULL;
    }
#endif
    first = GFL_G3DManagerGetSceneFirstActorIdx(system->g3d, system->scenes[scene].scene);
    return GFL_G3DManagerGetActor(system->g3d, first + actor);
}

void FieldExpObj_SetSceneFrameStep(FieldExpObjSystem *system, u16 scene, fx32 frameStep) {
    if (system->scenes[scene].active == TRUE) {
        u8 i;
        int actorCount = GFL_G3DSceneGetNodeActorCount(system->g3d, system->scenes[scene].scene);

        for (i = 0; i < actorCount; i++) {
            u8 j;
            int animCount;

            // The actor is fetched and not used
            FieldExpObj_GetActor(system, scene, i);
            animCount = system->scenes[scene].animSets[i].count;
            for (j = 0; j < animCount; j++) {
                if (system->scenes[scene].animSets[i].anms[j].active) {
                    FieldExpObjAnim_SetFrameStep(&system->scenes[scene].animSets[i].anms[j], frameStep);
                }
            }
        }
    }
}

void FieldExpObj_Draw(FieldExpObjSystem *system) {
    u8 i;

    for (i = 0; i < FIELD_EXP_OBJ_SCENE_MAX; i++) {
        if (system->scenes[i].active == TRUE) {
            u8 j;
            int firstActor = GFL_G3DManagerGetSceneFirstActorIdx(system->g3d, system->scenes[i].scene);
            int actorCount = GFL_G3DSceneGetNodeActorCount(system->g3d, system->scenes[i].scene);

            for (j = 0; j < actorCount; j++) {
                if (!system->scenes[i].actors[j].hidden) {
                    G3DActor *g3dActor = GFL_G3DManagerGetActor(system->g3d, firstActor + j);

                    if (system->scenes[i].actors[j].cullByBBox) {
                        GFL_G3DSystemDrawObjBBoxCull(g3dActor, &system->scenes[i].actors[j].matrix);
                    } else {
                        GFL_G3DSystemDrawObj(g3dActor, &system->scenes[i].actors[j].matrix);
                    }
                }
            }
        }
    }
}

void FieldExpObj_StepAllAnimations(FieldExpObjSystem *system) {
    u8 i, j, k;
    u16 actorCount;
    int animCount;
    G3DActor *g3dActor;
    FieldExpObjAnim *anm;

    for (i = 0; i < FIELD_EXP_OBJ_SCENE_MAX; i++) {
        if (system->scenes[i].active == TRUE) {
            actorCount = GFL_G3DSceneGetNodeActorCount(system->g3d, system->scenes[i].scene);
            for (j = 0; j < actorCount; j++) {
                g3dActor = FieldExpObj_GetActor(system, i, j);
                animCount = system->scenes[i].animSets[j].count;
                for (k = 0; k < animCount; k++) {
                    anm = &system->scenes[i].animSets[j].anms[k];
                    if (anm->active && !anm->paused) {
                        if (anm->looped) {
                            anm->playing = GFL_G3DActorStepAnimFrameLoop(g3dActor, k, anm->frameStep);
                        } else {
                            anm->playing = GFL_G3DActorStepAnimFrame(g3dActor, k, anm->frameStep);
                        }
                    }
                }
            }
        }
    }
}

static void FieldExpObj_AllocAnimSet(FieldExpObjAnimSet *set, int count, u32 heapId) {
    int i;
    FieldExpObjAnim *anms = GFL_HeapAllocate(heapId, count * sizeof(FieldExpObjAnim), TRUE, "fld_exp_obj.c", 463);

    set->anms = anms;
    set->count = count;
    for (i = 0; i < count; i++) {
        anms[i].paused = FALSE;
        anms[i].looped = TRUE;
        anms[i].active = FALSE;
        anms[i].frameStep = FX32_ONE;
    }
}

FieldExpObjAnim *FieldExpObj_GetAnimInfo(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm) {
    FieldExpObjAnim *anms;

    if (!system->scenes[scene].active) {
        return NULL;
    }
    if (actor >= system->scenes[scene].actorCount) {
        return NULL;
    }
    anms = system->scenes[scene].animSets[actor].anms;
    if (anm >= system->scenes[scene].animSets[actor].count) {
        return NULL;
    }
    return &anms[anm];
}

void FieldExpObjAnim_SetFrameStep(FieldExpObjAnim *anm, fx32 step) {
    anm->frameStep = step;
}

void FieldExpObjAnim_SetPaused(FieldExpObjAnim *anm, u8 paused) {
    anm->paused = paused;
}

u8 FieldExpObjAnim_IsPaused(FieldExpObjAnim *anm) {
    return anm->paused;
}

void FieldExpObjAnim_SetLooped(FieldExpObjAnim *anm, u8 looped) {
    anm->looped = looped;
}

BOOL FieldExpObjAnim_IsPlaybackFinished(FieldExpObjAnim *anm) {
    return !anm->playing;
}

void FieldExpObj_SetAnimFrame(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm, fx32 frame) {
    // The frame is copied into a local, whose address is passed
    fx32 value = frame;

    GFL_G3DActorSetAnimFrame(FieldExpObj_GetActor(system, scene, actor), anm, &value);
}

fx32 FieldExpObj_GetAnimFrame(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm) {
    fx32 frame;

    GFL_G3DActorGetAnimFrame(FieldExpObj_GetActor(system, scene, actor), anm, &frame);
    return frame;
}

void FieldExpObj_SetAnim(FieldExpObjSystem *system, u16 scene, u16 actor, u16 anm, BOOL bind) {
    G3DActor *g3dActor = FieldExpObj_GetActor(system, scene, actor);
    FieldExpObjAnim *info = FieldExpObj_GetAnimInfo(system, scene, actor, anm);

    if (info != NULL) {
        if (bind) {
            if (info->active) {
                return;
            }
            GFL_G3DActorBindAnim(g3dActor, anm);
        } else {
            if (!info->active) {
                return;
            }
            GFL_G3DActorUnbindAnim(g3dActor, anm);
        }
        info->active = bind;
    }
}

fx32 FieldExpObjAnim_GetLastFrame(FieldExpObjAnim *anm) {
    return NNS_G3dAnmObjGetNumFrame(GFL_G3DAnimGetRenderObj(anm->anm)) - FX32_ONE;
}

void LoadFieldExpandObjData(FieldExpObjSystem *system, const G3DSceneSetup *setup, u16 scene) {
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(setup->resources->arcId, HEAPID_TAIL((HeapID)system->heapId));
    u16 sceneId = GFL_G3DManagerNewSceneFastEx(system->g3d, setup, arc);
    FieldExpObjActor *actors;
    u16 actorCount;
    u16 i;
    int j;
    FieldExpObjAnimSet *set;
    G3DActor *g3dActor;

    GFL_ArcToolFree(arc);
    actorCount = setup->actorCount;
    system->scenes[scene].actorCount = actorCount;
    system->scenes[scene].active = TRUE;
    system->scenes[scene].scene = sceneId;
    actors = GFL_HeapAllocate(system->heapId, actorCount * sizeof(FieldExpObjActor), TRUE, "fld_exp_obj.c", 632);
    system->scenes[scene].actors = actors;
    system->scenes[scene].animSets =
        GFL_HeapAllocate(system->heapId, actorCount * sizeof(FieldExpObjAnimSet), TRUE, "fld_exp_obj.c", 635);
    for (i = 0; i < actorCount; i++) {
        FieldExpObj_AllocAnimSet(&system->scenes[scene].animSets[i], setup->actors[i].animationCount, system->heapId);
        actors[i].matrix.scale.x = FX32_ONE;
        actors[i].matrix.scale.y = FX32_ONE;
        actors[i].matrix.scale.z = FX32_ONE;
        MTX_Identity33_(&actors[i].matrix.rotation);
        actors[i].matrix.translation.x = 0;
        actors[i].matrix.translation.y = 0;
        actors[i].matrix.translation.z = 0;
        actors[i].cullByBBox = FALSE;
        actors[i].hidden = FALSE;
        g3dActor = FieldExpObj_GetActor(system, scene, i);
        set = &system->scenes[scene].animSets[i];
        for (j = 0; j < set->count; j++) {
            set->anms[j].anm = GFL_G3DActorGetAnim(g3dActor, j);
        }
    }
}
