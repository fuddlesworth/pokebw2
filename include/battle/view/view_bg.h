#ifndef POKEBW2_BATTLE_VIEW_VIEW_BG_H
#define POKEBW2_BATTLE_VIEW_VIEW_BG_H

// Overlay 168's btlv_bg.c (named by its string), the effects' moves and waves of the battle's background, BG 3. The
// names are ours; swan has none for this file

#include "types.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "struct_decls.h"

BattleViewBg *BattleViewBg_Create(TCBManager *tcbManager, HeapID heapId);
void BattleViewBg_Delete(BattleViewBg *work);
void BattleViewBg_SetOffsetRequest(BattleViewBg *work, s32 x, s32 y);
// Moves BG 3 to x, y in the effect's movement mode, BTLV_EFFTOOL_MOVE_*: BATTLE_VIEW_EFFTOOL_MOVE_STEP relative to the
// current offset, BATTLE_VIEW_EFFTOOL_MOVE_SCROLL by x, y each frame with x mirrored for an odd pos
void BattleViewBg_StartMove(BattleViewBg *work, u32 pos, u32 mode, s32 x, s32 y, s32 frames, s32 wait, s32 count);
BOOL BattleViewBg_IsMoving(BattleViewBg *work);

// The waves of BattleViewBg_StartWave: the lines shift horizontally (192 lines) or vertically (256)
enum {
    BATTLE_VIEW_BG_WAVE_HORIZONTAL,
    BATTLE_VIEW_BG_WAVE_VERTICAL,
};

// How a wave's amplitude fades over fadeFrames
enum {
    BATTLE_VIEW_BG_WAVE_FADE_NONE,
    BATTLE_VIEW_BG_WAVE_FADE_IN,
    BATTLE_VIEW_BG_WAVE_FADE_OUT,
    BATTLE_VIEW_BG_WAVE_FADE_IN_OUT,
};

void BattleViewBg_StartWave(BattleViewBg *work, u32 mode, fx32 amplitude, s32 step, s32 frames, u32 fadeMode,
                            s32 fadeFrames);
BOOL BattleViewBg_IsWaving(BattleViewBg *work);

#endif // POKEBW2_BATTLE_VIEW_VIEW_BG_H
