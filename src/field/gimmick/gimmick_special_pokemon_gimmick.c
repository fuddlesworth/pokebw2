// The field gimmick of the special Pokémon's zones, 53 and 614 (overlay 129), which script plugin 16 drives. The ROM
// embeds this file's name, sp_poke_gimmick.c. Its sound effects are Keldeo's form change, so the gimmick is probably
// the stage of that event. Four gimmicks (A to D here, in address order) differ in which scene of 3D models they add;
// each keeps its state in work block 1, which holds the field's expansion object system
#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/field_grid.h"
#include "field/field_task.h"
#include "field/gimmick/gimmick_special_pokemon_gimmick.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "system/game/game_event.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"

#define WORK_ID 1
#define WORK_SIZE 0x30

// The center of a grid square, in fx32

#define ACTOR_MOVEMENT_FLAG_SPECIAL_POKEMON 0x8000

#define OBJ_CODE_SPECIAL_POKEMON_STILL 123
#define OBJ_CODE_SPECIAL_POKEMON_SWORD 374

#define CURVE_ARC_FILE 3
// The curve's frames that GFL_G3DCurveCreateToLoadBuffer loads at a time, into the work block's buffer
#define CURVE_PRELOAD_COUNT 10

enum {
    CURVE_STATE_IDLE,
    CURVE_STATE_RUN,
};

// Which object code actor 2's effect gives the Pokémon, at its frame 12
enum {
    CURVE_PHASE_NONE,
    CURVE_PHASE_TO_STILL,
    CURVE_PHASE_TO_SWORD,
};

// The steps of the form change's event
enum {
    FORM_STEP_START,
    FORM_STEP_SHOW_ACTOR2,
    FORM_STEP_WAIT_TIMER,
    FORM_STEP_SHOW_FIRST,
    FORM_STEP_WAIT_FIRST,
    FORM_STEP_SHOW_SECOND,
    FORM_STEP_WAIT_SECOND,
    FORM_STEP_SHOW_THIRD,
    FORM_STEP_WAIT_THIRD,
    FORM_STEP_WAIT_LEAVE,
    FORM_STEP_WAIT_LEFT,
    FORM_STEP_END,
};

// Gimmick B's work of actor 0, 0x198 bytes: it runs a Pokémon of the zone along a curve of archive 305
struct SpecialPokemonGimmickCurve {
    FieldActor *actor;
    u8 buffer[0x180];
    G3DCurve *curve;
    VecFx32 basePosition;
    u8 state;
    u8 phase;
};

// What the task that lowers the actor to the ground keeps
typedef struct {
    FieldActor *actor;
    VecFx32 start;
    VecFx32 end;
} SpecialPokemonDropTask;

typedef struct {
    FieldExpObjSystem *system;
    Field *field;
    s32 timer;
} SpecialPokemonFormEventWork;

static void SpecialPokemonGimmick_StartDrop(SpecialPokemonGimmickCurve *curve, Field *field);
static BOOL SpecialPokemonGimmick_DropTask(void *data);
static void SpecialPokemonGimmick_InitScene(SpecialPokemonGimmickWork *work);
static void SpecialPokemonGimmick_FreeScene(SpecialPokemonGimmickWork *work);
static void SpecialPokemonGimmick_StepAnimations(SpecialPokemonGimmickWork *work);
static void SpecialPokemonGimmick_PlayAnimation(FieldExpObjSystem *system, u16 actor, u16 anm);
static void SpecialPokemonGimmick_PauseAnimation(FieldExpObjSystem *system, u16 actor, u16 anm);
static void SpecialPokemonGimmick_ShowAndPlay01(FieldExpObjSystem *system, u16 actor);
static BOOL SpecialPokemonGimmick_IsAnimation01Done(FieldExpObjSystem *system, u16 actor);
static void SpecialPokemonGimmick_PlayAnimation23(FieldExpObjSystem *system, u16 actor);
static void SpecialPokemonGimmick_PlayAnimation456(FieldExpObjSystem *system, u16 actor);
static BOOL SpecialPokemonGimmick_IsAnimation456Done(FieldExpObjSystem *system, u16 actor);
static GameEvent *SpecialPokemonGimmick_CreateFormEvent(GameSystem *gsys);
static GameEventReturnCode SpecialPokemonGimmick_FormEvent(GameEvent *event, u32 *state, void *data);

static const G3DSceneAnimationSetup sActor2AnimsB[2] = { { 9, 0 }, { 10, 0 } };
static const G3DSceneAnimationSetup sActor2AnimsD[2] = { { 9, 0 }, { 10, 0 } };
static const G3DSceneAnimationSetup sActor0Anims[3] = { { 2, 0 }, { 3, 0 }, { 4, 0 } };
static const G3DSceneAnimationSetup sActor1Anims[3] = { { 5, 0 }, { 6, 0 }, { 7, 0 } };
static const G3DSceneAnimationSetup sActor2AnimsC[3] = { { 9, 0 }, { 10, 0 }, { 11, 0 } };
static const G3DSceneAnimationSetup sSwordAnims[7] = { { 14, 0 }, { 15, 0 }, { 16, 0 }, { 17, 0 },
                                                       { 18, 0 }, { 19, 0 }, { 20, 0 } };

static const G3DSceneResourceSetup sResourcesA[8] = {
    { ARCID_SP_POKE_ACTORS, 4, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 7, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sResourcesB[11] = {
    { ARCID_SP_POKE_ACTORS, 4, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 7, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_CURVE, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_CURVE, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_CURVE, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sResourcesC[12] = {
    { ARCID_SP_POKE_ACTORS, 4, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 7, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_C, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_C, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_C, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_C, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneResourceSetup sResourcesD[21] = {
    { ARCID_SP_POKE_ACTORS, 4, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 7, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_ACTORS, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 0, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 1, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 2, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 3, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 4, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 5, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 6, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 7, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 8, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 9, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 10, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 11, 0, G3D_SCENE_RESOURCE_ARCSYS },
    { ARCID_SP_POKE_SCENE_D, 12, 0, G3D_SCENE_RESOURCE_ARCSYS },
};

static const G3DSceneActorSetup sActorsA[2] = {
    { 0, 0, 0, 0, sActor0Anims, 3 },
    { 1, 0, 1, 0, sActor1Anims, 3 },
};

static const G3DSceneActorSetup sActorsB[3] = {
    { 0, 0, 0, 0, sActor0Anims, 3 },
    { 1, 0, 1, 0, sActor1Anims, 3 },
    { 8, 0, 8, 0, sActor2AnimsB, 2 },
};

static const G3DSceneActorSetup sActorsC[3] = {
    { 0, 0, 0, 0, sActor0Anims, 3 },
    { 1, 0, 1, 0, sActor1Anims, 3 },
    { 8, 0, 8, 0, sActor2AnimsC, 3 },
};

static const G3DSceneActorSetup sActorsD[6] = {
    { 0, 0, 0, 0, sActor0Anims, 3 },  { 1, 0, 1, 0, sActor1Anims, 3 },  { 8, 0, 8, 0, sActor2AnimsD, 2 },
    { 11, 0, 11, 0, sSwordAnims, 7 }, { 12, 0, 12, 0, sSwordAnims, 7 }, { 13, 0, 13, 0, sSwordAnims, 7 },
};

static const G3DSceneSetup sSceneD = { sResourcesD, NELEMS(sResourcesD), sActorsD, NELEMS(sActorsD) };
static const G3DSceneSetup sSceneA = { sResourcesA, NELEMS(sResourcesA), sActorsA, NELEMS(sActorsA) };
static const G3DSceneSetup sSceneC = { sResourcesC, NELEMS(sResourcesC), sActorsC, NELEMS(sActorsC) };
static const G3DSceneSetup sSceneB = { sResourcesB, NELEMS(sResourcesB), sActorsB, NELEMS(sActorsB) };

// The animations of each actor of scene D
static const s32 sActorAnimCounts[6] = { 3, 3, 2, 7, 7, 7 };

// Where scene D's actors start
static const VecFx32 sActorPositions[6] = {
    { 0, 0, 0 },
    { 0, 0, 0 },
    { FIELD_GRID_CENTER(15), 0, FIELD_GRID_CENTER(13) },
    { FIELD_GRID_CENTER(17), 0, FIELD_GRID_CENTER(13) },
    { FIELD_GRID_CENTER(15), 6 * FX32_CONST(8), FIELD_GRID_CENTER(13) },
    { FIELD_GRID_CENTER(13), 0, FIELD_GRID_CENTER(13) },
};

// Sets up an animation of a scene 0 actor to start paused and not looping, at its first frame
static inline void SpecialPokemonGimmick_InitAnimation(FieldExpObjSystem *system, u16 actor, u16 anm) {
    FieldExpObjAnim *info = FieldExpObj_GetAnimInfo(system, 0, actor, anm);

    FieldExpObjAnim_SetLooped(info, FALSE);
    FieldExpObjAnim_SetPaused(info, TRUE);
    FieldExpObj_SetAnim(system, 0, actor, anm, FALSE);
}

void SpecialPokemonGimmickA_Init(Field *field) {
    SpecialPokemonGimmickWork *work;
    int i;
    FieldExpObjSystem *system;

    system = Field_GetExpObjSystem(field);
    Field_AllocGimmickWorkBlock(field, WORK_ID, Field_GetHeapID(field), WORK_SIZE);
    work = Field_GetGimmickWorkBlock(field, WORK_ID);
    work->field = field;
    work->system = Field_GetExpObjSystem(field);
    LoadFieldExpandObjData(system, &sSceneA, 0);
    FieldExpObj_SetActorHidden(system, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
    for (i = 0; i < 3; i++) {
        SpecialPokemonGimmick_InitAnimation(system, 0, i);
        SpecialPokemonGimmick_InitAnimation(system, 1, i);
    }
}

void SpecialPokemonGimmickA_End(Field *field) {
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);

    Field_DeleteGimmickWorkBlock(field, WORK_ID);
    FieldExpObj_FreeScene(system, 0);
}

void SpecialPokemonGimmickA_Update(Field *field) {
    FieldExpObj_StepAllAnimations(Field_GetExpObjSystem(field));
}

void SpecialPokemonGimmickB_Init(Field *field) {
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);
    HeapID heapId = Field_GetHeapID(field);
    SpecialPokemonGimmickWork *work;
    int i;
    u32 j;

    Field_AllocGimmickWorkBlock(field, WORK_ID, Field_GetHeapID(field), WORK_SIZE);
    work = Field_GetGimmickWorkBlock(field, WORK_ID);
    work->data.curve =
        GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(SpecialPokemonGimmickCurve), TRUE, "sp_poke_gimmick.c", 697);
    work->field = field;
    work->system = Field_GetExpObjSystem(field);
    FieldExpObj_AddScene(system, &sSceneB, 0);
    FieldExpObj_SetActorHidden(system, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
    for (i = 0; i < 3; i++) {
        SpecialPokemonGimmick_InitAnimation(system, 0, i);
        SpecialPokemonGimmick_InitAnimation(system, 1, i);
    }
    FieldExpObj_SetActorHidden(system, 0, 2, TRUE);
    for (j = 0; j < 2; j++) {
        SpecialPokemonGimmick_InitAnimation(system, 2, j);
    }
}

void SpecialPokemonGimmickB_End(Field *field) {
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);

    GFL_HeapFree(work->data.curve);
    Field_DeleteGimmickWorkBlock(field, WORK_ID);
    FieldExpObj_FreeScene(system, 0);
}

void SpecialPokemonGimmickB_Update(Field *field) {
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);
    SpecialPokemonGimmickCurve *curve = work->data.curve;
    VecFx32 pos;
    u32 i;

    switch (curve->state) {
    case CURVE_STATE_IDLE:
        break;
    case CURVE_STATE_RUN:
        if (!GFL_G3DCurveFrameStepLoop(curve->curve, FX32_ONE)) {
            GFL_G3DCurveGetNowTranslation(curve->curve, &pos);
            VEC_Add(&pos, &curve->basePosition, &pos);
            SetActorWPositionValue(curve->actor, &pos);
            if (curve->phase != CURVE_PHASE_NONE) {
                SRTMatrix *matrix = FieldExpObj_GetActorMatrixPtr(system, 0, 2);
                VecFx32 actorPosition;

                CopyActorWPosition(curve->actor, &actorPosition);
                matrix->translation = actorPosition;
                if (FieldExpObj_GetAnimFrame(system, 0, 2, 0) == FX32_CONST(12)) {
                    if (curve->phase == CURVE_PHASE_TO_SWORD) {
                        FieldActor_UpdateBlInfoForNewObjCode(curve->actor, OBJ_CODE_SPECIAL_POKEMON_SWORD);
                    } else {
                        FieldActor_UpdateBlInfoForNewObjCode(curve->actor, OBJ_CODE_SPECIAL_POKEMON_STILL);
                    }
                    SetActorMovementFlag(curve->actor, ACTOR_MOVEMENT_FLAG_SPECIAL_POKEMON);
                }
                if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, 2, 0)) == TRUE) {
                    FieldExpObj_SetActorHidden(system, 0, 2, TRUE);
                    curve->phase = CURVE_PHASE_NONE;
                }
            }
            // The curve's frames at which actor 2 appears: 554 in its still form, 835 with its sword
            switch (GFL_G3DCurveGetNowFrame(curve->curve) >> FX32_SHIFT) {
            case 554:
                curve->phase++;
                // fall through
            case 835:
                curve->phase++;
                CopyActorWPosition(curve->actor, &FieldExpObj_GetActorMatrixPtr(system, 0, 2)->translation);
                FieldExpObj_SetActorHidden(system, 0, 2, FALSE);
                for (i = 0; i < 2; i++) {
                    FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(system, 0, 2, i);

                    FieldExpObjAnim_SetLooped(anm, FALSE);
                    FieldExpObjAnim_SetPaused(anm, FALSE);
                    FieldExpObj_SetAnim(system, 0, 2, i, TRUE);
                    FieldExpObj_SetAnimFrame(system, 0, 2, i, 0);
                }
                break;
            }
        } else {
            GFL_G3DCurveFree(curve->curve);
            curve->curve = NULL;
            curve->state = CURVE_STATE_IDLE;
        }
        FieldActor_InvokeUpdateCallback(curve->actor);
        break;
    }
    FieldExpObj_StepAllAnimations(system);
}

void SpecialPokemonGimmick_StartChase(Field *field, u16 actorId) {
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);
    SpecialPokemonGimmickCurve *curve = work->data.curve;
    VecFx32 pos;

    curve->curve = GFL_G3DCurveCreateToLoadBuffer(Field_GetHeapID(field), ARCID_SP_POKE_CURVE, CURVE_ARC_FILE,
                                                  CURVE_PRELOAD_COUNT, curve->buffer, sizeof(curve->buffer));
    curve->actor = FindFieldActor(Field_GetActorSystem(field), actorId);
    if (curve->actor != NULL) {
        SetActorMovementFlag(curve->actor, ACTOR_MOVEMENT_FLAG_SPECIAL_POKEMON);
        CopyActorWPosition(curve->actor, &curve->basePosition);
        GFL_G3DCurveGetNowTranslation(curve->curve, &pos);
        VEC_Add(&pos, &curve->basePosition, &pos);
        SetActorWPositionValue(curve->actor, &pos);
        curve->state = CURVE_STATE_RUN;
        curve->phase = CURVE_PHASE_NONE;
    }
}

BOOL SpecialPokemonGimmick_IsChaseDone(Field *field) {
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);
    BOOL done = TRUE;

    if (work->data.curve->state != CURVE_STATE_IDLE) {
        done = FALSE;
    }
    return done;
}

void SpecialPokemonGimmick_DropActor(Field *field) {
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);

    SpecialPokemonGimmick_StartDrop(work->data.curve, field);
}

// Lowers the actor from where it is to the ground of grid square (5, 7), a square at a time
static void SpecialPokemonGimmick_StartDrop(SpecialPokemonGimmickCurve *curve, Field *field) {
    HeapID heapId = Field_GetHeapID(field);
    VecFx32 pos;
    VecFx32 ground;
    fx32 height;
    FieldTaskManager *taskManager;
    FieldTask *task;
    SpecialPokemonDropTask *drop;

    CopyActorWPosition(curve->actor, &pos);
    height = 0;
    ground.x = FIELD_GRID_CENTER(5);
    ground.y = 0;
    ground.z = FIELD_GRID_CENTER(7);
    GetHeightFromMap(curve->actor, &ground, &height);
    ground.y = height;
    taskManager = Field_GetTaskManager(field);
    task = FieldTask_Create(heapId, sizeof(SpecialPokemonDropTask), SpecialPokemonGimmick_DropTask);
    drop = FieldTask_GetData(task);
    drop->actor = curve->actor;
    drop->start = pos;
    drop->end = ground;
    FieldTaskManager_AddTask(taskManager, task, 0);
}

static BOOL SpecialPokemonGimmick_DropTask(void *data) {
    SpecialPokemonDropTask *drop = data;
    VecFx32 pos;

    CopyActorWPosition(drop->actor, &pos);
    if (pos.y > drop->end.y) {
        pos.y -= FX32_ONE;
        SetActorWPositionValue(drop->actor, &pos);
    } else {
        pos.y = drop->end.y;
        pos.x = drop->end.x;
        pos.z = drop->end.z;
        SetActorWPositionAll(drop->actor, &pos, GetActorFaceDirection(drop->actor));
        ClearActorMovementFlag(drop->actor, ACTOR_MOVEMENT_FLAG_SPECIAL_POKEMON);
        return TRUE;
    }
    return FALSE;
}

void SpecialPokemonGimmickC_Init(Field *field) {
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);
    u32 heapId = (Field_GetHeapID(field) & (HEAPID_TAIL_BIT - 1)) | HEAPID_TAIL_BIT;
    SpecialPokemonGimmickWork *work;
    int i;

    Field_AllocGimmickWorkBlock(field, WORK_ID, heapId, WORK_SIZE);
    work = Field_GetGimmickWorkBlock(field, WORK_ID);
    work->data.npc = GFL_HeapAllocate(heapId, sizeof(SpecialPokemonGimmickNpc), TRUE, "sp_poke_gimmick.c", 1144);
    work->field = field;
    work->system = Field_GetExpObjSystem(field);
    FieldExpObj_AddScene(system, &sSceneC, 0);
    FieldExpObj_SetActorHidden(system, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
    for (i = 0; i < 3; i++) {
        SpecialPokemonGimmick_InitAnimation(system, 0, i);
        SpecialPokemonGimmick_InitAnimation(system, 1, i);
    }
    for (i = 0; i < 3; i++) {
        SpecialPokemonGimmick_InitAnimation(system, 2, i);
    }
}

void SpecialPokemonGimmickC_End(Field *field) {
    FieldExpObjSystem *system = Field_GetExpObjSystem(field);
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(field, WORK_ID);

    GFL_HeapFree(work->data.npc);
    Field_DeleteGimmickWorkBlock(field, WORK_ID);
    FieldExpObj_FreeScene(system, 0);
}

void SpecialPokemonGimmickC_Update(Field *field) {
    FieldExpObj_StepAllAnimations(Field_GetExpObjSystem(field));
}

void SpecialPokemonGimmickD_Init(Field *field) {
    SpecialPokemonGimmickWork *work;

    Field_AllocGimmickWorkBlock(field, WORK_ID, Field_GetHeapID(field), WORK_SIZE);
    work = Field_GetGimmickWorkBlock(field, WORK_ID);
    work->field = field;
    work->system = Field_GetExpObjSystem(field);
    SpecialPokemonGimmick_InitScene(work);
}

void SpecialPokemonGimmickD_End(Field *field) {
    SpecialPokemonGimmick_FreeScene(Field_GetGimmickWorkBlock(field, WORK_ID));
    Field_DeleteGimmickWorkBlock(field, WORK_ID);
}

void SpecialPokemonGimmickD_Update(Field *field) {
    SpecialPokemonGimmick_StepAnimations(Field_GetGimmickWorkBlock(field, WORK_ID));
}

GameEvent *SpecialPokemonGimmick_CallFormEvent(GameSystem *gsys) {
    Field_GetGimmickWorkBlock(GSYS_GetField(gsys), WORK_ID);
    return SpecialPokemonGimmick_CreateFormEvent(gsys);
}

void SpecialPokemonGimmick_HideActor2(GameSystem *gsys) {
    SpecialPokemonGimmickWork *work = Field_GetGimmickWorkBlock(GSYS_GetField(gsys), WORK_ID);
    int i;

    FieldExpObj_SetActorHidden(work->system, 0, 2, TRUE);
    for (i = 0; i < 2; i++) {
        SpecialPokemonGimmick_PauseAnimation(work->system, 2, i);
    }
}

static void SpecialPokemonGimmick_InitScene(SpecialPokemonGimmickWork *work) {
    s32 anm;
    s32 animCount;
    u16 actor;
    SRTMatrix *matrix;

    FieldExpObj_AddScene(work->system, &sSceneD, 0);
    for (actor = 0; actor < 6; actor++) {
        animCount = sActorAnimCounts[actor];
        matrix = FieldExpObj_GetActorMatrixPtr(work->system, 0, actor);
        matrix->translation.x = sActorPositions[actor].x;
        matrix->translation.y = sActorPositions[actor].y;
        matrix->translation.z = sActorPositions[actor].z;
        FieldExpObj_SetActorCulling(work->system, 0, actor, 1);
        FieldExpObj_SetActorHidden(work->system, 0, actor, TRUE);
        for (anm = 0; anm < animCount; anm++) {
            FieldExpObjAnim *info = FieldExpObj_GetAnimInfo(work->system, 0, actor, anm);

            FieldExpObjAnim_SetLooped(info, FALSE);
            FieldExpObjAnim_SetPaused(info, TRUE);
            FieldExpObj_SetAnim(work->system, 0, actor, anm, FALSE);
        }
    }
}

static void SpecialPokemonGimmick_FreeScene(SpecialPokemonGimmickWork *work) {
    FieldExpObj_FreeScene(work->system, 0);
}

static void SpecialPokemonGimmick_StepAnimations(SpecialPokemonGimmickWork *work) {
    FieldExpObj_StepAllAnimations(work->system);
}

// Starts an animation at its first frame, played once
static void SpecialPokemonGimmick_PlayAnimation(FieldExpObjSystem *system, u16 actor, u16 anm) {
    FieldExpObjAnim *info = FieldExpObj_GetAnimInfo(system, 0, actor, anm);

    FieldExpObjAnim_SetLooped(info, FALSE);
    FieldExpObjAnim_SetPaused(info, FALSE);
    FieldExpObj_SetAnim(system, 0, actor, anm, TRUE);
    FieldExpObj_SetAnimFrame(system, 0, actor, anm, 0);
}

static void SpecialPokemonGimmick_PauseAnimation(FieldExpObjSystem *system, u16 actor, u16 anm) {
    FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(system, 0, actor, anm), TRUE);
    FieldExpObj_SetAnim(system, 0, actor, anm, FALSE);
}

// Shows an actor, stopping its animations but animations 0 and 1, which play
static void SpecialPokemonGimmick_ShowAndPlay01(FieldExpObjSystem *system, u16 actor) {
    u32 i;

    FieldExpObj_SetActorHidden(system, 0, actor, FALSE);
    for (i = 0; i < 7; i++) {
        SpecialPokemonGimmick_PauseAnimation(system, actor, i);
    }
    SpecialPokemonGimmick_PlayAnimation(system, actor, 0);
    SpecialPokemonGimmick_PlayAnimation(system, actor, 1);
}

static BOOL SpecialPokemonGimmick_IsAnimation01Done(FieldExpObjSystem *system, u16 actor) {
    if (!FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, actor, 0))) {
        return FALSE;
    }
    if (!FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, actor, 1))) {
        return FALSE;
    }
    return TRUE;
}

// Stops all animations but 2 and 3, which play
static void SpecialPokemonGimmick_PlayAnimation23(FieldExpObjSystem *system, u16 actor) {
    u32 i;

    for (i = 0; i < 7; i++) {
        SpecialPokemonGimmick_PauseAnimation(system, actor, i);
    }
    SpecialPokemonGimmick_PlayAnimation(system, actor, 2);
    SpecialPokemonGimmick_PlayAnimation(system, actor, 3);
}

// Stops all animations but 4, 5 and 6, which play
static void SpecialPokemonGimmick_PlayAnimation456(FieldExpObjSystem *system, u16 actor) {
    u32 i;

    for (i = 0; i < 7; i++) {
        SpecialPokemonGimmick_PauseAnimation(system, actor, i);
    }
    SpecialPokemonGimmick_PlayAnimation(system, actor, 4);
    SpecialPokemonGimmick_PlayAnimation(system, actor, 5);
    SpecialPokemonGimmick_PlayAnimation(system, actor, 6);
}

static BOOL SpecialPokemonGimmick_IsAnimation456Done(FieldExpObjSystem *system, u16 actor) {
    if (!FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, actor, 4))) {
        return FALSE;
    }
    if (!FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, actor, 5))) {
        return FALSE;
    }
    if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, actor, 6))) {
        return TRUE;
    }
    return FALSE;
}

static GameEvent *SpecialPokemonGimmick_CreateFormEvent(GameSystem *gsys) {
    Field *field = GSYS_GetField(gsys);
    GameEvent *event =
        GameEvent_Create(gsys, NULL, SpecialPokemonGimmick_FormEvent, sizeof(SpecialPokemonFormEventWork));
    SpecialPokemonFormEventWork *work = GameEvent_GetData(event);

    work->system = Field_GetExpObjSystem(field);
    work->field = field;
    work->timer = 0;
    return event;
}

// The three swordsmen (actors 5, 3 and 4) appear one after the other around actor 2, then leave together
static GameEventReturnCode SpecialPokemonGimmick_FormEvent(GameEvent *event, u32 *state, void *data) {
    SpecialPokemonFormEventWork *work = data;
    int i;

    Field_GetGimmickWorkBlock(GSYS_GetField(GameEvent_GetGameSystem(event)), WORK_ID);
    switch (*state) {
    case FORM_STEP_START:
        *state = FORM_STEP_SHOW_ACTOR2;
        break;
    case FORM_STEP_SHOW_ACTOR2:
        FieldExpObj_SetActorHidden(work->system, 0, 2, FALSE);
        for (i = 0; i < 2; i++) {
            SpecialPokemonGimmick_PlayAnimation(work->system, 2, i);
        }
        GFL_SoundSEPlay(SEQ_SE_SW_KERTIO_FORM_01);
        work->timer = 60;
        *state = FORM_STEP_WAIT_TIMER;
        break;
    case FORM_STEP_WAIT_TIMER:
        if (work->timer-- <= 0) {
            *state = FORM_STEP_SHOW_FIRST;
        }
        break;
    case FORM_STEP_SHOW_FIRST:
        SpecialPokemonGimmick_ShowAndPlay01(work->system, 5);
        GFL_SoundSEPlay(SEQ_SE_SW_KERTIO_FORM_02);
        *state = FORM_STEP_WAIT_FIRST;
        break;
    case FORM_STEP_WAIT_FIRST:
        if (SpecialPokemonGimmick_IsAnimation01Done(work->system, 5)) {
            SpecialPokemonGimmick_PlayAnimation23(work->system, 5);
            *state = FORM_STEP_SHOW_SECOND;
        }
        break;
    case FORM_STEP_SHOW_SECOND:
        SpecialPokemonGimmick_ShowAndPlay01(work->system, 3);
        GFL_SoundSEPlay(SEQ_SE_SW_KERTIO_FORM_02);
        *state = FORM_STEP_WAIT_SECOND;
        break;
    case FORM_STEP_WAIT_SECOND:
        if (SpecialPokemonGimmick_IsAnimation01Done(work->system, 3)) {
            SpecialPokemonGimmick_PlayAnimation23(work->system, 3);
            *state = FORM_STEP_SHOW_THIRD;
        }
        break;
    case FORM_STEP_SHOW_THIRD:
        SpecialPokemonGimmick_ShowAndPlay01(work->system, 4);
        GFL_SoundSEPlay(SEQ_SE_SW_KERTIO_FORM_02);
        *state = FORM_STEP_WAIT_THIRD;
        break;
    case FORM_STEP_WAIT_THIRD:
        if (SpecialPokemonGimmick_IsAnimation01Done(work->system, 4)) {
            SpecialPokemonGimmick_PlayAnimation23(work->system, 4);
            work->timer = 20;
            *state = FORM_STEP_WAIT_LEAVE;
        }
        break;
    case FORM_STEP_WAIT_LEAVE:
        if (work->timer-- <= 0) {
            SpecialPokemonGimmick_PlayAnimation456(work->system, 5);
            SpecialPokemonGimmick_PlayAnimation456(work->system, 3);
            SpecialPokemonGimmick_PlayAnimation456(work->system, 4);
            GFL_SoundSEPlay(SEQ_SE_SW_KERTIO_FORM_06);
            *state = FORM_STEP_WAIT_LEFT;
        }
        break;
    case FORM_STEP_WAIT_LEFT:
        if (SpecialPokemonGimmick_IsAnimation456Done(work->system, 5)) {
            FieldExpObj_SetActorHidden(work->system, 0, 5, TRUE);
            FieldExpObj_SetActorHidden(work->system, 0, 3, TRUE);
            FieldExpObj_SetActorHidden(work->system, 0, 4, TRUE);
            *state = FORM_STEP_END;
        }
        break;
    case FORM_STEP_END:
        return GAMEEVENT_DONE;
    }
    return GAMEEVENT_CONTINUE;
}
