// The ROM names this file btlv_bg.c.
// The effects' moves and waves of the battle's background, BG 3. The name is the ROM's string, from
// GFL_HeapAllocate's asserts. The names are ours; swan has none for this file

#include "battle/view/view_bg.h"
#include "types.h"
#include "gfl/graphics/graphics_bg_system.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "system/system_sine_wave_table.h"

struct BattleViewBg {
    TCBManager *tcbManager; // 0x0
    u32 moving : 1;         // 0x4
    u32 waving : 1;
    HeapID heapId; // 0x8
};

// The offset to set at the next V-blank
typedef struct {
    s32 x;
    s32 y;
} BattleViewBgScroll;

// A move of the offset, by the effect tools' moving value
typedef struct {
    BattleViewBg *bg;              // 0x00
    VecFx32 pos;                   // 0x04
    BattleViewEffectToolMove move; // 0x10
} BattleViewBgMove;

// A wave of the lines' horizontal or vertical offset
typedef struct {
    BattleViewBg *bg; // 0x000
    TCB *vblankTcb;   // 0x004
    TCB *hblankTcb;   // 0x008
    s32 frames;       // 0x00c
    fx32 amplitude;   // 0x010
    s32 step;         // 0x014  in degrees
    u32 fadeMode;     // 0x018  BTLV_BG_WAVE_FADE_*
    s32 fadeFrames;   // 0x01c
    s16 table[256];   // 0x020
    s16 shift;        // 0x220  the table's line at line 0
    u32 lines;        // 0x224  192 shifts the lines horizontally, 256 vertically
    u16 counter;      // 0x228
    fx32 fadeStep;    // 0x22c
} BattleViewBgWave;

static void BattleViewBg_AddMoveTask(BattleViewBg *work, u32 mode, VecFx32 *start, const VecFx32 *end, s32 frames,
                                     s32 wait, s32 count, TCBFunction func);
static void BattleViewBg_MoveTask(TCB *tcb, void *data);
static void BattleViewBg_MoveTaskEnd(TCB *tcb);
static void BattleViewBg_SetOffsetVBlank(TCB *tcb, void *data);
static void BattleViewBg_WaveTask(TCB *tcb, void *data);
static void BattleViewBg_WaveTaskEnd(TCB *tcb);
static void BattleViewBg_WaveVBlank(TCB *tcb, void *data);
static void BattleViewBg_WaveHBlank(TCB *tcb, void *data);

BattleViewBg *BattleViewBg_Create(TCBManager *tcbManager, HeapID heapId) {
    BattleViewBg *work = GFL_HeapAllocate(heapId, sizeof(BattleViewBg), TRUE, "btlv_bg.c", 0x6f);
    work->tcbManager = tcbManager;
    work->heapId = heapId;
    return work;
}

void BattleViewBg_Delete(BattleViewBg *work) {
    GFL_HeapFree(work);
}

void BattleViewBg_SetOffsetRequest(BattleViewBg *work, s32 x, s32 y) {
    BattleViewBgScroll *scroll =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewBgScroll), FALSE, "btlv_bg.c", 0x8e);
    scroll->x = x;
    scroll->y = y;
    BattleViewEffect_AddTask(GFL_VBlankTCBAdd(BattleViewBg_SetOffsetVBlank, scroll, 0), NULL,
                             BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
}

void BattleViewBg_StartMove(BattleViewBg *work, u32 pos, u32 mode, s32 x, s32 y, s32 frames, s32 wait, s32 count) {
    VecFx32 start;
    VecFx32 end;

    end.x = x << FX32_SHIFT;
    end.y = y << FX32_SHIFT;
    end.z = 0;
    start.x = GFL_BGSystemGetBGOffsetX(3) << FX32_SHIFT;
    start.y = GFL_BGSystemGetBGOffsetY(3) << FX32_SHIFT;
    start.z = 0;
    if (mode == BATTLE_VIEW_EFFTOOL_MOVE_SCROLL && (pos & 1)) {
        end.x *= -1;
    }
    if (mode == BATTLE_VIEW_EFFTOOL_MOVE_STEP) {
        end.x += start.x;
        end.y += start.y;
        end.z += start.z;
    }
    BattleViewBg_AddMoveTask(work, mode, &start, &end, frames, wait, count, BattleViewBg_MoveTask);
    work->moving = TRUE;
}

BOOL BattleViewBg_IsMoving(BattleViewBg *work) {
    if (work->moving) {
        return TRUE;
    }
    return FALSE;
}

void BattleViewBg_StartWave(BattleViewBg *work, u32 mode, fx32 amplitude, s32 step, s32 frames, u32 fadeMode,
                            s32 fadeFrames) {
    BattleViewBgWave *wave =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewBgWave), TRUE, "btlv_bg.c", 0xe6);
    wave->bg = work;
    wave->frames = frames;
    wave->amplitude = amplitude;
    wave->step = step;
    wave->fadeMode = fadeMode;
    wave->fadeFrames = fadeFrames;
    wave->fadeStep = FX_Div(amplitude, FX32_CONST(fadeFrames));
    switch (mode) {
    case BATTLE_VIEW_BG_WAVE_HORIZONTAL:
        wave->lines = 192;
        break;
    case BATTLE_VIEW_BG_WAVE_VERTICAL:
        wave->lines = 256;
        break;
    }
    wave->shift = 0;
    SineWaveTable_Make(wave->table, wave->lines, 0xffff * step / 360, amplitude);
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(work->tcbManager, BattleViewBg_WaveTask, wave, 0),
                             BattleViewBg_WaveTaskEnd, BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
    wave->hblankTcb = GFL_HBlankTCBAdd(BattleViewBg_WaveHBlank, wave, 0);
    wave->vblankTcb = GFL_VBlankTCBAdd(BattleViewBg_WaveVBlank, wave, 10);
    work->waving = TRUE;
}

BOOL BattleViewBg_IsWaving(BattleViewBg *work) {
    if (work->waving) {
        return TRUE;
    }
    return FALSE;
}

static void BattleViewBg_AddMoveTask(BattleViewBg *work, u32 mode, VecFx32 *start, const VecFx32 *end, s32 frames,
                                     s32 wait, s32 count, TCBFunction func) {
    BattleViewBgMove *move = GFL_HeapAllocate(work->heapId, sizeof(BattleViewBgMove), FALSE, "btlv_bg.c", 0x138);
    move->bg = work;
    move->pos.x = start->x;
    move->pos.y = start->y;
    move->pos.z = start->z;
    move->move.type = mode;
    move->move.stepTime = frames;
    move->move.stepTimeReset = frames;
    move->move.wait = 0;
    move->move.waitReset = wait;
    move->move.count = count * 2;
    move->move.start.x = start->x;
    move->move.start.y = start->y;
    move->move.start.z = start->z;
    move->move.end.x = end->x;
    move->move.end.y = end->y;
    move->move.end.z = end->z;
    switch (mode) {
    case BATTLE_VIEW_EFFTOOL_MOVE_JUMP:
        break;
    case BATTLE_VIEW_EFFTOOL_MOVE_STEP:
        BattleViewEffectTool_CalculationStepVec(&move->move.start, end, &move->move.step, FX32_CONST(frames));
        break;
    case BATTLE_VIEW_EFFTOOL_MOVE_SHAKE:
        move->move.stepTimeReset *= 2;
        move->move.count *= 2;
    case BATTLE_VIEW_EFFTOOL_MOVE_SWING:
        move->move.step.x = FX_Div(end->x, FX32_CONST(frames));
        move->move.step.y = FX_Div(end->y, FX32_CONST(frames));
        move->move.step.z = FX_Div(end->z, FX32_CONST(frames));
        break;
    }
    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(work->tcbManager, func, move, 0), BattleViewBg_MoveTaskEnd,
                             BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
}

static void BattleViewBg_MoveTask(TCB *tcb, void *data) {
    BattleViewBgMove *move = data;
    BattleViewBg *work = move->bg;
    BOOL done;

    if (move->move.type == BATTLE_VIEW_EFFTOOL_MOVE_SCROLL) {
        move->pos.x += move->move.end.x;
        move->pos.y += move->move.end.y;
        if (move->move.stepTime == 0) {
            done = TRUE;
        } else {
            move->move.stepTime--;
            done = FALSE;
        }
    } else {
        done = BattleViewEffectTool_Move(&move->move, &move->pos);
    }
    BattleViewBg_SetOffsetRequest(work, move->pos.x >> FX32_SHIFT, move->pos.y >> FX32_SHIFT);
    if (done == TRUE) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewBg_MoveTaskEnd(TCB *tcb) {
    BattleViewBgMove *move = GFL_TCBGetData(tcb);
    move->bg->moving = FALSE;
}

static void BattleViewBg_SetOffsetVBlank(TCB *tcb, void *data) {
    BattleViewBgScroll *scroll = GFL_TCBGetData(tcb);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_X, scroll->x);
    GFL_BGSystemMoveBG(3, BG_MOVE_SET_Y, scroll->y);
    BattleViewEffect_EndTask(tcb);
}

static void BattleViewBg_WaveTask(TCB *tcb, void *data) {
    BattleViewBgWave *wave = data;
    fx32 amplitude;

    switch (wave->fadeMode) {
    case BATTLE_VIEW_BG_WAVE_FADE_NONE:
        break;
    case BATTLE_VIEW_BG_WAVE_FADE_IN:
    case BATTLE_VIEW_BG_WAVE_FADE_IN_OUT:
        if (wave->counter < wave->fadeFrames) {
            amplitude = FX_MUL(wave->fadeStep, FX32_CONST(wave->counter));
            SineWaveTable_Make(wave->table, wave->lines, 0xffff * wave->step / 360, amplitude);
        } else if (wave->fadeMode == BATTLE_VIEW_BG_WAVE_FADE_IN_OUT) {
            wave->fadeMode = BATTLE_VIEW_BG_WAVE_FADE_OUT;
        }
        break;
    case BATTLE_VIEW_BG_WAVE_FADE_OUT:
        if (wave->counter > wave->frames - wave->fadeFrames) {
            amplitude = FX_MUL(wave->fadeStep, FX32_CONST(wave->frames - wave->counter));
            SineWaveTable_Make(wave->table, wave->lines, 0xffff * wave->step / 360, amplitude);
        }
        break;
    }
    wave->counter++;
    if (wave->counter >= wave->frames) {
        GFL_TCBRemove(wave->hblankTcb);
        GFL_TCBRemove(wave->vblankTcb);
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewBg_WaveTaskEnd(TCB *tcb) {
    BattleViewBgWave *wave = GFL_TCBGetData(tcb);
    wave->bg->waving = FALSE;
    // BUG: BattleViewEffect_EndTask, which calls this end function, frees the task's data again after it
#ifndef BUGFIX
    GFL_HeapFree(wave);
#endif
}

static void BattleViewBg_WaveVBlank(TCB *tcb, void *data) {
    BattleViewBgWave *wave = data;

    wave->shift++;
    if (wave->shift < 0) {
        wave->shift += wave->lines;
    } else {
        wave->shift %= wave->lines;
    }
}

static void BattleViewBg_WaveHBlank(TCB *tcb, void *data) {
    BattleViewBgWave *wave = data;
    int x = GFL_BGSystemGetBGOffsetX(3);
    int y = GFL_BGSystemGetBGOffsetY(3);
    u32 line;

    line = reg_GX_VCOUNT + (wave->shift + 1);
    line %= wave->lines;
    if (GX_IsHBlank()) {
        switch (wave->lines) {
        case 256:
            G2_SetBG3Offset(x, y + wave->table[line]);
            break;
        case 192:
            G2_SetBG3Offset(x + wave->table[line], y);
            break;
        }
    }
}
