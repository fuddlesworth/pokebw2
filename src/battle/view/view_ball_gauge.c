// The ROM names this file btlv_b_gauge.c.
// A side's gauge of party balls, which slides in at a trainer battle's start. The name is the ROM's string, from
// GFL_HeapAllocate's asserts. The names are ours; swan has none for this file

#include "battle/view/view_ball_gauge.h"
#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "constants/sound.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "system/sound/sound_system.h"
#include "system/ui/ui_palette_anim.h"

// A ball, or the gauge's frame as the last, 0x1c bytes
typedef struct {
    CellActor *actor;      // 0x00
    s32 slideEndX;         // 0x04  where the slide stops, past restX
    s32 restX;             // 0x08  where it bounces back to
    s32 speed;             // 0x0c  0 once it stopped
    u32 sequence;          // 0x10  its animation once it stopped
    s32 wait;              // 0x14  frames before it starts
    CellActorPosition pos; // 0x18
} BattleViewBallGaugeBall;

struct BattleViewBallGauge {
    CellActorUnit *unit;              // 0x00
    u32 chars;                        // 0x04
    u32 cellAnims;                    // 0x08
    u32 palette;                      // 0x0c
    BattleViewBallGaugeBall balls[7]; // 0x10  the frame last
    s32 seq;                          // 0xd4  SLIDE_SEQ_*
    BOOL busy;                        // 0xd8
    s32 sePlayer;                     // 0xdc  alternates between 0 and 1
    HeapID heapId;                    // 0xe0
    BOOL loaded;                      // 0xe4
    BattleViewBallGaugeParam param;   // 0xe8
};

typedef struct {
    BattleViewBallGauge *gauge;
} BattleViewBallGaugeTask;

// The steps of BattleViewBallGauge_SlideTask: the balls slide in past their place, then bounce back to it
enum {
    SLIDE_SEQUENCE_SLIDE,
    SLIDE_SEQUENCE_BOUNCE,
};

// Where a side's balls start and where its frame rests
typedef struct {
    s16 ballX;
    s16 ballY;
    s16 frameX;
    s16 frameY;
} BattleViewBallGaugePosition;

// Ball-gauge animations selected by the empty state and each side frame.
enum {
    BALL_SEQUENCE_EMPTY = 9,
    BALL_SEQUENCE_ENEMY_FRAME = 10,
    BALL_SEQUENCE_PLAYER_FRAME = 11,
};

static void BattleViewBallGauge_LoadResources(BattleViewBallGauge *work);
static void BattleViewBallGauge_FreeResources(BattleViewBallGauge *work);
static void BattleViewBallGauge_SlideTask(TCB *tcb, void *data);
static void BattleViewBallGauge_SlideTaskEnd(TCB *tcb);

static const BattleViewBallGaugePosition SIDE_POSITIONS[2] = { { 166, 112, 184, 120 }, { 90, 40, 56, 48 } };

// The animations by ball state: a ball's while it slides on each side, then once it stopped; column 4 is the frame's
static const u32 BALL_SEQUENCES[3][5] = { { BALL_SEQUENCE_EMPTY, 3, 5, 4, BALL_SEQUENCE_PLAYER_FRAME },
                                          { BALL_SEQUENCE_EMPTY, 0, 2, 1, BALL_SEQUENCE_ENEMY_FRAME },
                                          { BALL_SEQUENCE_EMPTY, 6, 8, 7, BALL_SEQUENCE_ENEMY_FRAME } };

BattleViewBallGauge *BattleViewBallGauge_Create(const BattleViewBallGaugeParam *param, HeapID heapId) {
    BattleViewBallGauge *work;
    BattleViewBallGaugeTask *task;

    work = GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(BattleViewBallGauge), TRUE, "btlv_b_gauge.c", 0x7e);
    work->param = *param;
    work->heapId = HEAPID_TAIL(heapId);
    work->unit = CellActorUnit_Create(7, 0, work->heapId);
    if (param->studioMode != BTL_STUDIO_MODE_PLAYBACK) {
        BattleViewBallGauge_LoadResources(work);
    }

    task = GFL_HeapAllocate(HEAPID_TAIL(heapId), sizeof(BattleViewBallGaugeTask), FALSE, "btlv_b_gauge.c", 0x8b);
    task->gauge = work;
    BattleViewEffect_AddTask(
        GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewBallGauge_SlideTask, task, 0),
        BattleViewBallGauge_SlideTaskEnd, BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
    work->busy = TRUE;
    GFL_SoundSEPlay(SEQ_SE_TB_START);
    return work;
}

void BattleViewBallGauge_Delete(BattleViewBallGauge *work) {
    BattleViewBallGauge_FreeResources(work);
    CellActorUnit_Delete(work->unit);
    GFL_HeapFree(work);
}

BOOL BattleViewBallGauge_IsBusy(BattleViewBallGauge *work) {
    if (work->busy) {
        return TRUE;
    }
    return FALSE;
}

static void BattleViewBallGauge_LoadResources(BattleViewBallGauge *work) {
    ArcTool *arc;
    int i;
    int x;
    BattleViewBallGaugeParam *param;

    arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->heapId));
    work->loaded = TRUE;
    work->chars = CellActorSystem_LoadChars(arc, 0x1cb, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->cellAnims = CellActorSystem_LoadCellAnims(arc, 0x1cd, 0x1ce, work->heapId);
    work->palette = CellActorSystem_LoadPltt(arc, 0x1cc, CELL_ACTOR_VRAM_MAIN, 0xc0, work->heapId);
    PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                             CellActorSystem_GetPlttVramAddr(work->palette, FALSE) / 2, 0x20);

    {
        CellActorSetup setup = { 0, 0, 0, 0, 0 };

        param = &work->param;
        x = SIDE_POSITIONS[param->side].ballX;
        setup.x = x + (param->side == 0 ? 0x80 : -0x80);
        setup.y = SIDE_POSITIONS[param->side].ballY;
        for (i = 0; i < 6; i++) {
            work->balls[i].actor = CellActor_Create(work->unit, work->chars, work->palette, work->cellAnims, &setup,
                                                    CELL_ACTOR_SURFACE_MAIN, work->heapId);
            CellActor_GetSurfacePosition(work->balls[i].actor, &work->balls[i].pos, CELL_ACTOR_SURFACE_MAIN);
            CellActor_SetAutoAnim(work->balls[i].actor, TRUE);
            CellActor_SetSequence(work->balls[i].actor, BALL_SEQUENCES[param->side][param->balls[i]]);
            work->balls[i].sequence = BALL_SEQUENCES[2][param->balls[i]];
            work->balls[i].wait = (i + 1) * 6;
            work->balls[i].restX = x;
            work->balls[i].slideEndX = x + (param->side == 0 ? -2 : 2) * (i + 1);
            work->balls[i].speed = param->side == 0 ? -12 : 12;
            x += param->side == 0 ? 15 : -15;
        }

        setup.x = SIDE_POSITIONS[param->side].frameX + (param->side == 0 ? 0x80 : -0x80);
        setup.y = SIDE_POSITIONS[param->side].frameY;
        work->balls[i].actor = CellActor_Create(work->unit, work->chars, work->palette, work->cellAnims, &setup,
                                                CELL_ACTOR_SURFACE_MAIN, work->heapId);
        CellActor_GetSurfacePosition(work->balls[i].actor, &work->balls[i].pos, CELL_ACTOR_SURFACE_MAIN);
        CellActor_SetAutoAnim(work->balls[i].actor, TRUE);
        CellActor_SetSequence(work->balls[i].actor, BALL_SEQUENCES[param->side][4]);
        work->balls[i].sequence = BALL_SEQUENCES[param->side][4];
        work->balls[i].wait = 0;
        work->balls[i].restX = work->balls[i].slideEndX = SIDE_POSITIONS[param->side].frameX;
        work->balls[i].speed = param->side == 0 ? -16 : 16;
    }

    GFL_ArcToolFree(arc);
}

static void BattleViewBallGauge_FreeResources(BattleViewBallGauge *work) {
    int i;

    if (work->loaded == TRUE) {
        for (i = 0; i < 7; i++) {
            CellActor_Delete(work->balls[i].actor);
        }
        CellActorSystem_FreeChars(work->chars);
        CellActorSystem_FreePltt(work->palette);
        CellActorSystem_FreeCellAnims(work->cellAnims);
        work->loaded = FALSE;
    }
}

static void BattleViewBallGauge_SlideTask(TCB *tcb, void *data) {
    BattleViewBallGaugeTask *task = data;
    BOOL moving = FALSE;
    int i;
    u32 se;

    if (task->gauge->loaded == FALSE) {
        BattleViewEffect_EndTask(tcb);
        return;
    }

    switch (task->gauge->seq) {
    case SLIDE_SEQUENCE_SLIDE:
        for (i = 0; i < 7; i++) {
            if (task->gauge->balls[i].wait) {
                moving = TRUE;
                task->gauge->balls[i].wait--;
            } else if (task->gauge->balls[i].speed) {
                task->gauge->balls[i].pos.x += task->gauge->balls[i].speed;
                moving = TRUE;
                if (task->gauge->balls[i].speed > 0) {
                    if (task->gauge->balls[i].pos.x >= task->gauge->balls[i].slideEndX) {
                        task->gauge->balls[i].pos.x = task->gauge->balls[i].slideEndX;
                        task->gauge->balls[i].speed = 0;
                    }
                } else if (task->gauge->balls[i].pos.x <= task->gauge->balls[i].slideEndX) {
                    task->gauge->balls[i].pos.x = task->gauge->balls[i].slideEndX;
                    task->gauge->balls[i].speed = 0;
                }
                CellActor_SetSurfacePosition(task->gauge->balls[i].actor, &task->gauge->balls[i].pos,
                                             CELL_ACTOR_SURFACE_MAIN);
                if (task->gauge->balls[i].speed == 0) {
                    CellActor_SetSequence(task->gauge->balls[i].actor, task->gauge->balls[i].sequence);
                    switch (task->gauge->balls[i].sequence) {
                    case BALL_SEQUENCE_EMPTY:
                        se = SEQ_SE_TB_KARA;
                        break;
                    case BALL_SEQUENCE_ENEMY_FRAME:
                    case BALL_SEQUENCE_PLAYER_FRAME:
                        se = 0;
                        break;
                    default:
                        se = SEQ_SE_TB_KON;
                        break;
                    }
                    if (se) {
                        GFL_SEPlayKeepVol(se, task->gauge->sePlayer);
                        task->gauge->sePlayer ^= 1;
                    }
                }
            }
        }
        if (moving == FALSE) {
            task->gauge->seq++;
        }
        break;
    case SLIDE_SEQUENCE_BOUNCE:
        for (i = 0; i < 7; i++) {
            if (task->gauge->balls[i].pos.x < task->gauge->balls[i].restX) {
                task->gauge->balls[i].pos.x += 2;
                if (task->gauge->balls[i].pos.x >= task->gauge->balls[i].restX) {
                    task->gauge->balls[i].pos.x = task->gauge->balls[i].restX;
                }
                moving = TRUE;
            } else if (task->gauge->balls[i].pos.x > task->gauge->balls[i].restX) {
                task->gauge->balls[i].pos.x -= 2;
                if (task->gauge->balls[i].pos.x <= task->gauge->balls[i].restX) {
                    task->gauge->balls[i].pos.x = task->gauge->balls[i].restX;
                }
                moving = TRUE;
            }
            CellActor_SetSurfacePosition(task->gauge->balls[i].actor, &task->gauge->balls[i].pos,
                                         CELL_ACTOR_SURFACE_MAIN);
        }
        if (moving == FALSE) {
            BattleViewEffect_EndTask(tcb);
        }
        break;
    }
}

static void BattleViewBallGauge_SlideTaskEnd(TCB *tcb) {
    BattleViewBallGaugeTask *task = GFL_TCBGetData(tcb);
    task->gauge->busy = FALSE;
}
