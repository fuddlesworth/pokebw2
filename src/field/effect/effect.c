// The ROM names this file field_effect.c.
// The field effects: the effects that a map has loaded, by ID, and the tasks that play them. The name is the ROM's
// own, from GFL_HeapAllocate's file argument. Function names from swan
// (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/arc.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/g3d/g3d_billboard.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nnsys/g3d.h"
#include "system/ui/ui_palette_anim.h"
#include "system/zone/zone_area_data.h"
#include "system/zone/zone_season.h"

// What an effect loads and frees
typedef struct {
    u32 id;
    void *(*create)(FieldEffects *effects, HeapID heapId);
    void (*free)(FieldEffects *effects, void *data);
} FieldEffectVTable;

// A loaded effect
typedef struct {
    u32 id;
    void *data;
} FieldEffectHandle;

struct FieldEffectTaskStore {
    u32 count;
    u16 heapId;
    FieldEffectTask *tasks;
    TCBManager *tcbManager;
    FieldEffects *effects;
};

struct FieldEffects {
    int count;
    u16 heapId;
    Field *field;
    ArcTool *arc;
    FieldEffectHandle *handles;
    u16 taskCount;
    u8 season;
    u8 isExterior;
    void *tcbManagerWork;
    TCBManager *tcbManager;
    FieldEffectTaskStore *taskStore;
    const u8 *luminanceTable;
};

static void FieldEffects_InitEffectBuffer(FieldEffects *effects);
static void FieldEffects_FreeEffectBuffer(FieldEffects *effects);
static FieldEffectHandle *FieldEffects_GetHandleByID(FieldEffects *effects, u32 id);
static const FieldEffectVTable *FieldEffects_GetVTable(u32 id);
static void FieldEffects_ExitObjectSystem(FieldEffects *effects);
static void FieldEffects_TCBManagerUpdate(FieldEffects *effects);
static void FieldEffects_DrawObjects(FieldEffects *effects);
static FieldEffectTaskStore *FieldEffectTCBStore_Create(HeapID heapId, TCBManager *tcbManager, u32 count,
                                                        FieldEffects *effects);
static void FieldEffects_DeleteObjectManager(FieldEffectTaskStore *store);
static void FieldEffects_DrawObjectManager(FieldEffectTaskStore *store);
static FieldEffectTask *FieldTerrainEffectTCB_Create(FieldEffectTaskStore *store, const FieldEffectTaskVTable *vtable,
                                                     const VecFx32 *pos, u32 mode, void *params, u32 priority);
static void FieldEffects_ObjectTask(TCB *tcb, void *data);
static void FieldEffects_InitObject(FieldEffectTask *task);
static void FieldEffects_DrawObject(FieldEffectTask *task);

const u32 STATIC_LOADED_FIELD_EFFECT_COUNT = 21;

static const VecFx32 FIELD_EFFECT_SCALE = { FX32_CONST(8), FX32_CONST(8), FX32_CONST(8) };

const u32 STATIC_LOADED_FIELD_EFFECT_IDS[21] = {
    FIELD_EFFECT_SHADOW,
    FIELD_EFFECT_DUST,
    FIELD_EFFECT_GRASS,
    FIELD_EFFECT_SURF_POKEMON,
    FIELD_EFFECT_EMOTION_BUBBLE,
    FIELD_EFFECT_FOOTMARK,
    FIELD_EFFECT_REFLECT,
    FIELD_EFFECT_RIPPLE,
    FIELD_EFFECT_HIDE,
    FIELD_EFFECT_BUBBLE,
    FIELD_EFFECT_SPLASH,
    FIELD_EFFECT_FISHING,
    FIELD_EFFECT_CUT,
    FIELD_EFFECT_LEAVES,
    FIELD_EFFECT_FUNFEST_SPARKLE,
    FIELD_EFFECT_ENCOUNTER_GRASS,
    FIELD_EFFECT_ENCOUNTER_REALLY_TALL_GRASS,
    FIELD_EFFECT_ENCOUNTER_DUST_CLOUD,
    FIELD_EFFECT_ENCOUNTER_WATER_0,
    FIELD_EFFECT_ENCOUNTER_WATER_1,
    FIELD_EFFECT_ENCOUNTER_FLYING_SHADOW,
};

static const FieldEffectVTable FIELD_EFFECT_VTABLES[FIELD_EFFECT_MAX + 1] = {
    { FIELD_EFFECT_SHADOW, FieldEffect_Shadow_Create, FieldEffect_Shadow_Free },
    { FIELD_EFFECT_DUST, playSmokeEffect, freeSmokeEffect },
    { FIELD_EFFECT_GRASS, loadGrassEffects, freeGrassEffects },
    { FIELD_EFFECT_SURF_POKEMON, FieldEffectSurfPokemon_Create, FieldEffectSurfPokemon_Delete },
    { FIELD_EFFECT_EMOTION_BUBBLE, FieldEffectEmotionBubble_Create, FieldEffectEmotionBubble_Delete },
    { FIELD_EFFECT_FOOTMARK, Footmark_Init, Footmark_Delete },
    { FIELD_EFFECT_REFLECT, FieldEffectReflect_Create, FieldEffectReflect_Delete },
    { FIELD_EFFECT_RIPPLE, FieldEffectRipple_Create, FieldEffectRipple_Delete },
    { FIELD_EFFECT_SURF_POKEMON_SPLASH, FieldEffectSurfPokemonSplash_Create, FieldEffectSurfPokemonSplash_Delete },
    { FIELD_EFFECT_ROCK_SMASH, FieldEffectRockSmash_Create, FieldEffectRockSmash_Delete },
    { FIELD_EFFECT_D06_ELECTRIC, StoneTask_Create, D06Electric_Delete },
    { FIELD_EFFECT_CUT, FieldEffectCut_Create, FieldEffectCut_Delete },
    { FIELD_EFFECT_FISHING, FieldEffectFishing_Create, FieldEffectFishing_Delete },
    { FIELD_EFFECT_BTRAIN, FieldEffect_BTrain_Create, FieldEffect_BTrain_Free },
    { FIELD_EFFECT_HIDE, Hide_CreateResources, Hide_DeleteResources },
    { FIELD_EFFECT_BUBBLE, FieldEffectBubble_CreateResource, FieldEffectBubble_DeleteResource },
    { FIELD_EFFECT_SPLASH, FieldEffectSplash_CreateModelResource, FieldEffectSplash_DeleteModelResource },
    { FIELD_EFFECT_LEAVES, FieldEffectLeaves_Create, FieldEffectLeaves_Delete },
    { FIELD_EFFECT_FUNFEST_SPARKLE, FieldEffectFunfestSparkle_Create, FieldEffectFunfestSparkle_Delete },
    { FIELD_EFFECT_ENCOUNTER_GRASS, EncounterTask_CreateGrass, EncounterTask_Delete },
    { FIELD_EFFECT_ENCOUNTER_REALLY_TALL_GRASS, EncounterTask_CreateReallyTallGrass, EncounterTask_Delete },
    { FIELD_EFFECT_ENCOUNTER_DUST_CLOUD, EncounterTask_CreateDustCloud, EncounterTask_Delete },
    { FIELD_EFFECT_ENCOUNTER_WATER_0, EncounterTask_CreateWater0, EncounterTask_Delete },
    { FIELD_EFFECT_ENCOUNTER_WATER_1, EncounterTask_CreateWater1, EncounterTask_Delete },
    { FIELD_EFFECT_ENCOUNTER_FLYING_SHADOW, EncounterTask_CreateFlyingShadow, EncounterTask_Delete },
    { FIELD_EFFECT_NONE, NULL, NULL },
};

FieldEffects *FieldEffects_Create(Field *field, int count, HeapID heapId) {
    VecFx32 scale;
    u8 polyId;
    BillboardActorScene *scene;
    FieldEffects *effects = GFL_HeapAllocate(heapId, sizeof(FieldEffects), TRUE, "field_effect.c", 128);

    effects->count = count;
    effects->heapId = heapId;
    effects->field = field;
    effects->arc = GFL_ArcSystemCreateFileHandle(ARCID_FIELD_EFFECT, heapId);
    effects->season = GameSystem_GetSeason(Field_GetGameSystem(field));
    effects->isExterior = AreaData_IsExterior(Field_GetAreaData(field));
    FieldEffects_InitEffectBuffer(effects);
    scene = BillboardActorSystem_GetScene(Field_GetEffectBillboardActor(effects->field));
    BillboardActorScene_SetGeomOrigin(scene, 0);
    scale = FIELD_EFFECT_SCALE;
    BillboardActorScene_SetScale(scene, &scale);
    polyId = 0;
    BillboardActorScene_SetBasePolyID(scene, &polyId);
    return effects;
}

void FieldEffects_Free(FieldEffects *effects) {
    FieldEffects_ExitObjectSystem(effects);
    FieldEffects_FreeEffectBuffer(effects);
    GFL_ArcToolFree(effects->arc);
    GFL_HeapFree(effects);
}

void FieldEffects_Update(FieldEffects *effects) {
    FieldEffects_TCBManagerUpdate(effects);
}

void FieldEffects_Draw(FieldEffects *effects) {
    FieldEffects_DrawObjects(effects);
}

Field *FieldEffects_GetField(FieldEffects *effects) {
    return effects->field;
}

struct FieldG3DObjSystem *FieldEffects_GetFieldMapData(FieldEffects *effects) {
    return Field_GetG3DObjSystem(effects->field);
}

ArcTool *FieldEffects_GetArc(FieldEffects *effects) {
    return effects->arc;
}

u32 FieldEffects_GetSeason(FieldEffects *effects) {
    return effects->season;
}

BOOL FieldEffects_GetAreaIsExterior(FieldEffects *effects) {
    return effects->isExterior;
}

void FieldEffects_Load(FieldEffects *effects, const u32 *ids, u32 count) {
    FieldEffectHandle *handle;
    const FieldEffectVTable *vtable;

    while (count != 0) {
        handle = FieldEffects_GetHandleByID(effects, FIELD_EFFECT_NONE);
        vtable = FieldEffects_GetVTable(*ids);
        handle->id = *ids;
        handle->data = vtable->create(effects, effects->heapId);
        ids++;
        count--;
    }
}

void FieldEffects_FreeEffect(FieldEffects *effects, u32 id) {
    FieldEffectHandle *handle = FieldEffects_GetHandleByID(effects, id);

    if (handle != NULL) {
        FieldEffects_GetVTable(id)->free(effects, handle->data);
        handle->id = FIELD_EFFECT_NONE;
        handle->data = NULL;
    }
}

BOOL FieldEffects_IsLoaded(FieldEffects *effects, u32 id) {
    if (FieldEffects_GetHandleByID(effects, id) != NULL) {
        return TRUE;
    }
    return FALSE;
}

void *FieldEffects_GetHandleData(FieldEffects *effects, u32 id) {
    return FieldEffects_GetHandleByID(effects, id)->data;
}

static void FieldEffects_InitEffectBuffer(FieldEffects *effects) {
    int i;
    FieldEffectHandle *handle;

    handle = GFL_HeapAllocate(effects->heapId, effects->count * sizeof(FieldEffectHandle), TRUE, "field_effect.c", 373);
    effects->handles = handle;
    for (i = 0; i < effects->count; i++, handle++) {
        handle->id = FIELD_EFFECT_NONE;
    }
}

static void FieldEffects_FreeEffectBuffer(FieldEffects *effects) {
    int i;
    FieldEffectHandle *handle = effects->handles;

    for (i = 0; i < effects->count; i++, handle++) {
        if (handle->id != FIELD_EFFECT_NONE) {
            FieldEffects_GetVTable(handle->id)->free(effects, handle->data);
            handle->id = FIELD_EFFECT_NONE;
            handle->data = NULL;
        }
    }
    GFL_HeapFree(effects->handles);
    effects->handles = NULL;
}

static FieldEffectHandle *FieldEffects_GetHandleByID(FieldEffects *effects, u32 id) {
    u32 count = effects->count;
    FieldEffectHandle *handle = effects->handles;

    for (; count != 0; count--, handle++) {
        if (handle->id == id) {
            return handle;
        }
    }
    return NULL;
}

// The effect's functions, or the empty last entry for an unknown ID
static const FieldEffectVTable *FieldEffects_GetVTable(u32 id) {
    int i;
    const FieldEffectVTable *vtable = FIELD_EFFECT_VTABLES;

    for (i = 0; i < FIELD_EFFECT_MAX; i++, vtable++) {
        if (vtable->id == id) {
            return vtable;
        }
    }
    return vtable;
}

void FieldEffects_TCBManagerInit(FieldEffects *effects, u32 count) {
    effects->taskCount = count;
    effects->tcbManagerWork =
        GFL_HeapAllocate(effects->heapId, GFL_TCBManagerCalculationAllocSize(count), FALSE, "field_effect.c", 476);
    effects->tcbManager = GFL_TCBManagerCreate(count, effects->tcbManagerWork);
    effects->taskStore = FieldEffectTCBStore_Create(effects->heapId, effects->tcbManager, count, effects);
}

FieldEffectTask *FieldEffects_TCBCreate(FieldEffects *effects, const FieldEffectTaskVTable *vtable, const VecFx32 *pos,
                                        u32 mode, void *params, u32 priority) {
    return FieldTerrainEffectTCB_Create(effects->taskStore, vtable, pos, mode, params, priority);
}

static void FieldEffects_ExitObjectSystem(FieldEffects *effects) {
    if (effects->taskStore != NULL) {
        FieldEffects_DeleteObjectManager(effects->taskStore);
        GFL_TCBManagerDelete(effects->tcbManager);
        GFL_HeapFree(effects->tcbManagerWork);
    }
}

static void FieldEffects_TCBManagerUpdate(FieldEffects *effects) {
    if (effects->tcbManager != NULL) {
        GFL_TCBManagerUpdate(effects->tcbManager);
    }
}

static void FieldEffects_DrawObjects(FieldEffects *effects) {
    if (effects->taskStore != NULL) {
        FieldEffects_DrawObjectManager(effects->taskStore);
    }
}

static FieldEffectTaskStore *FieldEffectTCBStore_Create(HeapID heapId, TCBManager *tcbManager, u32 count,
                                                        FieldEffects *effects) {
    FieldEffectTaskStore *store = GFL_HeapAllocate(heapId, sizeof(FieldEffectTaskStore), TRUE, "field_effect.c", 571);

    store->count = count;
    store->heapId = heapId;
    store->tasks = GFL_HeapAllocate(heapId, count * sizeof(FieldEffectTask), TRUE, "field_effect.c", 575);
    store->tcbManager = tcbManager;
    store->effects = effects;
    return store;
}

static void FieldEffects_DeleteObjectManager(FieldEffectTaskStore *store) {
    u32 i;

    for (i = 0; i < store->count; i++) {
        if (store->tasks[i].active) {
            FieldEffects_DeleteObject(&store->tasks[i]);
        }
    }
    GFL_HeapFree(store->tasks);
    GFL_HeapFree(store);
}

static void FieldEffects_DrawObjectManager(FieldEffectTaskStore *store) {
    u32 i;

    for (i = 0; i < store->count; i++) {
        if (store->tasks[i].active) {
            FieldEffects_DrawObject(&store->tasks[i]);
        }
    }
}

static FieldEffectTask *FieldTerrainEffectTCB_Create(FieldEffectTaskStore *store, const FieldEffectTaskVTable *vtable,
                                                     const VecFx32 *pos, u32 mode, void *params, u32 priority) {
    u32 i;
    FieldEffectTask *task = store->tasks;

    i = 0;
    do {
        if (!task->active) {
            MI_CpuFill8(task, 0, sizeof(FieldEffectTask));
            task->active = TRUE;
            task->vtable = *vtable;
            task->mode = mode;
            task->params = params;
            if (pos != NULL) {
                task->pos = *pos;
            }
            task->store = store;
            task->tcb = GFL_TCBManagerAddTask(store->tcbManager, FieldEffects_ObjectTask, task, priority);
            break;
        }
        i++;
        task++;
    } while (i < store->count);
    if (i < store->count) {
        FieldEffects_InitObject(task);
        return task;
    }
    return NULL;
}

static void FieldEffects_ObjectTask(TCB *tcb, void *data) {
    FieldEffects_UpdateObject(data);
}

static void FieldEffects_InitObject(FieldEffectTask *task) {
    if (task != NULL) {
        task->vtable.init(task, task->work);
    }
}

void FieldEffects_DeleteObject(FieldEffectTask *task) {
    if (task != NULL) {
        task->vtable.delete(task, task->work);
        GFL_TCBRemove(task->tcb);
        task->active = FALSE;
    }
}

void FieldEffects_UpdateObject(FieldEffectTask *task) {
    if (task != NULL) {
        task->vtable.update(task, task->work);
    }
}

static void FieldEffects_DrawObject(FieldEffectTask *task) {
    if (task != NULL) {
        task->vtable.draw(task, task->work);
    }
}

u32 FieldEffects_GetObjectMode(FieldEffectTask *task) {
    if (task != NULL) {
        return task->mode;
    }
    return 0;
}

void *FieldEffects_GetObjectParam(FieldEffectTask *task) {
    if (task != NULL) {
        return task->params;
    }
    return NULL;
}

void FieldEffects_GetObjectPosition(FieldEffectTask *task, VecFx32 *pos) {
    if (task != NULL) {
        *pos = task->pos;
    }
}

void FieldEffects_SetObjectPosition(FieldEffectTask *task, const VecFx32 *pos) {
    if (task != NULL) {
        task->pos = *pos;
    }
}

void *FieldEffects_GetObjectWork(FieldEffectTask *task) {
    if (task != NULL) {
        return task->work;
    }
    return NULL;
}

void FieldEffects_SetLuminanceTable(FieldEffects *effects, const u8 *table) {
    effects->luminanceTable = table;
}

// Recolor the texture's palettes through the luminance table, if the map has one
void FieldEffects_ApplyLuminanceTable(FieldEffects *effects, G3DResource *resource) {
    NNSG3dResTex *tex;

    if (effects->luminanceTable != NULL) {
        tex = NNS_G3dGetTex(GFL_G3DResourceGetResourceData(resource));
        ColorFilter_ApplyLUT((u16 *)((u8 *)tex + tex->plttInfo.ofsPlttData),
                             (tex->plttInfo.sizePltt << 3) / sizeof(u16), effects->luminanceTable);
    }
}
