#ifndef POKEBW2_FIELD_MAP_MAP_BUILD_MODEL_H
#define POKEBW2_FIELD_MAP_MAP_BUILD_MODEL_H

#include "types.h"
#include "field/map/map_g3d_map.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

// The most resource infos a prop system has, which is also what resourceIdToIndex holds for a resource it has none of
#define FIELD_PROP_RESOURCE_INFO_MAX 0x80
// A resource info without a door, an animation slot without an animation, and a resource instance without a resource
#define FIELD_PROP_DOOR_NONE 0xffff
#define FIELD_PROP_ANIM_NONE 0xffffffff
#define FIELD_PROP_RESOURCE_INDEX_NONE 0xffffffff

// What each of a prop's animations is doing, its animationState
enum {
    FIELD_PROP_ANIM_STATE_STOPPED,
    FIELD_PROP_ANIM_STATE_LOOP,
    // Paused, or played to its end
    FIELD_PROP_ANIM_STATE_PAUSED,
    FIELD_PROP_ANIM_STATE_PLAY,
    FIELD_PROP_ANIM_STATE_PLAY_INV,
};

// The commands of a dynamic prop's animations
enum {
    FIELD_PROP_ANIM_COMMAND_PLAY,
    FIELD_PROP_ANIM_COMMAND_PLAY_INV,
    FIELD_PROP_ANIM_COMMAND_LOOP,
    FIELD_PROP_ANIM_COMMAND_PAUSE,
    FIELD_PROP_ANIM_COMMAND_STOP,
};

// A prop of a chunk's or a land data patch's file: where it is, and its models
struct FieldPropSourceInfo {
    s32 x;
    s32 y;
    s32 z;
    u16 rotationY;
    u8 highResourceId;
    u8 lowResourceId;
};

struct FieldPropAreaBounds {
    fx32 minZ;
    fx32 maxZ;
    fx32 minX;
    fx32 maxX;
};

// The ways a prop's animations play, the index of its controller in field_buildmodel.c's FIELD_PROP_ANMCNT_VTABLES
typedef enum {
    FIELD_PROP_ANMCNT_STATIC,
    FIELD_PROP_ANMCNT_AMBIENT,
    FIELD_PROP_ANMCNT_DYNAMIC,
    FIELD_PROP_ANMCNT_RTC, // by the time of day
    FIELD_PROP_ANMCNT_COUNT
} FieldPropAnimControllerType;

// Partial resource layouts inferred from the Swan-named overlay 36 helpers.
struct FieldPropResourceAnimHeader {
    u8 controllerType; // FieldPropAnimControllerType
    u8 unk1;
    u8 ambientAnimationCount;
    u8 unk3;
    u32 animationIds[4];
};

// How a prop's animations play, by its animation header's controllerType: static, ambient, dynamic or by the time of
// day
struct FieldPropAnimController {
    void (*init)(FieldPropSystem *system, FieldPropResourceInstance *instance);
    void (*update)(FieldPropSystem *system, FieldPropResourceInstance *instance);
    void (*command)(FieldPropResourceInstance *instance, u32 animation, u32 command);
};

struct FieldPropResourceBundle {
    u8 unk0[2];
    u8 countFlags;
    u8 unk3;
    u32 offsets[1];
};

// Field names from swan's field_static_prop.h.
struct FieldPropResourceInfo {
    u16 resourceId;
    u16 type;
    u16 doorResourceId;
    s16 doorX;
    s16 doorY;
    s16 doorZ;
    u16 unk0c;
    u16 unk0e;
    FieldPropResourceAnimHeader animationHeader;
};

// A prop's loaded resources, 0x18 bytes. Layout from swan.
struct FieldPropResource {
    FieldPropResourceInfo *info;
    G3DResource *model;
    G3DResource *animations[4];
};

// A prop placed in a chunk's data. Layout from swan's field_static_prop.h.
struct FieldPropPosition {
    VecFx32 position;
    u16 rotationY;
    u16 pad0e;
};

struct FieldPropInstance {
    u32 resourceIndex;
    FieldPropPosition pos;
};

struct FieldChunkPropHolder {
    FieldChunk *chunk;
    u32 savedResourceIndex;
    u16 propIndex;
    u16 visible;
    FieldPropInstance *instance;
};

// Layout inferred from the Swan-named FieldPropRTCState helpers in overlay 36.
struct FieldPropRTCState {
    u32 dayPeriod;
    u32 previousDayPeriod;
    BOOL dayPartChanged;
    u8 playAnimIndex;
    u8 season;
    u8 padding[2];
};

struct FieldPropResourceInstanceHandle {
    G3DActor *actor;
    u32 unk4;
};

// The props' actors, which the mapper reads. Swan has the first two fields; the rest is cleared and freed with them
struct FieldPropResourceBank {
    FieldPropResourceInstanceHandle *handles;
    u32 count;
    void *unk08;
    u32 unk0C;
    u32 unk10;
    u32 unk14;
};

// Layout from swan
struct FieldPropSystem {
    u16 heapId;
    FieldG3DMapper *mapper;
    FieldPropRTCState rtcState;
    FieldPropResourceBundle *resourceBundle;
    u8 resourceIdToIndex[0x200];
    u32 resourceInfoCount;
    FieldPropResourceBank resourceBank;
    u32 resourceCount;
    FieldPropResource *resources;
    G3DResource *textureResource;
    u32 resourceInstanceCount;
    FieldPropResourceInstance *resourceInstances;
    FieldPropHandle *handles[7];
    FieldChunkPropHolder chunkPropHolders[0x120];
};

struct FieldPropResourceInstance {
    G3DActor *actor;
    FieldPropResource *resource;
    u32 animationState[4];
};

struct FieldPropHandle {
    FieldPropSystem *system;
    u32 animation;
    FieldChunkPropHolder *holder;
    FieldPropResourceInstance instance;
    SRTMatrix transform;
};

u32 FieldPropResourceAnimHeader_GetAnimCount(const FieldPropResourceAnimHeader *header);
FieldPropResourceAnimHeader *FieldPropResourceInfo_GetAnimHeader(FieldPropResourceInfo *resourceInfo);
u8 FieldPropResourceInfo_GetTypeConv(const FieldPropResourceInfo *resourceInfo);
u32 FieldPropSystem_ConvResourceIDToIndex(const FieldPropSystem *system, u32 resourceId);
void *FieldPropResourceBundle_GetResourceInfo(FieldPropResourceBundle *bundle, u32 index);
void *FieldPropResourceBundle_GetModelData(FieldPropResourceBundle *bundle, u32 index);
void *FieldPropResourceAnimHeader_GetAnimData(FieldPropResourceAnimHeader *header, u32 index);
FieldPropResourceInfo *FieldPropSystem_FindResourceInfo(FieldPropSystem *system, u32 resourceId);
FieldPropResourceInfo *FieldPropSystem_GetResourceInfo(FieldPropSystem *system, u32 index);
FieldPropResourceBank *FieldPropSystem_GetResourceBank(FieldPropSystem *system);
FieldPropSystem *FieldPropSystem_Create(HeapID heapId, FieldG3DMapper *mapper, u16 season);
// Loads the props of the area, and recolors their textures with the field's color post-FX
void FieldPropSystem_LoadArea(FieldPropSystem *system, u16 zoneId, AreaData *area, FieldColorPostFX *postFx);
void FieldPropSystem_LoadTextures(FieldPropSystem *system, u16 arcId, u32 fileId, FieldColorPostFX *postFx);
void FieldPropSystem_InitResources(FieldPropSystem *system, FieldColorPostFX *postFx);
void FieldPropSystem_InstantiateResources(FieldPropSystem *system, FieldPropResourceBank *bank);
void FieldPropSystem_InitResource(FieldPropSystem *system, FieldPropResource *resource, u32 index,
                                  FieldColorPostFX *postFx);
void FieldPropResource_Free(FieldPropResource *resource);
void FieldPropSystem_LoadResourceBundle(FieldPropSystem *system, u16 arcId, u32 fileId);
void FieldPropSystem_FreeResourceBundle(FieldPropSystem *system);
void FieldPropSystem_BuildResourceIDLUT(FieldPropSystem *system, u32 defaultResourceId);
void FieldPropSystem_FreeTextures(FieldPropSystem *system);
void FieldPropResourceInstance_CallAnimCommand(FieldPropResourceInstance *instance, u32 animation, u32 command);
BOOL FieldPropResourceInstance_IsAnimIdle(FieldPropResourceInstance *instance, u32 animation);
void FieldPropResourceInstance_Free(FieldPropResourceInstance *instance);
void FieldPropResourceInstance_Init(FieldPropSystem *system, FieldPropResourceInstance *instance,
                                    FieldPropResource *resource);
void FieldPropSystem_DeleteHandle(FieldPropSystem *system, FieldPropHandle *handle);
void FieldPropSystem_RegistHandle(FieldPropSystem *system, FieldPropHandle *handle);
u16 FieldPropSystem_GetHandleID(FieldPropSystem *system, FieldPropHandle *handle);
FieldPropHandle *FieldPropSystem_FindHandleByID(FieldPropSystem *system, u32 id);
void FieldPropSystem_UpdateResourceInstance(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropSystem_Update(FieldPropSystem *system);
void FieldPropSystem_DrawAllHandles(FieldPropSystem *system);
void FieldPropSystem_UnlinkChunk(FieldPropSystem *system, FieldChunk *chunk);
s32 FieldPropSystem_InstantiateProps(FieldPropSystem *system, FieldChunk *chunk, const FieldPropSourceInfo *infos,
                                     s32 count);
BOOL FieldPropSystem_CheckCreateDoorRequest(FieldPropSystem *system, u32 resourceId, VecFx32 *position,
                                            u32 *resourceIndex);
void FieldPropSystem_InstantiateFromInfo(FieldPropSystem *system, FieldChunk *chunk, const FieldPropSourceInfo *info,
                                         u32 propIndex);
void FieldPropSystem_FreeResourceInstances(FieldPropSystem *system, FieldPropResourceBank *bank);
void FieldPropSystem_FreeResources(FieldPropSystem *system);
void FieldPropSystem_Free(FieldPropSystem *system);
void FieldPropSystem_InstantiateProp(FieldChunk *chunk, FieldPropInstance *instance, u32 propIndex);
FieldPropInstance *FieldChunk_GetPropInstance(FieldChunk *chunk, u32 propIndex);
FieldChunkPropHolder *FieldPropSystem_LinkPropToChunk(FieldPropSystem *system, FieldChunk *chunk,
                                                      FieldPropInstance *instance, u32 propIndex);
void FieldChunkPropHolder_Release(FieldPropSystem *system, FieldChunkPropHolder *holder);
void FieldPropSystem_ReleaseChunkPropHolders(FieldPropSystem *system, FieldChunk *chunk);
void FieldPropSystem_ReleaseChunkPropHolder(FieldPropSystem *system, FieldChunkPropHolder *holder);
u8 FieldChunkPropHolder_GetResourceIndex(FieldChunkPropHolder *holder);
u8 FieldChunkPropHolder_GetPropType(FieldPropSystem *system, FieldChunkPropHolder *holder);
void FieldChunkPropHolder_SetVisible(FieldChunkPropHolder *holder, BOOL visible);
void FieldChunkPropHolder_ChangeResourceID(FieldPropSystem *system, FieldChunkPropHolder *holder, u32 resourceId);
void FieldPropRTCState_Init(FieldPropRTCState *state, u8 season);
void FieldPropAnimController_Static_Update(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_Static_Init(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_Ambient_Init(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_RTC_Init(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_Static_ExecCommand(FieldPropResourceInstance *instance, u32 animation, u32 command);
void FieldPropAnimController_Ambient_Update(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_RTC_Update(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_Dynamic_Update(FieldPropSystem *system, FieldPropResourceInstance *instance);
void FieldPropAnimController_Dynamic_ExecCommand(FieldPropResourceInstance *instance, u32 animation, u32 command);
void FieldPropResourceInstance_AnimStopAll(FieldPropResourceInstance *instance);
void FieldPropResourceInstance_AnimSetPlay(FieldPropResourceInstance *instance, u32 animation);
void FieldPropResourceInstance_AnimSetPlayLoop(FieldPropResourceInstance *instance, u32 animation);
void FieldPropResourceInstance_AnimSetPlayInv(FieldPropResourceInstance *instance, u32 animation);
void FieldPropResourceInstance_AnimSetPause(FieldPropResourceInstance *instance, u32 animation);
void FieldPropRTCState_Update(FieldPropRTCState *state);
BOOL FieldPropRTCState_HasDayPartChanged(FieldPropRTCState *state);
u8 FieldPropRTCState_GetPlayAnimIndex(FieldPropRTCState *state);

void FieldPropHandle_CallAnimCommand(FieldPropHandle *handle, u32 animation, u32 command);
void FieldPropHandle_CallAnimCommandSilent(FieldPropHandle *handle, u32 command);
BOOL FieldPropHandle_IsAnimIdle(FieldPropHandle *handle, u32 animation);
BOOL FieldPropHandle_IsCurrentAnimIdle(FieldPropHandle *handle);
BOOL FieldPropHandle_IsAnimFinished(FieldPropHandle *handle);
u16 FieldPropHandle_GetPropType(FieldPropHandle *handle);
void FieldPropHandle_Draw(FieldPropHandle *handle);
BOOL FieldPropHandle_GetAnimSoundIDCore(FieldPropHandle *handle, u32 animation, u16 *soundId);
BOOL FieldPropHandle_GetAnimSoundID(FieldPropHandle *handle, u16 *soundId);
BOOL FieldPropHandle_IsAnimSoundFinished(FieldPropHandle *handle);
void FieldPropHandle_Free(FieldPropHandle *handle);
void FieldChunkPropHolder_CallAnimCommand(FieldPropSystem *system, FieldChunkPropHolder *prop, u32 animation,
                                          u32 command);
FieldPropHandle *FieldPropSystem_CreateHandleNew(FieldPropSystem *system, u32 propId, SRTMatrix *transform);
FieldPropHandle *FieldPropSystem_CreateHandleFromExisting(FieldPropSystem *system, FieldChunkPropHolder *prop);
FieldPropHandle *FieldPropSystem_CreateHandleAtPosition(FieldPropSystem *system, u32 propId, const VecFx32 *position);
FieldChunkPropHolder *FieldPropSystem_FindProp(FieldPropSystem *system, u32 propId, const FieldPropAreaBounds *bounds);
FieldChunkPropHolder *FieldPropSystem_FindPropAtPosition(FieldPropSystem *system, u32 propId, const VecFx32 *position);
FieldChunkPropHolder **FieldPropSystem_FindPropsInArea(FieldPropSystem *system, const FieldPropAreaBounds *bounds,
                                                       u32 filter, u32 *count);
void FieldPropSearchArea_Set(FieldPropAreaBounds *bounds, const VecFx32 *position);
void FieldChunkPropHolder_GetPositionAbs(FieldChunkPropHolder *prop, VecFx32 *position);

#endif // POKEBW2_FIELD_MAP_MAP_BUILD_MODEL_H
