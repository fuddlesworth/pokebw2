#include "types.h"
#include "constants/arc.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/field_grid.h"
#include "field/gimmick/gimmick_gym_driftveil_lift.h"
#include "field/map/map.h"
#include "field/map/map_expansion_obj.h"
#include "gfl/g3d/g3d_system.h"
#include "nitro/fx.h"
#include "system/game/game_data.h"
#include "system/game/game_event.h"
#include "system/game/game_event_work.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"

// The height of the lift's lower stop; the upper one is 0
#define LIFT_BOTTOM_Y FX32_CONST(-80)
// How far the lift moves a frame
#define LIFT_SPEED FX32_CONST(2)

// The work var that says which lift is in use: 1 for the second one
#define WORK_LIFT 0x4000

// The steps of the lift's move event
enum {
    LIFT_STEP_START,
    LIFT_STEP_MOVE,
    LIFT_STEP_ARRIVED,
    LIFT_STEP_WAIT_ANIM,
};

typedef struct {
    fx32 y;
    fx32 targetY;
    fx32 speed;
    BOOL down;
    // The camera's binding, taken off while the lift moves
    const VecFx32 *cameraBind;
    u32 lift;
    // The actor riding along on the second lift, if any
    FieldActor *rider;
} DriftveilGymLiftWork;

static GameEventReturnCode DriftveilLift_MoveEvent(GameEvent *event, u32 *state, void *data);
static BOOL DriftveilLift_HasArrived(DriftveilGymLiftWork *work);
static void DriftveilLift_ResetAnim(FieldExpObjSystem *system, u32 lift);

static const G3DSceneAnimationSetup sAnimations03[] = { { 3, 0 } };
static const G3DSceneAnimationSetup sAnimations01[] = { { 1, 0 } };

static const G3DSceneActorSetup sActors[2] = {
    { 0, 0, 0, 0, sAnimations01, NELEMS(sAnimations01) },
    { 2, 0, 2, 0, sAnimations03, NELEMS(sAnimations03) },
};

static const G3DSceneResourceSetup sResources[] = {
    { ARCID_GYM_DRIFTVEIL, 5, 0 },
    { ARCID_GYM_DRIFTVEIL, 6, 0 },
    { ARCID_GYM_DRIFTVEIL, 11, 0 },
    { ARCID_GYM_DRIFTVEIL, 12, 0 },
};

static const G3DSceneSetup sSceneSetup = { sResources, NELEMS(sResources), sActors, NELEMS(sActors) };

void DriftveilLift_Init(Field *field) {
    // Where each lift is
    VecFx32 lift0Position = { FX32_CONST(120), 0, FX32_CONST(72) };
    VecFx32 lift1Position = { FX32_CONST(120), 0, FX32_CONST(72) };
    FieldExpObjSystem *system;
    FieldExpObjAnim *anm;

    system = Field_GetExpObjSystem(field);
    Field_AllocGimmickWorkBlock(field, 1, Field_GetHeapID(field), sizeof(DriftveilGymLiftWork));
    LoadFieldExpandObjData(system, &sSceneSetup, 0);

    FieldExpObj_GetActorMatrixPtr(system, 0, 0)->translation = lift0Position;
    FieldExpObj_SetActorCulling(system, 0, 0, 1);
    anm = FieldExpObj_GetAnimInfo(system, 0, 0, 0);
    FieldExpObj_SetAnim(system, 0, 0, 0, TRUE);
    FieldExpObjAnim_SetLooped(anm, TRUE);
    FieldExpObjAnim_SetPaused(anm, TRUE);
    DriftveilLift_ResetAnim(system, 0);

    FieldExpObj_GetActorMatrixPtr(system, 0, 1)->translation = lift1Position;
    FieldExpObj_SetActorCulling(system, 0, 1, 1);
    FieldExpObj_SetActorHidden(system, 0, 1, TRUE);
    anm = FieldExpObj_GetAnimInfo(system, 0, 1, 0);
    FieldExpObj_SetAnim(system, 0, 1, 0, TRUE);
    FieldExpObjAnim_SetLooped(anm, TRUE);
    FieldExpObjAnim_SetPaused(anm, TRUE);
    DriftveilLift_ResetAnim(system, 1);

    if (*EventWork_GetWorkPtr(GameData_GetEventWork(GSYS_GetGameData(Field_GetGameSystem(field))), WORK_LIFT) == 1) {
        FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
        FieldExpObj_SetActorHidden(system, 0, 1, FALSE);
        FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(system, 0, 1, 0), FALSE);
    }
}

void DriftveilLift_End(Field *field) {
    FieldExpObjSystem *system;

    system = Field_GetExpObjSystem(field);
    Field_GetGimmickWorkBlock(field, 1);
    Field_DeleteGimmickWorkBlock(field, 1);
    FieldExpObj_FreeScene(system, 0);
}

void DriftveilLift_Update(Field *field) {
    FieldExpObj_StepAllAnimations(Field_GetExpObjSystem(field));
}

GameEvent *DriftveilLift_CreateMoveEvent(GameSystem *gsys, BOOL down, BOOL withRider) {
    Field *field;
    DriftveilGymLiftWork *work;

    field = GSYS_GetField(gsys);
    work = Field_GetGimmickWorkBlock(field, 1);
    work->down = down;
    work->lift = withRider == TRUE;
    if (withRider == TRUE) {
        work->rider = GetFirstActorOnGPosition(Field_GetActorSystem(field), 7, 4, TRUE);
    } else {
        work->rider = NULL;
    }
    if (down) {
        work->y = 0;
        work->targetY = LIFT_BOTTOM_Y;
    } else {
        work->y = LIFT_BOTTOM_Y;
        work->targetY = 0;
    }
    FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(Field_GetExpObjSystem(field), 0, work->lift, 0), FALSE);
    if (work->targetY - work->y < 0) {
        work->speed = -LIFT_SPEED;
    } else {
        work->speed = LIFT_SPEED;
    }
    return GameEvent_Create(gsys, NULL, DriftveilLift_MoveEvent, 0);
}

static GameEventReturnCode DriftveilLift_MoveEvent(GameEvent *event, u32 *state, void *data) {
    Field *field;
    FieldExpObjSystem *system;
    DriftveilGymLiftWork *work;
    FieldCamera *camera;
    FieldPlayer *player;
    VecFx32 playerPosition;
    VecFx32 riderPosition;

    field = GSYS_GetField(GameEvent_GetGameSystem(event));
    system = Field_GetExpObjSystem(field);
    work = Field_GetGimmickWorkBlock(field, 1);
    camera = Field_GetCameraSystem(field);
    switch (*state) {
    case LIFT_STEP_START:
        if (work->down) {
            work->cameraBind = FieldCamera_GetBind(camera);
            FieldCamera_ClearBind(camera);
        }
        GFL_SoundSEPlay(!work->down ? SEQ_SE_FLD_75 : SEQ_SE_FLD_59);
        (*state)++;
        break;
    case LIFT_STEP_MOVE:
        work->y += work->speed;
        if (DriftveilLift_HasArrived(work)) {
            work->y = work->targetY;
            if (!work->down) {
                GFL_SoundSEPlay(SEQ_SE_FLD_60);
            }
            (*state)++;
        }
        FieldExpObj_GetActorMatrixPtr(system, 0, work->lift)->translation.y = work->y;
        player = Field_GetPlayer(field);
        FieldPlayer_GetWPosition(player, &playerPosition);
        playerPosition.y = work->y;
        FieldPlayer_SetWPosition(player, &playerPosition);
        if (work->rider != NULL) {
            riderPosition = *GetMModelWPositionPtr(work->rider);
            riderPosition.y = work->y;
            SetActorGPositionY(work->rider, FIELD_POSITION_TO_GRID(riderPosition.y));
            SetActorWPositionValue(work->rider, &riderPosition);
        }
        break;
    case LIFT_STEP_ARRIVED:
        if (work->down) {
            return GAMEEVENT_DONE;
        }
        if (work->cameraBind != NULL) {
            FieldCamera_SetBind(camera, work->cameraBind);
        }
        FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(system, 0, work->lift, 0), FALSE);
        (*state)++;
        break;
    case LIFT_STEP_WAIT_ANIM:
        if (FieldExpObjAnim_IsPlaybackFinished(FieldExpObj_GetAnimInfo(system, 0, work->lift, 0))) {
            DriftveilLift_ResetAnim(system, work->lift);
            return GAMEEVENT_DONE;
        }
        break;
    }
    return GAMEEVENT_CONTINUE;
}

void DriftveilLift_PlaceAtBottom(GameSystem *gsys, u16 withRider) {
    Field *field;
    FieldExpObjSystem *system;
    DriftveilGymLiftWork *work;
    FieldCamera *camera;
    fx32 y;
    FieldPlayer *player;
    VecFx32 playerPosition;
    FieldActor *rider;
    VecFx32 riderPosition;

    field = GSYS_GetField(gsys);
    system = Field_GetExpObjSystem(field);
    work = Field_GetGimmickWorkBlock(field, 1);
    camera = Field_GetCameraSystem(field);
    work->cameraBind = FieldCamera_GetBind(camera);
    FieldCamera_ClearBind(camera);
    if (withRider == TRUE) {
        FieldExpObj_SetActorHidden(system, 0, 0, TRUE);
        FieldExpObj_SetActorHidden(system, 0, 1, FALSE);
    }
    y = LIFT_BOTTOM_Y;
    FieldExpObj_GetActorMatrixPtr(system, 0, withRider == TRUE)->translation.y = y;
    player = Field_GetPlayer(field);
    FieldPlayer_GetWPosition(player, &playerPosition);
    playerPosition.y = y;
    FieldPlayer_SetWPosition(player, &playerPosition);
    if (withRider == TRUE) {
        rider = GetFirstActorOnGPosition(Field_GetActorSystem(field), 7, 4, TRUE);
        riderPosition = *GetMModelWPositionPtr(rider);
        riderPosition.y = y;
        SetActorGPositionY(rider, FIELD_POSITION_TO_GRID(riderPosition.y));
        SetActorWPositionValue(rider, &riderPosition);
    }
}

static BOOL DriftveilLift_HasArrived(DriftveilGymLiftWork *work) {
    if (work->speed < 0) {
        if (work->targetY >= work->y) {
            return TRUE;
        }
    } else if (work->targetY <= work->y) {
        return TRUE;
    }
    return FALSE;
}

static void DriftveilLift_ResetAnim(FieldExpObjSystem *system, u32 lift) {
    FieldExpObj_SetAnim(system, 0, lift, 0, TRUE);
    FieldExpObj_SetAnimFrame(system, 0, lift, 0, 0);
    FieldExpObjAnim_SetPaused(FieldExpObj_GetAnimInfo(system, 0, lift, 0), TRUE);
}
