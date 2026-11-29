// The ROM names this file btlv_finger_cursor.c.
// The pointing finger that the catching demonstration and the battle bag show tapping the touch screen. The name is
// the ROM's string, from GFL_HeapAllocate's assert. BattleViewFingerCursor_Create is swan's name; the other names are
// ours

#include "battle/view/view_finger_cursor.h"
#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "constants/arc.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "system/ui/ui_palette_anim.h"

// The finger's work, 0x30 bytes
struct BattleViewFingerCursor {
    CellActorUnit *unit; // 0x00
    CellActor *actor;    // 0x04
    TCB *task;           // 0x08
    u32 chars;           // 0x0c
    u32 palette;         // 0x10
    u32 cellAnims;       // 0x14
    s32 seq;             // 0x18  FINGER_SEQ_*
    u32 wait;            // 0x1c  frames before the tap
    s32 tapFrame;        // 0x20  the frame of the tap animation that touches the screen
    u32 hideWait;        // 0x24  frames the finger stays on the screen after touching it
    BOOL touched;        // 0x28
    u16 heapId;          // 0x2c
};

// The steps of BattleViewFingerCursor_AnimCallback: wait, tap, hide, done
enum {
    FINGER_SEQUENCE_WAIT,
    FINGER_SEQUENCE_TAP,
    FINGER_SEQUENCE_HIDE,
    FINGER_SEQUENCE_DONE,
};

static void BattleViewFingerCursor_AnimCallback(u32 param, fx32 frame);
static void BattleViewFingerCursor_Task(TCB *tcb, void *data);

static const CellActorSetupEx FINGER_ACTOR_SETUP = { { 0, 0, 0, 0, 0 }, { 0, 0 }, FX32_ONE, FX32_ONE, 0, 2 };

BattleViewFingerCursor *BattleViewFingerCursor_Create(PaletteFade *fade, u32 paletteRow, HeapID heapId) {
    BattleViewFingerCursor *cursor =
        GFL_HeapAllocate(heapId, sizeof(BattleViewFingerCursor), TRUE, "btlv_finger_cursor.c", 0x52);
    ArcTool *arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(heapId));

    cursor->heapId = heapId;
    cursor->chars = CellActorSystem_LoadChars(arc, 0x1e7, FALSE, CELL_ACTOR_VRAM_SUB, heapId);
    cursor->cellAnims = CellActorSystem_LoadCellAnims(arc, 0x1e9, 0x1ea, heapId);
    cursor->palette = CellActorSystem_LoadPlttRange(arc, 0x1e8, CELL_ACTOR_VRAM_SUB, paletteRow * 32, 0, 1, heapId);
    PaletteFade_LoadFromVRAM(fade, PALFADE_VRAM_SUB_OBJ, CellActorSystem_GetPlttVramAddr(cursor->palette, TRUE) / 2,
                             0x20);
    cursor->unit = CellActorUnit_Create(1, 0, heapId);
    GFL_ArcToolFree(arc);
    cursor->task = GFL_TCBManagerAddTask(BattleViewEffect_GetTCBManager(), BattleViewFingerCursor_Task, cursor, 0);
    return cursor;
}

void BattleViewFingerCursor_Delete(BattleViewFingerCursor *cursor) {
    GFL_TCBRemove(cursor->task);
    BattleViewFingerCursor_RemoveActor(cursor);
    CellActorSystem_FreeChars(cursor->chars);
    CellActorSystem_FreeCellAnims(cursor->cellAnims);
    CellActorSystem_FreePltt(cursor->palette);
    CellActorUnit_Delete(cursor->unit);
    GFL_HeapFree(cursor);
}

BOOL BattleViewFingerCursor_Start(BattleViewFingerCursor *cursor, s32 x, s32 y, u32 wait, s32 tapFrame, u32 hideWait) {
    CellActorSetupEx setup = FINGER_ACTOR_SETUP;
    CellActorCallback callback;

    if (cursor->touched) {
        return FALSE;
    }
    if (cursor->actor != NULL) {
        BattleViewFingerCursor_RemoveActor(cursor);
        cursor->actor = NULL;
    }
    setup.base.x = x;
    setup.base.y = y;
    cursor->actor = CellActor_CreateEx(cursor->unit, cursor->chars, cursor->palette, cursor->cellAnims, &setup,
                                       CELL_ACTOR_SURFACE_SUB, cursor->heapId);
    CellActor_SetSequence(cursor->actor, 0);
    CellActor_SetAnimTime(cursor->actor, 0);
    CellActor_SetAutoAnim(cursor->actor, TRUE);
    CellActor_SetVisible(cursor->actor, TRUE);
    if (wait != 0) {
        cursor->wait = wait;
    } else {
        cursor->wait = 1;
    }
    if (hideWait != 0) {
        cursor->hideWait = hideWait;
    } else {
        cursor->hideWait = 1;
    }
    cursor->seq = FINGER_SEQUENCE_WAIT;
    cursor->tapFrame = tapFrame;
    cursor->touched = FALSE;
    callback.param = (u32)cursor;
    callback.type = CELL_ACTOR_CALLBACK_LAST_FRAME;
    callback.frame = 0;
    callback.func = BattleViewFingerCursor_AnimCallback;
    CellActor_SetAnimCallback(cursor->actor, &callback);
    return TRUE;
}

void BattleViewFingerCursor_RemoveActor(BattleViewFingerCursor *cursor) {
    if (cursor->actor != NULL) {
        CellActor_Delete(cursor->actor);
        cursor->actor = NULL;
    }
}

BOOL BattleViewFingerCursor_IsTouched(BattleViewFingerCursor *cursor) {
    return cursor->touched;
}

// The actor's animation callback, at the end of each animation and on the tap's frame
static void BattleViewFingerCursor_AnimCallback(u32 param, fx32 frame) {
    BattleViewFingerCursor *cursor = (BattleViewFingerCursor *)param;

    switch (cursor->seq) {
    case FINGER_SEQUENCE_WAIT:
        if (--cursor->wait == 0) {
            CellActorCallback callback;

            CellActor_SetSequence(cursor->actor, 1);
            cursor->seq++;
            callback.param = (u32)cursor;
            callback.type = CELL_ACTOR_CALLBACK_FRAME;
            callback.frame = cursor->tapFrame;
            callback.func = BattleViewFingerCursor_AnimCallback;
            CellActor_SetAnimCallback(cursor->actor, &callback);
        }
        break;
    case FINGER_SEQUENCE_TAP: {
        CellActorCallback callback;

        cursor->touched = TRUE;
        cursor->seq++;
        callback.param = (u32)cursor;
        callback.type = CELL_ACTOR_CALLBACK_EVERY_FRAME;
        callback.frame = 0;
        callback.func = BattleViewFingerCursor_AnimCallback;
        CellActor_SetAnimCallback(cursor->actor, &callback);
        break;
    }
    case FINGER_SEQUENCE_HIDE:
        CellActor_SetVisible(cursor->actor, FALSE);
        cursor->touched = FALSE;
        cursor->seq++;
        break;
    case FINGER_SEQUENCE_DONE:
        break;
    }
}

static void BattleViewFingerCursor_Task(TCB *tcb, void *data) {
    BattleViewFingerCursor *cursor = data;

    if (cursor->actor != NULL && cursor->touched && --cursor->hideWait == 0) {
        CellActor_SetVisible(cursor->actor, FALSE);
        cursor->touched = FALSE;
    }
}
