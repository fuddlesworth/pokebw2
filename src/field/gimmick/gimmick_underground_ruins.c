#include "types.h"
#include "constants/arc.h"
#include "field/gimmick/gimmick_underground_ruins.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "nitro/fx.h"
#include "system/game/game_system.h"

// The gimmick of the Underground Ruins (zone 565): one animated model and four others, of which the scripts show one.
// The file's name is a guess, since the overlay holds no string

typedef struct {
    FieldExpObjSystem *expObj;
    Field *field;
} UndergroundRuinsGimmickWork;

// The actors 1 to 4 are the models the scripts show one of, and this one is shown to begin with
#define ACTOR_DEFAULT_MODEL 4

static void UndergroundRuins_LoadScene(UndergroundRuinsGimmickWork *work);
static void UndergroundRuins_FreeScene(UndergroundRuinsGimmickWork *work);
static void UndergroundRuins_StepAnimations(UndergroundRuinsGimmickWork *work);

static const G3DSceneAnimationSetup sAnimations[] = { { 1, 0 } };

static const G3DSceneResourceSetup sResources[] = {
    { ARCID_GIMMICK_UNDERGROUND_RUINS, 0, 0 }, { ARCID_GIMMICK_UNDERGROUND_RUINS, 1, 0 },
    { ARCID_GIMMICK_UNDERGROUND_RUINS, 2, 0 }, { ARCID_GIMMICK_UNDERGROUND_RUINS, 3, 0 },
    { ARCID_GIMMICK_UNDERGROUND_RUINS, 4, 0 }, { ARCID_GIMMICK_UNDERGROUND_RUINS, 5, 0 },
};

static const G3DSceneActorSetup sActors[] = {
    { 0, 0, 0, 0, sAnimations, NELEMS(sAnimations) },
    { 2, 0, 2, 0, NULL, 0 },
    { 3, 0, 3, 0, NULL, 0 },
    { 4, 0, 4, 0, NULL, 0 },
    { 5, 0, 5, 0, NULL, 0 },
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

void UndergroundRuins_Init(Field *field) {
    UndergroundRuinsGimmickWork *work;

    Field_AllocGimmickWorkBlock(field, 1, Field_GetHeapID(field), sizeof(UndergroundRuinsGimmickWork));
    work = Field_GetGimmickWorkBlock(field, 1);
    work->field = field;
    work->expObj = Field_GetExpObjSystem(field);
    UndergroundRuins_LoadScene(work);
}

void UndergroundRuins_End(Field *field) {
    UndergroundRuins_FreeScene(Field_GetGimmickWorkBlock(field, 1));
    Field_DeleteGimmickWorkBlock(field, 1);
}

void UndergroundRuins_Update(Field *field) {
    UndergroundRuins_StepAnimations(Field_GetGimmickWorkBlock(field, 1));
}

void UndergroundRuins_ShowModel(GameSystem *gsys, u8 model) {
    GameData *gameData;
    UndergroundRuinsGimmickWork *work;

    gameData = GSYS_GetGameData(gsys);
    work = Field_GetGimmickWorkBlock(GSYS_GetField(gsys), 1);
    FieldExpObj_SetActorHidden(work->expObj, 0, 1, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 2, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 3, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, 4, TRUE);
    FieldExpObj_SetActorHidden(work->expObj, 0, model + 1, FALSE);
}

void UndergroundRuins_SetAnimEnd(GameSystem *gsys, u16 atEnd) {
    GameData *gameData;
    UndergroundRuinsGimmickWork *work;
    FieldExpObjAnim *anm;
    fx32 lastFrame;
    int i;

    gameData = GSYS_GetGameData(gsys);
    work = Field_GetGimmickWorkBlock(GSYS_GetField(gsys), 1);
    for (i = 0; i < NELEMS(sAnimations); i++) {
        anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 0, i);
        FieldExpObj_SetAnim(work->expObj, 0, 0, i, TRUE);
        lastFrame = FieldExpObjAnim_GetLastFrame(anm);
        if (atEnd == 1) {
            FieldExpObj_SetAnimFrame(work->expObj, 0, 0, i, lastFrame);
        } else {
            FieldExpObj_SetAnimFrame(work->expObj, 0, 0, i, 0);
        }
    }
}

void UndergroundRuins_PlayAnim(GameSystem *gsys, u16 forward) {
    GameData *gameData;
    UndergroundRuinsGimmickWork *work;
    int i;
    FieldExpObjAnim *anm;

    gameData = GSYS_GetGameData(gsys);
    work = Field_GetGimmickWorkBlock(GSYS_GetField(gsys), 1);
    for (i = 0; i < NELEMS(sAnimations); i++) {
        anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 0, i);
        FieldExpObj_SetAnim(work->expObj, 0, 0, i, TRUE);
        if (forward == 1) {
            FieldExpObjAnim_SetFrameStep(anm, FX32_ONE);
        } else {
            FieldExpObjAnim_SetFrameStep(anm, -FX32_ONE);
        }
        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, FALSE);
    }
}

static void UndergroundRuins_LoadScene(UndergroundRuinsGimmickWork *work) {
    SRTMatrix *matrix;
    int i;

    LoadFieldExpandObjData(work->expObj, &sSceneSetup, 0);
    matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 0, 0);
    matrix->translation.x = FX32_CONST(208);
    matrix->translation.y = 0;
    matrix->translation.z = FX32_CONST(32);
    FieldExpObj_SetActorCulling(work->expObj, 0, 0, 1);
    FieldExpObj_SetActorHidden(work->expObj, 0, 0, FALSE);
    for (i = 0; i < NELEMS(sAnimations); i++) {
        FieldExpObjAnim *anm = FieldExpObj_GetAnimInfo(work->expObj, 0, 0, i);

        FieldExpObjAnim_SetLooped(anm, FALSE);
        FieldExpObjAnim_SetPaused(anm, TRUE);
        FieldExpObj_SetAnim(work->expObj, 0, 0, i, FALSE);
    }
    for (i = 1; i <= 4; i++) {
        u16 actor = i;

        matrix = FieldExpObj_GetActorMatrixPtr(work->expObj, 0, actor);
        matrix->translation.x = FX32_CONST(224);
        matrix->translation.y = 0;
        matrix->translation.z = FX32_CONST(112);
        FieldExpObj_SetActorCulling(work->expObj, 0, actor, 1);
        if (actor == ACTOR_DEFAULT_MODEL) {
            FieldExpObj_SetActorHidden(work->expObj, 0, actor, FALSE);
        } else {
            FieldExpObj_SetActorHidden(work->expObj, 0, actor, TRUE);
        }
    }
}

static void UndergroundRuins_FreeScene(UndergroundRuinsGimmickWork *work) {
    FieldExpObj_FreeScene(work->expObj, 0);
}

static void UndergroundRuins_StepAnimations(UndergroundRuinsGimmickWork *work) {
    FieldExpObj_StepAllAnimations(work->expObj);
}
