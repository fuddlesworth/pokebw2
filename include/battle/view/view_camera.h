#ifndef POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H
#define POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H

// Overlay 168's btlv_camera.c (named by its string), the battle view's 3D camera: its position and target, their
// moves toward a goal, its rotation around the target and its shakes. BattleViewCamera_Create is swan's name; the
// others are ours

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

BtlvCamera *BattleViewCamera_Create(TCBManager *tcbManager, HeapID heapId);
void BattleViewCamera_Delete(BtlvCamera *camera);
void BattleViewCamera_Main(BtlvCamera *camera);
void BattleViewCamera_SetPositionTarget(BtlvCamera *camera, const VecFx32 *pos, const VecFx32 *target);
void BattleViewCamera_Rotate(BtlvCamera *camera, s32 pitch, s32 yaw);
void BattleViewCamera_MoveTo(BtlvCamera *camera, const VecFx32 *pos, const VecFx32 *target, int frames, int wait,
                             int brakeFrames);
void BattleViewCamera_Shake(BtlvCamera *camera, int dir, fx32 amplitude, int unused, int frames, int wait, int count);
void BattleViewCamera_GetPositionTarget(BtlvCamera *camera, VecFx32 *pos, VecFx32 *target);
void BattleViewCamera_CalculationRotatedPosition(BtlvCamera *camera, s32 pitch, s32 yaw, VecFx32 *pos, VecFx32 *target);
void BattleViewCamera_GetDefaultPositionTarget(VecFx32 *pos, VecFx32 *target);
BOOL BattleViewCamera_IsMoving(BtlvCamera *camera);

#endif // POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H
