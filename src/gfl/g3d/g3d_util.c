#include "types.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"

#define G3D_MANAGER_SCENE_MAX 64
#define G3D_MANAGER_SCENE_NONE 0xffff

// What an actor loaded a copy of, as its model's resource was already taken, and frees with it
#define G3D_ACTOR_OWN_MODEL (1 << 0)
#define G3D_ACTOR_OWN_TEXTURE (1 << 1)

typedef struct {
    u16 firstResource;
    u16 resourceCount;
    u16 firstActor;
    u16 actorCount;
} G3DScene;

struct G3DManager {
    G3DResource **resources;
    // Whether an actor has taken each resource
    u8 *resourceUsed;
    u16 resourceLimit;
    G3DActor **actors;
    u8 *actorFlags;
    u16 actorLimit;
    G3DScene scenes[G3D_MANAGER_SCENE_MAX];
    HeapID heapId;
};

static void GFL_G3DManagerLoadResources(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId);
static void GFL_G3DManagerProcessArcLoadRequest(G3DManager *manager, u16 scene, const G3DSceneSetup *setup,
                                                HeapID heapId, ArcTool *arc);
static void GFL_G3DManagerFreeSceneResources(G3DManager *manager, u16 scene);
static void GFL_G3DManagerLoadActors(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId);
static void GFL_G3DManagerLoadActorsFast(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId);
static void GFL_G3DManagerFreeSceneActors(G3DManager *manager, u16 scene);

G3DManager *GFL_G3DManagerCreate(u16 resourceLimit, u16 actorLimit, HeapID heapId) {
    G3DManager *manager = GFL_HeapAllocate(heapId, sizeof(G3DManager), TRUE, "g3d_util.c", 92);
    int i;

    manager->heapId = heapId;
    manager->resources = GFL_HeapAllocate(heapId, resourceLimit * sizeof(G3DResource *), TRUE, "g3d_util.c", 97);
    manager->resourceUsed = GFL_HeapAllocate(heapId, resourceLimit, TRUE, "g3d_util.c", 98);
    manager->resourceLimit = resourceLimit;
    for (i = 0; i < resourceLimit; i++) {
        manager->resourceUsed[i] = FALSE;
    }
    manager->actors = GFL_HeapAllocate(heapId, actorLimit * sizeof(G3DActor *), TRUE, "g3d_util.c", 105);
    manager->actorFlags = GFL_HeapAllocate(heapId, actorLimit, TRUE, "g3d_util.c", 106);
    manager->actorLimit = actorLimit;
    for (i = 0; i < actorLimit; i++) {
        manager->actorFlags[i] = 0;
    }
    for (i = 0; i < G3D_MANAGER_SCENE_MAX; i++) {
        manager->scenes[i].firstResource = G3D_MANAGER_SCENE_NONE;
        manager->scenes[i].resourceCount = G3D_MANAGER_SCENE_NONE;
        manager->scenes[i].firstActor = G3D_MANAGER_SCENE_NONE;
        manager->scenes[i].actorCount = G3D_MANAGER_SCENE_NONE;
    }
    return manager;
}

void GFL_G3DManagerFree(G3DManager *manager) {
    GFL_HeapFree(manager->actorFlags);
    GFL_HeapFree(manager->actors);
    GFL_HeapFree(manager->resourceUsed);
    GFL_HeapFree(manager->resources);
    GFL_HeapFree(manager);
}

u16 GFL_G3DManagerNewScene(G3DManager *manager, const G3DSceneSetup *setup) {
    u16 firstResource = 0;
    u16 firstActor = 0;
    int i;

    for (i = 0; i < G3D_MANAGER_SCENE_MAX; i++) {
        if (manager->scenes[i].firstResource == G3D_MANAGER_SCENE_NONE) {
            manager->scenes[i].firstResource = firstResource;
            manager->scenes[i].resourceCount = setup->resourceCount;
            manager->scenes[i].firstActor = firstActor;
            manager->scenes[i].actorCount = setup->actorCount;
            GFL_G3DManagerLoadResources(manager, i, setup, manager->heapId);
            GFL_G3DManagerLoadActors(manager, i, setup, manager->heapId);
            return i;
        }
        firstResource = manager->scenes[i].firstResource + manager->scenes[i].resourceCount;
        firstActor = manager->scenes[i].firstActor + manager->scenes[i].actorCount;
    }
    return G3D_MANAGER_SCENE_NONE;
}

u16 GFL_G3DManagerNewSceneFast(G3DManager *manager, const G3DSceneSetup *setup) {
    u16 firstResource = 0;
    u16 firstActor = 0;
    int i;

    for (i = 0; i < G3D_MANAGER_SCENE_MAX; i++) {
        if (manager->scenes[i].firstResource == G3D_MANAGER_SCENE_NONE) {
            manager->scenes[i].firstResource = firstResource;
            manager->scenes[i].resourceCount = setup->resourceCount;
            manager->scenes[i].firstActor = firstActor;
            manager->scenes[i].actorCount = setup->actorCount;
            GFL_G3DManagerLoadResources(manager, i, setup, manager->heapId);
            GFL_G3DManagerLoadActorsFast(manager, i, setup, manager->heapId);
            return i;
        }
        firstResource = manager->scenes[i].firstResource + manager->scenes[i].resourceCount;
        firstActor = manager->scenes[i].firstActor + manager->scenes[i].actorCount;
    }
    return G3D_MANAGER_SCENE_NONE;
}

u16 GFL_G3DManagerNewSceneFastEx(G3DManager *manager, const G3DSceneSetup *setup, ArcTool *arc) {
    u16 firstResource = 0;
    u16 firstActor = 0;
    int i;

    for (i = 0; i < G3D_MANAGER_SCENE_MAX; i++) {
        if (manager->scenes[i].firstResource == G3D_MANAGER_SCENE_NONE) {
            manager->scenes[i].firstResource = firstResource;
            manager->scenes[i].resourceCount = setup->resourceCount;
            manager->scenes[i].firstActor = firstActor;
            manager->scenes[i].actorCount = setup->actorCount;
            GFL_G3DManagerProcessArcLoadRequest(manager, i, setup, manager->heapId, arc);
            GFL_G3DManagerLoadActorsFast(manager, i, setup, manager->heapId);
            return i;
        }
        firstResource = manager->scenes[i].firstResource + manager->scenes[i].resourceCount;
        firstActor = manager->scenes[i].firstActor + manager->scenes[i].actorCount;
    }
    return G3D_MANAGER_SCENE_NONE;
}

void GFL_G3DManagerDeleteScene(G3DManager *manager, u16 scene) {
    GFL_G3DManagerFreeSceneActors(manager, scene);
    GFL_G3DManagerFreeSceneResources(manager, scene);
    manager->scenes[scene].firstResource = G3D_MANAGER_SCENE_NONE;
    manager->scenes[scene].resourceCount = G3D_MANAGER_SCENE_NONE;
    manager->scenes[scene].firstActor = G3D_MANAGER_SCENE_NONE;
    manager->scenes[scene].actorCount = G3D_MANAGER_SCENE_NONE;
}

static inline void G3DManager_ReadResource(G3DManager *manager, const G3DSceneResourceSetup *setup,
                                           G3DResource **resource) {
    switch (setup->type) {
    case G3D_SCENE_RESOURCE_ARCSYS:
        *resource = GFL_G3DSystemReadArcSystemResource(setup->arcId, setup->fileId);
        break;
    case G3D_SCENE_RESOURCE_FS:
        *resource = GFL_G3DSystemReadFSResource((const char *)setup->arcId, setup->fileId);
        break;
    case G3D_SCENE_RESOURCE_ARCSYS_MGRHEAP: {
        G3DResource *res = GFL_HeapAllocate(manager->heapId, GFL_G3DResourceGetAllocSize(), FALSE, "g3d_util.c", 342);

        GFL_G3DResourceSetup(res, GFL_ArcSystemReadHeapNew(setup->arcId, setup->fileId, manager->heapId));
        *resource = res;
        break;
    }
    case G3D_SCENE_RESOURCE_FS_MGRHEAP: {
        G3DResource *res = GFL_HeapAllocate(manager->heapId, GFL_G3DResourceGetAllocSize(), FALSE, "g3d_util.c", 355);

        GFL_G3DResourceSetup(
            res, GFL_ArcSystemReadHeapNewDirect((const char *)setup->arcId, setup->fileId, manager->heapId));
        *resource = res;
        break;
    }
    }
}

static void GFL_G3DManagerLoadResources(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId) {
    u16 firstResource = manager->scenes[scene].firstResource;
    u16 count = manager->scenes[scene].resourceCount;
    int i;

    for (i = 0; i < count; i++) {
        G3DManager_ReadResource(manager, &setup->resources[i], &manager->resources[firstResource + i]);
    }
}

static void GFL_G3DManagerProcessArcLoadRequest(G3DManager *manager, u16 scene, const G3DSceneSetup *setup,
                                                HeapID heapId, ArcTool *arc) {

    u16 count = manager->scenes[scene].resourceCount;
    u16 firstResource = manager->scenes[scene].firstResource;
    int i;

    for (i = 0; i < count; i++) {
        manager->resources[firstResource + i] = GFL_G3DSystemReadArcToolResource(arc, setup->resources[i].fileId);
    }
}

static void GFL_G3DManagerFreeSceneResources(G3DManager *manager, u16 scene) {

    u16 firstResource = manager->scenes[scene].firstResource;
    u16 count = manager->scenes[scene].resourceCount;
    int i;

    for (i = 0; i < count; i++) {
        G3DResource *resource = manager->resources[firstResource + i];

        if (resource != NULL) {
            manager->resourceUsed[firstResource + i] = FALSE;
            if (GFL_G3DResourceCheckType(resource, G3D_RESOURCE_CHECK_TEX) == TRUE) {
                GFL_G3DResourceFreeTexData(resource);
            }
            GFL_G3DResourceFree(resource);
        }
    }
}

// The scene's resource, which the actor takes without a copy
static inline G3DResource *G3DManager_UseResource(G3DManager *manager, u16 firstResource, u16 index) {
    manager->resourceUsed[firstResource + index] = TRUE;
    return manager->resources[firstResource + index];
}

// The scene's resource for an actor, or a copy of it if another actor has taken it, returning whether it is a copy
static inline BOOL G3DManager_TakeResource(G3DManager *manager, u16 firstResource, u16 index,
                                           const G3DSceneSetup *setup, G3DResource **resource) {
    if (manager->resourceUsed[firstResource + index] == TRUE) {
        G3DManager_ReadResource(manager, &setup->resources[index], resource);
        return TRUE;
    }
    *resource = G3DManager_UseResource(manager, firstResource, index);
    return FALSE;
}

static void GFL_G3DManagerLoadActors(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId) {
    u16 firstResource = manager->scenes[scene].firstResource;
    u16 firstActor = manager->scenes[scene].firstActor;
    u16 count = manager->scenes[scene].actorCount;
    int i;

    for (i = 0; i < count; i++) {
        const G3DSceneActorSetup *actorSetup = &setup->actors[i];
        G3DResource *mdlResource;
        G3DResource *texResource;
        G3DModel *model;
        G3DAnimation **animations;
        int j;

        if (G3DManager_TakeResource(manager, firstResource, actorSetup->modelResource, setup, &mdlResource) == TRUE) {
            manager->actorFlags[firstActor + i] |= G3D_ACTOR_OWN_MODEL;
        }
        if (actorSetup->texResource != actorSetup->modelResource) {
            if (GFL_G3DResourceCheckType(manager->resources[firstResource + actorSetup->texResource],
                                         G3D_RESOURCE_CHECK_MDL) == TRUE) {
                if (G3DManager_TakeResource(manager, firstResource, actorSetup->texResource, setup, &texResource) ==
                    TRUE) {
                    manager->actorFlags[firstActor + i] |= G3D_ACTOR_OWN_TEXTURE;
                    GFL_G3DResourceUploadTexData(texResource);
                }
            } else {
                texResource = manager->resources[firstResource + actorSetup->texResource];
                GFL_G3DResourceUploadTexData(texResource);
            }
        } else {
            texResource = mdlResource;
            if (!GFL_G3DResourceIsTexUploadDone(mdlResource)) {
                GFL_G3DResourceUploadTexData(mdlResource);
            }
        }
        model = GFL_G3DMdlCreate(mdlResource, actorSetup->modelIndex, texResource);
        animations = GFL_HeapAllocate(HEAPID_TAIL(heapId), actorSetup->animationCount * sizeof(G3DAnimation *), TRUE,
                                      "g3d_util.c", 534);
        for (j = 0; j < actorSetup->animationCount; j++) {
            const G3DSceneAnimationSetup *animSetup = &actorSetup->animations[j];
            G3DAnimation *animation;

            if (animSetup->resource == 0xff) {
                animation = NULL;
            } else {
                animation =
                    GFL_G3DAnimCreate(model, manager->resources[firstResource + animSetup->resource], animSetup->index);
            }
            animations[j] = animation;
        }
        manager->actors[firstActor + i] = GFL_G3DActorCreate(model, animations, actorSetup->animationCount);
        GFL_HeapFree(animations);
    }
}

static void GFL_G3DManagerLoadActorsFast(G3DManager *manager, u16 scene, const G3DSceneSetup *setup, HeapID heapId) {
    u16 firstResource = manager->scenes[scene].firstResource;
    u16 firstActor = manager->scenes[scene].firstActor;
    u16 count = manager->scenes[scene].actorCount;
    int i;

    for (i = 0; i < count; i++) {
        const G3DSceneActorSetup *actorSetup = &setup->actors[i];
        G3DResource *mdlResource;
        G3DResource *texResource;
        G3DModel *model;
        G3DAnimation **animations;
        int j;

        mdlResource = G3DManager_UseResource(manager, firstResource, actorSetup->modelResource);
        if (actorSetup->texResource != actorSetup->modelResource) {
            if (GFL_G3DResourceCheckType(manager->resources[firstResource + actorSetup->texResource],
                                         G3D_RESOURCE_CHECK_MDL) == TRUE) {
                texResource = G3DManager_UseResource(manager, firstResource, actorSetup->texResource);
            } else {
                texResource = manager->resources[firstResource + actorSetup->texResource];
                GFL_G3DResourceUploadTexData(texResource);
            }
        } else {
            texResource = mdlResource;
            if (!GFL_G3DResourceIsTexUploadDone(mdlResource)) {
                GFL_G3DResourceUploadTexData(mdlResource);
            }
        }
        model = GFL_G3DMdlCreate(mdlResource, actorSetup->modelIndex, texResource);
        animations = GFL_HeapAllocate(HEAPID_TAIL(heapId), actorSetup->animationCount * sizeof(G3DAnimation *), TRUE,
                                      "g3d_util.c", 609);
        for (j = 0; j < actorSetup->animationCount; j++) {
            const G3DSceneAnimationSetup *animSetup = &actorSetup->animations[j];
            G3DAnimation *animation;

            if (animSetup->resource == 0xff) {
                animation = NULL;
            } else {
                animation =
                    GFL_G3DAnimCreate(model, manager->resources[firstResource + animSetup->resource], animSetup->index);
            }
            animations[j] = animation;
        }
        manager->actors[firstActor + i] = GFL_G3DActorCreate(model, animations, actorSetup->animationCount);
        GFL_HeapFree(animations);
    }
}

static void GFL_G3DManagerFreeSceneActors(G3DManager *manager, u16 scene) {

    u16 firstActor = manager->scenes[scene].firstActor;
    u16 count = manager->scenes[scene].actorCount;
    int i;

    for (i = 0; i < count; i++) {
        G3DActor *actor = manager->actors[firstActor + i];
        G3DModel *model = GFL_G3DActorGetMdl(actor);
        int animCount = GFL_G3DActorGetAnimCount(actor);
        int j;

        for (j = 0; j < animCount; j++) {
            GFL_G3DAnimFree(GFL_G3DActorGetAnim(actor, j));
        }
        // BUG: each test is for every flag but its own, so an actor with its own copy of only a model resource frees
        // the texture resource the model uses, and one with its own texture frees the scene's model resource
#ifdef BUGFIX
        if (manager->actorFlags[firstActor + i] & G3D_ACTOR_OWN_TEXTURE) {
#else
        if (manager->actorFlags[firstActor + i] & (u8)~G3D_ACTOR_OWN_TEXTURE) {
#endif
            G3DResource *texResource = GFL_G3DMdlGetTexResource(model);

            GFL_G3DResourceFreeTexData(texResource);
            GFL_G3DResourceFree(texResource);
        }
#ifdef BUGFIX
        if (manager->actorFlags[firstActor + i] & G3D_ACTOR_OWN_MODEL) {
#else
        if (manager->actorFlags[firstActor + i] & (u8)~G3D_ACTOR_OWN_MODEL) {
#endif
            GFL_G3DResourceFree(GFL_G3DMdlGetMdlResource(model));
        }
        GFL_G3DMdlFree(model);
        GFL_G3DActorFree(actor);
    }
}

u16 GFL_G3DManagerGetSceneResourceCount(G3DManager *manager, u16 scene) {
    return manager->scenes[scene].resourceCount;
}

u16 GFL_G3DManagerGetSceneFirstActorIdx(G3DManager *manager, u16 scene) {
    return manager->scenes[scene].firstActor;
}

u16 GFL_G3DSceneGetNodeActorCount(G3DManager *manager, u16 scene) {
    return manager->scenes[scene].actorCount;
}

G3DResource *GFL_G3DManagerGetResource(G3DManager *manager, u16 resource) {
    return manager->resources[resource];
}

G3DActor *GFL_G3DManagerGetActor(G3DManager *manager, u16 actor) {
    return manager->actors[actor];
}
