// The ROM names this file rail_slipdown.c.
#include "types.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/camera/camera.h"
#include "field/effect/effect.h"
#include "field/gimmick/gimmick_rail_slip_down.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/map/map_no_grid_mapper.h"
#include "field/player/player.h"
#include "field/rail/rail_field_rail.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"
#include "tournament/battle_subway/battle_subway_script.h"

// 2, 3, 6 and 7 are unused
enum {
    SLIPDOWN_STATE_INIT = 0,
    SLIPDOWN_STATE_WAIT_CAMERA = 1,
    SLIPDOWN_STATE_START = 4,
    SLIPDOWN_STATE_SLIDE = 5,
    SLIPDOWN_STATE_END = 8,
    SLIPDOWN_STATE_DONE = 9,
};

// How far ahead of the actor the slide starts, the height it slides down to, and how far it slides per frame
#define SLIPDOWN_START_DISTANCE FX32_CONST(16)
#define SLIPDOWN_END_Y (-FX32_CONST(10))
#define SLIPDOWN_SPEED FX32_CONST(8)

struct RailSlipdown {
    u32 state;
    NoGridMapper *mapper;
    RailUnit *railUnit;
    // NULL when the slide moves another actor than the player
    FieldPlayer *player;
    FieldActor *actor;
    FieldEffects *effects;
    FieldCamera *camera;
    u32 unused1C;
    VecFx32 start;
    VecFx32 end;
    VecFx16 dir;
    int frame;
    u32 frames;
    // The camera at the start of the slide, and how far it moves by the end
    VecFx32 eye;
    VecFx32 target;
    VecFx32 eyeDelta;
    VecFx32 targetDelta;
    // Where the slide lands on the rail
    RailPosition railPosition;
    TCB *task;
};

static void RailSlipdown_Task(TCB *tcb, void *data);

RailSlipdown *RailSlipdown_Create(GameSystem *gsys, Field *field, FieldActor *actor, BOOL stopPlayer) {
    RailSlipdown *work;

    work = GFL_HeapAllocate(Field_GetHeapID(field), sizeof(RailSlipdown), TRUE, "rail_slipdown.c", 128);
    work->mapper = Field_GetNoGridMapper(field);
    work->actor = actor;
    work->railUnit = FieldActor_GetRailUnit(actor);
    work->effects = Field_GetFieldEffects(field);
    work->camera = Field_GetCameraSystem(field);
    if (stopPlayer) {
        work->player = Field_GetPlayer(field);
        FieldPlayer_ForceBrake(work->player);
    } else {
        work->player = NULL;
    }
    FieldActor_SetHeightCalculationDisabled(work->actor, TRUE);
    FieldActor_SetMapAttributeDisabled(work->actor, TRUE);
    SetActorCollisionEnabled(work->actor, FALSE);
    DisableActorMovement(work->actor);
    work->task = GFL_TCBManagerAddTask(Field_GetTCBManager(field), RailSlipdown_Task, work, 0);
    return work;
}

void RailSlipdown_Delete(RailSlipdown *work) {
    GFL_TCBRemove(work->task);
    GFL_HeapFree(work);
}

BOOL RailSlipdown_IsDone(RailSlipdown *work) {
    if (work->state == SLIPDOWN_STATE_DONE) {
        return TRUE;
    }
    return FALSE;
}

static void RailSlipdown_Task(TCB *tcb, void *data) {
    RailSlipdown *work = data;

    switch (work->state) {
    case SLIPDOWN_STATE_INIT: {
        VecFx16 dir;
        VecFx32 pos;
        VecFx32 diff;
        FieldRailSystem *rail;
        RailPosition railPosition;
        fx32 height;
        fx32 len;
        fx32 distance;
        s32 maxSide;
        BOOL found;
        u16 count;
        int i;

        RailActor_GetDrawOffset(work->actor, &dir);
        found = FALSE;
        dir.y = 0;
        VEC_Fx16Normalize(&dir, &dir);
        RailUnit_GetCalculationPosition(work->railUnit, &pos);
        work->start.x = pos.x + FX_Mul(dir.x, SLIPDOWN_START_DISTANCE);
        work->start.y = pos.y + FX_Mul(dir.y, SLIPDOWN_START_DISTANCE);
        work->start.z = pos.z + FX_Mul(dir.z, SLIPDOWN_START_DISTANCE);
        height = work->start.y - SLIPDOWN_END_Y;
        work->end.y = SLIPDOWN_END_Y;
        // The slope's length for its height, about 1.155 (2 / sqrt(3)) times it
        len = FX_Mul(height, 0x127b);
        work->end.x = work->start.x + FX_Mul(dir.x, len);
        work->end.z = work->start.z + FX_Mul(dir.z, len);

        rail = FieldNoGridMapper_GetRailSystem(work->mapper);
        if (!CalculateRailCurves(rail, &work->start, &work->end, &work->railPosition, &work->end)) {
            work->state = SLIPDOWN_STATE_DONE;
            return;
        }

        // From two steps to the side, step across the rail and land on the last free tile before a blocked one
        railPosition = work->railPosition;
        maxSide = FieldRailSystem_GetLocationWidthGrid(rail, &work->railPosition);
        if (!(GetTileFlags(FieldNoGridMapper_GetTileAtPosition(work->mapper, &railPosition)) & 1)) {
            found = TRUE;
        }
        railPosition.positionSide += 2;
        if (railPosition.positionSide > maxSide) {
            railPosition.positionSide = maxSide;
        }
        count = maxSide + railPosition.positionSide;
        for (i = 0; i < count; i++) {
            railPosition.positionSide--;
            if (GetTileFlags(FieldNoGridMapper_GetTileAtPosition(work->mapper, &railPosition)) & 1) {
                break;
            }
            work->railPosition = railPosition;
            found = TRUE;
        }
        if (!found) {
            work->state = SLIPDOWN_STATE_DONE;
            return;
        }

        FieldRailSystem_GetLocationPosition(rail, &work->railPosition, &work->end);
        VEC_Subtract(&work->end, &work->start, &diff);
        distance = VEC_Mag(&diff);
        VEC_Normalize(&diff, &diff);
        VEC_Fx16Set(&work->dir, diff.x, diff.y, diff.z);
        distance = FX_Div(distance, SLIPDOWN_SPEED);
        if (FX_Modf(distance, &distance) == 0) {
            work->frames = FX_Whole(distance);
        } else {
            work->frames = FX_Whole(distance) + 1;
        }
        work->frame = 0;
        if (work->player != NULL) {
            FieldCamera_FinishDelay(work->camera);
            work->state = SLIPDOWN_STATE_WAIT_CAMERA;
        } else {
            work->state = SLIPDOWN_STATE_START;
        }
        break;
    }
    case SLIPDOWN_STATE_WAIT_CAMERA:
        if (FieldCamera_IsDelayActive(work->camera)) {
            break;
        }
        FieldCamera_ClearBind(work->camera);
        FieldCamera_ChangeTransformType(work->camera, 2);
        FieldCamera_CoordsGetEye(work->camera, &work->eye);
        FieldCamera_CoordsGetTarget(work->camera, &work->target);
        FieldNoGridMapper_SetPlayerPosition(work->mapper, &work->railPosition);
        if (FieldCamera_GetBind(work->camera) != NULL) {
            FieldCamera_CoordsSetTarget(work->camera, &work->end);
            FieldCamera_ClearBind(work->camera);
        }
        FieldCamera_ChangeTransformType(work->camera, 2);
        FieldCamera_CoordsGetEye(work->camera, &work->eyeDelta);
        FieldCamera_CoordsGetTarget(work->camera, &work->targetDelta);
        VEC_Subtract(&work->eyeDelta, &work->eye, &work->eyeDelta);
        VEC_Subtract(&work->targetDelta, &work->target, &work->targetDelta);
        FieldNoGridMapper_SetCameraAreaEnabled(work->mapper, FALSE);
        FieldCamera_SetTransformType(work->camera, 2);
        FieldCamera_ClearBind(work->camera);
        FieldCamera_CoordsSetTarget(work->camera, &work->target);
        FieldCamera_CoordsSetEye(work->camera, &work->eye);
        work->state = SLIPDOWN_STATE_START;
        break;
    case SLIPDOWN_STATE_START:
        GFL_SoundSEPlay(SEQ_SE_FLD_92);
        work->state = SLIPDOWN_STATE_SLIDE;
        SetActorMovementFlag(work->actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
        // fallthrough
    case SLIPDOWN_STATE_SLIDE: {
        VecFx32 pos;
        VecFx32 eye;
        VecFx32 target;
        fx32 distance;

        if (++work->frame >= work->frames) {
            VEC_Set(&pos, work->end.x, work->end.y, work->end.z);
            work->state = SLIPDOWN_STATE_END;
        } else {
            distance = FX_Mul(FX32_CONST(work->frame), SLIPDOWN_SPEED);
            VEC_Set(&pos, work->start.x + FX_Mul(work->dir.x, distance), work->start.y + FX_Mul(work->dir.y, distance),
                    work->start.z + FX_Mul(work->dir.z, distance));
            // Dust every other frame
            if (work->frame % 2 == 0) {
                FieldEffectDust_Start(work->actor, work->effects);
            }
        }
        if (work->player != NULL) {
            FieldPlayer_SetWPosition(work->player, &pos);
        } else {
            SetActorWPositionValue(work->actor, &pos);
        }
        if (work->player == NULL) {
            break;
        }
        VEC_Set(&eye, work->eye.x + FX_Div(FX_Mul(work->eyeDelta.x, work->frame * FX32_ONE), work->frames * FX32_ONE),
                work->eye.y + FX_Div(FX_Mul(work->eyeDelta.y, work->frame * FX32_ONE), work->frames * FX32_ONE),
                work->eye.z + FX_Div(FX_Mul(work->eyeDelta.z, work->frame * FX32_ONE), work->frames * FX32_ONE));
        VEC_Set(&target,
                work->target.x + FX_Div(FX_Mul(work->targetDelta.x, work->frame * FX32_ONE), work->frames * FX32_ONE),
                work->target.y + FX_Div(FX_Mul(work->targetDelta.y, work->frame * FX32_ONE), work->frames * FX32_ONE),
                work->target.z + FX_Div(FX_Mul(work->targetDelta.z, work->frame * FX32_ONE), work->frames * FX32_ONE));
        FieldCamera_CoordsSetTarget(work->camera, &target);
        FieldCamera_CoordsSetEye(work->camera, &eye);
        break;
    }
    case SLIPDOWN_STATE_END: {
        VecFx32 pos;

        GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_92));
        if (work->player != NULL) {
            FieldPlayer_SetRailPosition(work->player, &work->railPosition);
            FieldPlayer_GetRailWorldPosition(work->player, &pos);
            FieldPlayer_SetWPosition(work->player, &pos);
            FieldNoGridMapper_SetCameraAreaEnabled(work->mapper, TRUE);
            FieldNoGridMapper_ForceUpdateCamera(work->mapper);
        } else {
            SetActorInitedPositionRail(work->actor, &work->railPosition);
        }
        ClearActorMovementFlag(work->actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
        FieldActor_SetHeightCalculationDisabled(work->actor, FALSE);
        FieldActor_SetMapAttributeDisabled(work->actor, FALSE);
        SetActorCollisionEnabled(work->actor, TRUE);
        EnableActorMovement(work->actor);
        work->state = SLIPDOWN_STATE_DONE;
        break;
    }
    case SLIPDOWN_STATE_DONE:
        break;
    }
}
