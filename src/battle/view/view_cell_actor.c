// The ROM names this file btlv_clact.c.
// The battle view's 2D cell actors: up to three OBJ actors the effects load, move, scale and fade, and while a movie is
// filmed a turn gauge with a popup that shows a message. The name is the ROM's string, from GFL_HeapAllocate's asserts.
// The names are ours; swan has none for this file

#include "battle/view/view_cell_actor.h"
#include "types.h"
#include "battle/battle_pokemon_param.h"
#include "battle/battle_string.h"
#include "constants/arc.h"
#include "constants/battle.h"
#include "gfl/archive/archive_arc_tool.h"
#include "gfl/graphics/graphics_bmp.h"
#include "gfl/graphics/graphics_cell_actor.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "gfl/text/text_string_buffer.h"
#include "move_effect/move_effect_battle_view_effect.h"
#include "nitro/fx.h"
#include "system/ui/ui_palette_anim.h"
#include "system/ui/ui_print_system.h"

// An actor with the resources it was created from
typedef struct {
    CellActor *actor; // 0x0
    u32 chars;        // 0x4
    u32 palette;      // 0x8
    u32 cellAnims;    // 0xc
} BattleViewCellActorEntry;

// 0x1c8 bytes
struct BattleViewCellActor {
    TCBManager *tcbManager;              // 0x000
    CellActorUnit *unit;                 // 0x004
    BattleViewCellActorEntry entries[3]; // 0x008  the effects' actors
    // 0x038  the turn gauge: its left end, which holds the resources of all the gauge's and the popup's actors, a
    // cell per turn and its right end
    BattleViewCellActorEntry gauge[22];
    BattleViewCellActorEntry popup[2]; // 0x198  the popup and the message drawn into the gauge's characters
    u32 moveFlags;                     // 0x1b8  bit n: entries[n] moves, bit 31: the popup shows
    u32 scaleFlags;                    // 0x1bc  bit n: entries[n] scales
    u32 studioMode;                    // 0x1c0  BTL_STUDIO_MODE_*: a film has the gauge, a playback no effect actors
    HeapID heapId;                     // 0x1c4
};

// A move or scaling of an actor, 0x50 bytes. The popup's task uses it too, with the message in index and its state
// in move.count
typedef struct {
    BattleViewCellActor *work;     // 0x00
    VecFx32 value;                 // 0x04
    int index;                     // 0x10
    BattleViewEffectToolMove move; // 0x14
} BattleViewCellActorMove;

#define POPUP_SHOWING (1 << 31)

// The popup waits for its animation, hides both actors, then removes its task.
enum {
    POPUP_SEQUENCE_WAIT_ANIMATION = 0,
    POPUP_SEQUENCE_HIDE = 1,
    POPUP_SEQUENCE_REMOVE = 2,
    POPUP_SEQUENCE_DONE = 3,
};

static void BattleViewCellActor_InitGauge(BattleViewCellActor *work);
static void BattleViewCellActor_ExitGauge(BattleViewCellActor *work);
static void BattleViewCellActor_AddMoveTask(BattleViewCellActor *work, int index, int type, VecFx32 *start,
                                            VecFx32 *end, int frames, int wait, int count, TCBFunction func,
                                            void (*endFunction)(TCB *tcb));
static void BattleViewCellActor_MoveTask(TCB *tcb, void *data);
static void BattleViewCellActor_MoveTaskEnd(TCB *tcb);
static void BattleViewCellActor_ScaleTask(TCB *tcb, void *data);
static void BattleViewCellActor_ScaleTaskEnd(TCB *tcb);
static void BattleViewCellActor_PopupTask(TCB *tcb, void *data);
static void BattleViewCellActor_StartPopupTask(BattleViewCellActor *work, int number);
static void BattleViewCellActor_PrintPopupMessage(BattleViewCellActor *work, int number, Font *font);

static const CellActorSetup GAUGE_ACTOR_SETUP = { 16, 16, 0, 0, 0 };
static const CellActorSetupEx EFFECT_ACTOR_SETUP = { { 0, 0, 0, 0, 1 }, { 0, 0 }, FX32_ONE, FX32_ONE, 0, 1 };
static const CellActorSetupEx POPUP_ACTOR_SETUP = { { 0, 0, 0, 0, 0 }, { 0, 0 }, FX32_ONE, FX32_ONE, 0, 0 };

BattleViewCellActor *BattleViewCellActor_Create(TCBManager *tcbManager, HeapID heapId, u32 studioMode) {
    BattleViewCellActor *work = GFL_HeapAllocate(heapId, sizeof(BattleViewCellActor), TRUE, "btlv_clact.c", 0x56);

    work->tcbManager = tcbManager;
    work->heapId = heapId;
    work->studioMode = studioMode;
    work->unit = CellActorUnit_Create(25, 0, heapId);
    BattleViewCellActor_InitGauge(work);
    return work;
}

void BattleViewCellActor_Delete(BattleViewCellActor *work) {
    int i;

    BattleViewCellActor_ExitGauge(work);
    for (i = 0; i < 3; i++) {
        if (work->entries[i].actor != NULL) {
            BattleViewCellActor_DeleteActor(work, i);
        }
    }
    CellActorUnit_Delete(work->unit);
    GFL_HeapFree(work);
}

void BattleViewCellActor_Draw(BattleViewCellActor *work) {
    CellActorSystem_Draw();
}

int BattleViewCellActor_AddActor(BattleViewCellActor *work, u32 arcId, u32 fileId, s16 x, s16 y, fx32 scaleX,
                                 fx32 scaleY) {
    return BattleViewCellActor_AddActorEx(work, arcId, fileId, fileId + 1, fileId + 2, fileId + 3, x, y, scaleX,
                                          scaleY);
}

int BattleViewCellActor_AddActorEx(BattleViewCellActor *work, u32 arcId, u32 charFileId, u32 plttFileId, u32 cellFileId,
                                   u32 animFileId, s16 x, s16 y, fx32 scaleX, fx32 scaleY) {
    CellActorSetupEx setup = EFFECT_ACTOR_SETUP;
    ArcTool *arc;
    PaletteFade *fade;
    int i;

    if (work->studioMode == BTL_STUDIO_MODE_PLAYBACK) {
        return 0;
    }

    arc = GFL_ArcSystemCreateFileHandle(arcId, HEAPID_TAIL(work->heapId));
    for (i = 0; i < 3; i++) {
        if (work->entries[i].actor == NULL) {
            break;
        }
    }
    work->entries[i].chars = CellActorSystem_LoadChars(arc, charFileId, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->entries[i].palette =
        CellActorSystem_LoadPlttEx(arc, plttFileId, CELL_ACTOR_VRAM_MAIN, 0x20 * i + 0x140, work->heapId);
    work->entries[i].cellAnims = CellActorSystem_LoadCellAnims(arc, cellFileId, animFileId, work->heapId);
    fade = BattleViewEffect_GetPaletteFade();
    PaletteFade_LoadNCLR(fade, arcId, plttFileId, work->heapId, PALFADE_BUFFER_MAIN_OBJ, 0x20,
                         (CellActorSystem_GetPlttVramAddr(work->entries[i].palette, FALSE) & 0x3ff) / 2);
    setup.base.x = x;
    setup.base.y = y;
    if (scaleX == 0 && scaleY == 0) {
        work->entries[i].actor =
            CellActor_Create(work->unit, work->entries[i].chars, work->entries[i].palette, work->entries[i].cellAnims,
                             &setup.base, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    } else {
        setup.scaleX = scaleX;
        setup.scaleY = scaleY;
        work->entries[i].actor =
            CellActor_CreateEx(work->unit, work->entries[i].chars, work->entries[i].palette, work->entries[i].cellAnims,
                               &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    }
    CellActor_SetAutoAnim(work->entries[i].actor, TRUE);
    GFL_ArcToolFree(arc);
    return i;
}

static void BattleViewCellActor_InitGauge(BattleViewCellActor *work) {
    CellActorSetup setup = GAUGE_ACTOR_SETUP;
    CellActorSetupEx setupEx = POPUP_ACTOR_SETUP;
    ArcTool *arc;
    PaletteFade *fade;
    int i;

    if (work->studioMode != BTL_STUDIO_MODE_FILM) {
        return;
    }

    arc = GFL_ArcSystemCreateFileHandle(ARCID_BTLV, HEAPID_TAIL(work->heapId));
    work->gauge[0].chars = CellActorSystem_LoadChars(arc, 0x22b, FALSE, CELL_ACTOR_VRAM_MAIN, work->heapId);
    work->gauge[0].palette = CellActorSystem_LoadPltt(arc, 0x22a, CELL_ACTOR_VRAM_MAIN, 0x1a0, work->heapId);
    work->gauge[0].cellAnims = CellActorSystem_LoadCellAnims(arc, 0x22c, 0x22d, work->heapId);
    fade = BattleViewEffect_GetPaletteFade();
    // BUG: The offset is the first effect actor's palette's, not the gauge's
#ifdef BUGFIX
    PaletteFade_LoadNCLR(fade, ARCID_BTLV, 0x22a, work->heapId, PALFADE_BUFFER_MAIN_OBJ, 0x20,
                         (CellActorSystem_GetPlttVramAddr(work->gauge[0].palette, FALSE) & 0x3ff) / 2);
#else
    PaletteFade_LoadNCLR(fade, ARCID_BTLV, 0x22a, work->heapId, PALFADE_BUFFER_MAIN_OBJ, 0x20,
                         (CellActorSystem_GetPlttVramAddr(work->entries[0].palette, FALSE) & 0x3ff) / 2);
#endif
    for (i = 0; i < 22; i++) {
        setup.x = i * 8;
        work->gauge[i].actor =
            CellActor_Create(work->unit, work->gauge[0].chars, work->gauge[0].palette, work->gauge[0].cellAnims, &setup,
                             CELL_ACTOR_SURFACE_MAIN, work->heapId);
        CellActor_SetAutoAnim(work->gauge[i].actor, TRUE);
    }
    BattleViewCellActor_SetGauge(work, 10, 0);

    setupEx.base.x = 128;
    setupEx.base.y = 96;
    setupEx.affineMode = 1;
    work->popup[0].actor =
        CellActor_CreateEx(work->unit, work->gauge[0].chars, work->gauge[0].palette, work->gauge[0].cellAnims, &setupEx,
                           CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetAutoAnim(work->popup[0].actor, TRUE);
    CellActor_SetVisible(work->popup[0].actor, FALSE);
    CellActor_SetSequence(work->popup[0].actor, 20);
    CellActor_SetPriority(work->popup[0].actor, 1);

    setup.x = 128;
    setup.y = 96;
    work->popup[1].actor = CellActor_Create(work->unit, work->gauge[0].chars, work->gauge[0].palette,
                                            work->gauge[0].cellAnims, &setup, CELL_ACTOR_SURFACE_MAIN, work->heapId);
    CellActor_SetAutoAnim(work->popup[1].actor, TRUE);
    CellActor_SetAutoAnim(work->popup[1].actor, TRUE);
    CellActor_SetVisible(work->popup[1].actor, FALSE);
    CellActor_SetSequence(work->popup[1].actor, 21);
    GFL_ArcToolFree(arc);
}

void BattleViewCellActor_SetGauge(BattleViewCellActor *work, int count, int pos) {
    int i;
    int sequence;

    if (pos == 0) {
        CellActor_SetSequence(work->gauge[0].actor, 3);
    } else {
        CellActor_SetSequence(work->gauge[0].actor, 4);
    }
    for (i = 0; i < count; i++) {
        if (i < pos) {
            sequence = 1;
        } else if (i == pos) {
            sequence = 2;
        } else if (i > pos) {
            sequence = 0;
        }
        CellActor_SetSequence(work->gauge[i + 1].actor, sequence);
    }
    CellActor_SetSequence(work->gauge[i + 1].actor, 5);
    for (i += 2; i < 22; i++) {
        CellActor_SetSequence(work->gauge[i].actor, 17);
    }
}

void BattleViewCellActor_DeleteActor(BattleViewCellActor *work, int index) {
    if (work->entries[index].actor != NULL) {
        CellActorSystem_FreeChars(work->entries[index].chars);
        CellActorSystem_FreePltt(work->entries[index].palette);
        CellActorSystem_FreeCellAnims(work->entries[index].cellAnims);
        CellActor_Delete(work->entries[index].actor);
        work->entries[index].actor = NULL;
    }
}

static void BattleViewCellActor_ExitGauge(BattleViewCellActor *work) {
    int i;

    if (work->studioMode == BTL_STUDIO_MODE_FILM) {
        for (i = 0; i < 2; i++) {
            CellActor_Delete(work->popup[i].actor);
            work->popup[i].actor = NULL;
        }
        for (i = 0; i < 22; i++) {
            CellActor_Delete(work->gauge[i].actor);
            work->gauge[i].actor = NULL;
        }
        // BUG: These are the first effect actor's resources, which BattleViewCellActor_Delete frees again, and the
        // gauge's are never freed
#ifdef BUGFIX
        CellActorSystem_FreeChars(work->gauge[0].chars);
        CellActorSystem_FreePltt(work->gauge[0].palette);
        CellActorSystem_FreeCellAnims(work->gauge[0].cellAnims);
#else
        CellActorSystem_FreeChars(work->entries[0].chars);
        CellActorSystem_FreePltt(work->entries[0].palette);
        CellActorSystem_FreeCellAnims(work->entries[0].cellAnims);
#endif
    }
}

void BattleViewCellActor_StartMove(BattleViewCellActor *work, int index, int type, CellActorPosition *pos, int frames,
                                   int wait, int count) {
    VecFx32 start;
    VecFx32 end;
    CellActorPosition current;

    if (work->entries[index].actor != NULL) {
        end.x = pos->x << FX32_SHIFT;
        end.y = pos->y << FX32_SHIFT;
        end.z = 0;
        CellActor_GetSurfacePosition(work->entries[index].actor, &current, CELL_ACTOR_SURFACE_MAIN);
        start.x = current.x << FX32_SHIFT;
        start.y = current.y << FX32_SHIFT;
        start.z = 0;
        if (type == BATTLE_VIEW_EFFTOOL_MOVE_STEP) {
            end.x += start.x;
            end.y += start.y;
            end.z += start.z;
        }
        BattleViewCellActor_AddMoveTask(work, index, type, &start, &end, frames, wait, count,
                                        BattleViewCellActor_MoveTask, BattleViewCellActor_MoveTaskEnd);
        work->moveFlags |= 1 << index;
    }
}

void BattleViewCellActor_StartScale(BattleViewCellActor *work, int index, int type, VecFx32 *scale, int frames,
                                    int wait, int count) {
    VecFx32 start;

    if (work->entries[index].actor != NULL) {
        start.x = FX32_ONE;
        start.y = FX32_ONE;
        start.z = FX32_ONE;
        BattleViewCellActor_AddMoveTask(work, index, type, &start, scale, frames, wait, count,
                                        BattleViewCellActor_ScaleTask, BattleViewCellActor_ScaleTaskEnd);
        work->scaleFlags |= 1 << index;
    }
}

void BattleViewCellActor_SetAnimSequence(BattleViewCellActor *work, int index, int sequence) {
    if (work->entries[index].actor != NULL) {
        CellActor_SetSequence(work->entries[index].actor, sequence);
    }
}

void BattleViewCellActor_StartPaletteFade(BattleViewCellActor *work, int index, u8 start, u8 end, s8 delay, u16 color) {
    u16 mask;

    if (work->entries[index].actor != NULL) {
        mask = 1 << ((CellActorSystem_GetPlttVramAddr(work->entries[index].palette, FALSE) & 0x3ff) / 32);
        PaletteFade_StartFade(BattleViewEffect_GetPaletteFade(), 1 << PALFADE_BUFFER_MAIN_OBJ, mask, delay, start, end,
                              color, BattleViewEffect_GetTCBManager());
    }
}

BOOL BattleViewCellActor_IsPopupShowing(BattleViewCellActor *work) {
    return work->moveFlags & POPUP_SHOWING;
}

static void BattleViewCellActor_AddMoveTask(BattleViewCellActor *work, int index, int type, VecFx32 *start,
                                            VecFx32 *end, int frames, int wait, int count, TCBFunction func,
                                            void (*endFunction)(TCB *tcb)) {
    BattleViewCellActorMove *task =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewCellActorMove), FALSE, "btlv_clact.c", 0x277);

    task->work = work;
    task->index = index;
    task->value.x = start->x;
    task->value.y = start->y;
    task->value.z = start->z;
    task->move.type = type;
    task->move.stepTime = frames;
    task->move.stepTimeReset = frames;
    task->move.wait = 0;
    task->move.waitReset = wait;
    task->move.count = count * 2;
    task->move.start.x = start->x;
    task->move.start.y = start->y;
    task->move.start.z = start->z;
    task->move.end.x = end->x;
    task->move.end.y = end->y;
    task->move.end.z = end->z;

    switch (type) {
    case BATTLE_VIEW_EFFTOOL_MOVE_JUMP:
        break;
    case BATTLE_VIEW_EFFTOOL_MOVE_STEP:
        BattleViewEffectTool_CalculationStepVec(&task->move.start, end, &task->move.step, FX32_CONST(frames));
        break;
    case BATTLE_VIEW_EFFTOOL_MOVE_SHAKE:
        task->move.stepTimeReset *= 2;
        task->move.count *= 2;
    case BATTLE_VIEW_EFFTOOL_MOVE_SWING:
        task->move.step.x = FX_Div(end->x, FX32_CONST(frames));
        task->move.step.y = FX_Div(end->y, FX32_CONST(frames));
        task->move.step.z = FX_Div(end->z, FX32_CONST(frames));
        break;
    }

    BattleViewEffect_AddTask(GFL_TCBManagerAddTask(work->tcbManager, func, task, 0), endFunction,
                             BATTLE_VIEW_EFFECT_TASK_PERSISTENT);
}

static void BattleViewCellActor_MoveTask(TCB *tcb, void *data) {
    BattleViewCellActorMove *task = data;
    BattleViewCellActor *work = task->work;
    BOOL done = BattleViewEffectTool_Move(&task->move, &task->value);
    CellActorPosition pos;

    pos.x = FX_Whole(task->value.x);
    pos.y = FX_Whole(task->value.y);
    CellActor_SetSurfacePosition(work->entries[task->index].actor, &pos, CELL_ACTOR_SURFACE_MAIN);
    if (done == TRUE) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewCellActor_MoveTaskEnd(TCB *tcb) {
    BattleViewCellActorMove *task = GFL_TCBGetData(tcb);

    task->work->moveFlags &= (1 << task->index) ^ 0xffffffff;
}

static void BattleViewCellActor_ScaleTask(TCB *tcb, void *data) {
    BattleViewCellActorMove *task = data;
    BattleViewCellActor *work = task->work;
    BOOL done = BattleViewEffectTool_Move(&task->move, &task->value);
    CellActorScale scale;

    scale.x = task->value.x;
    scale.y = task->value.y;
    CellActor_SetAffineMode(work->entries[task->index].actor, 1);
    CellActor_SetScale(work->entries[task->index].actor, &scale);
    if (done == TRUE) {
        BattleViewEffect_EndTask(tcb);
    }
}

static void BattleViewCellActor_ScaleTaskEnd(TCB *tcb) {
    BattleViewCellActorMove *task = GFL_TCBGetData(tcb);

    task->work->scaleFlags &= (1 << task->index) ^ 0xffffffff;
}

static void BattleViewCellActor_PopupTask(TCB *tcb, void *data) {
    BattleViewCellActorMove *task = data;

    switch (task->move.count) {
    case POPUP_SEQUENCE_WAIT_ANIMATION:
        if (CellActor_IsAnimActive(task->work->popup[0].actor) == FALSE) {
            task->move.count++;
        }
        break;
    case POPUP_SEQUENCE_HIDE:
        CellActor_SetVisible(task->work->popup[0].actor, FALSE);
        CellActor_SetVisible(task->work->popup[1].actor, FALSE);
        task->move.count++;
        break;
    case POPUP_SEQUENCE_REMOVE:
        // BUG: The task's work is read after it is freed
#ifdef BUGFIX
        task->work->moveFlags &= ~POPUP_SHOWING;
        GFL_HeapFree(task);
        GFL_TCBRemove(tcb);
#else
        GFL_HeapFree(task);
        GFL_TCBRemove(tcb);
        task->work->moveFlags &= ~POPUP_SHOWING;
#endif
        break;
    case POPUP_SEQUENCE_DONE:
        break;
    }
}

static void BattleViewCellActor_StartPopupTask(BattleViewCellActor *work, int number) {
    BattleViewCellActorMove *task =
        GFL_HeapAllocate(HEAPID_TAIL(work->heapId), sizeof(BattleViewCellActorMove), FALSE, "btlv_clact.c", 0x2f8);

    task->work = work;
    task->index = number;
    task->move.wait = 0;
    task->move.count = POPUP_SEQUENCE_WAIT_ANIMATION;
    GFL_TCBManagerAddTask(work->tcbManager, BattleViewCellActor_PopupTask, task, 0);
    work->moveFlags |= POPUP_SHOWING;
}

void BattleViewCellActor_ShowPopup(BattleViewCellActor *work, int number, Font *font) {
    CellActor_SetVisible(work->popup[0].actor, TRUE);
    CellActor_RestartAnim(work->popup[0].actor);
    CellActor_SetVisible(work->popup[1].actor, TRUE);
    CellActor_RestartAnim(work->popup[1].actor);
    BattleViewCellActor_PrintPopupMessage(work, number, font);
    BattleViewCellActor_StartPopupTask(work, number);
}

// Draws the message into the gauge's characters, centered on a bitmap 8 by 2 tiles
static void BattleViewCellActor_PrintPopupMessage(BattleViewCellActor *work, int number, Font *font) {
    StringBuf *stringBuffer = GFL_StringBufCreate(10, work->heapId);
    GFLBitmap *bitmap = GFL_BitmapCreate(8, 2, 0x20, work->heapId);
    int width;

    BattleString_FormatStdMessage(stringBuffer, number + 0xc9, 0);
    width = GFL_FontGetBlockWidth(stringBuffer, font, 0);
    GFL_BitmapFill(bitmap, 0xff);
    GFL_TextRendererDrawToBitmapEx(bitmap, 32 - width / 2, 0, stringBuffer, font, 0x1d0f);
    CellActorSystem_WriteCharData(work->gauge[0].chars, GFL_BitmapGetPixelData(bitmap), 0x200, 0x680,
                                  CELL_ACTOR_VRAM_MAIN);
    GFL_StringBufFree(stringBuffer);
    GFL_BitmapFree(bitmap);
}
