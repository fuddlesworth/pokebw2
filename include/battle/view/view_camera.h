#ifndef POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H
#define POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H

// Overlay 168's btlv_camera.c (named by its string), the battle view's 3D camera: its position and target, their
// moves toward a goal, its rotation around the target and its shakes. BattleViewCamera_Create is swan's name; the
// others are ours

#include "types.h"
#include "gfl/heap/heap.h"
#include "nitro/fx.h"
#include "struct_decls.h"

BattleViewCamera *BattleViewCamera_Create(TCBManager *tcbManager, HeapID heapId);
void BattleViewCamera_Delete(BattleViewCamera *camera);
void BattleViewCamera_Main(BattleViewCamera *camera);
void BattleViewCamera_SetPositionTarget(BattleViewCamera *camera, const VecFx32 *pos, const VecFx32 *target);
void BattleViewCamera_Rotate(BattleViewCamera *camera, s32 pitch, s32 yaw);
void BattleViewCamera_MoveTo(BattleViewCamera *camera, const VecFx32 *pos, const VecFx32 *target, int frames, int wait,
                             int brakeFrames);
void BattleViewCamera_Shake(BattleViewCamera *camera, int dir, fx32 amplitude, int unused, int frames, int wait,
                            int count);
void BattleViewCamera_GetPositionTarget(BattleViewCamera *camera, VecFx32 *pos, VecFx32 *target);
void BattleViewCamera_CalculationRotatedPosition(BattleViewCamera *camera, s32 pitch, s32 yaw, VecFx32 *pos,
                                                 VecFx32 *target);
void BattleViewCamera_GetDefaultPositionTarget(VecFx32 *pos, VecFx32 *target);
BOOL BattleViewCamera_IsMoving(BattleViewCamera *camera);

#endif // POKEBW2_BATTLE_VIEW_VIEW_CAMERA_H
