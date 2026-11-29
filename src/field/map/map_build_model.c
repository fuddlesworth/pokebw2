// The ROM names this file field_buildmodel.c.
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_build_model.h"
#include "field/map/map_g3d_mapper.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_rtc.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_data.h"

// The sounds of a prop type's animations
typedef struct {
    u16 propType;
    u16 soundIds[4];
} FieldPropDoorSounds;

// The tables' names are swan's
static const u8 FIELD_PROP_ANIM_IDX_FOR_DAY_PART[DAY_PERIOD_COUNT] = { 0, 1, 2, 3, 3 };

static const FieldPropAnimController FIELD_PROP_ANMCNT_VTABLES[FIELD_PROP_ANMCNT_COUNT] = {
    { FieldPropAnimController_Static_Init, FieldPropAnimController_Static_Update,
      FieldPropAnimController_Static_ExecCommand },
    { FieldPropAnimController_Ambient_Init, FieldPropAnimController_Ambient_Update,
      FieldPropAnimController_Static_ExecCommand },
    { FieldPropAnimController_Static_Init, FieldPropAnimController_Dynamic_Update,
      FieldPropAnimController_Dynamic_ExecCommand },
    { FieldPropAnimController_RTC_Init, FieldPropAnimController_RTC_Update,
      FieldPropAnimController_Static_ExecCommand },
};

static const FieldPropDoorSounds DOOR_SOUND_ID_LUT[6] = {
    { 1, { SEQ_SE_FLD_20, SEQ_SE_FLD_21 } },    { 2, { SEQ_SE_FLD_22, SEQ_SE_FLD_22 } },
    { 5, { SEQ_SE_FLD_22, SEQ_SE_FLD_22 } },    { 13, { SEQ_SE_FLD_134, SEQ_SE_FLD_134 } },
    { 14, { SEQ_SE_FLD_138, SEQ_SE_FLD_139 } }, { 15, { SEQ_SE_FLD_22, SEQ_SE_FLD_22 } },
};

FieldPropSystem *FieldPropSystem_Create(HeapID heapId, FieldG3DMapper *mapper, u16 season) {
    FieldPropSystem *system = GFL_HeapAllocate(heapId, sizeof(FieldPropSystem), FALSE, "field_buildmodel.c", 404);
    s32 i;
    u32 j;

    system->heapId = heapId;
    system->mapper = mapper;
    FieldPropRTCState_Init(&system->rtcState, season);
    for (i = 0; i < 7; i++) {
        system->handles[i] = NULL;
    }
    for (j = 0; j < 0x120; j++) {
        FieldChunkPropHolder_Release(system, &system->chunkPropHolders[j]);
    }
    system->resourceBank.handles = NULL;
    system->resourceBank.count = 0;
    system->resourceBank.unk08 = NULL;
    system->resourceBank.unk0C = 0;
    system->resourceBank.unk10 = 0;
    system->resourceBank.unk14 = 0;
    system->resourceCount = 0;
    system->resources = NULL;
    system->resourceInstanceCount = 0;
    system->resourceInstances = NULL;
    return system;
}

void FieldPropSystem_Free(FieldPropSystem *system) {
    s32 i;

    for (i = 0; i < 7; i++) {
        if (system->handles[i] != NULL) {
            FieldPropHandle_Free(system->handles[i]);
        }
    }
    FieldPropSystem_FreeResourceInstances(system, &system->resourceBank);
    FieldPropSystem_FreeResources(system);
    FieldPropSystem_FreeResourceBundle(system);
    FieldPropSystem_FreeTextures(system);
    GFL_HeapFree(system);
}

void FieldPropSystem_Update(FieldPropSystem *system) {
    s32 i;
    u32 j;

    FieldPropRTCState_Update(&system->rtcState);
    for (i = 0; i < 7; i++) {
        if (system->handles[i] != NULL) {
            FieldPropSystem_UpdateResourceInstance(system, &system->handles[i]->instance);
        }
    }
    for (j = 0; j < system->resourceInstanceCount; j++) {
        FieldPropSystem_UpdateResourceInstance(system, &system->resourceInstances[j]);
    }
}

void FieldPropSystem_DrawAllHandles(FieldPropSystem *system) {
    s32 i;

    for (i = 0; i < 7; i++) {
        if (system->handles[i] != NULL) {
            FieldPropHandle_Draw(system->handles[i]);
        }
    }
}

void FieldPropSystem_LoadArea(FieldPropSystem *system, u16 zoneId, AreaData *area, FieldColorPostFX *postFx) {
    u32 bundleId = AreaData_GetPropBundleID(area);
    u32 bundleArcId;
    u32 textureArcId;
    u32 defaultResourceId;

    if (AreaData_IsExterior(area)) {
        bundleArcId = ARCID_AREA_BMDATA_EXT;
        textureArcId = ARCID_AREA_BMTEX_EXT;
        defaultResourceId = 0x15;
    } else {
        bundleArcId = ARCID_AREA_BMDATA_INT;
        textureArcId = ARCID_AREA_BMTEX_INT;
        defaultResourceId = 0x14;
    }
    FieldPropSystem_LoadResourceBundle(system, bundleArcId, bundleId);
    FieldPropSystem_LoadTextures(system, textureArcId, bundleId, postFx);
    FieldPropSystem_BuildResourceIDLUT(system, defaultResourceId);
    FieldPropSystem_InitResources(system, postFx);
    FieldPropSystem_InstantiateResources(system, &system->resourceBank);
}

FieldPropResourceInfo *FieldPropSystem_FindResourceInfo(FieldPropSystem *system, u32 resourceId) {
    u32 index = FieldPropSystem_ConvResourceIDToIndex(system, resourceId);
    return FieldPropResourceBundle_GetResourceInfo(system->resourceBundle, index);
}

FieldPropResourceInfo *FieldPropSystem_GetResourceInfo(FieldPropSystem *system, u32 index) {
    return FieldPropResourceBundle_GetResourceInfo(system->resourceBundle, index);
}

BOOL FieldPropSystem_CheckCreateDoorRequest(FieldPropSystem *system, u32 resourceId, VecFx32 *position,
                                            u32 *resourceIndex) {
    FieldPropResourceInfo *info;

    info = FieldPropSystem_FindResourceInfo(system, resourceId);
    if (info->doorResourceId == FIELD_PROP_DOOR_NONE) {
        return FALSE;
    }
    *resourceIndex = FieldPropSystem_ConvResourceIDToIndex(system, info->doorResourceId);
    VEC_Set(position, info->doorX << FX32_SHIFT, info->doorY << FX32_SHIFT, info->doorZ << FX32_SHIFT);
    return TRUE;
}

s32 FieldPropSystem_InstantiateProps(FieldPropSystem *system, FieldChunk *chunk, const FieldPropSourceInfo *infos,
                                     s32 count) {
    FieldPropInstance instance;
    s32 i;
    s32 n;
    u16 resourceId;

    i = 0;
    n = 0;
    while (i < count) {
        FieldPropSystem_InstantiateFromInfo(system, chunk, &infos[i], n);
        resourceId = infos[i].lowResourceId + (infos[i].highResourceId << 8);
        if (FieldPropSystem_CheckCreateDoorRequest(system, resourceId, &instance.pos.position,
                                                   &instance.resourceIndex) == TRUE) {
            instance.pos.rotationY = infos[i].rotationY;
            n++;
            instance.pos.position.x += infos[i].x;
            instance.pos.position.y += infos[i].y;
            instance.pos.position.z -= infos[i].z;
            FieldPropSystem_LinkPropToChunk(system, chunk, &instance, n);
        }
        n++;
        i++;
    }
    return n;
}

void FieldPropSystem_UnlinkChunk(FieldPropSystem *system, FieldChunk *chunk) {
    FieldPropSystem_ReleaseChunkPropHolders(system, chunk);
}

void FieldPropSystem_InstantiateFromInfo(FieldPropSystem *system, FieldChunk *chunk,
                                         const struct FieldPropSourceInfo *info, u32 propIndex) {
    FieldPropInstance instance;
    u16 resourceId;

    resourceId = info->lowResourceId + (info->highResourceId << 8);
    instance.resourceIndex = FieldPropSystem_ConvResourceIDToIndex(system, resourceId);
    VEC_Set(&instance.pos.position, info->x, info->y, -info->z);
    instance.pos.rotationY = info->rotationY;
    FieldPropSystem_LinkPropToChunk(system, chunk, &instance, propIndex);
}

void FieldPropSystem_DeleteHandle(FieldPropSystem *system, FieldPropHandle *handle) {
    s32 i;

    for (i = 0; i < 7; i++) {
        if (system->handles[i] == handle) {
            system->handles[i] = NULL;
            return;
        }
    }
}

void FieldPropSystem_RegistHandle(FieldPropSystem *system, FieldPropHandle *handle) {
    s32 i;

    for (i = 0; i < 7; i++) {
        if (system->handles[i] == NULL) {
            system->handles[i] = handle;
            return;
        }
    }
}

FieldPropHandle *FieldPropSystem_FindHandleByID(FieldPropSystem *system, u32 id) {
    u16 index;
    u16 marker;

    index = id & 0xffff000f;
    marker = id & 0xfff0;
    if (marker != 0xfff0) {
        return NULL;
    }
    if (index >= 7) {
        return NULL;
    }
    return system->handles[index];
}

u16 FieldPropSystem_GetHandleID(FieldPropSystem *system, FieldPropHandle *handle) {
    s32 i;

    if (handle == NULL) {
        return 0;
    }
    for (i = 0; i < 7; i++) {
        if (system->handles[i] == handle) {
            return 0xfff0 | i;
        }
    }
    return 0;
}

FieldPropResourceBank *FieldPropSystem_GetResourceBank(FieldPropSystem *system) {
    return &system->resourceBank;
}

void FieldPropSystem_LoadResourceBundle(FieldPropSystem *system, u16 arcId, u32 fileId) {
    ArcTool *arc;
    u32 count;

    arc = GFL_ArcSystemCreateFileHandle(arcId, HEAPID_TAIL(system->heapId));
    if (GFL_ArcToolGetDataMax(arc) <= fileId) {
        fileId = 0;
    }
    system->resourceBundle = GFL_ArcToolReadHeapNew(arc, fileId, system->heapId);
    count = (u32)system->resourceBundle->countFlags >> 1;
    system->resourceInfoCount = count;
    if (count > 0x200) {
        system->resourceInfoCount = FIELD_PROP_RESOURCE_INFO_MAX;
    }
    GFL_ArcToolFree(arc);
}

void FieldPropSystem_FreeResourceBundle(FieldPropSystem *system) {
    GFL_HeapFree(system->resourceBundle);
    system->resourceInfoCount = 0;
}

void FieldPropSystem_BuildResourceIDLUT(FieldPropSystem *system, u32 defaultResourceId) {
    u8 i;
    u8 defaultIndex;
    s32 j;
    FieldPropResourceInfo *info;

    MI_CpuFill8(system->resourceIdToIndex, FIELD_PROP_RESOURCE_INFO_MAX, 0x200);
    for (i = 0; i < system->resourceInfoCount; i++) {
        info = FieldPropSystem_GetResourceInfo(system, i);
        system->resourceIdToIndex[info->resourceId] = i;
    }
    defaultIndex = system->resourceIdToIndex[defaultResourceId];
    for (j = 0; j < 0x200; j++) {
        if (system->resourceIdToIndex[j] == FIELD_PROP_RESOURCE_INFO_MAX) {
            system->resourceIdToIndex[j] = defaultIndex;
        }
    }
}

u32 FieldPropSystem_ConvResourceIDToIndex(const FieldPropSystem *system, u32 resourceId) {
    u8 index;

    if (resourceId >= 0x200) {
        resourceId = 0;
    }
    index = system->resourceIdToIndex[resourceId];
    if (index >= FIELD_PROP_RESOURCE_INFO_MAX || index >= system->resourceInfoCount) {
        index = 0;
    }
    return index;
}

void *FieldPropResourceBundle_GetResourceInfo(FieldPropResourceBundle *bundle, u32 index) {
    return (u8 *)bundle + bundle->offsets[index];
}

void *FieldPropResourceBundle_GetModelData(FieldPropResourceBundle *bundle, u32 index) {
    u32 count;

    count = (u32)bundle->countFlags >> 1;
    return (u8 *)bundle + bundle->offsets[count + index];
}

void *FieldPropResourceAnimHeader_GetAnimData(FieldPropResourceAnimHeader *header, u32 index) {
    return (u8 *)header + header->animationIds[index];
}

void FieldPropSystem_LoadTextures(FieldPropSystem *system, u16 arcId, u32 fileId, FieldColorPostFX *postFx) {
    system->textureResource = GFL_G3DSystemReadArcSystemResource(arcId, fileId);
    if (postFx != NULL) {
        FieldColorPostFX_Apply(postFx, system->textureResource);
    }
    if (!GFL_G3DResourceUploadAndReleaseTexData(system->textureResource)) {
        return;
    }
}

void FieldPropSystem_FreeTextures(FieldPropSystem *system) {
    if (system->textureResource != NULL) {
        GFL_G3DResourceFreeTexData(system->textureResource);
        GFL_G3DResourceFree(system->textureResource);
        system->textureResource = NULL;
    }
}

u32 FieldPropResourceAnimHeader_GetAnimCount(const FieldPropResourceAnimHeader *header) {
    u32 i = 0;
    u32 count = 0;

    for (; i < 4; i++) {
        if (header->animationIds[i] != FIELD_PROP_ANIM_NONE) {
            count++;
        }
    }
    return count;
}

FieldPropResourceAnimHeader *FieldPropResourceInfo_GetAnimHeader(FieldPropResourceInfo *resourceInfo) {
    return &resourceInfo->animationHeader;
}

u8 FieldPropResourceInfo_GetTypeConv(const FieldPropResourceInfo *resourceInfo) {
    const u8 lut[16] = { 0, 1, 1, 1, 2, 0, 3, 4, 5, 6, 7, 8, 9, 1, 1, 1 };
    u16 type = resourceInfo->type;

    if (type >= 16) {
        return 0;
    }
    return lut[type];
}

void FieldPropRTCState_Init(FieldPropRTCState *state, u8 season) {
    state->dayPeriod = DAY_PERIOD_COUNT;
    state->season = season;
    FieldPropRTCState_Update(state);
}

void FieldPropRTCState_Update(FieldPropRTCState *state) {
    state->previousDayPeriod = state->dayPeriod;
    state->dayPeriod = GetRealTimeDayPeriod(state->season);
    state->dayPartChanged = state->dayPeriod != state->previousDayPeriod;
    state->playAnimIndex = FIELD_PROP_ANIM_IDX_FOR_DAY_PART[state->dayPeriod];
}

BOOL FieldPropRTCState_HasDayPartChanged(FieldPropRTCState *state) {
    return state->dayPartChanged;
}

u8 FieldPropRTCState_GetPlayAnimIndex(FieldPropRTCState *state) {
    return state->playAnimIndex;
}

void FieldPropSystem_InitResources(FieldPropSystem *system, FieldColorPostFX *postFx) {
    u32 count = system->resourceInfoCount;
    u8 i;

    if (count != 0) {
        system->resourceCount = count;
        system->resources =
            GFL_HeapAllocate(system->heapId, count * sizeof(FieldPropResource), TRUE, "field_buildmodel.c", 1099);
        for (i = 0; i < system->resourceCount; i++) {
            FieldPropSystem_InitResource(system, &system->resources[i], i, postFx);
        }
    }
}

void FieldPropSystem_FreeResources(FieldPropSystem *system) {
    u32 i;

    if (system->resources != NULL) {
        for (i = 0; i < system->resourceCount; i++) {
            FieldPropResource_Free(&system->resources[i]);
        }
        GFL_HeapFree(system->resources);
        system->resourceCount = 0;
        system->resources = NULL;
    }
}

void FieldPropSystem_InstantiateResources(FieldPropSystem *system, FieldPropResourceBank *bank) {
    u32 count = system->resourceInfoCount;
    u32 i;
    FieldPropResourceInstance *instance;

    if (count != 0) {
        bank->count = count;
        bank->handles = GFL_HeapAllocate(system->heapId, count * sizeof(FieldPropResourceInstanceHandle), TRUE,
                                         "field_buildmodel.c", 1148);
        system->resourceInstanceCount = count;
        system->resourceInstances = GFL_HeapAllocate(system->heapId, count * sizeof(FieldPropResourceInstance), TRUE,
                                                     "field_buildmodel.c", 1152);
        for (i = 0; i < system->resourceInstanceCount; i++) {
            instance = system->resourceInstances;
            FieldPropResourceInstance_Init(system, &instance[i], &system->resources[i]);
            bank->handles[i].actor = instance[i].actor;
            bank->handles[i].unk4 = 0;
        }
    }
}

void FieldPropSystem_FreeResourceInstances(FieldPropSystem *system, FieldPropResourceBank *bank) {
    u32 i;

    if (bank->handles != NULL) {
        GFL_HeapFree(bank->handles);
        bank->handles = NULL;
    }
    if (bank->unk08 != NULL) {
        GFL_HeapFree(bank->unk08);
        bank->unk08 = NULL;
    }
    if (system->resourceInstances != NULL) {
        for (i = 0; i < system->resourceInstanceCount; i++) {
            FieldPropResourceInstance_Free(&system->resourceInstances[i]);
        }
        GFL_HeapFree(system->resourceInstances);
        system->resourceInstanceCount = 0;
        system->resourceInstances = NULL;
    }
}

void FieldPropSystem_InitResource(FieldPropSystem *system, FieldPropResource *resource, u32 index,
                                  FieldColorPostFX *postFx) {
    FieldPropResourceAnimHeader *header;
    s32 count;
    s32 i;

    resource->info = FieldPropSystem_GetResourceInfo(system, index);
    resource->model = GFL_HeapAllocate(system->heapId, GFL_G3DResourceGetAllocSize(), TRUE, "field_buildmodel.c", 1213);
    GFL_G3DResourceSetup(resource->model, FieldPropResourceBundle_GetModelData(system->resourceBundle, index));
    header = FieldPropResourceInfo_GetAnimHeader(resource->info);
    count = FieldPropResourceAnimHeader_GetAnimCount(header);
    for (i = 0; i < 4; i++) {
        if (i < count) {
            resource->animations[i] =
                GFL_HeapAllocate(system->heapId, GFL_G3DResourceGetAllocSize(), TRUE, "field_buildmodel.c", 1224);
            GFL_G3DResourceSetup(resource->animations[i], FieldPropResourceAnimHeader_GetAnimData(header, i));
        } else {
            resource->animations[i] = NULL;
        }
    }
}

void FieldPropResource_Free(FieldPropResource *resource) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (resource->animations[i] != NULL) {
            GFL_HeapFree(resource->animations[i]);
            resource->animations[i] = NULL;
        }
    }
    if (resource->model != NULL) {
        GFL_HeapFree(resource->model);
        resource->model = NULL;
    }
}

void FieldPropResourceInstance_Init(FieldPropSystem *system, FieldPropResourceInstance *instance,
                                    FieldPropResource *resource) {
    FieldPropResourceAnimHeader *header = FieldPropResourceInfo_GetAnimHeader(resource->info);
    G3DModel *model = GFL_G3DMdlCreate(resource->model, 0, system->textureResource);
    G3DAnimation *animations[4];
    s32 i;
    FieldPropAnimControllerType type;

    for (i = 0; i < 4; i++) {
        if (resource->animations[i] != NULL) {
            animations[i] = GFL_G3DAnimCreate(model, resource->animations[i], 0);
        } else {
            animations[i] = NULL;
        }
    }
    instance->actor = GFL_G3DActorCreate(model, animations, 4);
    instance->resource = resource;
    type = header->controllerType;
    FIELD_PROP_ANMCNT_VTABLES[type].init(system, instance);
}

void FieldPropAnimController_Static_Init(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    s32 i;

    for (i = 0; i < 4; i++) {
        instance->animationState[i] = FIELD_PROP_ANIM_STATE_STOPPED;
    }
}

void FieldPropAnimController_Ambient_Init(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    FieldPropResourceAnimHeader *header;
    u32 count;
    s32 i;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    count = header->ambientAnimationCount;
    for (i = 0; i < 4 && i < count; i++) {
        GFL_G3DActorBindAnim(instance->actor, i);
        GFL_G3DActorResetAnimFrame(instance->actor, i);
        instance->animationState[i] = FIELD_PROP_ANIM_STATE_LOOP;
    }
    for (; i < 4; i++) {
        instance->animationState[i] = FIELD_PROP_ANIM_STATE_STOPPED;
    }
}

void FieldPropAnimController_RTC_Init(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    u32 animation;
    s32 i;

    FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    animation = FieldPropRTCState_GetPlayAnimIndex(&system->rtcState);
    for (i = 0; i < 4; i++) {
        if (i != animation) {
            instance->animationState[i] = FIELD_PROP_ANIM_STATE_STOPPED;
        } else {
            GFL_G3DActorBindAnim(instance->actor, i);
            GFL_G3DActorResetAnimFrame(instance->actor, i);
            instance->animationState[i] = FIELD_PROP_ANIM_STATE_LOOP;
        }
    }
}

void FieldPropResourceInstance_Free(FieldPropResourceInstance *instance) {
    G3DModel *model;
    G3DAnimation *animation;
    s32 count;
    s32 i;

    if (instance->actor != NULL) {
        count = GFL_G3DActorGetAnimCount(instance->actor);
        for (i = 0; i < count; i++) {
            animation = GFL_G3DActorGetAnim(instance->actor, i);
            if (animation != NULL) {
                GFL_G3DAnimFree(animation);
            }
        }
        model = GFL_G3DActorGetMdl(instance->actor);
        GFL_G3DActorFree(instance->actor);
        instance->actor = NULL;
        instance->resource = NULL;
        GFL_G3DMdlFree(model);
    }
}

void FieldPropSystem_UpdateResourceInstance(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    FieldPropResourceAnimHeader *header;
    FieldPropAnimControllerType type;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    type = header->controllerType;
    if (instance->actor != NULL) {
        FIELD_PROP_ANMCNT_VTABLES[type].update(system, instance);
    }
}

void FieldPropAnimController_Static_Update(FieldPropSystem *system, FieldPropResourceInstance *instance) {
}

void FieldPropAnimController_RTC_Update(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    u32 animation;

    animation = FieldPropRTCState_GetPlayAnimIndex(&system->rtcState);
    if (FieldPropRTCState_HasDayPartChanged(&system->rtcState)) {
        FieldPropResourceInstance_AnimStopAll(instance);
        GFL_G3DActorBindAnim(instance->actor, animation);
        GFL_G3DActorResetAnimFrame(instance->actor, animation);
        instance->animationState[animation] = FIELD_PROP_ANIM_STATE_LOOP;
    } else {
        GFL_G3DActorStepAnimFrameLoop(instance->actor, animation, FX32_ONE);
    }
}

void FieldPropAnimController_Ambient_Update(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    s32 i;

    for (i = 0; i < 4; i++) {
        GFL_G3DActorStepAnimFrameLoop(instance->actor, i, FX32_ONE);
    }
}

void FieldPropAnimController_Dynamic_Update(FieldPropSystem *system, FieldPropResourceInstance *instance) {
    fx32 step;
    s32 i;

    step = FX32_ONE;
    i = 0;
    for (; i < 4; i++) {
        switch (instance->animationState[i]) {
        case FIELD_PROP_ANIM_STATE_STOPPED:
        case FIELD_PROP_ANIM_STATE_PAUSED:
            break;
        case FIELD_PROP_ANIM_STATE_PLAY:
            if (!GFL_G3DActorStepAnimFrame(instance->actor, i, step)) {
                instance->animationState[i] = FIELD_PROP_ANIM_STATE_PAUSED;
            }
            break;
        case FIELD_PROP_ANIM_STATE_PLAY_INV:
            if (!GFL_G3DActorStepAnimFrame(instance->actor, i, -step)) {
                // BUG: The frame setter dereferences its frame pointer.
#ifdef BUGFIX
                fx32 frame = 0;
                GFL_G3DActorSetAnimFrame(instance->actor, i, &frame);
#else
                GFL_G3DActorSetAnimFrame(instance->actor, i, NULL);
#endif
                instance->animationState[i] = FIELD_PROP_ANIM_STATE_PAUSED;
            }
            break;
        case FIELD_PROP_ANIM_STATE_LOOP:
            GFL_G3DActorStepAnimFrameLoop(instance->actor, i, step);
            break;
        }
    }
}

void FieldPropResourceInstance_AnimSetPlay(FieldPropResourceInstance *instance, u32 animation) {
    FieldPropResourceAnimHeader *header;
    s32 count;
    s32 i;
    u32 offset;
    u32 index;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    count = header->ambientAnimationCount;
    offset = count * animation;
    for (i = 0; i < header->ambientAnimationCount; i++) {
        index = offset + i;
        GFL_G3DActorBindAnim(instance->actor, index);
        GFL_G3DActorResetAnimFrame(instance->actor, index);
        instance->animationState[offset + i] = FIELD_PROP_ANIM_STATE_PLAY;
    }
}

void FieldPropResourceInstance_AnimSetPlayLoop(FieldPropResourceInstance *instance, u32 animation) {
    FieldPropResourceAnimHeader *header;
    s32 count;
    s32 i;
    u32 offset;
    u32 index;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    count = header->ambientAnimationCount;
    offset = count * animation;
    for (i = 0; i < header->ambientAnimationCount; i++) {
        index = offset + i;
        GFL_G3DActorBindAnim(instance->actor, index);
        GFL_G3DActorResetAnimFrame(instance->actor, index);
        instance->animationState[offset + i] = FIELD_PROP_ANIM_STATE_LOOP;
    }
}

void FieldPropResourceInstance_AnimSetPlayInv(FieldPropResourceInstance *instance, u32 animation) {
    FieldPropResourceAnimHeader *header;
    s32 count;
    s32 i;
    u32 offset;
    u32 index;
    G3DAnimation *animationObj;
    NNSG3dAnmObj *renderObj;
    fx32 frame;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    count = header->ambientAnimationCount;
    offset = count * animation;
    for (i = 0; i < header->ambientAnimationCount; i++) {
        index = offset + i;
        GFL_G3DActorBindAnim(instance->actor, index);
        animationObj = GFL_G3DActorGetAnim(instance->actor, index);
        renderObj = GFL_G3DAnimGetRenderObj(animationObj);
        frame = NNS_G3dAnmObjGetNumFrame(renderObj);
        GFL_G3DActorSetAnimFrame(instance->actor, index, &frame);
        instance->animationState[offset + i] = FIELD_PROP_ANIM_STATE_PLAY_INV;
    }
}

void FieldPropResourceInstance_AnimSetPause(FieldPropResourceInstance *instance, u32 animation) {
    FieldPropResourceAnimHeader *header;
    s32 count;
    s32 i;
    u32 offset;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    count = header->ambientAnimationCount;
    offset = count * animation;
    for (i = 0; i < header->ambientAnimationCount; i++) {
        if (instance->animationState[offset + i] != FIELD_PROP_ANIM_STATE_STOPPED) {
            instance->animationState[offset + i] = FIELD_PROP_ANIM_STATE_PAUSED;
        }
    }
}

void FieldPropResourceInstance_AnimStopAll(FieldPropResourceInstance *instance) {
    s32 i;

    for (i = 0; i < 4; i++) {
        if (instance->animationState[i] != FIELD_PROP_ANIM_STATE_STOPPED) {
            GFL_G3DActorUnbindAnim(instance->actor, i);
            instance->animationState[i] = FIELD_PROP_ANIM_STATE_STOPPED;
        }
    }
}

void FieldPropResourceInstance_CallAnimCommand(FieldPropResourceInstance *instance, u32 animation, u32 command) {
    FieldPropResourceAnimHeader *header;
    u8 index;
    FieldPropAnimControllerType type;

    header = FieldPropResourceInfo_GetAnimHeader(instance->resource->info);
    type = header->controllerType;
    index = animation;
    if (index >= 4) {
        index = 0;
    }
    FIELD_PROP_ANMCNT_VTABLES[type].command(instance, index, command);
}

void FieldPropAnimController_Dynamic_ExecCommand(FieldPropResourceInstance *instance, u32 animation, u32 command) {
    switch (command) {
    case FIELD_PROP_ANIM_COMMAND_PLAY:
        FieldPropResourceInstance_AnimStopAll(instance);
        FieldPropResourceInstance_AnimSetPlay(instance, animation);
        break;
    case FIELD_PROP_ANIM_COMMAND_PLAY_INV:
        FieldPropResourceInstance_AnimStopAll(instance);
        FieldPropResourceInstance_AnimSetPlayInv(instance, animation);
        break;
    case FIELD_PROP_ANIM_COMMAND_LOOP:
        FieldPropResourceInstance_AnimStopAll(instance);
        FieldPropResourceInstance_AnimSetPlayLoop(instance, animation);
        break;
    case FIELD_PROP_ANIM_COMMAND_PAUSE:
        FieldPropResourceInstance_AnimSetPause(instance, animation);
        break;
    case FIELD_PROP_ANIM_COMMAND_STOP:
        FieldPropResourceInstance_AnimStopAll(instance);
        break;
    }
}

void FieldPropAnimController_Static_ExecCommand(FieldPropResourceInstance *instance, u32 animation, u32 command) {
}

BOOL FieldPropResourceInstance_IsAnimIdle(FieldPropResourceInstance *instance, u32 animation) {
    u8 index;

    index = animation;
    if (index >= 4) {
        index = 0;
    }
    switch (instance->animationState[index]) {
    case FIELD_PROP_ANIM_STATE_STOPPED:
        return TRUE;
    case FIELD_PROP_ANIM_STATE_LOOP:
        return FALSE;
    case FIELD_PROP_ANIM_STATE_PAUSED:
        return TRUE;
    case FIELD_PROP_ANIM_STATE_PLAY:
    case FIELD_PROP_ANIM_STATE_PLAY_INV:
        return FALSE;
    default:
        break;
    }
    return FALSE;
}

void FieldChunkPropHolder_Release(FieldPropSystem *system, FieldChunkPropHolder *holder) {
    holder->chunk = NULL;
    holder->savedResourceIndex = 0xffffffff;
    holder->propIndex = 0;
    holder->visible = 0;
    holder->instance = NULL;
}

FieldChunkPropHolder *FieldPropSystem_LinkPropToChunk(FieldPropSystem *system, FieldChunk *chunk,
                                                      FieldPropInstance *instance, u32 propIndex) {
    FieldChunkPropHolder *holder;
    u32 i;

    for (i = 0; i < 0x120; i++) {
        holder = &system->chunkPropHolders[i];
        if (holder->chunk != NULL) {
            continue;
        }
        FieldPropSystem_InstantiateProp(chunk, instance, propIndex);
        holder->chunk = chunk;
        holder->savedResourceIndex = -1;
        holder->propIndex = propIndex;
        holder->visible = TRUE;
        holder->instance = FieldChunk_GetPropInstance(chunk, propIndex);
        return holder;
    }
    return NULL;
}

void FieldPropSystem_ReleaseChunkPropHolders(FieldPropSystem *system, FieldChunk *chunk) {
    FieldChunkPropHolder *holders;
    s32 i;

    i = 0;
    holders = system->chunkPropHolders;
    for (; i < 0x120; i++) {
        if (holders[i].chunk == chunk) {
            FieldPropSystem_ReleaseChunkPropHolder(system, &holders[i]);
        }
    }
}

void FieldPropSystem_ReleaseChunkPropHolder(FieldPropSystem *system, FieldChunkPropHolder *holder) {
    FieldChunk_ReleasePropInstance(holder->chunk, holder->propIndex);
    FieldChunkPropHolder_Release(system, holder);
}

u8 FieldChunkPropHolder_GetResourceIndex(FieldChunkPropHolder *holder) {
    if (holder->instance->resourceIndex == FIELD_PROP_RESOURCE_INDEX_NONE) {
        return holder->savedResourceIndex;
    }
    return holder->instance->resourceIndex;
}

void FieldChunkPropHolder_SetVisible(FieldChunkPropHolder *holder, BOOL visible) {
    if (visible) {
        holder->instance->resourceIndex = holder->savedResourceIndex;
        holder->savedResourceIndex = 0xffffffff;
        holder->visible = 1;
    } else {
        holder->savedResourceIndex = holder->instance->resourceIndex;
        holder->instance->resourceIndex = FIELD_PROP_RESOURCE_INDEX_NONE;
        holder->visible = 0;
    }
}

void FieldChunkPropHolder_ChangeResourceID(FieldPropSystem *system, FieldChunkPropHolder *holder, u32 resourceId) {
    holder->instance->resourceIndex = FieldPropSystem_ConvResourceIDToIndex(system, resourceId);
}

static inline BOOL FieldPropAreaBounds_Contains(const FieldPropAreaBounds *bounds, fx32 x, fx32 z) {
    if (bounds->minX <= x && bounds->maxX >= x && bounds->minZ <= z && bounds->maxZ >= z) {
        return TRUE;
    }
    return FALSE;
}

FieldChunkPropHolder **FieldPropSystem_FindPropsInArea(FieldPropSystem *system, const FieldPropAreaBounds *bounds,
                                                       u32 filter, u32 *count) {
    u32 found = 0;
    FieldChunkPropHolder **props = GFL_HeapAllocate(system->heapId, 0x80, TRUE, "field_buildmodel.c", 1846);
    u32 i;
    FieldChunkPropHolder *holder;
    VecFx32 position;

    for (i = 0; i < 0x120; i++) {
        holder = &system->chunkPropHolders[i];
        if (holder->chunk == NULL) {
            continue;
        }
        if (filter != 0 && filter != FieldChunkPropHolder_GetPropType(system, holder)) {
            continue;
        }
        FieldChunk_GetWorldPosition(holder->chunk, &position);
        VEC_Add(&holder->instance->pos.position, &position, &position);
        if (FieldPropAreaBounds_Contains(bounds, position.x, position.z) == TRUE) {
            props[found] = holder;
            found++;
        }
    }
    *count = found;
    return props;
}

FieldChunkPropHolder *FieldPropSystem_FindProp(FieldPropSystem *system, u32 propId, const FieldPropAreaBounds *bounds) {
    u32 count;
    FieldChunkPropHolder **holders;
    FieldChunkPropHolder *holder;

    holders = FieldPropSystem_FindPropsInArea(system, bounds, propId, &count);
    holder = holders[0];
    GFL_HeapFree(holders);
    return holder;
}

FieldChunkPropHolder *FieldPropSystem_FindPropAtPosition(FieldPropSystem *system, u32 propId, const VecFx32 *position) {
    FieldPropAreaBounds bounds;

    FieldPropSearchArea_Set(&bounds, position);
    return FieldPropSystem_FindProp(system, propId, &bounds);
}

u8 FieldChunkPropHolder_GetPropType(FieldPropSystem *system, FieldChunkPropHolder *holder) {
    u32 index = FieldChunkPropHolder_GetResourceIndex(holder);
    if (index >= FIELD_PROP_RESOURCE_INFO_MAX || index >= system->resourceInfoCount) {
        index = 0;
    }
    return FieldPropResourceInfo_GetTypeConv(FieldPropSystem_GetResourceInfo(system, index));
}

void FieldChunkPropHolder_CallAnimCommand(FieldPropSystem *system, FieldChunkPropHolder *holder, u32 animation,
                                          u32 command) {
    u32 index = FieldChunkPropHolder_GetResourceIndex(holder);
    if (index >= FIELD_PROP_RESOURCE_INFO_MAX || index >= system->resourceInfoCount) {
        index = 0;
    }
    FieldPropResourceInstance_CallAnimCommand(&system->resourceInstances[index], animation, command);
}

void FieldChunkPropHolder_GetPositionAbs(FieldChunkPropHolder *holder, VecFx32 *position) {
    VecFx32 chunkPosition;
    FieldChunk_GetWorldPosition(holder->chunk, &chunkPosition);
    VEC_Add(&holder->instance->pos.position, &chunkPosition, position);
}

FieldPropHandle *FieldPropSystem_CreateHandleFromExisting(FieldPropSystem *system, FieldChunkPropHolder *prop) {
    FieldPropInstance *instance = prop->instance;
    FieldPropHandle *handle =
        GFL_HeapAllocate(system->heapId, sizeof(FieldPropHandle), FALSE, "field_buildmodel.c", 2006);
    VecFx32 offset;

    handle->system = system;
    handle->holder = prop;
    handle->animation = 0xffff;
    MTX_RotY33_(&handle->transform.rotation, FX_SinIdx(instance->pos.rotationY), FX_CosIdx(instance->pos.rotationY));
    FieldChunk_GetWorldPosition(prop->chunk, &handle->transform.translation);
    VEC_Add(&handle->transform.translation, &instance->pos.position, &handle->transform.translation);
    FieldG3DMapper_GetOriginOffset(system->mapper, &offset);
    VEC_Add(&handle->transform.translation, &offset, &handle->transform.translation);
    handle->transform.scale.x = FX32_ONE;
    handle->transform.scale.y = FX32_ONE;
    handle->transform.scale.z = FX32_ONE;
    FieldPropResourceInstance_Init(system, &handle->instance, &system->resources[instance->resourceIndex]);
    FieldPropSystem_RegistHandle(system, handle);
    FieldChunkPropHolder_SetVisible(handle->holder, FALSE);
    return handle;
}

FieldPropHandle *FieldPropSystem_CreateHandleAtPosition(FieldPropSystem *system, u32 propId, const VecFx32 *position) {
    FieldChunkPropHolder *holder;

    holder = FieldPropSystem_FindPropAtPosition(system, propId, position);
    if (holder == NULL) {
        return NULL;
    }
    return FieldPropSystem_CreateHandleFromExisting(system, holder);
}

FieldPropHandle *FieldPropSystem_CreateHandleNew(FieldPropSystem *system, u32 propId, SRTMatrix *transform) {
    FieldPropHandle *handle;
    u32 index;

    handle = GFL_HeapAllocate(system->heapId, sizeof(FieldPropHandle), FALSE, "field_buildmodel.c", 0x812);
    handle->system = system;
    handle->holder = NULL;
    handle->animation = 0xffff;
    handle->transform = *transform;
    index = FieldPropSystem_ConvResourceIDToIndex(system, propId);
    FieldPropResourceInstance_Init(system, &handle->instance, &system->resources[index]);
    FieldPropSystem_RegistHandle(system, handle);
    return handle;
}

void FieldPropHandle_Free(FieldPropHandle *handle) {
    if (handle != NULL) {
        FieldPropSystem_DeleteHandle(handle->system, handle);
        FieldPropResourceInstance_Free(&handle->instance);
        if (handle->holder != NULL) {
            FieldChunkPropHolder_SetVisible(handle->holder, TRUE);
        }
        GFL_HeapFree(handle);
    }
}

void FieldPropHandle_CallAnimCommand(FieldPropHandle *handle, u32 animation, u32 command) {
    if (handle != NULL) {
        handle->animation = animation;
        FieldPropResourceInstance_CallAnimCommand(&handle->instance, animation, command);
    }
}

void FieldPropHandle_CallAnimCommandSilent(FieldPropHandle *handle, u32 command) {
    if (handle != NULL) {
        FieldPropResourceInstance_CallAnimCommand(&handle->instance, handle->animation, command);
    }
}

BOOL FieldPropHandle_IsAnimFinished(FieldPropHandle *handle) {
    if (handle == NULL) {
        return TRUE;
    }
    if (FieldPropHandle_IsCurrentAnimIdle(handle) == TRUE) {
        FieldPropHandle_CallAnimCommandSilent(handle, 3);
        return TRUE;
    }
    return FALSE;
}

BOOL FieldPropHandle_IsAnimIdle(FieldPropHandle *handle, u32 animation) {
    if (handle == NULL) {
        return FALSE;
    }
    return FieldPropResourceInstance_IsAnimIdle(&handle->instance, animation);
}

BOOL FieldPropHandle_IsCurrentAnimIdle(FieldPropHandle *handle) {
    if (handle == NULL) {
        return FALSE;
    }
    return FieldPropResourceInstance_IsAnimIdle(&handle->instance, handle->animation);
}

u16 FieldPropHandle_GetPropType(FieldPropHandle *handle) {
    if (handle == NULL) {
        return 0;
    }
    return handle->instance.resource->info->type;
}

void FieldPropHandle_Draw(FieldPropHandle *handle) {
    if (handle != NULL) {
        GFL_G3DSystemDrawObjBBoxCull(handle->instance.actor, &handle->transform);
    }
}

BOOL FieldPropHandle_GetAnimSoundIDCore(FieldPropHandle *handle, u32 animation, u16 *soundId) {
    u32 type;
    u32 i;

    if (handle == NULL) {
        return FALSE;
    }
    type = FieldPropHandle_GetPropType(handle);
    *soundId = 0;
    if (animation >= 4) {
        return FALSE;
    }
    for (i = 0; i < 6; i++) {
        if (type == DOOR_SOUND_ID_LUT[i].propType) {
            *soundId = DOOR_SOUND_ID_LUT[i].soundIds[animation];
            return TRUE;
        }
    }
    return FALSE;
}

BOOL FieldPropHandle_GetAnimSoundID(FieldPropHandle *handle, u16 *soundId) {
    if (handle == NULL) {
        return FALSE;
    }
    return FieldPropHandle_GetAnimSoundIDCore(handle, handle->animation, soundId);
}

BOOL FieldPropHandle_IsAnimSoundFinished(FieldPropHandle *handle) {
    u16 soundId;

    if (FieldPropHandle_GetAnimSoundID(handle, &soundId) == FALSE) {
        return FALSE;
    }
    return GFL_SoundPlayerIsActive(GFL_SoundSequenceGetPlayerIndex(soundId));
}

void FieldPropSearchArea_Set(FieldPropAreaBounds *bounds, const VecFx32 *position) {
    bounds->minZ = position->z - (3 << 16);
    bounds->maxZ = position->z + (3 << 16);
    bounds->minX = position->x - (2 << 16);
    bounds->maxX = position->x + (2 << 16);
}
