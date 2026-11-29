#include "types.h"
#include "constants/arc.h"
#include "field/gimmick/gimmick_marine_tube.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/gfl_gf_standard.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"

#define GIMMICK_WORK_ID 1
#define GIMMICK_STATE_ID 50

#define MODEL_COUNT 13
#define FRAME_COUNT 20

// What the save keeps of the tube: the frame of each animation, and which of the tube's stages is shown
typedef struct {
    // A model's frames start at its own index, so they overlap those of the next model when it has two animations
    fx32 frames[FRAME_COUNT];
    u32 stage;
} MarineTubeState;

typedef struct {
    FieldExpObjSystem *expObj;
    Field *field;
    MarineTubeState *state;
} MarineTubeWork;

static void MarineTube_PlaceModels(MarineTubeWork *work);
static void MarineTube_ShowStage(MarineTubeWork *work);
static void MarineTube_FreeScene(MarineTubeWork *work);
static void MarineTube_StepAnimations(MarineTubeWork *work);
static void MarineTube_InitModel(FieldExpObjSystem *expObj, u16 model, int animCount, VecFx32 pos);
static void MarineTube_ShowModel(FieldExpObjSystem *expObj, u16 model);
static void MarineTube_SaveFrames(MarineTubeWork *work);
static void MarineTube_LoadFrames(MarineTubeWork *work);

static const G3DSceneResourceSetup sResources[29] = {
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 0, 0 },  { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 1, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 2, 0 },  { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 3, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 4, 0 },  { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 5, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 6, 0 },  { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 7, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 8, 0 },  { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 9, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 10, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 11, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 12, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 13, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 14, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 15, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 16, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 17, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 18, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 19, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 20, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 21, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 22, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 23, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 24, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 25, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 26, 0 }, { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 27, 0 },
    { ARCID_GIMMICK_EXPOBJ_MARINETUBE, 28, 0 },
};

static const G3DSceneAnimationSetup sModel0Animations[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sModel1Animations[] = { { 3, 0 } };
static const G3DSceneAnimationSetup sModel2Animations[] = { { 5, 0 } };
static const G3DSceneAnimationSetup sModel3Animations[] = { { 7, 0 } };
static const G3DSceneAnimationSetup sModel4Animations[] = { { 9, 0 }, { 10, 0 } };
static const G3DSceneAnimationSetup sModel5Animations[] = { { 12, 0 } };
static const G3DSceneAnimationSetup sModel6Animations[] = { { 14, 0 } };
static const G3DSceneAnimationSetup sModel7Animations[] = { { 16, 0 }, { 17, 0 } };
static const G3DSceneAnimationSetup sModel8Animations[] = { { 19, 0 }, { 20, 0 } };
static const G3DSceneAnimationSetup sModel9Animations[] = { { 22, 0 } };
static const G3DSceneAnimationSetup sModel10Animations[] = { { 24, 0 } };
static const G3DSceneAnimationSetup sModel11Animations[] = { { 26, 0 } };
static const G3DSceneAnimationSetup sModel12Animations[] = { { 28, 0 } };

static const G3DSceneActorSetup sActors[MODEL_COUNT] = {
    { 0, 0, 0, 0, sModel0Animations, NELEMS(sModel0Animations) },
    { 0, 0, 2, 0, sModel1Animations, NELEMS(sModel1Animations) },
    { 4, 0, 4, 0, sModel2Animations, NELEMS(sModel2Animations) },
    { 6, 0, 6, 0, sModel3Animations, NELEMS(sModel3Animations) },
    { 8, 0, 8, 0, sModel4Animations, NELEMS(sModel4Animations) },
    { 11, 0, 11, 0, sModel5Animations, NELEMS(sModel5Animations) },
    { 13, 0, 13, 0, sModel6Animations, NELEMS(sModel6Animations) },
    { 15, 0, 15, 0, sModel7Animations, NELEMS(sModel7Animations) },
    { 18, 0, 18, 0, sModel8Animations, NELEMS(sModel8Animations) },
    { 21, 0, 21, 0, sModel9Animations, NELEMS(sModel9Animations) },
    { 23, 0, 23, 0, sModel10Animations, NELEMS(sModel10Animations) },
    { 25, 0, 25, 0, sModel11Animations, NELEMS(sModel11Animations) },
    { 27, 0, 27, 0, sModel12Animations, NELEMS(sModel12Animations) },
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

// How many animations each model has
static const int sAnimationCounts[MODEL_COUNT] = { 1, 1, 1, 1, 2, 1, 1, 2, 2, 1, 1, 1, 1 };

void MarineTube_Init(Field *field) {
    GameData *gameData = GSYS_GetGameData(Field_GetGameSystem(field));
    MarineTubeWork *work;

    Field_AllocGimmickWorkBlock(field, GIMMICK_WORK_ID, Field_GetHeapID(field), sizeof(MarineTubeWork));
    work = Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID);
    work->field = field;
    work->expObj = Field_GetExpObjSystem(field);
    work->state = GimmickState_GetUserData(GameData_GetGimmickState(gameData), GIMMICK_STATE_ID);
    MarineTube_PlaceModels(work);
    MarineTube_ShowStage(work);
    MarineTube_LoadFrames(work);
}

void MarineTube_End(Field *field) {
    MarineTubeWork *work = Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID);

    MarineTube_SaveFrames(work);
    MarineTube_FreeScene(work);
    Field_DeleteGimmickWorkBlock(field, GIMMICK_WORK_ID);
}

void MarineTube_Update(Field *field) {
    MarineTube_StepAnimations(Field_GetGimmickWorkBlock(field, GIMMICK_WORK_ID));
}

// Shows the models of the saved stage, which loop
static void MarineTube_ShowStage(MarineTubeWork *work) {
    switch (work->state->stage) {
    case 0:
        MarineTube_ShowModel(work->expObj, 0);
        MarineTube_ShowModel(work->expObj, 1);
        MarineTube_ShowModel(work->expObj, 2);
        MarineTube_ShowModel(work->expObj, 3);
        MarineTube_ShowModel(work->expObj, 5);
        MarineTube_ShowModel(work->expObj, 6);
        MarineTube_ShowModel(work->expObj, 7);
        MarineTube_ShowModel(work->expObj, 8);
        break;
    case 1:
        MarineTube_ShowModel(work->expObj, 0);
        MarineTube_ShowModel(work->expObj, 1);
        MarineTube_ShowModel(work->expObj, 2);
        MarineTube_ShowModel(work->expObj, 3);
        MarineTube_ShowModel(work->expObj, 9);
        MarineTube_ShowModel(work->expObj, 10);
        MarineTube_ShowModel(work->expObj, 11);
        MarineTube_ShowModel(work->expObj, 12);
        break;
    case 2:
        MarineTube_ShowModel(work->expObj, 4);
        break;
    }
}

// Places the models, hidden
static void MarineTube_PlaceModels(MarineTubeWork *work) {
    VecFx32 positions[7] = {
        { FX32_CONST(256), FX32_CONST(0), FX32_CONST(256) },  { FX32_CONST(256), FX32_CONST(0), FX32_CONST(768) },
        { FX32_CONST(256), FX32_CONST(0), FX32_CONST(1280) }, { FX32_CONST(256), FX32_CONST(0), FX32_CONST(1792) },
        { FX32_CONST(256), FX32_CONST(0), FX32_CONST(2304) }, { FX32_CONST(256), FX32_CONST(0), FX32_CONST(2816) },
        { FX32_CONST(256), FX32_CONST(0), FX32_CONST(3328) },
    };
    VecFx32 positionA;
    VecFx32 positionB;
    VecFx32 positionC;

    LoadFieldExpandObjData(work->expObj, &sSceneSetup, 0);
    positionA = positions[3];
    MarineTube_InitModel(work->expObj, 0, 1, positionA);
    positionB = positions[1];
    MarineTube_InitModel(work->expObj, 1, 1, positionB);
    MarineTube_InitModel(work->expObj, 2, 1, positionA);
    MarineTube_InitModel(work->expObj, 3, 1, positionB);
    MarineTube_InitModel(work->expObj, 4, 2, positionA);
    positionC = positions[4];
    MarineTube_InitModel(work->expObj, 5, 1, positionC);
    MarineTube_InitModel(work->expObj, 6, 1, positionB);
    MarineTube_InitModel(work->expObj, 7, 2, positionC);
    MarineTube_InitModel(work->expObj, 8, 2, positionB);
    MarineTube_InitModel(work->expObj, 9, 1, positionA);
    MarineTube_InitModel(work->expObj, 10, 1, positionB);
    MarineTube_InitModel(work->expObj, 11, 1, positionA);
    MarineTube_InitModel(work->expObj, 12, 1, positionB);
}

static void MarineTube_FreeScene(MarineTubeWork *work) {
    FieldExpObj_FreeScene(work->expObj, 0);
}

static void MarineTube_StepAnimations(MarineTubeWork *work) {
    FieldExpObj_StepAllAnimations(work->expObj);
}

// Places the model, hidden, with its animations set looping and paused
static void MarineTube_InitModel(FieldExpObjSystem *expObj, u16 model, int animCount, VecFx32 pos) {
    SRTMatrix *matrix;
    FieldExpObjAnim *anm;
    int i;
    fx32 z = pos.z;
    fx32 y = pos.y;

    matrix = FieldExpObj_GetActorMatrixPtr(expObj, 0, model);
    matrix->translation.x = pos.x;
    matrix->translation.y = y;
    matrix->translation.z = z;
    FieldExpObj_SetActorCulling(expObj, 0, model, 0);
    FieldExpObj_SetActorHidden(expObj, 0, model, TRUE);
    for (i = 0; i < animCount; i++) {
        anm = FieldExpObj_GetAnimInfo(expObj, 0, model, i);
        FieldExpObjAnim_SetLooped(anm, TRUE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
        FieldExpObj_SetAnim(expObj, 0, model, i, FALSE);
    }
}

// Shows the model with its animations playing in a loop
static void MarineTube_ShowModel(FieldExpObjSystem *expObj, u16 model) {
    int animCount = sAnimationCounts[model];
    FieldExpObjAnim *anm;
    int i;

    FieldExpObj_SetActorHidden(expObj, 0, model, FALSE);
    for (i = 0; i < animCount; i++) {
        anm = FieldExpObj_GetAnimInfo(expObj, 0, model, i);
        FieldExpObj_SetAnim(expObj, 0, model, i, TRUE);
        FieldExpObjAnim_SetLooped(anm, TRUE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}

// Keeps the frame of each animation in the save
static void MarineTube_SaveFrames(MarineTubeWork *work) {
    FieldExpObjSystem *expObj = work->expObj;
    MarineTubeState *state = work->state;
    int i;
    int j;
    int animCount;

    for (i = 0; i < MODEL_COUNT; i++) {
        animCount = sAnimationCounts[i];
        for (j = 0; j < animCount; j++) {
            state->frames[i + j] = FieldExpObj_GetAnimFrame(expObj, 0, i, (u16)j);
        }
    }
}

// Sets each animation to the frame that the save kept
static void MarineTube_LoadFrames(MarineTubeWork *work) {
    FieldExpObjSystem *expObj = work->expObj;
    MarineTubeState *state = work->state;
    int i;
    int j;
    int animCount;

    for (i = 0; i < MODEL_COUNT; i++) {
        animCount = sAnimationCounts[i];
        for (j = 0; j < animCount; j++) {
            FieldExpObj_SetAnimFrame(expObj, 0, i, j, state->frames[i + j]);
        }
    }
}
