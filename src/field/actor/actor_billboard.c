// The billboard actors of the field actors: which materials they share, and the loading and unloading of their
// resources, which spreads over frames. The ROM names it fldmmdl_blact.c, by GFL_HeapAllocate's file argument.
// Names from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0), in English: swan's BlAct is BillboardActor.
// Additional helper and table names are our descriptive guesses.
#include "types.h"
#include "field/actor/actor.h"
#include "field/actor/actor_draw_data.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "nitro/mi.h"

// A material of an object code, for the actors that share it. A free one has BILLBOARD_ACTOR_NONE as its object code
typedef struct {
    u16 objCode;
    u16 mat;
    u16 flags;
    u16 pad6;
} MatCacheEntry;

typedef struct {
    int count;
    MatCacheEntry *entries;
} MatCache;

// A resource to read, once there is room for it
typedef struct {
    u16 objCode;
    u16 fileId;
    u8 sizeIdx;
    u8 atlasIdx;
    u32 flags;
} AsyncRead;

// A resource that has been read, until its material is loaded
typedef struct {
    u8 state;
    u32 flags;
    u16 objCode;
    u8 sizeIdx;
    u8 atlasIdx;
    u32 unkC;
    G3DResource *resource;
} AsyncResource;

// An actor that waits for its material
typedef struct {
    u16 *index;
    FieldActor *actor;
    u16 objCode;
    u8 sizeIdx;
    u8 atlasIdx;
    u8 controlType;
    u8 state;
    G3DResource *resource;
    void (*callback)(u16 index, void *data);
    void *callbackData;
    VecFx32 pos;
} PendingActor;

typedef struct {
    BOOL active;
    u16 readCount;
    u16 resourceCount;
    u16 actorCount;
    AsyncRead *reads;
    AsyncResource *resources;
    PendingActor *actors;
} AsyncLoader;

// An actor whose billboard actor is deleted once it is safe
typedef struct {
    FieldActor *actor;
    u16 index;
    u16 objCode;
    u16 newObjCode;
} UnloadEntry;

struct FieldBillboardActor {
    u8 callbackFlag;
    u16 count;
    BillboardActorSystem *sys;
    u16 firstMat;
    u32 unkC;
    MMSystem *system;
    MatCache cache;
    AsyncLoader *loader;
    UnloadEntry *unloader;
};

static u32 BillboardActorSystem_LoadSingleUseTexMaterial(BillboardActorSystem *sys, G3DResource *resource, u32 sizeIdx,
                                                         u32 atlasIdx);
static void FieldBillboardActor_FreeSingleUseMaterial(BillboardActorSystem *sys, u32 texMat);
static u16 FieldActorSystem_AddBillboardActorDefault(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType,
                                                     u16 mat);
static u16 FieldActorSystem_AddBillboardActor(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType, u16 mat,
                                              u32 lights);
static u16 FieldActor_InitBillboardActorWithMat(FieldActor *actor, u16 mat);
static u16 FieldActorSystem_AddBillboardActorWithPalette(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType,
                                                         u16 mat, u16 paletteMat);
static u16 FieldActor_InitBillboardActorWithPalette(FieldActor *actor, u16 mat, u16 paletteMat);
static u16 FieldActor_InitBillboardActorExistMat(FieldActor *actor, u16 objCode);
static void FieldBillboardActor_UnbindActorObjCode(FieldBillboardActor *billboardActor, FieldActor *actor, u16 index,
                                                   u16 objCode);
static void FieldBillboardActor_ActorCallback(BillboardActorSystem *sys, u32 actor, void *data);
static void FieldBillboardActor_CreateMatCache(MatCache *cache, int count, HeapID heapId);
static void FieldBillboardActor_FreeMatCache(MatCache *cache);
static void FieldBillboardActor_RegistCachedMat(MatCache *cache, u16 objCode, u16 mat, u16 flags);
static void FieldBillboardActor_RemoveCachedMat(MatCache *cache, u16 objCode);
static BOOL FieldBillboardActor_FindCachedMat(MatCache *cache, u16 objCode, u16 *mat, u16 *flags);
static void FieldBillboardActor_InitMatCache(FieldBillboardActor *billboardActor, int count);
static void FieldBillboardActor_FreeCachedMaterials(FieldBillboardActor *billboardActor);
static void FieldBillboardActor_LoadCachedMaterial(FieldBillboardActor *billboardActor, G3DResource *resource,
                                                   u16 objCode, u32 sizeIdx, u8 atlasIdx, u32 flags);
static void FieldBillboardActor_LoadConfigMaterial(FieldBillboardActor *billboardActor, const FieldActorConfig *config,
                                                   u32 flags);
static void FieldBillboardActor_UnloadCachedMaterial(FieldBillboardActor *billboardActor, u16 objCode);
static BOOL FieldBillboardActor_FindCachedObjMat(FieldBillboardActor *billboardActor, u16 objCode, u16 *mat,
                                                 u16 *flags);
static void FieldBillboardActor_InitLoader(FieldBillboardActor *billboardActor);
static void FieldBillboardActor_FreeLoader(FieldBillboardActor *billboardActor);
static BOOL FieldBillboardActor_IsAsyncLoadPending(FieldBillboardActor *billboardActor);
static void FieldBillboardActor_RequestAsyncLoad(FieldBillboardActor *billboardActor, u16 objCode, u8 sizeIdx,
                                                 u8 atlasIdx, u16 fileId, u32 flags);
static void FieldBillboardActor_UpdateAsyncRead(FieldBillboardActor *billboardActor);
static BOOL FieldBillboardActor_ExecAsyncRead(FieldBillboardActor *billboardActor, u16 objCode, u8 sizeIdx, u8 atlasIdx,
                                              u16 fileId, u32 flags);
static void FieldBillboardActor_FinishAsyncMatLoad(FieldBillboardActor *billboardActor);
static BOOL FieldBillboardActor_CheckAsyncLoading(FieldBillboardActor *billboardActor, u16 objCode, u16 *flags);
static BOOL FieldBillboardActor_CancelAsyncLoad(FieldBillboardActor *billboardActor, u16 objCode);
static void FieldActor_InitBillboardActorNewMat(FieldBillboardActor *billboardActor, FieldActor *actor,
                                                const FieldActorConfig *config, u16 *index,
                                                void (*callback)(u16 index, void *data), void *callbackData,
                                                const VecFx32 *pos);
static void FieldBillboardActor_SetupPendingActor(FieldBillboardActor *billboardActor, PendingActor *pending);
static void FieldBillboardActor_UpdateAsyncActorSetup(FieldBillboardActor *billboardActor);
static BOOL FieldBillboardActor_HasOtherPendingActor(FieldBillboardActor *billboardActor, u16 objCode,
                                                     FieldActor *exclude);
static void FieldBillboardActor_CancelPendingActor(FieldBillboardActor *billboardActor, FieldActor *actor);
static void FieldBillboardActor_ClearPendingActor(PendingActor *pending);
static void FieldBillboardActor_InitUnloader(FieldBillboardActor *billboardActor);
static void FieldBillboardActor_FreeUnloader(FieldBillboardActor *billboardActor);
static void FieldBillboardActor_UpdateUnloadEntry(FieldBillboardActor *billboardActor, UnloadEntry *entry);
static void FieldBillboardActor_UpdateAsyncDelete(FieldBillboardActor *billboardActor);
static BOOL FieldBillboardActor_IsUnloadPending(FieldBillboardActor *billboardActor, FieldActor *actor, u16 index);
static const FieldBillboardAnimSet *FieldBillboardActor_GetBillboardAnimSet(u32 controlType);
static u16 FieldBillboardActor_LoadMaterial(FieldBillboardActor *billboardActor, u16 objCode, u32 sizeIdx, u32 atlasIdx,
                                            G3DResource *resource, int mode);

// The scale of the billboard actors' scene
static const VecFx32 BILLBOARD_ACTOR_SCENE_SCALE = { 0x7000, 0x7000, 0x7000 };

// The texture size bits of each sprite atlas size
static const u16 ACTOR_TEXTURE_ATLAS_SIZE_BITS[64] = {
    0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x10, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17,
    0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
    0x40, 0x41, 0x42, 0x43, 0x44, 0x45, 0x46, 0x47, 0x50, 0x51, 0x52, 0x53, 0x54, 0x55, 0x56, 0x57,
    0x60, 0x61, 0x62, 0x63, 0x64, 0x65, 0x66, 0x67, 0x70, 0x71, 0x72, 0x73, 0x74, 0x75, 0x76, 0x77,
};

static u32 BillboardActorSystem_LoadSingleUseTexMaterial(BillboardActorSystem *sys, G3DResource *resource, u32 sizeIdx,
                                                         u32 atlasIdx) {
    u32 material = -1;

    if (GFL_G3DResourceUploadTexData(resource) == TRUE) {
        BillboardActorScene *scene;
        const BillboardSize *size;
        NNSGfdTexKey texKey;
        NNSGfdPlttKey plttKey;

        scene = BillboardActorSystem_GetScene(sys);
        size = &ACTOR_BILLBOARD_SIZES_INT[sizeIdx];
        texKey = GFL_G3DResourceGetTexVRAMHandle(resource);
        plttKey = GFL_G3DResourceGetPltVRAMHandle(resource);
        material = BillboardActorSystem_AddTexMat(
            sys,
            BillboardActorScene_AddMaterialExistTex(scene, texKey, plttKey, 0, ACTOR_TEXTURE_ATLAS_SIZE_BITS[atlasIdx],
                                                    size->width, size->height),
            NULL);
        GFL_G3DResourceFree(resource);
    }
    return material;
}

static void FieldBillboardActor_FreeSingleUseMaterial(BillboardActorSystem *sys, u32 texMat) {
    u16 material = BillboardActorSystem_GetTexMatMaterial(sys, texMat);
    BillboardActorScene *scene = BillboardActorSystem_GetScene(sys);

    BillboardActorSystem_FreeTexMat(sys, texMat);
    BillboardActorScene_FreeMaterialVram(scene, material);
}

void FieldActorSystem_InitBillboardActor(MMSystem *system, BillboardActorSystem *sys, u32 count) {
    FieldBillboardActor *billboardActor = GFL_HeapAllocate(FieldActorSystem_GetFieldHeapID(system),
                                                           sizeof(FieldBillboardActor), TRUE, "fldmmdl_blact.c", 364);
    BillboardActorScene *scene;
    VecFx32 scale;
    u8 polyId;

    billboardActor->system = system;
    billboardActor->sys = sys;
    billboardActor->count = count;
    FieldActorSystem_BindFieldBillboardActor(system, billboardActor);
    FieldBillboardActor_InitMatCache(billboardActor, count);
    FieldBillboardActor_InitLoader(billboardActor);
    FieldBillboardActor_InitUnloader(billboardActor);
    scene = BillboardActorSystem_GetScene(sys);
    scale = BILLBOARD_ACTOR_SCENE_SCALE;
    BillboardActorScene_SetScale(scene, &scale);
    polyId = 0;
    BillboardActorScene_SetBasePolyID(scene, &polyId);
}

void FieldBillboardActor_Exit(MMSystem *system) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);

    FieldBillboardActor_FreeUnloader(billboardActor);
    FieldBillboardActor_FreeLoader(billboardActor);
    FieldBillboardActor_FreeCachedMaterials(billboardActor);
    GFL_HeapFree(billboardActor);
    FieldActorSystem_BindFieldBillboardActor(system, NULL);
}

void FieldActorSystem_UpdateResourceLoader(MMSystem *system) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);

    if (billboardActor != NULL) {
        if (billboardActor->loader != NULL) {
            FieldBillboardActor_UpdateAsyncActorSetup(billboardActor);
            FieldBillboardActor_UpdateAsyncRead(billboardActor);
        }
        FieldBillboardActor_UpdateAsyncDelete(billboardActor);
        billboardActor->callbackFlag = 0;
    }
}

void FieldActorSystem_FinishAsyncMatLoad(MMSystem *system) {
    FieldBillboardActor_FinishAsyncMatLoad(FieldActorSystem_GetFieldBillboardActor(system));
}

BOOL FieldActorSystem_IsAsyncLoadPending(MMSystem *system) {
    if (FieldBillboardActor_IsAsyncLoadPending(FieldActorSystem_GetFieldBillboardActor(system)) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

u8 FieldBillboardActor_GetEntryHookFlag(FieldActor *actor) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor));

    return billboardActor->callbackFlag;
}

void FieldActorSystem_LoadStaticBillboardActor(MMSystem *system, u16 objCode) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);
    FieldActorConfig config;

    GetNPCMdlInfoForOBJCODE(system, objCode, &config);
    FieldBillboardActor_LoadConfigMaterial(billboardActor, &config, 0);
}

void FieldActorSystem_LoadCachedBillboardActor(MMSystem *system) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);
    int count = GetMMSystemMdlInfoCacheEntryCount(system);
    int i;
    FieldActorConfig config;

    for (i = 0; i < count; i++) {
        GetMMSystemMdlInfoCacheEntry(system, i, &config);
        FieldBillboardActor_LoadConfigMaterial(billboardActor, &config, 0);
    }
}

static u16 FieldActorSystem_AddBillboardActorDefault(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType,
                                                     u16 mat) {
    return FieldActorSystem_AddBillboardActor(system, pos, sizeIdx, controlType, mat, 1);
}

static u16 FieldActorSystem_AddBillboardActor(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType, u16 mat,
                                              u32 lights) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);
    BillboardActorRequest request;
    u16 actor;
    const FieldBillboardAnimSet *anims;
    BillboardActorSystem *sys;
    const BillboardScale *scale = &BILLBOARD_SCALES[sizeIdx];

    request.texMat = mat;
    request.scaleX = BILLBOARD_SCALES[sizeIdx].x;
    request.scaleY = scale->y;
    request.pos = *pos;
    request.alpha = 31;
    request.visible = TRUE;
    request.lights = lights;
    request.callback = FieldBillboardActor_ActorCallback;
    request.callbackData = billboardActor;
    actor = BillboardActorSystem_ExecActorRequests(billboardActor->sys, billboardActor->firstMat, &request, 1, 0);
    anims = FieldBillboardActor_GetBillboardAnimSet(controlType);
    if (anims->animations != NULL) {
        BillboardActorSystem_SetActorAnims(billboardActor->sys, actor, anims->animations, anims->count);
        sys = billboardActor->sys;
        BillboardActorSystem_SetActorAnim(sys, actor, 0);
        BillboardActorSystem_SetActorAnimating(sys, actor, TRUE);
    }
    return actor;
}

static u16 FieldActor_InitBillboardActorWithMat(FieldActor *actor, u16 mat) {
    MMSystem *system = GetActorMModelSystem(actor);
    const FieldActorConfig *config = GetActorMdlInfo(actor);
    VecFx32 pos;

    CopyActorPositionAllAdd(actor, &pos);
    return FieldActorSystem_AddBillboardActorDefault(system, &pos, config->billboardSize, config->spriteControllerType,
                                                     mat);
}

static u16 FieldActorSystem_AddBillboardActorWithPalette(MMSystem *system, VecFx32 *pos, u32 sizeIdx, u32 controlType,
                                                         u16 mat, u16 paletteMat) {
    u16 actor = FieldActorSystem_AddBillboardActorDefault(system, pos, sizeIdx, controlType, mat);

    if (paletteMat != BILLBOARD_ACTOR_NONE) {
        BillboardActorSystem_ShareActorPltt(FieldActorSystem_GetFieldBillboardActor(system)->sys, actor, paletteMat);
    }
    return actor;
}

static u16 FieldActor_InitBillboardActorWithPalette(FieldActor *actor, u16 mat, u16 paletteMat) {
    MMSystem *system = GetActorMModelSystem(actor);
    const FieldActorConfig *config = GetActorMdlInfo(actor);
    VecFx32 pos;

    CopyActorPositionAllAdd(actor, &pos);
    return FieldActorSystem_AddBillboardActorWithPalette(system, &pos, config->billboardSize,
                                                         config->spriteControllerType, mat, paletteMat);
}

static u16 FieldActor_InitBillboardActorExistMat(FieldActor *actor, u16 objCode) {
    u16 info[2];

    FieldBillboardActor_FindCachedObjMat(FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor)), objCode,
                                         &info[1], &info[0]);
    return FieldActor_InitBillboardActorWithMat(actor, info[1]);
}

BOOL FieldBillboardActor_AddFieldActorOrReserve(FieldActor *actor, u16 *index) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor));
    const FieldActorConfig *config = GetActorMdlInfo(actor);
    u16 info[2];

    FieldBillboardActor_FindCachedObjMat(billboardActor, config->uid, &info[1], &info[0]);
    if (info[1] != BILLBOARD_ACTOR_NONE && !(info[0] & 2)) {
        *index = FieldActor_InitBillboardActorExistMat(actor, config->uid);
        return TRUE;
    }
    *index = BILLBOARD_ACTOR_NONE;
    FieldActor_InitBillboardActorNewMat(billboardActor, actor, config, index, NULL, NULL, NULL);
    return FALSE;
}

static void FieldBillboardActor_UnbindActorObjCode(FieldBillboardActor *billboardActor, FieldActor *actor, u16 index,
                                                   u16 objCode) {
    u16 info[2];

    if (FieldBillboardActor_FindCachedObjMat(billboardActor, objCode, &info[1], &info[0]) == TRUE) {
        if (info[0] & 2) {
            BillboardActorSystem_FreeMaterials(billboardActor->sys,
                                               BillboardActorSystem_GetMatByActor(billboardActor->sys, index), 1);
        }
        if (info[0] & 1) {
            if (!FieldActor_CheckObjCodeShared(actor, objCode)) {
                FieldBillboardActor_UnloadCachedMaterial(billboardActor, objCode);
            }
        }
    }
}

void FieldBillboardActor_DeleteFieldActor(FieldActor *actor, u32 index) {
    u16 objCode = FieldActor_GetObjCode(actor);
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor));

    if (index == BILLBOARD_ACTOR_NONE) {
        FieldBillboardActor_CancelPendingActor(billboardActor, actor);
        return;
    }
    if (FieldBillboardActor_IsUnloadPending(billboardActor, actor, index) != TRUE) {
        FieldBillboardActor_UnbindActorObjCode(billboardActor, actor, index, objCode);
        BillboardActorSystem_DeleteActors(billboardActor->sys, (u16)index, 1);
    }
}

BOOL FieldBillboardActor_AddActorPositionOrReserve(MMSystem *system, const FieldActorConfig *config, u16 *out,
                                                   VecFx32 *pos, void (*callback)(u16 index, void *data),
                                                   void *callbackData, u32 lights) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);
    u16 mat;

    FieldBillboardActor_FindCachedObjMat(billboardActor, config->uid, &mat, &out[0]);
    if (!(out[0] & 2)) {
        out[1] = FieldActorSystem_AddBillboardActor(system, pos, config->billboardSize, config->spriteControllerType,
                                                    mat, lights);
        return TRUE;
    }
    out[1] = BILLBOARD_ACTOR_NONE;
    FieldActor_InitBillboardActorNewMat(billboardActor, NULL, config, &out[1], callback, callbackData, pos);
    return FALSE;
}

void FieldBillboardActor_DeleteActorPosition(MMSystem *system, u16 *out) {
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(system);

    if (out[1] != BILLBOARD_ACTOR_NONE) {
        if (out[0] & 2) {
            BillboardActorSystem_FreeMaterials(billboardActor->sys,
                                               BillboardActorSystem_GetMatByActor(billboardActor->sys, out[1]), 1);
        }
        BillboardActorSystem_DeleteActors(billboardActor->sys, out[1], 1);
    }
    out[0] = 0;
    out[1] = BILLBOARD_ACTOR_NONE;
}

static void FieldBillboardActor_ActorCallback(BillboardActorSystem *sys, u32 actor, void *data) {
    FieldBillboardActor *billboardActor = data;

    billboardActor->callbackFlag |= 1;
}

BillboardActorSystem *FieldBillboardActor_GetBillboardActorSystem(FieldBillboardActor *billboardActor) {
    return billboardActor->sys;
}

void FieldBillboardActor_GetActorSize(FieldActor *actor, u16 *scaleX, u16 *scaleY) {
    u32 sizeIdx = GetActorMdlInfo(actor)->billboardSize;
    const BillboardScale *scale = &BILLBOARD_SCALES[sizeIdx];

    *scaleX = BILLBOARD_SCALES[sizeIdx].x;
    *scaleY = scale->y;
}

static void FieldBillboardActor_CreateMatCache(MatCache *cache, int count, HeapID heapId) {
    MatCacheEntry *entry = GFL_HeapAllocate(heapId, count * sizeof(MatCacheEntry), TRUE, "fldmmdl_blact.c", 1177);

    cache->count = count;
    cache->entries = entry;
    do {
        entry->objCode = BILLBOARD_ACTOR_NONE;
        entry->mat = BILLBOARD_ACTOR_NONE;
        entry++;
        count--;
    } while (count != 0);
}

static void FieldBillboardActor_FreeMatCache(MatCache *cache) {
    GFL_HeapFree(cache->entries);
}

static void FieldBillboardActor_RegistCachedMat(MatCache *cache, u16 objCode, u16 mat, u16 flags) {
    int i = 0;
    MatCacheEntry *entry = cache->entries;

    do {
        if (entry->objCode == BILLBOARD_ACTOR_NONE) {
            entry->objCode = objCode;
            entry->mat = mat;
            entry->flags = flags;
            return;
        }
        i++;
        entry++;
    } while (i < cache->count);
}

static void FieldBillboardActor_RemoveCachedMat(MatCache *cache, u16 objCode) {
    int i = 0;
    MatCacheEntry *entry = cache->entries;

    do {
        if (entry->objCode == objCode) {
            entry->objCode = BILLBOARD_ACTOR_NONE;
            entry->mat = BILLBOARD_ACTOR_NONE;
            entry->flags = 0;
            return;
        }
        i++;
        entry++;
    } while (i < cache->count);
}

static BOOL FieldBillboardActor_FindCachedMat(MatCache *cache, u16 objCode, u16 *mat, u16 *flags) {
    int i = 0;
    MatCacheEntry *entry = cache->entries;

    if (mat != NULL) {
        *mat = BILLBOARD_ACTOR_NONE;
    }
    do {
        if (entry->objCode == objCode) {
            if (mat != NULL) {
                *mat = entry->mat;
            }
            if (flags != NULL) {
                *flags = entry->flags;
            }
            return TRUE;
        }
        i++;
        entry++;
    } while (i < cache->count);
    return FALSE;
}

static void FieldBillboardActor_InitMatCache(FieldBillboardActor *billboardActor, int count) {
    FieldBillboardActor_CreateMatCache(&billboardActor->cache, count,
                                       FieldActorSystem_GetFieldHeapID(billboardActor->system));
}

static void FieldBillboardActor_FreeCachedMaterials(FieldBillboardActor *billboardActor) {
    MatCacheEntry *entry = billboardActor->cache.entries;
    int i = 0;

    do {
        if (entry->objCode != BILLBOARD_ACTOR_NONE) {
            FieldBillboardActor_UnloadCachedMaterial(billboardActor, entry->objCode);
        }
        i++;
        entry++;
    } while (i < billboardActor->cache.count);
    FieldBillboardActor_FreeMatCache(&billboardActor->cache);
}

static void FieldBillboardActor_LoadCachedMaterial(FieldBillboardActor *billboardActor, G3DResource *resource,
                                                   u16 objCode, u32 sizeIdx, u8 atlasIdx, u32 flags) {
    int mode = -1;
    u16 mat;

    if (flags & 2) {
        mode = 2;
    }
    mat = FieldBillboardActor_LoadMaterial(billboardActor, objCode, sizeIdx, atlasIdx, resource, mode);
    FieldBillboardActor_RegistCachedMat(&billboardActor->cache, objCode, mat, flags);
}

static void FieldBillboardActor_LoadConfigMaterial(FieldBillboardActor *billboardActor, const FieldActorConfig *config,
                                                   u32 flags) {
    const FieldActorResourceGroup *group = GetNPCMdlInfoG2DRscGroup(config);
    G3DResource *resource =
        GFL_G3DSystemReadArcToolResource(GetMMSystemDataArcHandle(billboardActor->system), group->resource1);

    FieldBillboardActor_LoadCachedMaterial(billboardActor, resource, config->uid, config->billboardSize,
                                           config->spriteAtlasSize, flags);
}

static void FieldBillboardActor_UnloadCachedMaterial(FieldBillboardActor *billboardActor, u16 objCode) {
    u16 info[2];

    FieldBillboardActor_FindCachedMat(&billboardActor->cache, objCode, &info[0], &info[1]);
    if (info[1] & 2) {
        BillboardActorSystem_FreeMaterials(billboardActor->sys, info[0], 1);
    } else {
        FieldBillboardActor_FreeSingleUseMaterial(billboardActor->sys, info[0]);
    }
    FieldBillboardActor_RemoveCachedMat(&billboardActor->cache, objCode);
}

static BOOL FieldBillboardActor_FindCachedObjMat(FieldBillboardActor *billboardActor, u16 objCode, u16 *mat,
                                                 u16 *flags) {
    return FieldBillboardActor_FindCachedMat(&billboardActor->cache, objCode, mat, flags);
}

static void FieldBillboardActor_InitLoader(FieldBillboardActor *billboardActor) {
    HeapID heapId = FieldActorSystem_GetFieldHeapID(billboardActor->system);
    AsyncLoader *loader = GFL_HeapAllocate(heapId, sizeof(AsyncLoader), TRUE, "fldmmdl_blact.c", 1515);
    AsyncRead *read;
    int i;

    loader->readCount = billboardActor->count;
    loader->actorCount = GetActorLimit(billboardActor->system);
    loader->resourceCount = 1;
    read = loader->reads =
        GFL_HeapAllocate(heapId, sizeof(AsyncRead) * loader->readCount, TRUE, "fldmmdl_blact.c", 1522);
    for (i = 0; i < loader->readCount; i++, read++) {
        read->objCode = BILLBOARD_ACTOR_NONE;
    }
    loader->resources =
        GFL_HeapAllocate(heapId, sizeof(AsyncResource) * loader->resourceCount, TRUE, "fldmmdl_blact.c", 1535);
    loader->actors = GFL_HeapAllocate(heapId, sizeof(PendingActor) * loader->actorCount, TRUE, "fldmmdl_blact.c", 1537);
    loader->active = TRUE;
    billboardActor->loader = loader;
}

static void FieldBillboardActor_FreeLoader(FieldBillboardActor *billboardActor) {
    AsyncLoader *loader = billboardActor->loader;
    AsyncResource *resource;
    PendingActor *actor;
    u32 i;

    if (loader != NULL) {
        loader->active = FALSE;
        GFL_HeapFree(loader->reads);
        resource = loader->resources;
        for (i = 0; i < loader->resourceCount; i++, resource++) {
            if (resource->resource != NULL) {
                GFL_G3DResourceFree(resource->resource);
            }
        }
        GFL_HeapFree(loader->resources);
        actor = loader->actors;
        for (i = 0; i < loader->actorCount; i++, actor++) {
            if (actor->index != NULL && actor->resource != NULL) {
                GFL_G3DResourceFree(actor->resource);
            }
        }
        GFL_HeapFree(loader->actors);
        GFL_HeapFree(loader);
        billboardActor->loader = NULL;
    }
}

static BOOL FieldBillboardActor_IsAsyncLoadPending(FieldBillboardActor *billboardActor) {
    const AsyncLoader *loader = billboardActor->loader;
    u32 i;
    AsyncRead *read = loader->reads;
    AsyncResource *resource;
    PendingActor *actor;

    for (i = 0; i < loader->readCount; i++, read++) {
        if (read->objCode != BILLBOARD_ACTOR_NONE) {
            return TRUE;
        }
    }
    resource = loader->resources;
    for (i = 0; i < loader->resourceCount; i++, resource++) {
        if (resource->resource != NULL) {
            return TRUE;
        }
    }
    actor = loader->actors;
    for (i = 0; i < loader->actorCount; i++, actor++) {
        if (actor->index != NULL && actor->resource != NULL) {
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldBillboardActor_RequestAsyncLoad(FieldBillboardActor *billboardActor, u16 objCode, u8 sizeIdx,
                                                 u8 atlasIdx, u16 fileId, u32 flags) {
    u32 i;
    AsyncRead *read;

    for (i = 0, read = billboardActor->loader->reads; i < billboardActor->loader->readCount; i++, read++) {
        if (read->objCode == BILLBOARD_ACTOR_NONE) {
            read->objCode = objCode;
            read->sizeIdx = sizeIdx;
            read->atlasIdx = atlasIdx;
            read->fileId = fileId;
            read->flags = flags;
            return;
        }
    }
}

static void FieldBillboardActor_UpdateAsyncRead(FieldBillboardActor *billboardActor) {
    AsyncLoader *loader = billboardActor->loader;
    u32 i = 0;
    u32 done;
    u32 j;
    AsyncRead *read = loader->reads;

    done = 0;
    for (; i < loader->readCount; i++, read++) {
        if (read->objCode != BILLBOARD_ACTOR_NONE) {
            j = FieldBillboardActor_ExecAsyncRead(billboardActor, read->objCode, read->sizeIdx, read->atlasIdx,
                                                  read->fileId, read->flags);
            if (!j) {
                break;
            }
            done++;
            read->objCode = BILLBOARD_ACTOR_NONE;
            if (done >= loader->resourceCount) {
                break;
            }
        }
    }
    if (done != 0) {
        read = loader->reads;
        for (i = 0; i < loader->readCount - 1; i++) {
            if (read[i].objCode == BILLBOARD_ACTOR_NONE) {
                for (j = i + 1; j < loader->readCount; j++) {
                    if (read[j].objCode != BILLBOARD_ACTOR_NONE) {
                        read[i] = read[j];
                        read[j].objCode = BILLBOARD_ACTOR_NONE;
                        break;
                    }
                }
            }
        }
    }
}

static BOOL FieldBillboardActor_ExecAsyncRead(FieldBillboardActor *billboardActor, u16 objCode, u8 sizeIdx, u8 atlasIdx,
                                              u16 fileId, u32 flags) {
    AsyncLoader *loader = billboardActor->loader;
    AsyncResource *resource = loader->resources;
    u32 i;

    for (i = 0; i < loader->resourceCount; i++, resource++) {
        if (resource->resource == NULL) {
            resource->state = 0;
            resource->objCode = objCode;
            resource->sizeIdx = sizeIdx;
            resource->atlasIdx = atlasIdx;
            resource->flags = flags;
            resource->resource =
                GFL_G3DSystemReadArcToolResource(GetMMSystemDataArcHandle(billboardActor->system), fileId);
            resource->state = 1;
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldBillboardActor_FinishAsyncMatLoad(FieldBillboardActor *billboardActor) {
    AsyncLoader *loader = billboardActor->loader;
    u32 i;
    AsyncResource *resource;

    if (loader != NULL && loader->active == TRUE) {
        i = 0;
        resource = loader->resources;
        for (; i < loader->resourceCount; i++, resource++) {
            if (resource->resource != NULL && resource->state == 1) {
                resource->state = 0;
                FieldBillboardActor_LoadCachedMaterial(billboardActor, resource->resource, resource->objCode,
                                                       resource->sizeIdx, resource->atlasIdx, resource->flags);
                resource->resource = NULL;
            }
        }
    }
}

static BOOL FieldBillboardActor_CheckAsyncLoading(FieldBillboardActor *billboardActor, u16 objCode, u16 *flags) {
    u32 i;
    AsyncRead *read;
    u32 j;
    AsyncResource *resource;

    for (i = 0, read = billboardActor->loader->reads; i < billboardActor->loader->readCount; i++, read++) {
        if (read->objCode == objCode) {
            *flags = read->flags;
            return TRUE;
        }
    }
    for (j = 0, resource = billboardActor->loader->resources; j < billboardActor->loader->resourceCount;
         j++, resource++) {
        if (resource->objCode == objCode && resource->resource != NULL) {
            *flags = resource->flags;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldBillboardActor_CancelAsyncLoad(FieldBillboardActor *billboardActor, u16 objCode) {
    u32 i;
    AsyncRead *read;
    u32 j;
    AsyncResource *resource;

    for (i = 0, read = billboardActor->loader->reads; i < billboardActor->loader->readCount; i++, read++) {
        if (read->objCode == objCode) {
            read->objCode = BILLBOARD_ACTOR_NONE;
            return TRUE;
        }
    }
    for (j = 0, resource = billboardActor->loader->resources; j < billboardActor->loader->resourceCount;
         j++, resource++) {
        if (resource->resource != NULL && resource->objCode == objCode) {
            resource->state = 0;
            GFL_G3DResourceFree(resource->resource);
            resource->resource = NULL;
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldActor_InitBillboardActorNewMat(FieldBillboardActor *billboardActor, FieldActor *actor,
                                                const FieldActorConfig *config, u16 *index,
                                                void (*callback)(u16 index, void *data), void *callbackData,
                                                const VecFx32 *pos) {
    u32 i = 0;
    u16 limit = GetActorLimit(billboardActor->system);
    PendingActor *pending = billboardActor->loader->actors;
    u16 info[2];

    for (; i < limit; i++, pending++) {
        if (pending->index == NULL) {
            pending->state = 0;
            pending->actor = actor;
            pending->index = index;
            pending->objCode = config->uid;
            pending->sizeIdx = config->billboardSize;
            pending->atlasIdx = config->spriteAtlasSize;
            pending->controlType = config->spriteControllerType;
            FieldBillboardActor_FindCachedObjMat(billboardActor, pending->objCode, &info[1], &info[0]);
            if (info[1] == BILLBOARD_ACTOR_NONE &&
                !FieldBillboardActor_CheckAsyncLoading(billboardActor, pending->objCode, &info[0])) {
                const FieldActorResourceGroup *group = GetNPCMdlInfoG2DRscGroup(config);

                info[0] = 1;
                FieldBillboardActor_RequestAsyncLoad(billboardActor, pending->objCode, pending->sizeIdx,
                                                     pending->atlasIdx, group->resource1, 1);
            }
            pending->callback = callback;
            pending->callbackData = callbackData;
            if (pos != NULL) {
                pending->pos = *pos;
            }
            pending->state = 1;
            return;
        }
    }
}

static void FieldBillboardActor_SetupPendingActor(FieldBillboardActor *billboardActor, PendingActor *pending) {
    u16 index;
    u16 mat;
    u16 flags;
    u16 paletteMat = BILLBOARD_ACTOR_NONE;

    pending->state = 0;
    if (pending->resource != NULL) {
        mat = FieldBillboardActor_LoadMaterial(billboardActor, pending->objCode, pending->sizeIdx, pending->atlasIdx,
                                               pending->resource, 1);
        pending->resource = NULL;
        FieldBillboardActor_FindCachedObjMat(billboardActor, pending->objCode, &paletteMat, &flags);
    } else {
        FieldBillboardActor_FindCachedObjMat(billboardActor, pending->objCode, &mat, &flags);
    }
    if (pending->actor != NULL) {
        index = FieldActor_InitBillboardActorWithPalette(pending->actor, mat, paletteMat);
    } else {
        index = FieldActorSystem_AddBillboardActorWithPalette(billboardActor->system, &pending->pos, pending->sizeIdx,
                                                              pending->controlType, mat, paletteMat);
    }
    *pending->index = index;
    if (pending->callback != NULL) {
        pending->callback(*pending->index, pending->callbackData);
    }
    if (pending->actor != NULL) {
        FieldActor_InvokeUpdateCallback(pending->actor);
    }
}

static void FieldBillboardActor_UpdateAsyncActorSetup(FieldBillboardActor *billboardActor) {
    u32 i = 0;
    u16 limit = GetActorLimit(billboardActor->system);
    PendingActor *pending = billboardActor->loader->actors;
    u16 info[2];

    for (; i < limit; i++, pending++) {
        if (pending->index != NULL && pending->state == 1) {
            if (FieldBillboardActor_FindCachedObjMat(billboardActor, pending->objCode, &info[0], &info[1]) == TRUE) {
                FieldBillboardActor_SetupPendingActor(billboardActor, pending);
                FieldBillboardActor_ClearPendingActor(pending);
            }
        }
    }
}

static BOOL FieldBillboardActor_HasOtherPendingActor(FieldBillboardActor *billboardActor, u16 objCode,
                                                     FieldActor *exclude) {
    u32 i = 0;
    u16 limit = GetActorLimit(billboardActor->system);
    PendingActor *pending = billboardActor->loader->actors;

    for (; i < limit; i++, pending++) {
        if (pending->index != NULL && pending->actor != NULL && pending->actor != exclude &&
            pending->objCode == objCode) {
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldBillboardActor_CancelPendingActor(FieldBillboardActor *billboardActor, FieldActor *actor) {
    u32 i = 0;
    u16 limit = GetActorLimit(billboardActor->system);
    PendingActor *pending = billboardActor->loader->actors;
    u16 flags;

    for (; i < limit; i++, pending++) {
        if (pending->index != NULL && pending->actor == actor) {
            pending->state = 0;
            if (FieldBillboardActor_CheckAsyncLoading(billboardActor, pending->objCode, &flags) == TRUE &&
                (flags & 1)) {
                if (!FieldBillboardActor_HasOtherPendingActor(billboardActor, pending->objCode, pending->actor)) {
                    FieldBillboardActor_CancelAsyncLoad(billboardActor, pending->objCode);
                }
            }
            if (pending->resource != NULL) {
                GFL_G3DResourceFree(pending->resource);
                pending->resource = NULL;
            }
            FieldBillboardActor_ClearPendingActor(pending);
            return;
        }
    }
}

static void FieldBillboardActor_ClearPendingActor(PendingActor *pending) {
    pending->state = 0;
    MI_CpuFill8(pending, 0, sizeof(PendingActor));
}

void FieldActor_SwapObjCode(FieldActor *actor, u16 newObjCode) {
    int i;
    FieldBillboardActor *billboardActor = FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor));
    UnloadEntry *entry = billboardActor->unloader;
    u16 info[2];
    u16 index;

    FieldBillboardActor_FindCachedObjMat(billboardActor, newObjCode, &info[1], &info[0]);
    if (info[1] != BILLBOARD_ACTOR_NONE && !(info[0] & 2)) {
        FieldActor_UpdateBlInfoForNewObjCode(actor, newObjCode);
        return;
    }
    index = FieldActor_GetBillboardActorIdx(actor, 0);
    if (index == BILLBOARD_ACTOR_NONE) {
        FieldActor_UpdateBlInfoForNewObjCode(actor, newObjCode);
        return;
    }
    // BUG: The search repeatedly checks the first slot instead of advancing to the next entry.
#ifdef BUGFIX
    for (i = 0; i < 4; i++, entry++) {
#else
    for (i = 0; i < 4; i++) {
#endif
        if (entry->actor == NULL) {
            break;
        }
    }
    if (i >= 4) {
        FieldActor_UpdateBlInfoForNewObjCode(actor, newObjCode);
        return;
    }
    entry->actor = actor;
    entry->index = index;
    entry->objCode = FieldActor_GetObjCode(actor);
    entry->newObjCode = newObjCode;
    FieldActor_UpdateBlInfoForNewObjCode(actor, newObjCode);
    if (FieldActor_GetBillboardActorIdx(actor, 0) != BILLBOARD_ACTOR_NONE) {
        FieldBillboardActor_UnbindActorObjCode(billboardActor, actor, entry->index, entry->objCode);
        BillboardActorSystem_DeleteActors(billboardActor->sys, entry->index, 1);
        entry->actor = NULL;
    }
}

static void FieldBillboardActor_InitUnloader(FieldBillboardActor *billboardActor) {
    billboardActor->unloader = GFL_HeapAllocate(FieldActorSystem_GetFieldHeapID(billboardActor->system),
                                                4 * sizeof(UnloadEntry), TRUE, "fldmmdl_blact.c", 2449);
}

static void FieldBillboardActor_FreeUnloader(FieldBillboardActor *billboardActor) {
    UnloadEntry *entry = billboardActor->unloader;
    int i;

    if (entry != NULL) {
        for (i = 0; i < 4; i++, entry++) {
            if (entry->actor != NULL) {
                BillboardActorSystem_DeleteActors(billboardActor->sys, entry->index, 1);
                entry->actor = NULL;
            }
        }
        GFL_HeapFree(billboardActor->unloader);
    }
}

static void FieldBillboardActor_UpdateUnloadEntry(FieldBillboardActor *billboardActor, UnloadEntry *entry) {
    FieldActor *actor = entry->actor;
    u16 index = FieldActor_GetBillboardActorIdx(actor, 0);
    u16 objCode;

    if (index != BILLBOARD_ACTOR_NONE) {
        if (FieldActor_GetShadowGroup(actor) != 0) {
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, TRUE, 3);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 0);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 1);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 2);
        } else {
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, TRUE, 0);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 1);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 2);
            BillboardActorSystem_SetActorLight(billboardActor->sys, index, FALSE, 3);
        }
    }
    if (!FieldActor_IsInUse(actor)) {
        FieldBillboardActor_UnbindActorObjCode(billboardActor, actor, entry->index, entry->objCode);
        BillboardActorSystem_DeleteActors(billboardActor->sys, entry->index, 1);
        entry->actor = NULL;
        return;
    }
    index = FieldActor_GetBillboardActorIdx(actor, 0);
    if (index != BILLBOARD_ACTOR_NONE) {
        objCode = entry->objCode;
        if (objCode != FieldActor_GetObjCode(actor)) {
            FieldBillboardActor_UnbindActorObjCode(billboardActor, actor, entry->index, objCode);
        }
        BillboardActorSystem_DeleteActors(billboardActor->sys, entry->index, 1);
        entry->actor = NULL;
    }
}

static void FieldBillboardActor_UpdateAsyncDelete(FieldBillboardActor *billboardActor) {
    UnloadEntry *entry = billboardActor->unloader;
    int i;

    if (entry != NULL) {
        for (i = 0; i < 4; i++, entry++) {
            if (entry->actor != NULL) {
                FieldBillboardActor_UpdateUnloadEntry(billboardActor, entry);
            }
        }
    }
}

static BOOL FieldBillboardActor_IsUnloadPending(FieldBillboardActor *billboardActor, FieldActor *actor, u16 index) {
    UnloadEntry *entry = billboardActor->unloader;
    int i;

    if (entry != NULL) {
        for (i = 0; i < 4; i++, entry++) {
            if (entry->actor != NULL && entry->actor == actor && entry->index == index) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

static const FieldBillboardAnimSet *FieldBillboardActor_GetBillboardAnimSet(u32 controlType) {
    return &FIELD_BILLBOARD_ANIM_SETS[controlType];
}

static u16 FieldBillboardActor_LoadMaterial(FieldBillboardActor *billboardActor, u16 objCode, u32 sizeIdx, u32 atlasIdx,
                                            G3DResource *resource, int mode) {
    BillboardActorMatRequest request;
    const BillboardSize *size;

    if (mode == -1) {
        return BillboardActorSystem_LoadSingleUseTexMaterial(billboardActor->sys, resource, sizeIdx, atlasIdx);
    }
    request.texResource = resource;
    request.format = 0;
    request.size = ACTOR_TEXTURE_ATLAS_SIZE_BITS[atlasIdx];
    size = &ACTOR_BILLBOARD_SIZES_INT[sizeIdx];
    request.faceWidth = ACTOR_BILLBOARD_SIZES_INT[sizeIdx].width;
    request.faceHeight = size->height;
    request.mode = mode;
    return BillboardActorSystem_ExecMatLoadRequests(billboardActor->sys, &request, 1);
}
