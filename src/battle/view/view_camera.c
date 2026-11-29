// The ROM names this file btlv_camera.c.
// The battle view's 3D camera. The name is the ROM's string, from GFL_HeapAllocate's assert. BattleViewCamera_Create is
// swan's name; the others are ours

#include "battle/view/view_camera.h"
#include "types.h"
#include "gfl/g3d/g3d_system.h"
#include "gfl/heap/heap.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"

// The camera's work, 0xb8 bytes
struct BattleViewCamera {
    TCBManager *tcbManager;         // 0x00  never read
    G3DCamera *camera;              // 0x04
    s32 pitch;                      // 0x08  the angles and distance of the position from the target
    s32 yaw;                        // 0x0c
    fx32 distance;                  // 0x10
    u32 flags;                      // 0x14  bit 0: the position moves, bit 1: the target moves, bit 2: a shake runs
    VecFx32 pos;                    // 0x18
    VecFx32 target;                 // 0x24
    VecFx32 positionGoal;           // 0x30
    VecFx32 targetGoal;             // 0x3c
    VecFx32 positionStep;           // 0x48
    VecFx32 targetStep;             // 0x54
    VecFx32 shakeOffset;            // 0x60  added to both the position and the target
    s32 wait;                       // 0x6c  frames until the next step
    s32 waitReset;                  // 0x70
    s32 brakeFrames;                // 0x74  steps until the steps are halved, 0 for never
    BattleViewEffectToolMove shake; // 0x78
    HeapID heapId;                  // 0xb4
};

#define CAMERA_MOVE_POS (1 << 0)
#define CAMERA_MOVE_TARGET (1 << 1)
#define CAMERA_SHAKE (1 << 2)

static void BattleViewCamera_Update(BattleViewCamera *camera);
static void BattleViewCamera_UpdateAngles(BattleViewCamera *camera);

// The position, target and up vector the camera starts with; the declaration order lays them out as in the ROM
static const VecFx32 CAMERA_DEFAULT_POS = { FX32_CONST(6.7), FX32_CONST(6.7), FX32_CONST(17.3) };
static const VecFx32 CAMERA_DEFAULT_TARGET = { 0, FX32_CONST(2.6), 0 };
static const VecFx32 CAMERA_UP = { 0, FX32_ONE, 0 };

BattleViewCamera *BattleViewCamera_Create(TCBManager *tcbManager, HeapID heapId) {
    BattleViewCamera *camera = GFL_HeapAllocate(heapId, sizeof(BattleViewCamera), TRUE, "btlv_camera.c", 0x56);

    camera->heapId = heapId;
    camera->tcbManager = tcbManager;
    // The sine and cosine of 13 degrees
    camera->camera =
        GFL_G3DCameraCreate(G3DCAM_PROJECTION_PERSPECTIVE, 0x399, 0xf97, FX32_CONST(1.35), 0, FX32_ONE, FX32_CONST(512),
                            0, &CAMERA_DEFAULT_POS, &CAMERA_UP, &CAMERA_DEFAULT_TARGET, heapId);
    BattleViewCamera_UpdateAngles(camera);
    GFL_G3DCameraFlush(camera->camera);
    BattleViewCamera_GetDefaultPositionTarget(&camera->pos, &camera->target);
    return camera;
}

void BattleViewCamera_Delete(BattleViewCamera *camera) {
    GFL_G3DCameraFree(camera->camera);
    GFL_HeapFree(camera);
}

void BattleViewCamera_Main(BattleViewCamera *camera) {
    BattleViewCamera_Update(camera);
}

void BattleViewCamera_SetPositionTarget(BattleViewCamera *camera, const VecFx32 *pos, const VecFx32 *target) {
    if (pos != NULL) {
        camera->pos.x = pos->x;
        camera->pos.y = pos->y;
        camera->pos.z = pos->z;
        GFL_G3DCameraSetLookatPosition(camera->camera, pos);
    }
    if (target != NULL) {
        camera->target.x = target->x;
        camera->target.y = target->y;
        camera->target.z = target->z;
        GFL_G3DCameraSetLookatTarget(camera->camera, target);
    }
    GFL_G3DCameraFlush(camera->camera);
    BattleViewCamera_UpdateAngles(camera);
}

void BattleViewCamera_Rotate(BattleViewCamera *camera, s32 pitch, s32 yaw) {
    BattleViewCamera_CalculationRotatedPosition(camera, pitch, yaw, &camera->pos, &camera->target);
    GFL_G3DCameraSetLookatPosition(camera->camera, &camera->pos);
    GFL_G3DCameraFlush(camera->camera);
}

void BattleViewCamera_MoveTo(BattleViewCamera *camera, const VecFx32 *pos, const VecFx32 *target, int frames, int wait,
                             int brakeFrames) {
    camera->brakeFrames = brakeFrames;
    camera->wait = wait;
    camera->waitReset = wait;
    if (pos != NULL) {
        camera->positionGoal.x = pos->x;
        camera->positionGoal.y = pos->y;
        camera->positionGoal.z = pos->z;
        BattleViewEffectTool_CalculationStepVec(&camera->pos, pos, &camera->positionStep, FX32_CONST(frames));
        camera->flags |= CAMERA_MOVE_POS;
    }
    if (target != NULL) {
        camera->targetGoal.x = target->x;
        camera->targetGoal.y = target->y;
        camera->targetGoal.z = target->z;
        BattleViewEffectTool_CalculationStepVec(&camera->target, target, &camera->targetStep, FX32_CONST(frames));
        camera->flags |= CAMERA_MOVE_TARGET;
    }
}

// Shakes the camera sideways (dir 1) or vertically by amplitude: count full swings of 4 * frames steps
void BattleViewCamera_Shake(BattleViewCamera *camera, int dir, fx32 amplitude, int unused, int frames, int wait,
                            int count) {
    camera->shake.type = BATTLE_VIEW_EFFTOOL_MOVE_SHAKE;
    camera->shake.stepTime = frames;
    camera->shake.stepTimeReset = frames;
    camera->shake.wait = 0;
    camera->shake.waitReset = wait;
    camera->shake.start.x = 0;
    camera->shake.count = count * 4;
    camera->shake.start.y = 0;
    camera->shake.start.z = 0;
    if (dir == 1) {
        camera->shake.end.x = amplitude;
        camera->shake.end.y = 0;
        camera->shake.step.x = FX_Div(amplitude, FX32_CONST(frames));
        camera->shake.step.y = 0;
    } else {
        camera->shake.end.x = 0;
        camera->shake.end.y = amplitude;
        camera->shake.step.x = 0;
        camera->shake.step.y = FX_Div(amplitude, FX32_CONST(frames));
    }
    camera->shake.end.z = 0;
    camera->shake.step.z = 0;
    camera->flags |= CAMERA_SHAKE;
}

void BattleViewCamera_GetPositionTarget(BattleViewCamera *camera, VecFx32 *pos, VecFx32 *target) {
    GFL_G3DCameraGetLookatPosition(camera->camera, pos);
    GFL_G3DCameraGetLookatTarget(camera->camera, target);
}

// Turns the camera's angles by pitch and yaw and gives the position they put it at around its target
void BattleViewCamera_CalculationRotatedPosition(BattleViewCamera *camera, s32 pitch, s32 yaw, VecFx32 *pos,
                                                 VecFx32 *target) {
    GFL_G3DCameraGetLookatTarget(camera->camera, target);
    camera->pitch += pitch;
    camera->yaw += yaw;
    pos->x = FX_Mul(FX_CosIdx(camera->yaw), FX_CosIdx(camera->pitch));
    pos->y = FX_SinIdx(camera->pitch);
    pos->z = FX_Mul(FX_SinIdx(camera->yaw), FX_CosIdx(camera->pitch));
    pos->x = FX_Mul(pos->x, camera->distance);
    pos->y = FX_Mul(pos->y, camera->distance);
    pos->z = FX_Mul(pos->z, camera->distance);
    pos->x += target->x;
    pos->y += target->y;
    pos->z += target->z;
}

void BattleViewCamera_GetDefaultPositionTarget(VecFx32 *pos, VecFx32 *target) {
    pos->x = FX32_CONST(6.7);
    pos->y = FX32_CONST(6.7);
    pos->z = FX32_CONST(17.3);
    target->x = 0;
    target->y = FX32_CONST(2.6);
    target->z = 0;
}

BOOL BattleViewCamera_IsMoving(BattleViewCamera *camera) {
    if (camera->flags) {
        return TRUE;
    }
    return FALSE;
}

static void BattleViewCamera_Update(BattleViewCamera *camera) {
    BOOL done = TRUE;
    VecFx32 pos;
    VecFx32 target;

    if (camera->flags) {
        if (camera->wait == 0) {
            camera->wait = camera->waitReset;
            if (camera->brakeFrames != 0 && --camera->brakeFrames == 0) {
                if (camera->positionStep.x >> 1) {
                    camera->positionStep.x >>= 1;
                }
                if (camera->positionStep.y >> 1) {
                    camera->positionStep.y >>= 1;
                }
                if (camera->positionStep.z >> 1) {
                    camera->positionStep.z >>= 1;
                }
                if (camera->targetStep.x >> 1) {
                    camera->targetStep.x >>= 1;
                }
                if (camera->targetStep.y >> 1) {
                    camera->targetStep.y >>= 1;
                }
                if (camera->targetStep.z >> 1) {
                    camera->targetStep.z >>= 1;
                }
            }
            if (camera->flags & CAMERA_MOVE_POS) {
                BattleViewEffectTool_Step(&camera->pos.x, &camera->positionStep.x, &camera->positionGoal.x, &done);
                BattleViewEffectTool_Step(&camera->pos.y, &camera->positionStep.y, &camera->positionGoal.y, &done);
                BattleViewEffectTool_Step(&camera->pos.z, &camera->positionStep.z, &camera->positionGoal.z, &done);
                if (done == TRUE) {
                    camera->flags &= ~CAMERA_MOVE_POS;
                }
            }
            if (camera->flags & CAMERA_MOVE_TARGET) {
                BattleViewEffectTool_Step(&camera->target.x, &camera->targetStep.x, &camera->targetGoal.x, &done);
                BattleViewEffectTool_Step(&camera->target.y, &camera->targetStep.y, &camera->targetGoal.y, &done);
                BattleViewEffectTool_Step(&camera->target.z, &camera->targetStep.z, &camera->targetGoal.z, &done);
                if (done == TRUE) {
                    camera->flags &= ~CAMERA_MOVE_TARGET;
                }
            }
            if (camera->flags & CAMERA_SHAKE) {
                done = BattleViewEffectTool_Move(&camera->shake, &camera->shakeOffset);
                if (done == TRUE) {
                    camera->flags &= ~CAMERA_SHAKE;
                }
            }
            pos.x = camera->pos.x + camera->shakeOffset.x;
            pos.y = camera->pos.y + camera->shakeOffset.y;
            pos.z = camera->pos.z + camera->shakeOffset.z;
            target.x = camera->target.x + camera->shakeOffset.x;
            target.y = camera->target.y + camera->shakeOffset.y;
            target.z = camera->target.z + camera->shakeOffset.z;
            GFL_G3DCameraSetLookatPosition(camera->camera, &pos);
            GFL_G3DCameraSetLookatTarget(camera->camera, &target);
            GFL_G3DCameraFlush(camera->camera);
            BattleViewCamera_UpdateAngles(camera);
        } else {
            camera->wait--;
        }
    }
}

// Takes the angles and distance of the position from the target from the G3D camera
static void BattleViewCamera_UpdateAngles(BattleViewCamera *camera) {
    VecFx32 pos;
    VecFx32 target;

    GFL_G3DCameraGetLookatPosition(camera->camera, &pos);
    GFL_G3DCameraGetLookatTarget(camera->camera, &target);
    pos.x -= target.x;
    pos.y -= target.y;
    pos.z -= target.z;
    camera->pitch = FX_Atan2Idx(pos.y, pos.z);
    camera->yaw = FX_Atan2Idx(pos.z, pos.x);
    camera->distance = VEC_Mag(&pos);
}
