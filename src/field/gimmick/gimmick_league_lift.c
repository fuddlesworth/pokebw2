#include "types.h"
#include "constants/arc.h"
#include "field/gimmick/gimmick_league_lift.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "nitro/fx.h"

typedef struct {
    u16 heapId;
} LeagueLiftGimmickWork;

void GimmickLeagueLift_LoadScene(LeagueLiftGimmickWork *work, Field *field);
void GimmickLeagueLift_DummyInit(LeagueLiftGimmickWork *work, Field *field);
void GimmickLeagueLift_DummyEnd(LeagueLiftGimmickWork *work, Field *field);

static const G3DSceneAnimationSetup sAnimations01[] = { { 1, 0 } };
static const G3DSceneAnimationSetup sAnimations03[] = { { 3, 0 }, { 4, 0 } };

static const G3DSceneActorSetup sActors[2] = {
    { 0, 0, 0, 0, sAnimations01, NELEMS(sAnimations01) },
    { 2, 0, 2, 0, sAnimations03, NELEMS(sAnimations03) },
};

static const G3DSceneResourceSetup sResources[] = {
    { ARCID_GIMMICK_LEAGUE_STATUE, 1, 0 },  { ARCID_GIMMICK_LEAGUE_STATUE, 8, 0 },
    { ARCID_GIMMICK_LEAGUE_STATUE, 3, 0 },  { ARCID_GIMMICK_LEAGUE_STATUE, 14, 0 },
    { ARCID_GIMMICK_LEAGUE_STATUE, 23, 0 },
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

// Where each actor is
static const VecFx32 sActorPositions[2] = {
    { FX32_CONST(480), FX32_CONST(2), FX32_CONST(1296) },
    { FX32_CONST(480), FX32_CONST(2), FX32_CONST(1296) },
};

void GimmickLeagueLift_Init(Field *field) {
    u16 heapId;
    LeagueLiftGimmickWork *work;

    heapId = Field_GetHeapID(field);
    work = Field_AllocGimmickWorkBlock(field, 1, heapId, sizeof(LeagueLiftGimmickWork));
    work->heapId = heapId;
    GimmickLeagueLift_LoadScene(work, field);
    GimmickLeagueLift_DummyInit(work, field);
}

void GimmickLeagueLift_End(Field *field) {
    LeagueLiftGimmickWork *work;

    work = Field_GetGimmickWorkBlock(field, 1);
    GimmickLeagueLift_DummyEnd(work, field);
    Field_DeleteGimmickWorkBlock(field, 1);
}

void GimmickLeagueLift_Update(Field *field) {
    FieldExpObj_StepAllAnimations(Field_GetExpObjSystem(field));
}

void GimmickLeagueLift_PlayLiftAnim(Field *field) {
    FieldExpObjSystem *system;
    FieldExpObjAnim *anm;

    system = Field_GetExpObjSystem(field);
    FieldExpObj_SetAnim(system, 0, 0, 0, TRUE);
    anm = FieldExpObj_GetAnimInfo(system, 0, 0, 0);
    FieldExpObjAnim_SetLooped(anm, FALSE);
}

void GimmickLeagueLift_StopLiftAnim(Field *field) {
    FieldExpObj_SetAnim(Field_GetExpObjSystem(field), 0, 0, 0, FALSE);
}

BOOL GimmickLeagueLift_IsLiftAnimDone(Field *field) {
    s32 i;
    FieldExpObjSystem *system;
    FieldExpObjAnim *anm;

    system = Field_GetExpObjSystem(field);
    for (i = 0; i < 1; i++) {
        anm = FieldExpObj_GetAnimInfo(system, 0, 0, i);
        if (!FieldExpObjAnim_IsPlaybackFinished(anm)) {
            return FALSE;
        }
    }
    return TRUE;
}

void GimmickLeagueLift_HideArrivalModel(Field *field) {
    s32 i;
    FieldExpObjSystem *system;

    system = Field_GetExpObjSystem(field);
    FieldExpObj_SetActorHidden(system, 0, 1, TRUE);
    for (i = 0; i < 2; i++) {
        FieldExpObj_SetAnim(system, 0, 1, i, FALSE);
    }
}

void GimmickLeagueLift_PlayArrivalModel(Field *field) {
    s32 i;
    s32 j;
    FieldExpObjSystem *system;
    FieldExpObjAnim *anm;

    system = Field_GetExpObjSystem(field);
    FieldExpObj_SetActorHidden(system, 0, 1, FALSE);
    for (i = 0; i < 2; i++) {
        FieldExpObj_SetAnim(system, 0, 1, i, TRUE);
    }
    for (j = 0; j < 2; j++) {
        anm = FieldExpObj_GetAnimInfo(system, 0, 1, j);
        FieldExpObjAnim_SetLooped(anm, FALSE);
    }
}

BOOL GimmickLeagueLift_IsArrivalModelDone(Field *field) {
    s32 i;
    FieldExpObjSystem *system;
    FieldExpObjAnim *anm;

    system = Field_GetExpObjSystem(field);
    for (i = 0; i < 2; i++) {
        anm = FieldExpObj_GetAnimInfo(system, 0, 1, i);
        if (!FieldExpObjAnim_IsPlaybackFinished(anm)) {
            return FALSE;
        }
    }
    return TRUE;
}

void GimmickLeagueLift_LoadScene(LeagueLiftGimmickWork *work, Field *field) {
    FieldExpObjSystem *system;
    SRTMatrix *matrix;
    s32 i;

    system = Field_GetExpObjSystem(field);
    LoadFieldExpandObjData(system, &sSceneSetup, 0);
    for (i = 0; i < 2; i++) {
        matrix = FieldExpObj_GetActorMatrixPtr(system, 0, i);
        matrix->translation.x = sActorPositions[i].x;
        matrix->translation.y = sActorPositions[i].y;
        matrix->translation.z = sActorPositions[i].z;
    }
    GimmickLeagueLift_StopLiftAnim(field);
    GimmickLeagueLift_HideArrivalModel(field);
}

void GimmickLeagueLift_DummyInit(LeagueLiftGimmickWork *work, Field *field) {
}

void GimmickLeagueLift_DummyEnd(LeagueLiftGimmickWork *work, Field *field) {
}