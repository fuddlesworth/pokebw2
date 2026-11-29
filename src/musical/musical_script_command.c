// The ROM names this file script_command.c.
#include "types.h"
#include "gfl/gfl_random.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "musical/musical_stage_acting.h"
#include "musical/musical_stage_effect.h"
#include "musical/musical_stage_light.h"
#include "musical/musical_stage_obj.h"
#include "musical/musical_stage_pokemon.h"
#include "musical/musical_stage_script.h"
#include "nitro/fx.h"
#include "nitro/gx.h"
#include "nitro/math.h"
#include "nnsys/snd.h"
#include "system/game/game_vm.h"
#include "system/ui/ui_gf_font.h"

// The repeat timer keeps running, ends a period, or finishes its final period
enum {
    STAGE_SCRIPT_REPEAT_RUNNING = 0,
    STAGE_SCRIPT_REPEAT_PERIOD_COMPLETE = 1,
    STAGE_SCRIPT_REPEAT_DONE = 2,
};

// Overlay 209's script_command.c: the commands of the stage's scripts. Each reads its arguments from the script as
// 32-bit words. A command that moves something over time starts a task, which frees its work when it is done, and
// most of them can make the script wait for it

// The target of StageScript_GetPokemonMask that means the script's own Pokémon
#define STAGE_SCRIPT_OWN_POKEMON ((u32) - 1)

// Frames of each hop of the Pokémon as they line up at the end
#define STAGE_SCRIPT_LINE_UP_JUMP_PERIOD 15

// The file name of the allocations, which the original has in .data ahead of the command table rather than as
// string literals after it
static char sFile[] = "script_command.c";

// A value that goes from start to end over frames
typedef struct {
    StageActing *stage;
    int start;
    int end;
    u16 frames;
    u16 count;
} StageScriptMoveValue;

// A position that goes from start to end over frames, by step each frame
typedef struct {
    StageActing *stage;
    VecFx32 start;
    VecFx32 end;
    VecFx32 step;
    u16 frames;
    u16 count;
} StageScriptMoveVec;

// A position that follows a Pokémon at an offset for frames
typedef struct {
    StageActing *stage;
    StagePokemon *pokemon;
    VecFx32 offset;
    u16 frames;
    u16 count;
} StageScriptFollow;

// A period that repeats a number of times
typedef struct {
    StageActing *stage;
    u32 count;
    u32 period;
    u32 repeat;
} StageScriptRepeat;

// The work of the curtain and scroll tasks
typedef struct {
    StageScriptMoveValue move;
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptValueWork;

// The work of the tasks that move a Pokémon, an object or a light
typedef struct {
    void *target;
    StageScriptMoveVec move;
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptMoveWork;

typedef struct {
    StageScriptRepeat repeat;
    StagePokemon *pokemon;
    fx32 height;
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptJumpWork;

typedef struct {
    StageScriptMoveValue move;
    u32 unused[2];
    StagePokemon *pokemon;
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptRotateWork;

// Creates an emitter at a random position in a box every period
typedef struct {
    StageScriptRepeat repeat;
    StageEffect *effect;
    VecFx32 min;
    VecFx32 range;
    u16 emitterNumber;
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptEmitterWork;

typedef struct {
    u8 pokemonPosition;
    StageLight *light;
    StageScriptFollow follow;
    u32 unused[2];
    StageScriptSystem *sys;
    StageScriptTask *task;
} StageScriptLightFollowWork;

static BOOL StageScript_UpdateMoveValue(StageScriptMoveValue *move, int *value) {
    int diff;

    move->count++;
    if (move->count >= move->frames) {
        *value = move->end;
        return TRUE;
    }
    diff = move->end - move->start;
    *value = move->start + diff * move->count / move->frames;
    return FALSE;
}

static BOOL StageScript_UpdateMoveVec(StageScriptMoveVec *move, VecFx32 *pos) {
    move->count++;
    if (move->count >= move->frames) {
        pos->x = move->end.x;
        pos->y = move->end.y;
        pos->z = move->end.z;
        return TRUE;
    }
    VEC_MultAdd(FX32_CONST(move->count), &move->step, &move->start, pos);
    return FALSE;
}

static BOOL StageScript_UpdateFollow(StageScriptFollow *follow, VecFx32 *pos) {
    VecFx32 pokemonPosition;

    StagePokemon_GetPosition(StageActing_GetPokemonSystem(follow->stage), follow->pokemon, &pokemonPosition);
    VEC_Add(&pokemonPosition, &follow->offset, pos);
    follow->count++;
    if (follow->count >= follow->frames) {
        return TRUE;
    }
    return FALSE;
}

// 1 when a period ends, 2 when the last one does, else 0
static u32 StageScript_UpdateRepeat(StageScriptRepeat *repeat) {
    repeat->count++;
    if (repeat->count >= repeat->period) {
        repeat->repeat--;
        repeat->count = 0;
        if (repeat->repeat == 0) {
            return STAGE_SCRIPT_REPEAT_DONE;
        }
        return STAGE_SCRIPT_REPEAT_PERIOD_COMPLETE;
    }
    return STAGE_SCRIPT_REPEAT_RUNNING;
}

static BOOL StageScriptCommand_End(VM *vm, void *work) {
    StageScript *script = work;

    script->flags |= STAGE_SCRIPT_FLAG_END;
    return TRUE;
}

static BOOL StageScriptCommand_Nop(VM *vm, void *work) {
    StageScript *script = work;

    VM_Read32(script->vm);
    return FALSE;
}

static BOOL StageScriptCommand_Wait(VM *vm, void *work) {
    StageScript *script = work;

    script->wait = VM_Read32(script->vm);
    return TRUE;
}

static BOOL StageScriptCommand_WaitFrame(VM *vm, void *work) {
    StageScript *script = work;
    u32 frame = VM_Read32(script->vm);

    if (script->frame >= frame) {
        return FALSE;
    }
    script->wait = frame - script->frame;
    return TRUE;
}

static BOOL StageScriptCommand_SyncWait(VM *vm, void *work) {
    StageScript *script = work;

    VM_Read32(script->vm);
    if (script->flags & STAGE_SCRIPT_FLAG_SYNC) {
        script->flags |= STAGE_SCRIPT_FLAG_WAIT_SYNC;
    }
    return TRUE;
}

static void StageScript_CurtainTask(TCB *tcb, void *data);
static void StageScript_ScrollTask(TCB *tcb, void *data);
static void StageScript_PokemonMoveTask(TCB *tcb, void *data);
static void StageScript_PokemonJumpTask(TCB *tcb, void *data);
static void StageScript_PokemonRotateTask(TCB *tcb, void *data);
static void StageScript_ObjMoveTask(TCB *tcb, void *data);
static void StageScript_EmitterTask(TCB *tcb, void *data);
static void StageScript_LightMoveTask(TCB *tcb, void *data);
static void StageScript_LightFollowTask(TCB *tcb, void *data);

static BOOL StageScriptCommand_CurtainOpen(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    BOOL wait = VM_Read32(script->vm);
    StageScriptValueWork *curtain = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptValueWork), FALSE, sFile, 424);

    curtain->sys = sys;
    curtain->move.stage = sys->stage;
    curtain->move.count = 0;
    curtain->move.start = StageActing_GetCurtainOffset(sys->stage);
    curtain->move.end = 0xe0;
    curtain->move.frames = MATH_ABS(curtain->move.end - curtain->move.start) / 2;
    curtain->task = StageScript_AddTask(sys, StageScript_CurtainTask, curtain, 10);
    if (wait == TRUE) {
        script->wait = curtain->move.frames;
        return TRUE;
    }
    return FALSE;
}

static BOOL StageScriptCommand_CurtainClose(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    BOOL wait = VM_Read32(script->vm);
    StageScriptValueWork *curtain = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptValueWork), FALSE, sFile, 453);

    curtain->sys = sys;
    curtain->move.stage = sys->stage;
    curtain->move.count = 0;
    curtain->move.start = StageActing_GetCurtainOffset(sys->stage);
    curtain->move.end = 0;
    curtain->move.frames = MATH_ABS(curtain->move.end - curtain->move.start) / 2;
    curtain->task = StageScript_AddTask(sys, StageScript_CurtainTask, curtain, 10);
    StageActing_PlayApplause(sys->stage);
    if (wait == TRUE) {
        script->wait = curtain->move.frames;
        return TRUE;
    }
    return FALSE;
}

static BOOL StageScriptCommand_CurtainMove(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 frames = VM_Read32(script->vm);
    u32 offset = VM_Read32(script->vm);
    BOOL wait = VM_Read32(script->vm);

    if (frames == 0) {
        StageActing_SetCurtainOffset(sys->stage, offset);
    } else {
        StageScriptValueWork *curtain = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptValueWork), FALSE, sFile, 493);

        curtain->sys = sys;
        curtain->move.stage = sys->stage;
        curtain->move.count = 0;
        curtain->move.start = StageActing_GetCurtainOffset(sys->stage);
        curtain->move.end = offset;
        curtain->move.frames = frames;
        curtain->task = StageScript_AddTask(sys, StageScript_CurtainTask, curtain, 10);
        if (wait == TRUE) {
            script->wait = curtain->move.frames;
            return TRUE;
        }
    }
    return FALSE;
}

static void StageScript_CurtainTask(TCB *tcb, void *data) {
    StageScriptValueWork *curtain = data;
    int offset;
    BOOL end = StageScript_UpdateMoveValue(&curtain->move, &offset);

    StageActing_SetCurtainOffset(curtain->move.stage, offset);
    if (end == TRUE) {
        StageScript_DelTask(curtain->sys, curtain->task);
    }
}

static BOOL StageScriptCommand_Scroll(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 frames = VM_Read32(script->vm);
    u32 offset = VM_Read32(script->vm);
    BOOL wait = VM_Read32(script->vm);

    if (frames == 0) {
        StageActing_SetScrollTarget(sys->stage, offset);
    } else {
        StageScriptValueWork *scroll = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptValueWork), FALSE, sFile, 553);

        scroll->sys = sys;
        scroll->move.stage = sys->stage;
        scroll->move.count = 0;
        scroll->move.start = StageActing_GetScrollOffset(sys->stage);
        scroll->move.end = offset;
        scroll->move.frames = frames;
        scroll->task = StageScript_AddTask(sys, StageScript_ScrollTask, scroll, 10);
        if (wait == TRUE) {
            script->wait = scroll->move.frames;
            return TRUE;
        }
    }
    return FALSE;
}

static void StageScript_ScrollTask(TCB *tcb, void *data) {
    StageScriptValueWork *scroll = data;
    int offset;
    BOOL end = StageScript_UpdateMoveValue(&scroll->move, &offset);

    StageActing_SetScrollTarget(scroll->move.stage, offset);
    if (end == TRUE) {
        StageActing_SetScriptScroll(scroll->move.stage, FALSE);
        StageScript_DelTask(scroll->sys, scroll->task);
    }
}

static BOOL StageScriptCommand_Nop2(VM *vm, void *work) {
    StageScript *script = work;

    VM_Read32(script->vm);
    return FALSE;
}

static BOOL StageScriptCommand_ButtonEnable(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;

    StageActing_EnableButtons(sys->stage);
    StageActing_SetNpcItemTiming(sys->stage, STAGE_ACTING_NPC_TIMING_PROGRAMMED_DELAY, 0);
    return FALSE;
}

static BOOL StageScriptCommand_ButtonDisable(VM *vm, void *work) {
    StageScript *script = work;

    StageActing_DisableButtons(script->sys->stage);
    return FALSE;
}

// The Pokémon a command's target means, as a mask of positions
static u32 StageScript_GetPokemonMask(StageScript *script, u32 target) {
    if (target == STAGE_SCRIPT_OWN_POKEMON) {
        return script->pokemonNumber;
    }
    return 1 << target;
}

static BOOL StageScriptCommand_PokemonShow(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask;
    StagePokemonSystem *pokemonSystem;
    BOOL show;
    u8 i;

    mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    show = VM_Read32(script->vm);
    pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_SetShowFlag(pokemonSystem, StageActing_GetPokemon(sys->stage, i), show);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonFlip(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 flip = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon *pokemon = StageActing_GetPokemon(sys->stage, i);
            BOOL isFlip = FALSE;

            if (flip) {
                isFlip = TRUE;
            }
            StagePokemon_SetFlip(pokemonSystem, pokemon, isFlip);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonMove(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask;
    int frames;
    BOOL wait;
    StagePokemonSystem *pokemonSystem;
    fx32 x;
    fx32 y;
    fx32 z;
    u8 i;

    mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    frames = VM_Read32(script->vm);
    x = VM_Read32(script->vm);
    y = VM_Read32(script->vm);
    z = VM_Read32(script->vm);
    wait = VM_Read32(script->vm);
    pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon *pokemon = StageActing_GetPokemon(sys->stage, i);

            if (frames == 0) {
                VecFx32 pos;

                pos.x = x;
                pos.y = y;
                pos.z = z;
                StagePokemon_SetPosition(pokemonSystem, pokemon, &pos);
            } else {
                VecFx32 diff;
                StageScriptMoveWork *move =
                    GFL_HeapAllocate(sys->heapId, sizeof(StageScriptMoveWork), FALSE, sFile, 734);

                move->sys = sys;
                move->target = pokemon;
                move->move.stage = sys->stage;
                move->move.count = 0;
                StagePokemon_GetPosition(pokemonSystem, pokemon, &move->move.start);
                move->move.end.x = x;
                move->move.end.y = y;
                move->move.end.z = z;
                move->move.frames = frames;
                VEC_Subtract(&move->move.end, &move->move.start, &diff);
                move->move.step.x = diff.x / frames;
                move->move.step.y = diff.y / frames;
                move->move.step.z = diff.z / frames;
                move->task = StageScript_AddTask(sys, StageScript_PokemonMoveTask, move, 10);
            }
        }
    }
    if (wait == TRUE) {
        script->wait = frames;
        return TRUE;
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonMoveBy(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    int frames = VM_Read32(script->vm);
    fx32 x = VM_Read32(script->vm);
    fx32 y = VM_Read32(script->vm);
    fx32 z = VM_Read32(script->vm);
    BOOL wait = VM_Read32(script->vm);
    u8 i;
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon *pokemon = StageActing_GetPokemon(sys->stage, i);

            if (frames == 0) {
                VecFx32 pos;

                StagePokemon_GetPosition(pokemonSystem, pokemon, &pos);
                pos.x += x;
                pos.y += y;
                pos.z += z;
                StagePokemon_SetPosition(pokemonSystem, pokemon, &pos);
            } else {
                StageScriptMoveWork *move =
                    GFL_HeapAllocate(sys->heapId, sizeof(StageScriptMoveWork), FALSE, sFile, 799);

                move->sys = sys;
                move->target = pokemon;
                move->move.stage = sys->stage;
                move->move.count = 0;
                StagePokemon_GetPosition(pokemonSystem, pokemon, &move->move.start);
                VEC_Set(&move->move.end, move->move.start.x + x, move->move.start.y + y, move->move.start.z + z);
                move->move.frames = frames;
                move->move.step.x = x / frames;
                move->move.step.y = y / frames;
                move->move.step.z = z / frames;
                move->task = StageScript_AddTask(sys, StageScript_PokemonMoveTask, move, 10);
            }
        }
    }
    if (wait == TRUE) {
        script->wait = frames;
        return TRUE;
    }
    return FALSE;
}

static void StageScript_PokemonMoveTask(TCB *tcb, void *data) {
    StageScriptMoveWork *move = data;
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(move->move.stage);
    VecFx32 pos;
    BOOL end = StageScript_UpdateMoveVec(&move->move, &pos);

    StagePokemon_SetPosition(pokemonSystem, move->target, &pos);
    if (end == TRUE) {
        StageScript_DelTask(move->sys, move->task);
    }
}

static BOOL StageScriptCommand_PokemonStopAnim(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_StopAnim(pokemonSystem, StageActing_GetPokemon(sys->stage, i));
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonStartAnim(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_StartAnim(pokemonSystem, StageActing_GetPokemon(sys->stage, i));
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonChangeAnim(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 anim = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_ChangeAnim(pokemonSystem, StageActing_GetPokemon(sys->stage, i), anim);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonFront(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 front = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_SetFront(pokemonSystem, StageActing_GetPokemon(sys->stage, i), front != 0);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonShowItem(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 show = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon_SetShowItem(pokemonSystem, StageActing_GetPokemon(sys->stage, i), show != 0);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_PokemonAppeal(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StagePokemon *pokemon = StageActing_GetPokemon(sys->stage, i);

            StageActing_StartAppealEffect(sys->stage, i);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_AudienceFocus(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StageActing_SetAudienceFocus(sys->stage, i, TRUE);
        }
    }
    return FALSE;
}

static BOOL StageScriptCommand_AudienceUnfocus(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;

    StageActing_SetAudienceFocus(sys->stage, 0, FALSE);
    StageActing_SetAudienceFocus(sys->stage, 1, FALSE);
    StageActing_SetAudienceFocus(sys->stage, 2, FALSE);
    StageActing_SetAudienceFocus(sys->stage, 3, FALSE);
    return FALSE;
}

static BOOL StageScriptCommand_AppealScript(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 pos = VM_Read32(script->vm);
    u32 file = VM_Read32(script->vm);

    StageActing_StartAppealScript(sys->stage, file, pos);
    StageActing_SetNpcItemTiming(sys->stage, STAGE_ACTING_NPC_TIMING_ON_APPEAL, pos);
    return FALSE;
}

static BOOL StageScriptCommand_PokemonScript(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 file = VM_Read32(script->vm);

    StageActing_StartPokemonScript(sys->stage, file, mask);
    return FALSE;
}

static BOOL StageScriptCommand_PokemonJump(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask;
    BOOL wait;
    fx32 height;
    u32 period;
    u32 count;
    StagePokemonSystem *pokemonSystem;
    u8 i;

    mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    period = VM_Read32(script->vm);
    count = VM_Read32(script->vm);
    height = VM_Read32(script->vm);
    wait = VM_Read32(script->vm);
    pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StageScriptJumpWork *jump = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptJumpWork), FALSE, sFile, 1095);

            jump->sys = sys;
            jump->pokemon = StageActing_GetPokemon(sys->stage, i);
            jump->height = height;
            jump->repeat.stage = sys->stage;
            jump->repeat.count = 0;
            jump->repeat.period = period;
            jump->repeat.repeat = count;
            jump->task = StageScript_AddTask(sys, StageScript_PokemonJumpTask, jump, 10);
        }
    }
    if (wait == TRUE) {
        script->wait = count * period;
        return TRUE;
    }
    return FALSE;
}

static void StageScript_PokemonJumpTask(TCB *tcb, void *data) {
    StageScriptJumpWork *jump = data;
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(jump->repeat.stage);

    if (StageScript_UpdateRepeat(&jump->repeat) == STAGE_SCRIPT_REPEAT_DONE) {
        VecFx32 offset = { 0, 0, 0 };

        StagePokemon_SetPositionOffset(pokemonSystem, jump->pokemon, &offset);
        StageScript_DelTask(jump->sys, jump->task);
    } else {
        VecFx32 offset;

        offset.x = 0;
        offset.y = -FX_Mul(FX_SinIdx((jump->repeat.count << 15) / jump->repeat.period), jump->height);
        offset.z = 0;
        StagePokemon_SetPositionOffset(pokemonSystem, jump->pokemon, &offset);
    }
}

static BOOL StageScriptCommand_PokemonRotate(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    u32 frames = VM_Read32(script->vm);
    int start = VM_Read32(script->vm);
    int angle = VM_Read32(script->vm);
    BOOL wait = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 i;

    for (i = 0; i < 4; i++) {
        if ((1 << i) & mask) {
            StageScriptRotateWork *rotate =
                GFL_HeapAllocate(sys->heapId, sizeof(StageScriptRotateWork), FALSE, sFile, 1175);

            rotate->sys = sys;
            rotate->pokemon = StageActing_GetPokemon(sys->stage, i);
            rotate->move.stage = sys->stage;
            rotate->move.start = start;
            rotate->move.end = start + angle;
            rotate->move.frames = frames;
            rotate->move.count = 0;
            rotate->task = StageScript_AddTask(sys, StageScript_PokemonRotateTask, rotate, 10);
        }
    }
    if (wait == TRUE) {
        script->wait = frames;
        return TRUE;
    }
    return FALSE;
}

static void StageScript_PokemonRotateTask(TCB *tcb, void *data) {
    StageScriptRotateWork *rotate = data;
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(rotate->move.stage);
    int angle;

    if (StageScript_UpdateMoveValue(&rotate->move, &angle) == TRUE) {
        StagePokemon_SetRotate(pokemonSystem, rotate->pokemon, DEG_TO_IDX(rotate->move.end));
        StageScript_DelTask(rotate->sys, rotate->task);
    } else {
        StagePokemon_SetRotate(pokemonSystem, rotate->pokemon, DEG_TO_IDX(angle));
    }
}

// Lines the Pokémon up around the one with the most points, the others ahead of it in order of where they stand,
// hopping as they go, and scrolls to them
static BOOL StageScriptCommand_LineUp(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    int frames = VM_Read32(script->vm);
    BOOL wait = VM_Read32(script->vm);
    StagePokemonSystem *pokemonSystem = StageActing_GetPokemonSystem(sys->stage);
    u8 maxRank = 0;
    s8 ranks[4] = { 0, 0, 0, 0 };
    u16 maxPoints = 0;
    u8 top;
    fx32 totalX;
    fx32 topX;
    fx32 x[4];
    VecFx32 pos;
    u8 i;
    u8 j;

    for (i = 0; i < 4; i++) {
        u16 points = StageActing_GetBonusPoints(sys->stage, i) + StageActing_GetPoints(sys->stage, i);

        if (maxPoints < points) {
            maxPoints = points;
        }
    }
    for (i = 0; i < 4; i++) {
        u16 points = StageActing_GetBonusPoints(sys->stage, i) + StageActing_GetPoints(sys->stage, i);

        if (maxPoints == points) {
            top = i;
        }
    }
    for (i = 0; i < 4; i++) {
        StagePokemon_GetPosition(pokemonSystem, StageActing_GetPokemon(sys->stage, i), &pos);
        x[i] = pos.x;
        if (i == top) {
            topX = pos.x;
        }
    }
    for (i = 0; i < 4; i++) {
        x[i] -= topX;
    }
    for (i = 0; i < 4; i++) {
        if (i != top) {
            for (j = 0; j < 4; j++) {
                if (i != j) {
                    if (x[i] > 0 && x[j] >= 0 && x[i] > x[j]) {
                        ranks[i]++;
                    } else if (x[i] < 0 && x[j] <= 0 && x[i] < x[j]) {
                        ranks[i]--;
                    }
                }
            }
            if (maxRank < MATH_ABS(ranks[i])) {
                maxRank = MATH_ABS(ranks[i]);
            }
        }
    }

    totalX = 0;
    for (i = 0; i < 4; i++) {
        StageScriptMoveWork *move = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptMoveWork), FALSE, sFile, 1332);

        move->sys = sys;
        move->target = StageActing_GetPokemon(sys->stage, i);
        move->move.stage = sys->stage;
        move->move.count = 0;
        StagePokemon_GetPosition(pokemonSystem, move->target, &move->move.start);
        move->move.end.x = topX + ranks[i] * FX32_CONST(64);
        move->move.end.y = move->move.start.y;
        move->move.end.z = move->move.start.z;
        move->move.frames = MATH_ABS(ranks[i]) * frames / maxRank;
        move->move.step.x = (move->move.end.x - move->move.start.x) / move->move.frames;
        move->move.step.y = (move->move.end.y - move->move.start.y) / move->move.frames;
        move->move.step.z = (move->move.end.z - move->move.start.z) / move->move.frames;
        move->task = StageScript_AddTask(sys, StageScript_PokemonMoveTask, move, 10);
        if (move->move.frames != 0) {
            StageScriptJumpWork *jump = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptJumpWork), FALSE, sFile, 1359);
            u16 jumpFrames = move->move.frames;
            u8 rest = jumpFrames % STAGE_SCRIPT_LINE_UP_JUMP_PERIOD;
            int extra = rest != 0 ? 1 : 0;

            jump->sys = sys;
            jump->pokemon = StageActing_GetPokemon(sys->stage, i);
            jump->height = FX32_CONST(8);
            jump->repeat.stage = sys->stage;
            jump->repeat.count = 0;
            jump->repeat.period = STAGE_SCRIPT_LINE_UP_JUMP_PERIOD;
            jump->repeat.repeat = (u8)(jumpFrames / STAGE_SCRIPT_LINE_UP_JUMP_PERIOD + extra);
            jump->task = StageScript_AddTask(sys, StageScript_PokemonJumpTask, jump, 10);
        }
        totalX += move->move.end.x;
    }

    {
        StageScriptValueWork *scroll = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptValueWork), FALSE, sFile, 1383);

        scroll->sys = sys;
        scroll->move.stage = sys->stage;
        scroll->move.count = 0;
        scroll->move.start = StageActing_GetScrollOffset(sys->stage);
        scroll->move.end = FX_FX32_TO_F32(totalX / 4) - 128.0f;
        scroll->move.frames = frames;
        scroll->task = StageScript_AddTask(sys, StageScript_ScrollTask, scroll, 10);
    }
    StageActing_SetScriptScroll(sys->stage, TRUE);
    StageActing_SetScrollFixed(sys->stage, TRUE);
    if (wait == TRUE) {
        script->wait = frames;
        return TRUE;
    }
    return FALSE;
}

static BOOL StageScriptCommand_SetPokemonMask(VM *vm, void *work) {
    StageScript *script = work;
    u32 pokemon0 = VM_Read32(script->vm);
    u32 pokemon1 = VM_Read32(script->vm);
    u32 pokemon2 = VM_Read32(script->vm);
    u32 pokemon3 = VM_Read32(script->vm);

    script->pokemonNumber = 0;
    if (pokemon0 == TRUE) {
        script->pokemonNumber += 1;
    }
    if (pokemon1 == TRUE) {
        script->pokemonNumber += 2;
    }
    if (pokemon2 == TRUE) {
        script->pokemonNumber += 4;
    }
    if (pokemon3 == TRUE) {
        script->pokemonNumber += 8;
    }
    return FALSE;
}

static BOOL StageScriptCommand_ObjAdd(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 objId = VM_Read32(script->vm);

    StageActing_SetObj(sys->stage, StageObj_AddObj(StageActing_GetObjSystem(sys->stage), objId), index);
    return FALSE;
}

static BOOL StageScriptCommand_ObjDel(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    StageObjSystem *objSystem = StageActing_GetObjSystem(sys->stage);

    StageObj_DelObj(objSystem, StageActing_GetObj(sys->stage, index));
    StageActing_SetObj(sys->stage, NULL, index);
    return FALSE;
}

static BOOL StageScriptCommand_ObjShow(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    StageObjSystem *objSystem = StageActing_GetObjSystem(sys->stage);

    StageObj_SetShowFlag(objSystem, StageActing_GetObj(sys->stage, index), TRUE);
    return FALSE;
}

static BOOL StageScriptCommand_ObjHide(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    StageObjSystem *objSystem = StageActing_GetObjSystem(sys->stage);

    StageObj_SetShowFlag(objSystem, StageActing_GetObj(sys->stage, index), FALSE);
    return FALSE;
}

static BOOL StageScriptCommand_ObjMove(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    int frames = VM_Read32(script->vm);
    fx32 x = VM_Read32(script->vm);
    fx32 y = VM_Read32(script->vm);
    fx32 z = VM_Read32(script->vm);
    StageObjSystem *objSystem = StageActing_GetObjSystem(sys->stage);
    StageObj *obj = StageActing_GetObj(sys->stage, index);

    if (frames == 0) {
        VecFx32 pos;

        pos.x = x;
        pos.y = y;
        pos.z = z;
        StageObj_SetPosition(objSystem, obj, &pos);
    } else {
        VecFx32 diff;
        StageScriptMoveWork *move = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptMoveWork), FALSE, sFile, 1541);

        move->sys = sys;
        move->target = obj;
        move->move.stage = sys->stage;
        move->move.count = 0;
        StageObj_GetPosition(objSystem, obj, &move->move.start);
        move->move.end.x = x;
        move->move.end.y = y;
        move->move.end.z = z;
        move->move.frames = frames;
        VEC_Subtract(&move->move.end, &move->move.start, &diff);
        move->move.step.x = diff.x / frames;
        move->move.step.y = diff.y / frames;
        move->move.step.z = diff.z / frames;
        move->task = StageScript_AddTask(sys, StageScript_ObjMoveTask, move, 10);
    }
    return FALSE;
}

static void StageScript_ObjMoveTask(TCB *tcb, void *data) {
    StageScriptMoveWork *move = data;
    StageObjSystem *objSystem = StageActing_GetObjSystem(move->move.stage);
    VecFx32 pos;
    BOOL end = StageScript_UpdateMoveVec(&move->move, &pos);

    StageObj_SetPosition(objSystem, move->target, &pos);
    if (end == TRUE) {
        StageScript_DelTask(move->sys, move->task);
    }
}

static BOOL StageScriptCommand_EffectAdd(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 effectNumber = VM_Read32(script->vm);

    StageActing_SetEffect(sys->stage, StageEffect_AddEffect(StageActing_GetEffectSystem(sys->stage), effectNumber + 51),
                          index);
    return FALSE;
}

static BOOL StageScriptCommand_EffectDel(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    StageEffectSystem *effectSystem = StageActing_GetEffectSystem(sys->stage);

    StageEffect_DelEffect(effectSystem, StageActing_GetEffect(sys->stage, index));
    StageActing_SetEffect(sys->stage, NULL, index);
    return FALSE;
}

// Stage positions are in fixed point pixels from the top left, the particles' from the bottom left in 16ths
static BOOL StageScriptCommand_EmitterCreate(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 emitterNumber = VM_Read32(script->vm);
    fx32 x = VM_Read32(script->vm);
    fx32 y = VM_Read32(script->vm);
    fx32 z = VM_Read32(script->vm);
    StageEffect *effect = StageActing_GetEffect(sys->stage, index);
    VecFx32 pos;

    pos.x = x / 16;
    pos.y = (FX32_CONST(192) - y) / 16;
    pos.z = z;
    StageEffect_CreateEmitter(effect, emitterNumber, &pos);
    return FALSE;
}

static BOOL StageScriptCommand_EmitterDelete(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 emitterNumber = VM_Read32(script->vm);

    StageEffect_DeleteEmitter(StageActing_GetEffect(sys->stage, index), emitterNumber);
    return FALSE;
}

static BOOL StageScriptCommand_EmitterRandom(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 emitterNumber = VM_Read32(script->vm);
    u32 period = VM_Read32(script->vm);
    u32 count = VM_Read32(script->vm);
    fx32 minX = VM_Read32(script->vm);
    fx32 minY = VM_Read32(script->vm);
    fx32 minZ = VM_Read32(script->vm);
    fx32 maxX = VM_Read32(script->vm);
    fx32 maxY = VM_Read32(script->vm);
    fx32 maxZ = VM_Read32(script->vm);
    StageEffect *effect = StageActing_GetEffect(sys->stage, index);
    StageScriptEmitterWork *emitter = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptEmitterWork), FALSE, sFile, 1685);

    emitter->sys = sys;
    emitter->effect = effect;
    emitter->emitterNumber = emitterNumber;
    emitter->min.x = minX;
    emitter->min.y = minY;
    emitter->min.z = minZ;
    emitter->range.x = maxX - minX;
    emitter->range.y = maxY - minY;
    emitter->range.z = maxZ - minZ;
    emitter->repeat.stage = sys->stage;
    emitter->repeat.count = 0;
    emitter->repeat.period = period;
    emitter->repeat.repeat = count;
    emitter->task = StageScript_AddTask(sys, StageScript_EmitterTask, emitter, 10);
    return FALSE;
}

static void StageScript_EmitterTask(TCB *tcb, void *data) {
    StageScriptEmitterWork *emitter = data;
    u32 ret = StageScript_UpdateRepeat(&emitter->repeat);

    if (ret == STAGE_SCRIPT_REPEAT_DONE) {
        StageScript_DelTask(emitter->sys, emitter->task);
    } else if (ret == STAGE_SCRIPT_REPEAT_PERIOD_COMPLETE) {
        VecFx32 pos;

        pos.x = (emitter->min.x + GFL_RandomLCAlt(emitter->range.x)) / 16;
        pos.y = (FX32_CONST(192) - (emitter->min.y + GFL_RandomLCAlt(emitter->range.y))) / 16;
        pos.z = emitter->min.z + GFL_RandomLCAlt(emitter->range.z);
        StageEffect_CreateEmitter(emitter->effect, emitter->emitterNumber, &pos);
    }
}

static BOOL StageScriptCommand_LightAdd(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 paramA = VM_Read32(script->vm);
    StageLightSystem *lightSystem = StageActing_GetLightSystem(sys->stage);
    StageLight *light = StageLight_AddLight(lightSystem, 1);

    StageLight_SetColor(lightSystem, light, GX_RGB(31, 31, 0), 16);
    StageLight_SetElemB(lightSystem, light, paramA, 0);
    StageActing_SetLight(sys->stage, light, index);
    StageActing_RefreshAudience(sys->stage);
    return FALSE;
}

static BOOL StageScriptCommand_LightDel(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    StageLightSystem *lightSystem = StageActing_GetLightSystem(sys->stage);

    StageLight_DelLight(lightSystem, StageActing_GetLight(sys->stage, index));
    StageActing_SetLight(sys->stage, NULL, index);
    StageActing_RefreshAudience(sys->stage);
    return FALSE;
}

static BOOL StageScriptCommand_LightMove(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    int frames = VM_Read32(script->vm);
    fx32 x = VM_Read32(script->vm);
    fx32 y = VM_Read32(script->vm);
    fx32 z = VM_Read32(script->vm);
    StageLightSystem *lightSystem = StageActing_GetLightSystem(sys->stage);
    StageLight *light = StageActing_GetLight(sys->stage, index);

    if (frames == 0) {
        VecFx32 pos;

        pos.x = x;
        pos.y = y;
        pos.z = z;
        StageLight_SetPosition(lightSystem, light, &pos);
    } else {
        VecFx32 diff;
        StageScriptMoveWork *move = GFL_HeapAllocate(sys->heapId, sizeof(StageScriptMoveWork), FALSE, sFile, 1800);

        move->sys = sys;
        move->target = light;
        move->move.stage = sys->stage;
        move->move.count = 0;
        StageLight_GetPosition(lightSystem, light, &move->move.start);
        move->move.end.x = x;
        move->move.end.y = y;
        move->move.end.z = z;
        move->move.frames = frames;
        VEC_Subtract(&move->move.end, &move->move.start, &diff);
        move->move.step.x = diff.x / frames;
        move->move.step.y = diff.y / frames;
        move->move.step.z = diff.z / frames;
        move->task = StageScript_AddTask(sys, StageScript_LightMoveTask, move, 10);
    }
    return FALSE;
}

static void StageScript_LightMoveTask(TCB *tcb, void *data) {
    StageScriptMoveWork *move = data;
    StageLightSystem *lightSystem = StageActing_GetLightSystem(move->move.stage);
    VecFx32 pos;
    BOOL end = StageScript_UpdateMoveVec(&move->move, &pos);

    StageLight_SetPosition(lightSystem, move->target, &pos);
    if (end == TRUE) {
        StageScript_DelTask(move->sys, move->task);
    }
}

static BOOL StageScriptCommand_LightFollow(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index;
    u32 mask;
    u32 frames;
    StageLightSystem *lightSystem;
    StageLight *light;
    StagePokemonSystem *pokemonSystem;
    fx32 x;
    fx32 y;
    fx32 z;
    u8 i;

    index = VM_Read32(script->vm);
    mask = StageScript_GetPokemonMask(script, VM_Read32(script->vm));
    frames = VM_Read32(script->vm);
    x = VM_Read32(script->vm);
    y = VM_Read32(script->vm);
    z = VM_Read32(script->vm);
    lightSystem = StageActing_GetLightSystem(sys->stage);
    light = StageActing_GetLight(sys->stage, index);
    pokemonSystem = StageActing_GetPokemonSystem(sys->stage);

    for (i = 0; i < 4; i++) {
        StagePokemon *pokemon = StageActing_GetPokemon(sys->stage, i);

        if ((1 << i) & mask) {
            if (frames == 0) {
                VecFx32 pos;
                VecFx32 offset;

                StagePokemon_GetPosition(pokemonSystem, pokemon, &pos);
                offset.x = x;
                offset.y = y;
                offset.z = z;
                VEC_Add(&pos, &offset, &pos);
                StageLight_SetPosition(lightSystem, light, &pos);
            } else {
                StageAudience *audience = StageActing_GetAudience(sys->stage);
                StageScriptLightFollowWork *follow =
                    GFL_HeapAllocate(sys->heapId, sizeof(StageScriptLightFollowWork), FALSE, sFile, 1873);

                follow->sys = sys;
                follow->pokemonPosition = i;
                follow->light = light;
                follow->follow.stage = sys->stage;
                follow->follow.pokemon = pokemon;
                follow->follow.count = 0;
                follow->follow.offset.x = x;
                follow->follow.offset.y = y;
                follow->follow.offset.z = z;
                follow->follow.frames = frames;
                follow->task = StageScript_AddTask(sys, StageScript_LightFollowTask, follow, 7);
            }
        }
    }
    return FALSE;
}

static void StageScript_LightFollowTask(TCB *tcb, void *data) {
    StageScriptLightFollowWork *follow = data;
    StageLightSystem *lightSystem = StageActing_GetLightSystem(follow->follow.stage);
    StageAudience *audience = StageActing_GetAudience(follow->follow.stage);
    VecFx32 pos;
    BOOL end = StageScript_UpdateFollow(&follow->follow, &pos);

    StageLight_SetPosition(lightSystem, follow->light, &pos);
    if (end == TRUE) {
        StageScript_DelTask(follow->sys, follow->task);
    }
}

static BOOL StageScriptCommand_LightColor(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 index = VM_Read32(script->vm);
    u32 r = VM_Read32(script->vm);
    u32 g = VM_Read32(script->vm);
    u32 b = VM_Read32(script->vm);
    u32 alpha = VM_Read32(script->vm);
    StageLightSystem *lightSystem = StageActing_GetLightSystem(sys->stage);

    StageLight_SetColor(lightSystem, StageActing_GetLight(sys->stage, index), GX_RGB((u8)r, (u8)g, (u8)b), alpha);
    return FALSE;
}

static BOOL StageScriptCommand_PrintMessage(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 messageId = VM_Read32(script->vm);
    u32 wait = VM_Read32(script->vm);

    StageActing_PrintMessage(sys->stage, messageId, wait);
    return FALSE;
}

static BOOL StageScriptCommand_ClearMessage(VM *vm, void *work) {
    StageScript *script = work;

    StageActing_ClearMessage(script->sys->stage);
    return FALSE;
}

static BOOL StageScriptCommand_MessageColor(VM *vm, void *work) {
    StageScript *script = work;
    u32 letter = VM_Read32(script->vm);
    u32 shadow = VM_Read32(script->vm);
    u32 background = VM_Read32(script->vm);

    GFL_TextRndUpdateColorIndexLUT(letter, shadow, background);
    return FALSE;
}

static u32 StageScript_ConvertSequence(u32 seq);
static u16 StageScript_GetWaveArc(u32 seq);

static BOOL StageScriptCommand_PlayStream(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;

    StageActing_PlayStream(sys->stage, StageScript_ConvertSequence(VM_Read32(script->vm)));
    return FALSE;
}

static BOOL StageScriptCommand_PlaySequence(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;

    StageActing_PlaySequence(sys->stage, StageScript_ConvertSequence(VM_Read32(script->vm)));
    return FALSE;
}

static BOOL StageScriptCommand_StopSequence(VM *vm, void *work) {
    StageScript *script = work;

    StageActing_StopSequence(script->sys->stage);
    return FALSE;
}

static BOOL StageScriptCommand_PlayWave(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;
    u32 seq = VM_Read32(script->vm);
    u32 index = VM_Read32(script->vm);
    u32 srcIndex = VM_Read32(script->vm);

    StageActing_PlayWave(sys->stage, StageScript_GetWaveArc(StageScript_ConvertSequence(seq)), index, srcIndex);
    return FALSE;
}

// The first wave archive of a sequence's bank
static u16 StageScript_GetWaveArc(u32 seq) {
    const NNSSndArcBankInfo *bank = NNS_SndArcGetBankInfo(NNS_SndArcGetSeqInfo(seq)->param.bankNo);
    int i;

    for (i = 0; i < NNS_SND_ARC_BANK_TO_WAVEARC_NUM; i++) {
        if (bank->waveArcNo[i] != NNS_SND_ARC_INVALID_WAVEARC_NO) {
            return bank->waveArcNo[i];
        }
    }
    return NNS_SND_ARC_INVALID_WAVEARC_NO;
}

// The sequence a program plays in place of another, the same in both versions
static u32 StageScript_ConvertSequence(u32 seq) {
    u32 seqs[9][2] = {
        { 1109, 1109 }, { 1110, 1110 }, { 1111, 1111 }, { 1112, 1112 }, { 1113, 1113 },
        { 1174, 1172 }, { 1175, 1173 }, { 1176, 1174 }, { 1177, 1175 },
    };
    u32 i;

    for (i = 0; i < 9; i++) {
        if (seq == seqs[i][0]) {
            return seqs[i][1];
        }
    }
    return seq;
}

static BOOL StageScriptCommand_PlayBgm(VM *vm, void *work) {
    StageScript *script = work;
    StageScriptSystem *sys = script->sys;

    StageActing_PlayBgm(sys->stage, VM_Read32(script->vm));
    return FALSE;
}

static BOOL StageScriptCommand_StopBgm(VM *vm, void *work) {
    StageScript *script = work;

    StageActing_StopBgm(script->sys->stage);
    return FALSE;
}

VMCommand STAGE_SCRIPT_COMMANDS[] = {
    StageScriptCommand_End,
    StageScriptCommand_Wait,
    StageScriptCommand_WaitFrame,
    StageScriptCommand_SyncWait,
    StageScriptCommand_CurtainOpen,
    StageScriptCommand_CurtainClose,
    StageScriptCommand_CurtainMove,
    StageScriptCommand_Scroll,
    StageScriptCommand_Nop2,
    StageScriptCommand_PokemonShow,
    StageScriptCommand_PokemonFlip,
    StageScriptCommand_PokemonMove,
    StageScriptCommand_PokemonMoveBy,
    StageScriptCommand_PokemonStopAnim,
    StageScriptCommand_PokemonStartAnim,
    StageScriptCommand_PokemonChangeAnim,
    StageScriptCommand_PokemonJump,
    StageScriptCommand_SetPokemonMask,
    StageScriptCommand_ObjAdd,
    StageScriptCommand_ObjDel,
    StageScriptCommand_ObjShow,
    StageScriptCommand_ObjHide,
    StageScriptCommand_ObjMove,
    StageScriptCommand_EffectAdd,
    StageScriptCommand_EffectDel,
    StageScriptCommand_EmitterCreate,
    StageScriptCommand_EmitterDelete,
    StageScriptCommand_EmitterRandom,
    StageScriptCommand_LightAdd,
    StageScriptCommand_LightDel,
    StageScriptCommand_LightMove,
    StageScriptCommand_LightFollow,
    StageScriptCommand_LightColor,
    StageScriptCommand_PrintMessage,
    StageScriptCommand_ClearMessage,
    StageScriptCommand_MessageColor,
    StageScriptCommand_PlaySequence,
    StageScriptCommand_StopSequence,
    StageScriptCommand_PokemonRotate,
    StageScriptCommand_PokemonFront,
    StageScriptCommand_PokemonShowItem,
    StageScriptCommand_PokemonAppeal,
    StageScriptCommand_AudienceFocus,
    StageScriptCommand_AudienceUnfocus,
    StageScriptCommand_ButtonEnable,
    StageScriptCommand_ButtonDisable,
    StageScriptCommand_LineUp,
    StageScriptCommand_Nop,
    StageScriptCommand_PlayBgm,
    StageScriptCommand_StopBgm,
    StageScriptCommand_AppealScript,
    StageScriptCommand_PokemonScript,
    StageScriptCommand_PlayWave,
    StageScriptCommand_PlayStream,
};
