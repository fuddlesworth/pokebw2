// The ROM names this file btlv_timer.c.
// The two countdowns of a timed battle on the upper screen: the battle's time and the time to choose a command. The
// name is the ROM's string, from GFL_HeapAllocate's assert. The names are ours; swan has none for this file

#include "battle/view/view_timer.h"
#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "battle/view/view_gauge.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/os.h"
#include "system/ui/ui_palette_anim.h"

// A countdown's actors: its label, the minutes' tens and ones, the colon and the seconds' tens and ones
#define TIMER_ACTOR_COUNT 6
// The highest limit, 99:59
#define TIMER_MAX_SECONDS (99 * 60 + 59)

// The label, colon and digit sequence IDs; warning graphics are one bank after the normal sequences.
enum {
    TIMER_SEQUENCE_BATTLE_LABEL = 0,
    TIMER_SEQUENCE_COMMAND_LABEL = 1,
    TIMER_SEQUENCE_COLON = 2,
    TIMER_SEQUENCE_FIRST_DIGIT = 3,
};

#define TIMER_SEQUENCE_WARNING_OFFSET 13

// The timer's work, 0x78 bytes
struct BattleViewTimer {
    CellActorUnit *units[2]; // 0x00  one per countdown
    CellActor *actors[2][7]; // 0x08  the last of each row is never used
    u32 chars;               // 0x40
    u32 cellAnims;           // 0x44
    u32 palette;             // 0x48
    s32 limits[2];           // 0x4c  seconds
    u64 startTicks[2];       // 0x54
    u32 seqBase[2];          // 0x64  0, or 13 for the warning digits once the countdown reaches its warning time
    TCB *task;               // 0x6c
    TCB *task70;             // 0x70  removed with the actors, but never added
    u16 heapId;              // 0x74
};

static void BattleViewTimer_DeleteActors(BattleViewTimer *timer);
static void BattleViewTimer_Draw(BattleViewTimer *timer, int which);
static void BattleViewTimer_Task(TCB *tcb, void *data);

BattleViewTimer *BattleViewTimer_Create(HeapID heapId) {
    BattleViewTimer *timer = GFL_HeapAllocate(heapId, sizeof(BattleViewTimer), TRUE, "btlv_timer.c", 0x81);
    ArcTool *arc;

    timer->heapId = heapId;
    arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(timer->heapId));
    timer->units[BATTLE_VIEW_TIMER_BATTLE] = CellActorUnit_Create(TIMER_ACTOR_COUNT, 0, timer->heapId);
    timer->units[BATTLE_VIEW_TIMER_COMMAND] = CellActorUnit_Create(TIMER_ACTOR_COUNT, 0, timer->heapId);
    timer->chars = CellActorSystem_LoadChars(arc, 0x1ab, FALSE, CELL_ACTOR_VRAM_MAIN, timer->heapId);
    timer->cellAnims = CellActorSystem_LoadCellAnims(arc, 0x1ac, 0x1ad, timer->heapId);
    timer->palette =
        CellActorSystem_LoadPltt(arc, BattleViewGauge_PaletteFile(), CELL_ACTOR_VRAM_MAIN, 0xe0, timer->heapId);
    PaletteFade_LoadFromVRAM(BattleViewEffect_GetPaletteFade(), PALFADE_VRAM_MAIN_OBJ,
                             CellActorSystem_GetPlttVramAddr(timer->palette, FALSE) / 2, 0x20);
    GFL_ArcToolFree(arc);
    return timer;
}

void BattleViewTimer_Delete(BattleViewTimer *timer) {
    BattleViewTimer_DeleteActors(timer);
    CellActorSystem_FreeChars(timer->chars);
    CellActorSystem_FreeCellAnims(timer->cellAnims);
    CellActorSystem_FreePltt(timer->palette);
    CellActorUnit_Delete(timer->units[BATTLE_VIEW_TIMER_BATTLE]);
    CellActorUnit_Delete(timer->units[BATTLE_VIEW_TIMER_COMMAND]);
    GFL_HeapFree(timer);
}

void BattleViewTimer_Start(BattleViewTimer *timer, s32 battleLimit, s32 commandLimit) {
    CellActorSetup setup = { 0, 0, 0, 0, 0 };
    const s32 xs[TIMER_ACTOR_COUNT] = { 0, 64, 68, 72, 78, 82 };
    const s32 ys[2] = { 128, 136 };
    const s32 sequences[2][TIMER_ACTOR_COUNT] = {
        { TIMER_SEQUENCE_BATTLE_LABEL, TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_COLON,
          TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_FIRST_DIGIT },
        { TIMER_SEQUENCE_COMMAND_LABEL, TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_COLON,
          TIMER_SEQUENCE_FIRST_DIGIT, TIMER_SEQUENCE_FIRST_DIGIT },
    };
    int i, j;

    for (i = 0; i < 2; i++) {
        if ((i == BATTLE_VIEW_TIMER_BATTLE && battleLimit != 0) ||
            (i == BATTLE_VIEW_TIMER_COMMAND && commandLimit != 0)) {
            for (j = 0; j < TIMER_ACTOR_COUNT; j++) {
                setup.x = xs[j];
                setup.y = ys[i];
                setup.sequence = sequences[i][j];
                timer->actors[i][j] = CellActor_Create(timer->units[i], timer->chars, timer->palette, timer->cellAnims,
                                                       &setup, CELL_ACTOR_SURFACE_MAIN, timer->heapId);
                CellActor_SetAutoAnim(timer->actors[i][j], TRUE);
            }
        }
    }
    if (battleLimit > TIMER_MAX_SECONDS) {
        battleLimit = TIMER_MAX_SECONDS;
    }
    if (commandLimit > TIMER_MAX_SECONDS) {
        commandLimit = TIMER_MAX_SECONDS;
    }
    timer->limits[BATTLE_VIEW_TIMER_BATTLE] = battleLimit;
    timer->limits[BATTLE_VIEW_TIMER_COMMAND] = commandLimit;
    timer->startTicks[BATTLE_VIEW_TIMER_BATTLE] = timer->startTicks[BATTLE_VIEW_TIMER_COMMAND] = OS_GetTick();
    BattleViewTimer_SetVisible(timer, BATTLE_VIEW_TIMER_BATTLE, FALSE, FALSE);
    BattleViewTimer_SetVisible(timer, BATTLE_VIEW_TIMER_COMMAND, FALSE, FALSE);
    timer->task = GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewTimer_Task, timer, 0);
}

static void BattleViewTimer_DeleteActors(BattleViewTimer *timer) {
    int i, j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < TIMER_ACTOR_COUNT; j++) {
            if (timer->actors[i][j] != NULL) {
                CellActor_Delete(timer->actors[i][j]);
                timer->actors[i][j] = NULL;
            }
        }
    }
    if (timer->task != NULL) {
        GFL_TCBRemove(timer->task);
        timer->task = NULL;
    }
    if (timer->task70 != NULL) {
        GFL_TCBRemove(timer->task70);
        timer->task70 = NULL;
    }
}

void BattleViewTimer_SetVisible(BattleViewTimer *timer, int which, BOOL visible, BOOL restart) {
    if (timer->actors[which][0] != NULL) {
        if (visible == TRUE && restart == TRUE) {
            timer->startTicks[which] = OS_GetTick();
            timer->seqBase[which] = 0;
            BattleViewTimer_Draw(timer, which);
        }
        CellActorUnit_SetActive(timer->units[which], visible);
    }
}

BOOL BattleViewTimer_IsTimeUp(BattleViewTimer *timer, int which) {
    s32 left = timer->limits[which] - (s32)OS_TicksToSeconds(OS_GetTick() - timer->startTicks[which]);

    return left <= 0;
}

// Draws a countdown's time left
static void BattleViewTimer_Draw(BattleViewTimer *timer, int which) {
    const s32 warnTimes[2] = { 300, 15 };
    int label = which == BATTLE_VIEW_TIMER_BATTLE ? TIMER_SEQUENCE_BATTLE_LABEL : TIMER_SEQUENCE_COMMAND_LABEL;
    s32 left = timer->limits[which] - (s32)OS_TicksToSeconds(OS_GetTick() - timer->startTicks[which]);
    int minutes, seconds, minuteTens, minuteOnes, secondTens, secondOnes;

    if (timer->actors[which][0] == NULL) {
        return;
    }
    if (left < 0) {
        left = 0;
    }
    minutes = left / 60;
    seconds = left % 60;
    minuteTens = minutes / 10;
    minuteOnes = minutes % 10;
    secondTens = seconds / 10;
    secondOnes = seconds % 10;
    if (left == warnTimes[which]) {
        timer->seqBase[which] = TIMER_SEQUENCE_WARNING_OFFSET;
    }
    CellActor_SetSequence(timer->actors[which][0], label + timer->seqBase[which]);
    if (minuteTens == 0) {
        CellActor_SetVisible(timer->actors[which][1], FALSE);
    } else {
        CellActor_SetVisible(timer->actors[which][1], TRUE);
        CellActor_SetSequence(timer->actors[which][1], minuteTens + TIMER_SEQUENCE_FIRST_DIGIT + timer->seqBase[which]);
    }
    if (minuteTens == 0 && minuteOnes == 0) {
        CellActor_SetVisible(timer->actors[which][2], FALSE);
        CellActor_SetVisible(timer->actors[which][3], FALSE);
    } else {
        CellActor_SetVisible(timer->actors[which][2], TRUE);
        CellActor_SetVisible(timer->actors[which][3], TRUE);
        CellActor_SetSequence(timer->actors[which][2], minuteOnes + TIMER_SEQUENCE_FIRST_DIGIT + timer->seqBase[which]);
        CellActor_SetSequence(timer->actors[which][3], timer->seqBase[which] + TIMER_SEQUENCE_COLON);
    }
    if (minuteTens == 0 && minuteOnes == 0 && secondTens == 0) {
        CellActor_SetVisible(timer->actors[which][4], FALSE);
    } else {
        CellActor_SetVisible(timer->actors[which][4], TRUE);
        CellActor_SetSequence(timer->actors[which][4], secondTens + TIMER_SEQUENCE_FIRST_DIGIT + timer->seqBase[which]);
    }
    CellActor_SetSequence(timer->actors[which][5], secondOnes + TIMER_SEQUENCE_FIRST_DIGIT + timer->seqBase[which]);
}

static void BattleViewTimer_Task(TCB *tcb, void *data) {
    BattleViewTimer *timer = data;

    BattleViewTimer_Draw(timer, BATTLE_VIEW_TIMER_BATTLE);
    BattleViewTimer_Draw(timer, BATTLE_VIEW_TIMER_COMMAND);
}
