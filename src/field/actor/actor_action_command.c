// The field actors' action commands (the ROM's fldmmdl_acmd.c, by the file name that its allocation passes): the task
// that runs a list of them, and the start, update and end functions of each command with the tables of them that
// field_actor_movedata.c lists. Names such as FieldActionCommandTCB_Create, GetActionCommandForDirection and the ACMD_
// tables are swan's (https://github.com/ds-pokemon-hacking/swan, GPL-3.0). The code was first written by mariano54 on
// their parallel-decomp branch

#include "types.h"
#include "constants/directions.h"
#include "constants/obj_codes.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/actor/actor_internal.h"
#include "field/actor/actor_move_code_pair.h"
#include "field/effect/effect.h"
#include "field/map/map.h"
#include "gfl/heap/heap.h"
#include "gfl/task/task_tcb.h"
#include "nitro/fx.h"
#include "system/sound/sound_system.h"

// The state of an action command task, which is also the index of its function in ACTION_COMMAND_TCB_FUNCS
enum {
    ACTION_COMMAND_TCB_STATE_BEGIN,
    ACTION_COMMAND_TCB_STATE_WAIT_ACTION_COMMAND_READY,
    ACTION_COMMAND_TCB_STATE_COMMIT_ACTION_COMMAND,
    ACTION_COMMAND_TCB_STATE_CHECK_SEQUENCE_PERMS,
    ACTION_COMMAND_TCB_STATE_ADVANCE_QUEUE,
    ACTION_COMMAND_TCB_STATE_END,
};

// A command of an action list, as ACTION_COMMAND builds it
typedef struct {
    u16 code;
    u16 count;
} FieldActionCommandEntry;

typedef struct {
    u32 state;
    BOOL ended;
    s32 repeat;
    FieldActor *actor;
    const FieldActionCommandEntry *cursor;
    const u32 *queue;
} FieldActionCommandWork;

// The work of the moves that last some frames
typedef struct {
    u16 state;
    s16 frames;
    u32 dir;
    fx32 speed;
} FieldActionCommandWalkWork;

typedef struct {
    fx32 speed;
    fx32 progress;
    u16 heightStep;
    u16 height;
    s8 dir;
    s8 frames;
    u8 state;
    s8 heightTable;
} FieldActionCommandJumpWork;

typedef struct {
    s32 pos;
    s32 speed;
} ActionCommandPositionSpeedWork;

typedef struct {
    s32 kind;
    FieldEffectTask *task;
} ActionCommandEffectWork;

typedef struct {
    s16 dir;
    u16 state;
    s16 steps;
    s16 index;
} ActionCommandDirectionStepsWork;

typedef struct {
    s32 frames;
    VecFx32 delta;
} ActionCommandShiftWork;

typedef struct {
    u16 count;
    u16 limit;
} ActionCommandWaitWork;

// The work of a move that slides the actor over frames while a model bobs along an axis
typedef struct {
    u8 frames;
    u8 bobAxis;
    u8 axis;
    u8 bobNegate;
    s32 step;
    s32 distance;
    u16 angle;
    u16 angleStep;
} SlideBobWork;

// The work of a move that walks the actor over a few frames in a direction
typedef struct {
    u16 anim;
    s16 frames;
    s32 dir;
    fx32 distance;
} WalkFramesWork;

// The work of a move that lifts the actor
typedef struct {
    fx32 height;
    fx32 speed;
    u16 time;
    u8 lastFrame;
} ActionCommandLiftWork;

// The work of a move that shifts the model while a sound plays
typedef struct {
    u16 time;
    u8 lastFrame;
} ShiftWork;

static void FieldActionCommandTCB_Callback(TCB *tcb, void *data);
static BOOL FieldActionCommandTCB_Begin(FieldActionCommandWork *work);
static BOOL FieldActionCommandTCB_WaitActionCommandReady(FieldActionCommandWork *work);
static BOOL FieldActionCommandTCB_CommitActionCommand(FieldActionCommandWork *work);
static BOOL FieldActionCommandTCB_CheckSequencePerms(FieldActionCommandWork *work);
static BOOL FieldActionCommandTCB_AdvanceQueue(FieldActionCommandWork *work);
static BOOL FieldActionCommandTCB_End(FieldActionCommandWork *work);
static BOOL FieldActor_ExecActionCommand(FieldActor *actor, u32 actionCommand, u32 state);
static BOOL FieldActionCommandTCB_SetActionCommandEnd(FieldActor *actor);
static void FieldActionCommandTCB_FaceInit(FieldActor *actor, u32 dir);
static BOOL FieldActionCommandTCB_FaceUp(FieldActor *actor);
static BOOL FieldActionCommandTCB_FaceDown(FieldActor *actor);
static BOOL FieldActionCommandTCB_FaceLeft(FieldActor *actor);
static BOOL FieldActionCommandTCB_FaceRight(FieldActor *actor);
static void FieldActionCommandTCB_WalkInit(FieldActor *actor, u32 dir, fx32 speed, s16 frames, u16 state);
static BOOL FieldActionCommandTCB_WalkMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp1F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown1F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft1F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight1F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp16FFastAnim(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown16FFastAnim(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft16FFastAnim(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight16FFastAnim(FieldActor *actor);
static void FieldActionCommandTCB_StayWalkInit(FieldActor *actor, u32 dir, s16 frames, u16 state);
static BOOL FieldActionCommandTCB_StayWalkMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkUp32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkDown32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkLeft32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkRight32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkUp16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkDown16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkLeft16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkRight16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkUp2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkDown2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkLeft2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkRight2F(FieldActor *actor);

static void FieldActionCommandTCB_JumpInit(FieldActor *actor, u32 dir, fx32 speed, u32 frames, u16 state,
                                           s16 heightTable, u16 heightStep, u32 se);

static void FieldActionCommandTCB_JumpInitWithSe(FieldActor *actor, u32 dir, fx32 speed, u32 frames, u16 state,
                                                 s16 heightTable, u16 heightStep);

static BOOL FieldActionCommandTCB_JumpMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpUp16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpDown16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpLeft16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpRight16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayJumpRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpUp1G8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpDown1G8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpLeft1G8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpRight1G8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpUp2G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpDown2G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpLeft2G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpRight2G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpLeft1G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpRight1G16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpLeft3G12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpRight3G12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpUp3G24FNoSe(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpDown3G24FNoSe(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpLeft3G24FNoSe(FieldActor *actor);
static BOOL FieldActionCommandTCB_JumpRight3G24FNoSe(FieldActor *actor);
static void FieldActionCommandTCB_WaitInit(FieldActor *actor, u32 count);
static BOOL FieldActionCommandTCB_WaitMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait1F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait15F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait16F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Wait32F(FieldActor *actor);
static BOOL FieldActionCommandTCB_RiseInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_RiseMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_FallInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_FallMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetHiddenFlag(FieldActor *actor);
static BOOL FieldActionCommandTCB_ClearHiddenFlag(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetFaceDirectionLockFlag(FieldActor *actor);
static BOOL FieldActionCommandTCB_ClearFaceDirectionLockFlag(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetAnimPauseFlag(FieldActor *actor);
static BOOL FieldActionCommandTCB_ClearAnimPauseFlag(FieldActor *actor);
static void FieldActionCommandTCB_MarkWaitInit(FieldActor *actor, u32 kind, u32 unused, BOOL playSE);
static BOOL FieldActionCommandTCB_MarkWait(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitExcl(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitExclNoSe(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitNoteNoSe(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitExclDuplicate(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitExclDuplicate2(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitQuestion(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitNote(FieldActor *actor);
static BOOL FieldActionCommandTCB_MarkWaitEllipsis(FieldActor *actor);
static void FieldActionCommandTCB_WalkTableInit(FieldActor *actor, u32 dir, u32 steps, u32 state);
static BOOL FieldActionCommandTCB_WalkTableMove(FieldActor *actor, const s32 *distances);
static BOOL FieldActionCommandTCB_WalkUp6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashUp6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashDown6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashLeft6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashRight6F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Walk6FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp3F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown3F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft3F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight3F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Walk3FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp7F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown7F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft7F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight7F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Walk7FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkUp12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkDown12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkLeft12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_WalkRight12F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Walk12FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndInit10(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndInit11(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndInit12(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndInit10Se(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndInit11Se(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndStop(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEnd(FieldActor *actor);
static BOOL FieldActionCommandTCB_HideOffInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_HideOffMove(FieldActor *actor);
static void FieldActionCommandTCB_StayInit(FieldActor *actor, u32 value, u16 limit);
static BOOL FieldActionCommandTCB_StayMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalk32F40F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalk16F41F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayIdle8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkBobInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalkBobMove(FieldActor *actor);

static void FieldActionCommandTCB_StepInit(FieldActor *actor, const VecFx32 *delta, u32 faceDirection,
                                           u32 motionDirection, u32 value, u8 param);

static BOOL FieldActionCommandTCB_StepMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepUpFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepDownFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepLeftFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepRightFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepUpFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepDownFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepLeftFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepRightFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepUpFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepDownFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepLeftFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepRightFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepUpFaceDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepDownFaceUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepLeftFaceRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepRightFaceLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepUpFaceDown2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepDownFaceUp2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepLeftFaceRight2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StepRightFaceLeft2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepUpFaceLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepDownFaceRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepLeftFaceDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepRightFaceUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepUpFaceRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepDownFaceLeft4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepLeftFaceUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepRightFaceDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepUpFaceDown4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepDownFaceUp4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepLeftFaceRight4F(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashStepRightFaceLeft4F(FieldActor *actor);

static void FieldActionCommandTCB_HopInit(FieldActor *actor, s32 step, u32 faceDirection, u32 motionDirection,
                                          u8 frames, u8 anim, u8 axis, u8 bobAxis, u8 bobNegate);

static BOOL FieldActionCommandTCB_HopMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopUpFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopDownFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopLeftFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopRightFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopUpFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopDownFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopLeftFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopRightFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopUpFaceDown8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopDownFaceUp8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopLeftFaceRight8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_HopRightFaceLeft8F(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalk22FInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_StayWalk22FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetAnim10(FieldActor *actor);
static BOOL FieldActionCommandTCB_DashLeft2F(FieldActor *actor);
static BOOL FieldActionCommandTCB_Dash2FMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_FlyUpInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_FlyUpMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetAnim10Duplicate(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndFaceDownInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_AnimWaitEndFaceDown(FieldActor *actor);
static BOOL FieldActionCommandTCB_ResetDrawOffset(FieldActor *actor);
static BOOL FieldActionCommandTCB_FlyReadyInit(FieldActor *actor);
static BOOL FieldActionCommandTCB_FlyReadyMove(FieldActor *actor);
static BOOL FieldActionCommandTCB_SetAnim10Duplicate2(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWaitInit10(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWaitInit11(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWaitInit12(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWaitInit13(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWaitStop(FieldActor *actor);
static BOOL FieldActionCommandTCB_DrawReadyWait(FieldActor *actor);

static BOOL (*const ACTION_COMMAND_TCB_FUNCS[])(FieldActionCommandWork *work) = {
    FieldActionCommandTCB_Begin,
    FieldActionCommandTCB_WaitActionCommandReady,
    FieldActionCommandTCB_CommitActionCommand,
    FieldActionCommandTCB_CheckSequencePerms,
    FieldActionCommandTCB_AdvanceQueue,
    FieldActionCommandTCB_End
};

static const s32 sWalk3FSteps[];
static const s32 sWalk6FSteps[];
static const s32 sWalk7FSteps[];
static const s32 sWalk12FSteps[];
static const fx32 *sJumpHeightTables[];

void FieldActionCommandTCB_DeleteDrawSystem(MMSystem *system) {
    if (FieldActorSystem_GetFieldBillboardActor(system) != NULL) {
        FieldBillboardActor_Exit(system);
    }
    if (FieldActorSystem_GetActorG3DSystem(system) != NULL) {
        FieldActorG3DSystem_Delete(system);
    }
    FieldActorSystem_SetDrawInited(system, FALSE);
}

void FieldActionCommandTCB_DrawIfInitialized(FieldActor *actor) {
    if (!CheckMMSystemFlag(GetActorMModelSystem(actor), 4) && FieldActor_IsDrawCreated(actor)) {
        FieldActor_InvokeUpdateCallback(actor);
    }
}

BOOL FieldActionCommandTCB_CheckAnimPaused(FieldActor *actor) {
    if (IsActorMovementDisabled(actor) && !FieldActor_CheckActionCommandSet(actor)) {
        return TRUE;
    }
    if (CheckActorFlag(actor, 0x10)) {
        return TRUE;
    }
    return FALSE;
}

void CopyActorPositionAllAdd(FieldActor *actor, VecFx32 *dest) {
    VecFx32 wPosition;
    VecFx32 position1;
    VecFx32 pos2;
    VecFx32 position3;
    VecFx32 offset;

    CopyActorWPosition(actor, &wPosition);
    CopyActorWPositionOffset(actor, &position1);
    FieldActor_GetOuterDrawOffset(actor, &pos2);
    FieldActor_GetAttributeDrawOffset(actor, &position3);
    CopyActorPositionOffset(actor, &offset);
    dest->x = wPosition.x + position1.x + pos2.x + position3.x + offset.x;
    dest->y = wPosition.y + position1.y + pos2.y + position3.y + offset.y;
    dest->z = wPosition.z + position1.z + pos2.z + position3.z + offset.z;
}

void FieldActionCommandSyncBillboardPosition(FieldActor *actor) {
    VecFx32 pos;
    u32 idx = FieldActor_GetBillboardActorIdx(actor, 0);

    if (idx != BILLBOARD_ACTOR_NONE) {
        BillboardActorSystem *sys =
            FieldBillboardActor_GetBillboardActorSystem(FieldActor_GetFieldBillboardActor(actor));

        CopyActorPositionAllAdd(actor, &pos);
        pos.y += Field_GetActorYOffset(GetMMSystemField(GetActorMModelSystem(actor)));
        BillboardActorScene_SetActorPosition(BillboardActorSystem_GetScene(sys), idx, &pos);
    }
}

FieldActionCommandTCB *FieldActionCommandTCB_Create(FieldActor *actor, const u32 *action) {
    MMSystem *system = GetActorMModelSystem(actor);
    FieldActionCommandWork *work = GFL_HeapAllocate(HEAPID_TAIL(FieldActorSystem_GetFieldHeapID(system)),
                                                    sizeof(FieldActionCommandWork), TRUE, "fldmmdl_acmd.c", 278);
    u32 priority = FieldActorSystem_GetTaskPriority(GetActorMModelSystem(actor)) - 2;
    TCB *tcb = GFL_TCBManagerAddTask(GetMMSystemTCBManager(system), FieldActionCommandTCB_Callback, work, priority);

    work->actor = actor;
    work->cursor = (const FieldActionCommandEntry *)action;
    work->queue = action;
    return (FieldActionCommandTCB *)tcb;
}

BOOL FieldActionCommandTCB_CheckEnded(FieldActionCommandTCB *task) {
    FieldActionCommandWork *work = GFL_TCBGetData((TCB *)task);

    return work->ended;
}

void FieldActionCommandTCB_Remove(FieldActionCommandTCB *task) {
    FieldActionCommandWork *work = GFL_TCBGetData((TCB *)task);

    FieldActor_EndActionCommand(work->actor);
    if (work->queue != NULL) {
        GFL_HeapFree((void *)work->queue);
    }
    GFL_HeapFree(work);
    GFL_TCBRemove((TCB *)task);
}

static void FieldActionCommandTCB_Callback(TCB *tcb, void *data) {
    FieldActionCommandWork *work = data;

    while (ACTION_COMMAND_TCB_FUNCS[work->state](work) == TRUE) {
    }
}

static BOOL FieldActionCommandTCB_Begin(FieldActionCommandWork *work) {
    work->repeat = 0;
    work->state = ACTION_COMMAND_TCB_STATE_WAIT_ACTION_COMMAND_READY;
    return TRUE;
}

static BOOL FieldActionCommandTCB_WaitActionCommandReady(FieldActionCommandWork *work) {
    if (!IsAllActorActionCommandFinished(work->actor)) {
        return FALSE;
    }
    work->state = ACTION_COMMAND_TCB_STATE_COMMIT_ACTION_COMMAND;
    return TRUE;
}

static BOOL FieldActionCommandTCB_CommitActionCommand(FieldActionCommandWork *work) {
    FieldActor_SetActionCommand(work->actor, work->cursor->code);
    work->state = ACTION_COMMAND_TCB_STATE_CHECK_SEQUENCE_PERMS;
    return FALSE;
}

static BOOL FieldActionCommandTCB_CheckSequencePerms(FieldActionCommandWork *work) {
    if (!FieldActor_CheckActionCommandEnd(work->actor)) {
        return FALSE;
    }
    work->state = ACTION_COMMAND_TCB_STATE_ADVANCE_QUEUE;
    return TRUE;
}

static BOOL FieldActionCommandTCB_AdvanceQueue(FieldActionCommandWork *work) {
    const FieldActionCommandEntry *cursor = work->cursor;

    work->repeat++;
    if (work->repeat < cursor->count) {
        work->state = ACTION_COMMAND_TCB_STATE_WAIT_ACTION_COMMAND_READY;
        return TRUE;
    }
    work->cursor = cursor + 1;
    if (cursor[1].code == ACTION_COMMAND_END_KEEP) {
        work->ended = TRUE;
        work->state = ACTION_COMMAND_TCB_STATE_END;
        return FALSE;
    }
    if (cursor[1].code != ACTION_COMMAND_END) {
        work->state = ACTION_COMMAND_TCB_STATE_BEGIN;
        return TRUE;
    }
    work->queue = NULL;
    work->ended = TRUE;
    work->state = ACTION_COMMAND_TCB_STATE_END;
    return FALSE;
}

static BOOL FieldActionCommandTCB_End(FieldActionCommandWork *work) {
    return FALSE;
}

u16 GetActionCommandForDirection(u16 dir, u16 actionCommand) {
    int j;
    const u32 *const *lut = ACTION_COMMAND_DIRECTION_LUT;
    const u32 *table;

    do {
        table = *lut;
        for (j = 0; j < 4; j++) {
            if (actionCommand == table[j]) {
                return table[dir];
            }
        }
        lut++;
    } while (*lut != NULL);
    return actionCommand;
}

void FieldActionCommandTCB_RunCmds(FieldActor *actor) {
    u16 actionCommand;

    do {
        actionCommand = FieldActor_GetActionCommand(actor);
        if (actionCommand == ACTION_COMMAND_NONE) {
            break;
        }
    } while (FieldActor_ExecActionCommand(actor, actionCommand, FieldActor_GetActionCommandState(actor)));
}

BOOL FieldActionCommandTCB_Update(FieldActor *actor) {
    if (FieldActor_GetActionCommand(actor) != ACTION_COMMAND_NONE) {
        FieldActionCommandTCB_RunCmds(actor);
        if (!CheckActorMovementFlag(actor, 0x400)) {
            return FALSE;
        }
    }
    ClearActorMovementFlag(actor, 0x400);
    SetNextActorActionCommand(actor, 0xff);
    FieldActor_SetActionCommandState(actor, 0);
    return TRUE;
}

static BOOL FieldActor_ExecActionCommand(FieldActor *actor, u32 actionCommand, u32 state) {
    if (CheckActorFlag(actor, ACTOR_FLAG_RAIL)) {
        return ACTOR_ACTION_COMMAND_TABLES_RAIL[actionCommand][state](actor);
    }
    return ACTOR_ACTION_COMMAND_TABLES[actionCommand][state](actor);
}

static BOOL FieldActionCommandTCB_SetActionCommandEnd(FieldActor *actor) {
    SetActorMovementFlag(actor, 0x400);
    return FALSE;
}

static void FieldActionCommandTCB_FaceInit(FieldActor *actor, u32 dir) {
    CheckSetActorFaceDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_FaceUp(FieldActor *actor) {
    FieldActionCommandTCB_FaceInit(actor, DIR_UP);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FaceDown(FieldActor *actor) {
    FieldActionCommandTCB_FaceInit(actor, DIR_DOWN);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FaceLeft(FieldActor *actor) {
    FieldActionCommandTCB_FaceInit(actor, DIR_LEFT);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FaceRight(FieldActor *actor) {
    FieldActionCommandTCB_FaceInit(actor, DIR_RIGHT);
    return TRUE;
}

static void FieldActionCommandTCB_WalkInit(FieldActor *actor, u32 dir, fx32 speed, s16 frames, u16 state) {
    FieldActionCommandWalkWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(FieldActionCommandWalkWork));

    work->state = state;
    work->frames = frames;
    work->dir = dir;
    work->speed = speed;
    FieldActor_StepGPositionInDirection(actor, dir);
    ChangeActorDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, state);
    SetActorMovementFlag(actor, 0x20);
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_WalkMove(FieldActor *actor) {
    FieldActionCommandWalkWork *work = FieldActor_GetMoveCommandWork(actor);

    FieldActor_MoveWPositionInDirection(actor, work->dir, work->speed);
    CheckRecalcActorY(actor);
    work->frames--;
    if (work->frames > 0) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x440);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_WalkUp32F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x800, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown32F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x800, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft32F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x800, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight32F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x800, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp16F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x1000, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown16F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x1000, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft16F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x1000, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight16F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x1000, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp8F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x2000, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown8F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x2000, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x2000, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight8F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x2000, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x4000, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x4000, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x4000, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x4000, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp2F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x8000, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown2F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x8000, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft2F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x8000, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight2F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x8000, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp1F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x10000, 1, DRAW_STATUS_STOP);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown1F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x10000, 1, DRAW_STATUS_STOP);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft1F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x10000, 1, DRAW_STATUS_STOP);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight1F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x10000, 1, DRAW_STATUS_STOP);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashUp4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x4000, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashDown4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x4000, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashLeft4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x4000, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashRight4F(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x4000, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp16FFastAnim(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_UP, 0x1000, 16, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown16FFastAnim(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_DOWN, 0x1000, 16, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft16FFastAnim(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_LEFT, 0x1000, 16, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight16FFastAnim(FieldActor *actor) {
    FieldActionCommandTCB_WalkInit(actor, DIR_RIGHT, 0x1000, 16, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static void FieldActionCommandTCB_StayWalkInit(FieldActor *actor, u32 dir, s16 frames, u16 state) {
    FieldActionCommandWalkWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(FieldActionCommandWalkWork));

    work->state = state;
    work->frames = frames;
    CheckSetActorFaceDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, state);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_StayWalkMove(FieldActor *actor) {
    FieldActionCommandWalkWork *work = FieldActor_GetMoveCommandWork(actor);

    work->frames--;
    if (work->frames > 0) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x400);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayWalkUp32F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_UP, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkDown32F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_DOWN, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkLeft32F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_LEFT, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkRight32F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_RIGHT, 32, DRAW_STATUS_WALK_32F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkUp16F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_UP, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkDown16F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_DOWN, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkLeft16F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_LEFT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkRight16F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_RIGHT, 16, DRAW_STATUS_WALK_16F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkUp8F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkDown8F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkRight8F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkUp4F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_UP, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkDown4F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_DOWN, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkLeft4F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_LEFT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkRight4F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_RIGHT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkUp2F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_UP, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkDown2F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_DOWN, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkLeft2F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_LEFT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkRight2F(FieldActor *actor) {
    FieldActionCommandTCB_StayWalkInit(actor, DIR_RIGHT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static void FieldActionCommandTCB_JumpInit(FieldActor *actor, u32 dir, fx32 speed, u32 frames, u16 state,
                                           s16 heightTable, u16 heightStep, u32 se) {
    FieldActionCommandJumpWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(FieldActionCommandJumpWork));

    work->dir = dir;
    work->speed = speed;
    work->frames = frames;
    work->state = state;
    work->heightTable = heightTable;
    work->heightStep = heightStep;
    if (speed == 0) {
        SetActorInitialGPositionToNowGPosition(actor);
    } else {
        FieldActor_StepGPositionInDirection(actor, dir);
    }
    SetActorMovementFlag(actor, 0xa0);
    ChangeActorDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, state);
    FieldActor_NextActionCommandState(actor);
    if (se != 0) {
        GFL_SoundSEPlay(se);
    }
}

static void FieldActionCommandTCB_JumpInitWithSe(FieldActor *actor, u32 dir, fx32 speed, u32 frames, u16 state,
                                                 s16 heightTable, u16 heightStep) {
    FieldActionCommandTCB_JumpInit(actor, dir, speed, frames, state, heightTable, heightStep, SEQ_SE_DANSA);
}

static BOOL FieldActionCommandTCB_JumpMove(FieldActor *actor) {
    FieldActionCommandJumpWork *work = FieldActor_GetMoveCommandWork(actor);
    VecFx32 offset;
    fx32 speed;
    const fx32 *row;
    u16 index;

    if (work->speed != 0) {
        FieldActor_MoveWPositionInDirection(actor, work->dir, work->speed);
        CheckRecalcActorY(actor);
        if (work->progress >= 0x10000) {
            work->progress = 0;
            FieldActor_StepGPositionInDirection(actor, work->dir);
            SetActorMovementFlag(actor, 0x20);
        }
        speed = work->speed;
        if (speed < 0) {
            speed = -speed;
        }
        work->progress += speed;
    }
    work->height += work->heightStep;
    if (work->height > 0xf00) {
        work->height = 0xf00;
    }
    index = work->height / 256;
    row = sJumpHeightTables[work->heightTable];
    offset.x = 0;
    offset.y = row[index];
    offset.z = 0;
    SetActorWPositionOffset(actor, &offset);
    work->frames--;
    if (work->frames > 0) {
        return FALSE;
    }
    VecFx32 zero = { 0, 0, 0 };
    SetActorWPositionOffset(actor, &zero);
    SetActorMovementFlag(actor, 0x540);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    GFL_SoundSEPlay(SEQ_SE_FLD_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpUp16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_UP, 0x0, 16, DRAW_STATUS_WALK_16F, 1, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpDown16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_DOWN, 0x0, 16, DRAW_STATUS_WALK_16F, 1, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpLeft16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x0, 16, DRAW_STATUS_WALK_16F, 1, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpRight16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x0, 16, DRAW_STATUS_WALK_16F, 1, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpUp8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_UP, 0x0, 8, DRAW_STATUS_WALK_8F, 1, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpDown8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_DOWN, 0x0, 8, DRAW_STATUS_WALK_8F, 1, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x0, 8, DRAW_STATUS_WALK_8F, 1, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayJumpRight8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x0, 8, DRAW_STATUS_WALK_8F, 1, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpUp1G8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_UP, 0x2000, 8, DRAW_STATUS_WALK_8F, 0, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpDown1G8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_DOWN, 0x2000, 8, DRAW_STATUS_WALK_8F, 0, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpLeft1G8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x2000, 8, DRAW_STATUS_WALK_8F, 0, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpRight1G8F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x2000, 8, DRAW_STATUS_WALK_8F, 0, 0x200);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpUp2G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_UP, 0x2000, 16, DRAW_STATUS_WALK_8F, 0, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpDown2G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_DOWN, 0x2000, 16, DRAW_STATUS_WALK_8F, 0, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpLeft2G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x2000, 16, DRAW_STATUS_WALK_8F, 0, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpRight2G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x2000, 16, DRAW_STATUS_WALK_8F, 0, 0x100);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpLeft1G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x1000, 16, DRAW_STATUS_WALK_16F, 0, 0xf0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpRight1G16F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x1000, 16, DRAW_STATUS_WALK_16F, 0, 0xf0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpLeft3G12F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_LEFT, 0x4000, 12, DRAW_STATUS_WALK_8F, 0, 0x140);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpRight3G12F(FieldActor *actor) {
    FieldActionCommandTCB_JumpInitWithSe(actor, DIR_RIGHT, 0x4000, 12, DRAW_STATUS_WALK_8F, 0, 0x140);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpUp3G24FNoSe(FieldActor *actor) {
    FieldActionCommandTCB_JumpInit(actor, DIR_UP, 0x2000, 24, DRAW_STATUS_WALK_8F, 0, 0xa0, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpDown3G24FNoSe(FieldActor *actor) {
    FieldActionCommandTCB_JumpInit(actor, DIR_DOWN, 0x2000, 24, DRAW_STATUS_WALK_8F, 0, 0xa0, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpLeft3G24FNoSe(FieldActor *actor) {
    FieldActionCommandTCB_JumpInit(actor, DIR_LEFT, 0x2000, 24, DRAW_STATUS_WALK_8F, 0, 0xa0, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_JumpRight3G24FNoSe(FieldActor *actor) {
    FieldActionCommandTCB_JumpInit(actor, DIR_RIGHT, 0x2000, 24, DRAW_STATUS_WALK_8F, 0, 0xa0, 0);
    return TRUE;
}

static void FieldActionCommandTCB_WaitInit(FieldActor *actor, u32 count) {
    u32 *work = FieldActor_InitMoveCommandWork(actor, 4);

    *work = count;
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_WaitMove(FieldActor *actor) {
    u32 *work = FieldActor_GetMoveCommandWork(actor);

    if (*work != 0) {
        (*work)--;
        return FALSE;
    }
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait1F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 1);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait2F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 2);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait4F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 4);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait8F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 8);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait15F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 15);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait16F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 16);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Wait32F(FieldActor *actor) {
    FieldActionCommandTCB_WaitInit(actor, 32);
    return TRUE;
}

static BOOL FieldActionCommandTCB_RiseInit(FieldActor *actor) {
    ActionCommandPositionSpeedWork *work = FieldActor_InitMoveCommandWork(actor, 8);

    work->speed = 8 << 13;
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_RiseMove(FieldActor *actor) {
    ActionCommandPositionSpeedWork *work = FieldActor_GetMoveCommandWork(actor);

    work->pos += work->speed;
    VecFx32 offset = { 0, 0, 0 };

    offset.y = work->pos;
    SetActorWPositionOffset(actor, &offset);
    if (work->pos / 0x8000 < 40) {
        return FALSE;
    }
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FallInit(FieldActor *actor) {
    ActionCommandPositionSpeedWork *work = FieldActor_InitMoveCommandWork(actor, 8);

    work->pos = 5 << 18;
    work->speed = -0x10000;
    GFL_SoundSEPlay(SEQ_SE_FLD_05);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FallMove(FieldActor *actor) {
    ActionCommandPositionSpeedWork *work = FieldActor_GetMoveCommandWork(actor);

    work->pos += work->speed;
    if (work->pos < 0) {
        work->pos = 0;
    }
    VecFx32 offset = { 0, 0, 0 };

    offset.y = work->pos;
    SetActorWPositionOffset(actor, &offset);
    if (work->pos > 0) {
        return FALSE;
    }
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_SetHiddenFlag(FieldActor *actor) {
    SetActorFlag(actor, 4);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_ClearHiddenFlag(FieldActor *actor) {
    ClearActorFlag(actor, 4);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_SetFaceDirectionLockFlag(FieldActor *actor) {
    SetActorFlag(actor, ACTOR_FLAG_FACE_DIRECTION_LOCK);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_ClearFaceDirectionLockFlag(FieldActor *actor) {
    ClearActorFlag(actor, ACTOR_FLAG_FACE_DIRECTION_LOCK);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_SetAnimPauseFlag(FieldActor *actor) {
    SetActorFlag(actor, 16);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_ClearAnimPauseFlag(FieldActor *actor) {
    ClearActorFlag(actor, 16);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static void FieldActionCommandTCB_MarkWaitInit(FieldActor *actor, u32 kind, u32 unused, BOOL playSE) {
    ActionCommandEffectWork *work = FieldActor_InitMoveCommandWork(actor, 8);

    work->kind = kind;
    work->task = FieldEffectEmotionBubble_SetActor(Field_GetFieldEffects(GetMMSystemField(GetActorMModelSystem(actor))),
                                                   actor, kind, playSE);
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_MarkWait(FieldActor *actor) {
    ActionCommandEffectWork *work = FieldActor_GetMoveCommandWork(actor);

    if (FieldEffectEmotionBubble_IsFinished(work->task) == TRUE) {
        FieldEffects_DeleteObject(work->task);
        FieldActor_NextActionCommandState(actor);
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitExcl(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 0, 0, TRUE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitExclNoSe(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 0, 0, FALSE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitNoteNoSe(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 2, 0, FALSE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitExclDuplicate(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 0, 0, TRUE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitExclDuplicate2(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 0, 0, TRUE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitQuestion(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 1, 0, TRUE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitNote(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 2, 0, TRUE);
    return FALSE;
}

static BOOL FieldActionCommandTCB_MarkWaitEllipsis(FieldActor *actor) {
    FieldActionCommandTCB_MarkWaitInit(actor, 3, 0, TRUE);
    return FALSE;
}

static void FieldActionCommandTCB_WalkTableInit(FieldActor *actor, u32 dir, u32 steps, u32 state) {
    ActionCommandDirectionStepsWork *work =
        FieldActor_InitMoveCommandWork(actor, sizeof(ActionCommandDirectionStepsWork));

    work->dir = dir;
    work->state = state;
    work->steps = steps;
    FieldActor_StepGPositionInDirection(actor, dir);
    ChangeActorDirection(actor, dir);
    FieldActor_SetDrawStatus(actor, state);
    SetActorMovementFlag(actor, 0x20);
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_WalkTableMove(FieldActor *actor, const s32 *distances) {
    ActionCommandDirectionStepsWork *work = FieldActor_GetMoveCommandWork(actor);

    FieldActor_MoveWPositionInDirection(actor, work->dir, distances[work->index]);
    CheckRecalcActorY(actor);
    work->index++;
    if (work->index < work->steps) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x440);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkUp6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_UP, 6, DRAW_STATUS_WALK_6F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_DOWN, 6, DRAW_STATUS_WALK_6F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_LEFT, 6, DRAW_STATUS_WALK_6F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_RIGHT, 6, DRAW_STATUS_WALK_6F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashUp6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_UP, 6, DRAW_STATUS_ANIM_11);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashDown6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_DOWN, 6, DRAW_STATUS_ANIM_11);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashLeft6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_LEFT, 6, DRAW_STATUS_ANIM_11);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashRight6F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_RIGHT, 6, DRAW_STATUS_ANIM_11);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Walk6FMove(FieldActor *actor) {
    if (FieldActionCommandTCB_WalkTableMove(actor, sWalk6FSteps) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_WalkUp3F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_UP, 3, DRAW_STATUS_WALK_3F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown3F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_DOWN, 3, DRAW_STATUS_WALK_3F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft3F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_LEFT, 3, DRAW_STATUS_WALK_3F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight3F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_RIGHT, 3, DRAW_STATUS_WALK_3F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Walk3FMove(FieldActor *actor) {
    if (FieldActionCommandTCB_WalkTableMove(actor, sWalk3FSteps) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_WalkUp7F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_UP, 7, DRAW_STATUS_WALK_7F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown7F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_DOWN, 7, DRAW_STATUS_WALK_7F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft7F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_LEFT, 7, DRAW_STATUS_WALK_7F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight7F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_RIGHT, 7, DRAW_STATUS_WALK_7F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Walk7FMove(FieldActor *actor) {
    if (FieldActionCommandTCB_WalkTableMove(actor, sWalk7FSteps) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_WalkUp12F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_UP, 12, DRAW_STATUS_WALK_12F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkDown12F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_DOWN, 12, DRAW_STATUS_WALK_12F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkLeft12F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_LEFT, 12, DRAW_STATUS_WALK_12F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_WalkRight12F(FieldActor *actor) {
    FieldActionCommandTCB_WalkTableInit(actor, DIR_RIGHT, 12, DRAW_STATUS_WALK_12F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Walk12FMove(FieldActor *actor) {
    if (FieldActionCommandTCB_WalkTableMove(actor, sWalk12FSteps) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndInit10(FieldActor *actor) {
    FieldActor_InitMoveCommandWork(actor, 4);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndInit11(FieldActor *actor) {
    FieldActor_InitMoveCommandWork(actor, 4);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_11);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndInit12(FieldActor *actor) {
    FieldActor_InitMoveCommandWork(actor, 4);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_12);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndInit10Se(FieldActor *actor) {
    GFL_SoundSEPlay(SEQ_SE_FLD_152);
    return FieldActionCommandTCB_AnimWaitEndInit10(actor);
}

static BOOL FieldActionCommandTCB_AnimWaitEndInit11Se(FieldActor *actor) {
    GFL_SoundSEPlay(SEQ_SE_FLD_152);
    return FieldActionCommandTCB_AnimWaitEndInit11(actor);
}

static BOOL FieldActionCommandTCB_AnimWaitEndStop(FieldActor *actor) {
    u16 cmd;
    u32 index;

    FieldActor_GetMoveCommandWork(actor);
    index = FieldActor_GetBillboardActorIdx(actor, 0);
    if (index != BILLBOARD_ACTOR_NONE) {
        if (BillboardActorSystem_GetActorLastCommand(
                FieldBillboardActor_GetBillboardActorSystem(
                    FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor))),
                (u16)index, &cmd) == TRUE) {
            FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
            FieldActor_NextActionCommandState(actor);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEnd(FieldActor *actor) {
    u16 cmd;
    u32 index;

    FieldActor_GetMoveCommandWork(actor);
    index = FieldActor_GetBillboardActorIdx(actor, 0);
    if (index != BILLBOARD_ACTOR_NONE) {
        if (BillboardActorSystem_GetActorLastCommand(
                FieldBillboardActor_GetBillboardActorSystem(
                    FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor))),
                (u16)index, &cmd) == TRUE) {
            FieldActor_NextActionCommandState(actor);
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_HideOffInit(FieldActor *actor) {
    FieldEffectTask *task;

    FieldActor_InitMoveCommandWork(actor, 4);
    task = FieldActorMove_GetHideEffect(actor);
    if (task != NULL) {
        HideTask_RequestEnd(task);
    }
    VecFx32 offset = { 0, 0, 0 };

    SetActorWPositionOffset(actor, &offset);
    SetActorMovementFlag(actor, 0xa0);
    ClearActorMovementFlag(actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_HideOffMove(FieldActor *actor) {
    u32 *work = FieldActor_GetMoveCommandWork(actor);
    VecFx32 offset = { 0, 0, 0 };
    FieldEffectTask *task;

    offset.y = sJumpHeightTables[0][*work];
    SetActorWPositionOffset(actor, &offset);
    task = FieldActorMove_GetHideEffect(actor);
    if (task != NULL) {
        if (HideTask_IsFinished(task) == TRUE) {
            FieldEffects_DeleteObject(task);
            FieldActorMove_SetHideEffect(actor, 0);
        }
    }
    *work += 2;
    if (*work < 16) {
        return FALSE;
    }
    offset.y = 0;
    SetActorWPositionOffset(actor, &offset);
    SetActorMovementFlag(actor, 0x540);
    FieldActorMove_SetHideNoEffect(actor);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static void FieldActionCommandTCB_StayInit(FieldActor *actor, u32 value, u16 limit) {
    ActionCommandWaitWork *work = FieldActor_InitMoveCommandWork(actor, 4);

    work->limit = limit;
    FieldActor_SetDrawStatus(actor, value);
}

static BOOL FieldActionCommandTCB_StayMove(FieldActor *actor) {
    ActionCommandWaitWork *work = FieldActor_GetMoveCommandWork(actor);

    work->count++;
    if (work->count >= work->limit) {
        FieldActor_NextActionCommandState(actor);
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayWalk32F40F(FieldActor *actor) {
    FieldActionCommandTCB_StayInit(actor, DRAW_STATUS_WALK_32F, 40);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayWalk16F41F(FieldActor *actor) {
    FieldActionCommandTCB_StayInit(actor, DRAW_STATUS_WALK_16F, 41);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayIdle8F(FieldActor *actor) {
    FieldActionCommandTCB_StayInit(actor, DRAW_STATUS_STOP, 8);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayWalkBobInit(FieldActor *actor) {
    FieldActor_InitMoveCommandWork(actor, 4);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_WALK_32F);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalkBobMove(FieldActor *actor) {
    VecFx32 offset = { 0, 0, 0 };
    s32 heights[10] = { 0, 0, 0, 0, 0, 0x4000, 0x4000, 0x3000, 0, 0 };
    s32 *work;
    s32 index;

    work = FieldActor_GetMoveCommandWork(actor);
    index = *work;
    if (index >= 10) {
        index = 9;
    }
    offset.y = heights[index];
    SetActorWPositionOffset(actor, &offset);
    (*work)++;
    if (*work >= 9) {
        FieldActor_NextActionCommandState(actor);
    }
    return FALSE;
}

static void FieldActionCommandTCB_StepInit(FieldActor *actor, const VecFx32 *delta, u32 faceDirection,
                                           u32 motionDirection, u32 value, u8 param) {
    ActionCommandShiftWork *work = FieldActor_InitMoveCommandWork(actor, 16);

    work->frames = value;
    work->delta = *delta;
    CheckSetActorFaceDirection(actor, faceDirection);
    SetActorMotionDirection(actor, motionDirection);
    FieldActor_SetDrawStatus(actor, param);
    FieldActor_SetMoveStart(actor);
    SetActorInitialGPositionX(actor, GetGPositionX(actor));
    SetActorInitialGPositionY(actor, FieldActor_GetGPositionY(actor));
    SetActorInitialGPositionZ(actor, GetGPositionZ(actor));
    if (delta->x < 0) {
        adjustXPosition(actor, -1);
    } else if (delta->x > 0) {
        adjustXPosition(actor, 1);
    }
    if (delta->y < 0) {
        adjustZPosition(actor, -1);
    } else if (delta->y > 0) {
        adjustZPosition(actor, 1);
    }
    if (delta->z < 0) {
        adjustYPosition(actor, -1);
    } else if (delta->z > 0) {
        adjustYPosition(actor, 1);
    }
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_StepMove(FieldActor *actor) {
    ActionCommandShiftWork *work = FieldActor_GetMoveCommandWork(actor);

    FieldActor_AddWPosition(actor, &work->delta);
    work->frames--;
    if (work->frames > 0) {
        return FALSE;
    }
    SetActorMovementFlag(actor, 0x440);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepUpFaceLeft8F(FieldActor *actor) {
    VecFx32 delta = { 0, FX32_CONST(2), 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_LEFT, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepDownFaceRight8F(FieldActor *actor) {
    VecFx32 delta = { 0, FX32_CONST(-2), 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_RIGHT, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepLeftFaceDown8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_DOWN, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepRightFaceUp8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(-2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_UP, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepUpFaceRight8F(FieldActor *actor) {
    VecFx32 delta = { 0, FX32_CONST(2), 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_RIGHT, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepDownFaceLeft8F(FieldActor *actor) {
    VecFx32 delta = { 0, FX32_CONST(-2), 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_LEFT, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepLeftFaceUp8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(-2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_UP, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

// The DIR_RIGHT step, which a copy-paste from FieldActionCommandTCB_StepLeftFaceDown8F left moving left
static BOOL FieldActionCommandTCB_StepRightFaceDown8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_DOWN, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepUpFaceDown8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_DOWN, DIR_UP, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepDownFaceUp8F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(-2) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_UP, DIR_DOWN, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepLeftFaceRight8F(FieldActor *actor) {
    VecFx32 delta = { FX32_CONST(-2), 0, 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_RIGHT, DIR_LEFT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepRightFaceLeft8F(FieldActor *actor) {
    VecFx32 delta = { FX32_CONST(2), 0, 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_LEFT, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepUpFaceDown4F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(4) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_DOWN, DIR_UP, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepDownFaceUp4F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(-4) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_UP, DIR_DOWN, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepLeftFaceRight4F(FieldActor *actor) {
    VecFx32 delta = { FX32_CONST(-4), 0, 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_RIGHT, DIR_LEFT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepRightFaceLeft4F(FieldActor *actor) {
    VecFx32 delta = { FX32_CONST(4), 0, 0 };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_LEFT, DIR_RIGHT, 4, DRAW_STATUS_WALK_4F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepUpFaceDown2F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(8) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_DOWN, DIR_UP, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepDownFaceUp2F(FieldActor *actor) {
    VecFx32 delta = { 0, 0, FX32_CONST(-8) };

    FieldActionCommandTCB_StepInit(actor, &delta, DIR_UP, DIR_DOWN, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepLeftFaceRight2F(FieldActor *actor) {
    VecFx32 step = { -0x8000, 0, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_RIGHT, DIR_LEFT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StepRightFaceLeft2F(FieldActor *actor) {
    VecFx32 step = { 0x8000, 0, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_LEFT, DIR_RIGHT, 2, DRAW_STATUS_WALK_2F);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepUpFaceLeft4F(FieldActor *actor) {
    VecFx32 step = { 0, 0x4000, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_LEFT, DIR_UP, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepDownFaceRight4F(FieldActor *actor) {
    VecFx32 step = { 0, -0x4000, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_RIGHT, DIR_DOWN, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepLeftFaceDown4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, 0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_DOWN, DIR_LEFT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepRightFaceUp4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, -0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_UP, DIR_RIGHT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepUpFaceRight4F(FieldActor *actor) {
    VecFx32 step = { 0, 0x4000, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_RIGHT, DIR_UP, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepDownFaceLeft4F(FieldActor *actor) {
    VecFx32 step = { 0, -0x4000, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_LEFT, DIR_DOWN, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepLeftFaceUp4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, -0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_UP, DIR_LEFT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

// The DIR_RIGHT dash step, which a copy-paste from FieldActionCommandTCB_DashStepLeftFaceDown4F left moving left
static BOOL FieldActionCommandTCB_DashStepRightFaceDown4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, 0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_DOWN, DIR_LEFT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepUpFaceDown4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, 0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_DOWN, DIR_UP, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepDownFaceUp4F(FieldActor *actor) {
    VecFx32 step = { 0, 0, -0x4000 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_UP, DIR_DOWN, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepLeftFaceRight4F(FieldActor *actor) {
    VecFx32 step = { -0x4000, 0, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_RIGHT, DIR_LEFT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashStepRightFaceLeft4F(FieldActor *actor) {
    VecFx32 step = { 0x4000, 0, 0 };
    FieldActionCommandTCB_StepInit(actor, &step, DIR_LEFT, DIR_RIGHT, 4, DRAW_STATUS_ANIM_10);
    return TRUE;
}

static void FieldActionCommandTCB_HopInit(FieldActor *actor, s32 step, u32 faceDirection, u32 motionDirection,
                                          u8 frames, u8 anim, u8 axis, u8 bobAxis, u8 bobNegate) {
    s32 sign = 1;
    SlideBobWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(SlideBobWork));
    work->frames = frames;
    work->step = step;
    work->axis = axis;
    work->bobAxis = bobAxis;
    work->bobNegate = bobNegate;
    work->angleStep = 0x1000 / work->frames;
    CheckSetActorFaceDirection(actor, faceDirection);
    SetActorMotionDirection(actor, motionDirection);
    FieldActor_SetDrawStatus(actor, anim);
    FieldActor_SetMoveStart(actor);
    SetActorInitialGPositionX(actor, GetGPositionX(actor));
    SetActorInitialGPositionY(actor, FieldActor_GetGPositionY(actor));
    SetActorInitialGPositionZ(actor, GetGPositionZ(actor));
    if (step != 0) {
        switch (axis) {
        case 0:
            if (step < 0) {
                sign = -1;
            }
            adjustXPosition(actor, sign);
            break;
        case 1:
            if (step < 0) {
                sign = -1;
            }
            adjustZPosition(actor, sign * 2);
            break;
        case 2:
            if (step < 0) {
                sign = -1;
            }
            adjustYPosition(actor, sign);
            break;
        }
    }
    FieldActor_NextActionCommandState(actor);
}

static BOOL FieldActionCommandTCB_HopMove(FieldActor *actor) {
    SlideBobWork *work = FieldActor_GetMoveCommandWork(actor);
    VecFx32 position;
    s32 bobValue;
    CopyActorWPosition(actor, &position);
    switch (work->axis) {
    case 0:
        position.x += work->step;
        break;
    case 1:
        position.y += work->step;
        break;
    case 2:
        position.z += work->step;
        break;
    }
    SetActorWPositionValue(actor, &position);
    work->distance += work->step < 0 ? -work->step : work->step;
    work->angle += work->angleStep;
    if (work->angle > 0xf00) {
        work->angle = 0xf00;
    }
    VecFx32 bob = { 0, 0, 0 };
    u16 index = work->angle / 256;
    bobValue = sJumpHeightTables[1][index];
    if (work->bobNegate == 1) {
        bobValue = -bobValue;
    }
    switch (work->bobAxis) {
    case 0:
        bob.x = bobValue;
        break;
    case 1:
        bob.y = bobValue;
        break;
    case 2:
        bob.z = bobValue;
        break;
    }
    SetActorWPositionOffset(actor, &bob);
    work->frames--;
    if (work->distance >= 0x10000 && work->frames != 0) {
        s32 step;
        s32 sign;
        work->distance -= 0x10000;
        sign = 1;
        step = work->step;
        SetActorInitialGPositionX(actor, GetGPositionX(actor));
        SetActorInitialGPositionY(actor, FieldActor_GetGPositionY(actor));
        SetActorInitialGPositionZ(actor, GetGPositionZ(actor));
        switch (work->axis) {
        case 0:
            if (step < 0) {
                sign -= 2;
            }
            adjustXPosition(actor, sign);
            break;
        case 1:
            if (step < 0) {
                sign -= 2;
            }
            adjustZPosition(actor, sign * 2);
            break;
        case 2:
            if (step < 0) {
                sign -= 2;
            }
            adjustYPosition(actor, sign);
            break;
        }
    }
    if (work->frames != 0) {
        return FALSE;
    }
    VecFx32 zero = { 0, 0, 0 };
    SetActorWPositionOffset(actor, &zero);
    SetActorMovementFlag(actor, 0x540);
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopUpFaceLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_LEFT, DIR_UP, 8, DRAW_STATUS_WALK_8F, 1, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopDownFaceRight8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_RIGHT, DIR_DOWN, 8, DRAW_STATUS_WALK_8F, 1, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopLeftFaceDown8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_DOWN, DIR_LEFT, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopRightFaceUp8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_UP, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopUpFaceRight8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_RIGHT, DIR_UP, 8, DRAW_STATUS_WALK_8F, 1, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopDownFaceLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_LEFT, DIR_DOWN, 8, DRAW_STATUS_WALK_8F, 1, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopLeftFaceUp8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_UP, DIR_LEFT, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

// The DIR_RIGHT hop, which a copy-paste from FieldActionCommandTCB_HopLeftFaceDown8F left moving left
static BOOL FieldActionCommandTCB_HopRightFaceDown8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_DOWN, DIR_LEFT, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopUpFaceDown8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_DOWN, DIR_UP, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopDownFaceUp8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_UP, DIR_DOWN, 8, DRAW_STATUS_WALK_8F, 2, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopLeftFaceRight8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, -0x2000, DIR_RIGHT, DIR_LEFT, 8, DRAW_STATUS_WALK_8F, 0, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_HopRightFaceLeft8F(FieldActor *actor) {
    FieldActionCommandTCB_HopInit(actor, 0x2000, DIR_LEFT, DIR_RIGHT, 8, DRAW_STATUS_WALK_8F, 0, 1, 0);
    return TRUE;
}

static BOOL FieldActionCommandTCB_StayWalk22FInit(FieldActor *actor) {
    FieldActor_InitMoveCommandWork(actor, 4);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_WALK_32F);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_StayWalk22FMove(FieldActor *actor) {
    s32 *count = FieldActor_GetMoveCommandWork(actor);
    (*count)++;
    if (*count >= 22) {
        FieldActor_NextActionCommandState(actor);
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_SetAnim10(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DashLeft2F(FieldActor *actor) {
    WalkFramesWork *work = FieldActor_InitMoveCommandWork(actor, sizeof(WalkFramesWork));
    work->anim = DRAW_STATUS_ANIM_12;
    work->frames = 2;
    work->dir = 2;
    work->distance = 0x8000;
    FieldActor_StepGPositionInDirection(actor, work->dir);
    FieldActor_SetDrawStatus(actor, work->anim);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_Dash2FMove(FieldActor *actor) {
    WalkFramesWork *work = FieldActor_GetMoveCommandWork(actor);
    FieldActor_MoveWPositionInDirection(actor, work->dir, work->distance);
    CheckRecalcActorY(actor);
    work->frames--;
    if (work->frames > 0) {
        return FALSE;
    }
    SetActorInitialGPositionToNowGPosition(actor);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FlyUpInit(FieldActor *actor) {
    ActionCommandLiftWork *work = FieldActor_InitMoveCommandWork(actor, 0x10);
    work->speed = 0x2000;
    work->time = 0;
    work->lastFrame = 0;
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_11);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FlyUpMove(FieldActor *actor) {
    ActionCommandLiftWork *work = FieldActor_GetMoveCommandWork(actor);
    u16 anim;
    u16 step;
    if (RailActorAnim_GetBillboardActorAnimTypeA(actor, &anim, &step) != TRUE) {
        return FALSE;
    }
    work->time++;
    step--;
    if (FieldActor_GetObjCode(actor) == OBJ_CODE_211) {
        if (anim == 2 && work->lastFrame != step) {
            work->lastFrame = step;
            switch (step) {
            case 7:
            case 12:
            case 17:
                GFL_SoundSEPlay(SEQ_SE_FLD_167);
                break;
            case 10:
            case 15:
            case 20:
                GFL_SoundSEPlay(SEQ_SE_FLD_168);
                break;
            }
        }
    } else if (work->time == 0x5f) {
        GFL_SoundSEPlay(SEQ_SE_FLD_169);
    }
    if (work->time < 0x5f) {
        return FALSE;
    }
    work->height += work->speed;
    VecFx32 offset = { 0, 0, 0 };
    offset.y = work->height;
    SetActorWPositionOffset(actor, &offset);
    if (work->height / 0x8000 < 16) {
        return FALSE;
    }
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_SetAnim10Duplicate(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndFaceDownInit(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_11);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_AnimWaitEndFaceDown(FieldActor *actor) {
    BillboardActorSystem *billboardActor = FieldBillboardActor_GetBillboardActorSystem(
        FieldActorSystem_GetFieldBillboardActor(GetActorMModelSystem(actor)));
    u32 billboardActorIdx;
    u16 cmd;
    billboardActorIdx = FieldActor_GetBillboardActorIdx(actor, 0);
    if (billboardActorIdx != BILLBOARD_ACTOR_NONE &&
        !BillboardActorSystem_GetActorLastCommand(billboardActor, (u16)billboardActorIdx, &cmd)) {
        return FALSE;
    }
    CheckSetActorFaceDirection(actor, DIR_DOWN);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_ResetDrawOffset(FieldActor *actor) {
    VecFx32 offset = { 0, 0, 0 };
    SetActorWPositionOffset(actor, &offset);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FlyReadyInit(FieldActor *actor) {
    VecFx32 offset = { 0, 0x8000, 0 };
    ShiftWork *work = FieldActor_InitMoveCommandWork(actor, 6);
    work->time = 0;
    work->lastFrame = 0;
    SetActorWPositionOffset(actor, &offset);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_FlyReadyMove(FieldActor *actor) {
    ShiftWork *work = FieldActor_GetMoveCommandWork(actor);
    u16 anim;
    u16 step;
    if (RailActorAnim_GetBillboardActorAnimTypeB(actor, &anim, &step) != TRUE) {
        return FALSE;
    }
    work->time++;
    step--;
    if (FieldActor_GetObjCode(actor) == OBJ_CODE_221 && anim == 0 && work->lastFrame != step) {
        work->lastFrame = step;
        switch (step) {
        case 0:
            GFL_SoundSEPlay(SEQ_SE_FLD_167);
            break;
        case 3:
            GFL_SoundSEPlay(SEQ_SE_FLD_168);
            break;
        }
    }
    if (work->time < 0x5f) {
        return FALSE;
    }
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_SetAnim10Duplicate2(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return TRUE;
}

static BOOL FieldActionCommandTCB_DrawReadyWaitInit10(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_10);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_DrawReadyWaitInit11(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_11);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_DrawReadyWaitInit12(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_12);
    RailActorAnim_ResetBillboardActorAnim(actor);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_DrawReadyWaitInit13(FieldActor *actor) {
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_ANIM_13);
    RailActorAnim_ResetBillboardActorAnim(actor);
    FieldActor_NextActionCommandState(actor);
    return FALSE;
}

static BOOL FieldActionCommandTCB_DrawReadyWaitStop(FieldActor *actor) {
    if (RailActorAnim_CheckBillboardActorReady(actor) == TRUE) {
        FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
        FieldActor_NextActionCommandState(actor);
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActionCommandTCB_DrawReadyWait(FieldActor *actor) {
    if (RailActorAnim_CheckBillboardActorReady(actor) == TRUE) {
        FieldActor_NextActionCommandState(actor);
        return TRUE;
    }
    return FALSE;
}

// The command tables, after the functions. MWCC lays a file's data out sorted by size, and equal sizes come out in an
// order set by where every object is declared, so these are in the order the game's layout needs: that of their start
// functions (then update functions, for a shared start), except commands 88-91 (their index in
// ACTOR_ACTION_COMMAND_TABLES), which follow command 83's table, 117-120, which follow 152's, and 153-158, which follow
// 144's. The tables the functions read come last, declared at the top.
const ActorActionCommandFunction ACTION_COMMAND_DIRECTION_TABLE[] = { FieldActionCommandTCB_FaceUp,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_FACE_DOWN_TABLE[] = { FieldActionCommandTCB_FaceDown,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_FACE_LEFT_TABLE[] = { FieldActionCommandTCB_FaceLeft,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_FACE_RIGHT_TABLE[] = { FieldActionCommandTCB_FaceRight,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK32_TABLE[] = { FieldActionCommandTCB_WalkUp32F,
                                                                   FieldActionCommandTCB_WalkMove,
                                                                   FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN32_F_TABLE[] = { FieldActionCommandTCB_WalkDown32F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT32_F_TABLE[] = { FieldActionCommandTCB_WalkLeft32F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT32_F_TABLE[] = { FieldActionCommandTCB_WalkRight32F,
                                                                           FieldActionCommandTCB_WalkMove,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK16_TABLE[] = { FieldActionCommandTCB_WalkUp16F,
                                                                   FieldActionCommandTCB_WalkMove,
                                                                   FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN16_F_TABLE[] = { FieldActionCommandTCB_WalkDown16F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT16_F_TABLE[] = { FieldActionCommandTCB_WalkLeft16F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT16_F_TABLE[] = { FieldActionCommandTCB_WalkRight16F,
                                                                           FieldActionCommandTCB_WalkMove,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK8_TABLE[] = { FieldActionCommandTCB_WalkUp8F,
                                                                  FieldActionCommandTCB_WalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN8_F_TABLE[] = { FieldActionCommandTCB_WalkDown8F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT8_F_TABLE[] = { FieldActionCommandTCB_WalkLeft8F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT8_F_TABLE[] = { FieldActionCommandTCB_WalkRight8F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK4_TABLE[] = { FieldActionCommandTCB_WalkUp4F,
                                                                  FieldActionCommandTCB_WalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN4_F_TABLE[] = { FieldActionCommandTCB_WalkDown4F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT4_F_TABLE[] = { FieldActionCommandTCB_WalkLeft4F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT4_F_TABLE[] = { FieldActionCommandTCB_WalkRight4F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK2_TABLE[] = { FieldActionCommandTCB_WalkUp2F,
                                                                  FieldActionCommandTCB_WalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN2_F_TABLE[] = { FieldActionCommandTCB_WalkDown2F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT2_F_TABLE[] = { FieldActionCommandTCB_WalkLeft2F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT2_F_TABLE[] = { FieldActionCommandTCB_WalkRight2F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP1_F_TABLE[] = { FieldActionCommandTCB_WalkUp1F,
                                                                       FieldActionCommandTCB_WalkMove,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN1_F_TABLE[] = { FieldActionCommandTCB_WalkDown1F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT1_F_TABLE[] = { FieldActionCommandTCB_WalkLeft1F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT1_F_TABLE[] = { FieldActionCommandTCB_WalkRight1F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_TURN32_TABLE[] = { FieldActionCommandTCB_StayWalkUp32F,
                                                                   FieldActionCommandTCB_StayWalkMove,
                                                                   FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_DOWN32_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkDown32F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_LEFT32_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkLeft32F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_RIGHT32_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkRight32F, FieldActionCommandTCB_StayWalkMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_TURN16_TABLE[] = { FieldActionCommandTCB_StayWalkUp16F,
                                                                   FieldActionCommandTCB_StayWalkMove,
                                                                   FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_DOWN16_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkDown16F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_LEFT16_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkLeft16F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_RIGHT16_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkRight16F, FieldActionCommandTCB_StayWalkMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_TURN8_TABLE[] = { FieldActionCommandTCB_StayWalkUp8F,
                                                                  FieldActionCommandTCB_StayWalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkDown8F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkLeft8F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkRight8F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_TURN4_TABLE[] = { FieldActionCommandTCB_StayWalkUp4F,
                                                                  FieldActionCommandTCB_StayWalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_DOWN4_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkDown4F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_LEFT4_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkLeft4F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_RIGHT4_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkRight4F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_TURN2_TABLE[] = { FieldActionCommandTCB_StayWalkUp2F,
                                                                  FieldActionCommandTCB_StayWalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_DOWN2_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkDown2F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_LEFT2_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkLeft2F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_RIGHT2_F_TABLE[] = {
    FieldActionCommandTCB_StayWalkRight2F, FieldActionCommandTCB_StayWalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP16F[] = { FieldActionCommandTCB_StayJumpUp16F,
                                                              FieldActionCommandTCB_JumpMove,
                                                              FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_DOWN16_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpDown16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_LEFT16_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpLeft16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_RIGHT16_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpRight16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP8F[] = { FieldActionCommandTCB_StayJumpUp8F,
                                                             FieldActionCommandTCB_JumpMove,
                                                             FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpDown8F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpLeft8F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_JUMP_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_StayJumpRight8F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_UP1_G8_F_TABLE[] = { FieldActionCommandTCB_JumpUp1G8F,
                                                                          FieldActionCommandTCB_JumpMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_JUMP_DOWN1_G8_F_TABLE[] = { FieldActionCommandTCB_JumpDown1G8F,
                                                                            FieldActionCommandTCB_JumpMove,
                                                                            FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_JUMP_LEFT1_G8_F_TABLE[] = { FieldActionCommandTCB_JumpLeft1G8F,
                                                                            FieldActionCommandTCB_JumpMove,
                                                                            FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_JUMP_RIGHT1_G8_F_TABLE[] = {
    FieldActionCommandTCB_JumpRight1G8F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_UP2_G16_F_TABLE[] = { FieldActionCommandTCB_JumpUp2G16F,
                                                                           FieldActionCommandTCB_JumpMove,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_JUMP_DOWN2_G16_F_TABLE[] = {
    FieldActionCommandTCB_JumpDown2G16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_LEFT2_G16_F_TABLE[] = {
    FieldActionCommandTCB_JumpLeft2G16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_RIGHT2_G16_F_TABLE[] = {
    FieldActionCommandTCB_JumpRight2G16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP3G16F_TABLE[] = { FieldActionCommandTCB_JumpLeft1G16F,
                                                                      FieldActionCommandTCB_JumpMove,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_JUMP_RIGHT1_G16_F_TABLE[] = {
    FieldActionCommandTCB_JumpRight1G16F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_LEFT3_G12_F_TABLE[] = {
    FieldActionCommandTCB_JumpLeft3G12F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_RIGHT3_G12_F_TABLE[] = {
    FieldActionCommandTCB_JumpRight3G12F, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WAIT1_F_TABLE[] = { FieldActionCommandTCB_Wait1F,
                                                                    FieldActionCommandTCB_WaitMove,
                                                                    FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT2_F_TABLE[] = { FieldActionCommandTCB_Wait2F,
                                                                    FieldActionCommandTCB_WaitMove,
                                                                    FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT4_F_TABLE[] = { FieldActionCommandTCB_Wait4F,
                                                                    FieldActionCommandTCB_WaitMove,
                                                                    FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT8_F_TABLE[] = { FieldActionCommandTCB_Wait8F,
                                                                    FieldActionCommandTCB_WaitMove,
                                                                    FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT15_F_TABLE[] = { FieldActionCommandTCB_Wait15F,
                                                                     FieldActionCommandTCB_WaitMove,
                                                                     FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT16_F_TABLE[] = { FieldActionCommandTCB_Wait16F,
                                                                     FieldActionCommandTCB_WaitMove,
                                                                     FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WAIT32_F_TABLE[] = { FieldActionCommandTCB_Wait32F,
                                                                     FieldActionCommandTCB_WaitMove,
                                                                     FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_RISE_INIT_TABLE[] = { FieldActionCommandTCB_RiseInit,
                                                                      FieldActionCommandTCB_RiseMove,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_FALL_INIT_TABLE[] = { FieldActionCommandTCB_FallInit,
                                                                      FieldActionCommandTCB_FallMove,
                                                                      FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_SET_HIDDEN_FLAG_TABLE[] = { FieldActionCommandTCB_SetHiddenFlag,
                                                                            FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_CLEAR_HIDDEN_FLAG_TABLE[] = {
    FieldActionCommandTCB_ClearHiddenFlag, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_SET_FACE_DIRECTION_LOCK_FLAG_TABLE[] = {
    FieldActionCommandTCB_SetFaceDirectionLockFlag, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_CLEAR_FACE_DIRECTION_LOCK_FLAG_TABLE[] = {
    FieldActionCommandTCB_ClearFaceDirectionLockFlag, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_SET_ANIM_PAUSE_FLAG_TABLE[] = {
    FieldActionCommandTCB_SetAnimPauseFlag, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_CLEAR_ANIM_PAUSE_FLAG_TABLE[] = {
    FieldActionCommandTCB_ClearAnimPauseFlag, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_EXCL_TABLE[] = { FieldActionCommandTCB_MarkWaitExcl,
                                                                           FieldActionCommandTCB_MarkWait,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_EXCL_NO_SE_TABLE[] = {
    FieldActionCommandTCB_MarkWaitExclNoSe, FieldActionCommandTCB_MarkWait, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_NOTE_NO_SE_TABLE[] = {
    FieldActionCommandTCB_MarkWaitNoteNoSe, FieldActionCommandTCB_MarkWait, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_EXCL_DUPLICATE_TABLE[] = {
    FieldActionCommandTCB_MarkWaitExclDuplicate, FieldActionCommandTCB_MarkWait,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_QUESTION_TABLE[] = {
    FieldActionCommandTCB_MarkWaitQuestion, FieldActionCommandTCB_MarkWait, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_NOTE_TABLE[] = { FieldActionCommandTCB_MarkWaitNote,
                                                                           FieldActionCommandTCB_MarkWait,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_ELLIPSIS_TABLE[] = {
    FieldActionCommandTCB_MarkWaitEllipsis, FieldActionCommandTCB_MarkWait, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP6_F_TABLE[] = { FieldActionCommandTCB_WalkUp6F,
                                                                       FieldActionCommandTCB_Walk6FMove,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN6_F_TABLE[] = { FieldActionCommandTCB_WalkDown6F,
                                                                         FieldActionCommandTCB_Walk6FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT6_F_TABLE[] = { FieldActionCommandTCB_WalkLeft6F,
                                                                         FieldActionCommandTCB_Walk6FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT6_F_TABLE[] = { FieldActionCommandTCB_WalkRight6F,
                                                                          FieldActionCommandTCB_Walk6FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_UP6_F_TABLE[] = { FieldActionCommandTCB_DashUp6F,
                                                                       FieldActionCommandTCB_Walk6FMove,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_DOWN6_F_TABLE[] = { FieldActionCommandTCB_DashDown6F,
                                                                         FieldActionCommandTCB_Walk6FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_LEFT6_F_TABLE[] = { FieldActionCommandTCB_DashLeft6F,
                                                                         FieldActionCommandTCB_Walk6FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_RIGHT6_F_TABLE[] = { FieldActionCommandTCB_DashRight6F,
                                                                          FieldActionCommandTCB_Walk6FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP3_F_TABLE[] = { FieldActionCommandTCB_WalkUp3F,
                                                                       FieldActionCommandTCB_Walk3FMove,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN3_F_TABLE[] = { FieldActionCommandTCB_WalkDown3F,
                                                                         FieldActionCommandTCB_Walk3FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT3_F_TABLE[] = { FieldActionCommandTCB_WalkLeft3F,
                                                                         FieldActionCommandTCB_Walk3FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT3_F_TABLE[] = { FieldActionCommandTCB_WalkRight3F,
                                                                          FieldActionCommandTCB_Walk3FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_RUN4F_TABLE[] = { FieldActionCommandTCB_DashUp4F,
                                                                  FieldActionCommandTCB_WalkMove,
                                                                  FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_DOWN4_F_TABLE[] = { FieldActionCommandTCB_DashDown4F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_LEFT4_F_TABLE[] = { FieldActionCommandTCB_DashLeft4F,
                                                                         FieldActionCommandTCB_WalkMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_RIGHT4_F_TABLE[] = { FieldActionCommandTCB_DashRight4F,
                                                                          FieldActionCommandTCB_WalkMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP7_F_TABLE[] = { FieldActionCommandTCB_WalkUp7F,
                                                                       FieldActionCommandTCB_Walk7FMove,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN7_F_TABLE[] = { FieldActionCommandTCB_WalkDown7F,
                                                                         FieldActionCommandTCB_Walk7FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT7_F_TABLE[] = { FieldActionCommandTCB_WalkLeft7F,
                                                                         FieldActionCommandTCB_Walk7FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT7_F_TABLE[] = { FieldActionCommandTCB_WalkRight7F,
                                                                          FieldActionCommandTCB_Walk7FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP12_F_TABLE[] = { FieldActionCommandTCB_WalkUp12F,
                                                                        FieldActionCommandTCB_Walk12FMove,
                                                                        FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN12_F_TABLE[] = { FieldActionCommandTCB_WalkDown12F,
                                                                          FieldActionCommandTCB_Walk12FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT12_F_TABLE[] = { FieldActionCommandTCB_WalkLeft12F,
                                                                          FieldActionCommandTCB_Walk12FMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT12_F_TABLE[] = { FieldActionCommandTCB_WalkRight12F,
                                                                           FieldActionCommandTCB_Walk12FMove,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT10_ANIM_WAIT_END_STOP_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit10, FieldActionCommandTCB_AnimWaitEndStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT10_ANIM_WAIT_END_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit10, FieldActionCommandTCB_AnimWaitEnd,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT11_ANIM_WAIT_END_STOP_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit11, FieldActionCommandTCB_AnimWaitEndStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT11_ANIM_WAIT_END_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit11, FieldActionCommandTCB_AnimWaitEnd,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_STOP_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit12, FieldActionCommandTCB_AnimWaitEndStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT12_ANIM_WAIT_END_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit12, FieldActionCommandTCB_AnimWaitEnd,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT10_SE_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit10Se, FieldActionCommandTCB_AnimWaitEndStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_INIT11_SE_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndInit11Se, FieldActionCommandTCB_AnimWaitEndStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HIDE_OFF_INIT_TABLE[] = { FieldActionCommandTCB_HideOffInit,
                                                                          FieldActionCommandTCB_HideOffMove,
                                                                          FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK32_F40_F_TABLE[] = {
    FieldActionCommandTCB_StayWalk32F40F, FieldActionCommandTCB_StayMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK16_F41_F_TABLE[] = {
    FieldActionCommandTCB_StayWalk16F41F, FieldActionCommandTCB_StayMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_IDLE8_F_TABLE[] = { FieldActionCommandTCB_StayIdle8F,
                                                                         FieldActionCommandTCB_StayMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_STEP_UP_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_StepUpFaceLeft8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_DOWN_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_StepDownFaceRight8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_LEFT_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_StepLeftFaceDown8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_RIGHT_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_StepRightFaceUp8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_UP_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_StepUpFaceRight8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_DOWN_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_StepDownFaceLeft8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_LEFT_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_StepLeftFaceUp8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_RIGHT_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_StepRightFaceDown8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_UP_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_StepUpFaceDown8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_DOWN_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_StepDownFaceUp8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_LEFT_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_StepLeftFaceRight8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_RIGHT_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_StepRightFaceLeft8F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_UP_FACE_DOWN4_F_TABLE[] = {
    FieldActionCommandTCB_StepUpFaceDown4F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_DOWN_FACE_UP4_F_TABLE[] = {
    FieldActionCommandTCB_StepDownFaceUp4F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_LEFT_FACE_RIGHT4_F_TABLE[] = {
    FieldActionCommandTCB_StepLeftFaceRight4F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_RIGHT_FACE_LEFT4_F_TABLE[] = {
    FieldActionCommandTCB_StepRightFaceLeft4F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_UP_FACE_DOWN2_F_TABLE[] = {
    FieldActionCommandTCB_StepUpFaceDown2F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_DOWN_FACE_UP2_F_TABLE[] = {
    FieldActionCommandTCB_StepDownFaceUp2F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_LEFT_FACE_RIGHT2_F_TABLE[] = {
    FieldActionCommandTCB_StepLeftFaceRight2F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STEP_RIGHT_FACE_LEFT2_F_TABLE[] = {
    FieldActionCommandTCB_StepRightFaceLeft2F, FieldActionCommandTCB_StepMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_UP3_G24_F_NO_SE_TABLE[] = {
    FieldActionCommandTCB_JumpUp3G24FNoSe, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_DOWN3_G24_F_NO_SE_TABLE[] = {
    FieldActionCommandTCB_JumpDown3G24FNoSe, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_LEFT3_G24_F_NO_SE_TABLE[] = {
    FieldActionCommandTCB_JumpLeft3G24FNoSe, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_JUMP_RIGHT3_G24_F_NO_SE_TABLE[] = {
    FieldActionCommandTCB_JumpRight3G24FNoSe, FieldActionCommandTCB_JumpMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_UP_FACE_LEFT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepUpFaceLeft4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_DOWN_FACE_RIGHT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepDownFaceRight4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_LEFT_FACE_DOWN4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepLeftFaceDown4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_RIGHT_FACE_UP4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepRightFaceUp4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_UP_FACE_RIGHT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepUpFaceRight4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_DOWN_FACE_LEFT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepDownFaceLeft4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_LEFT_FACE_UP4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepLeftFaceUp4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_RIGHT_FACE_DOWN4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepRightFaceDown4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_UP_FACE_DOWN4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepUpFaceDown4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_DOWN_FACE_UP4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepDownFaceUp4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_LEFT_FACE_RIGHT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepLeftFaceRight4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DASH_STEP_RIGHT_FACE_LEFT4_F_TABLE[] = {
    FieldActionCommandTCB_DashStepRightFaceLeft4F, FieldActionCommandTCB_StepMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_UP_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_HopUpFaceLeft8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_DOWN_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_HopDownFaceRight8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_LEFT_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_HopLeftFaceDown8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_RIGHT_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_HopRightFaceUp8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_UP_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_HopUpFaceRight8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_DOWN_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_HopDownFaceLeft8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_LEFT_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_HopLeftFaceUp8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_RIGHT_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_HopRightFaceDown8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_UP_FACE_DOWN8_F_TABLE[] = {
    FieldActionCommandTCB_HopUpFaceDown8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_DOWN_FACE_UP8_F_TABLE[] = {
    FieldActionCommandTCB_HopDownFaceUp8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_LEFT_FACE_RIGHT8_F_TABLE[] = {
    FieldActionCommandTCB_HopLeftFaceRight8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_HOP_RIGHT_FACE_LEFT8_F_TABLE[] = {
    FieldActionCommandTCB_HopRightFaceLeft8F, FieldActionCommandTCB_HopMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_MARK_WAIT_EXCL_DUPLICATE2_TABLE[] = {
    FieldActionCommandTCB_MarkWaitExclDuplicate2, FieldActionCommandTCB_MarkWait,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK_BOB_INIT_TABLE[] = {
    FieldActionCommandTCB_StayWalkBobInit, FieldActionCommandTCB_StayWalkBobMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WALK_UP16_F_FAST_ANIM_TABLE[] = {
    FieldActionCommandTCB_WalkUp16FFastAnim, FieldActionCommandTCB_WalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WALK_DOWN16_F_FAST_ANIM_TABLE[] = {
    FieldActionCommandTCB_WalkDown16FFastAnim, FieldActionCommandTCB_WalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WALK_LEFT16_F_FAST_ANIM_TABLE[] = {
    FieldActionCommandTCB_WalkLeft16FFastAnim, FieldActionCommandTCB_WalkMove, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_WALK_RIGHT16_F_FAST_ANIM_TABLE[] = {
    FieldActionCommandTCB_WalkRight16FFastAnim, FieldActionCommandTCB_WalkMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_STAY_WALK22_F_INIT_TABLE[] = {
    FieldActionCommandTCB_StayWalk22FInit, FieldActionCommandTCB_StayWalk22FMove,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_SET_ANIM10_TABLE[] = { FieldActionCommandTCB_SetAnim10,
                                                                       FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_DASH_LEFT2_F_TABLE[] = { FieldActionCommandTCB_DashLeft2F,
                                                                         FieldActionCommandTCB_Dash2FMove,
                                                                         FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_FLY_UP_INIT_TABLE[] = { FieldActionCommandTCB_FlyUpInit,
                                                                        FieldActionCommandTCB_FlyUpMove,
                                                                        FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_SET_ANIM10_DUPLICATE_TABLE[] = {
    FieldActionCommandTCB_SetAnim10Duplicate, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_ANIM_WAIT_END_FACE_DOWN_INIT_TABLE[] = {
    FieldActionCommandTCB_AnimWaitEndFaceDownInit, FieldActionCommandTCB_AnimWaitEndFaceDown,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_RESET_DRAW_OFFSET_TABLE[] = {
    FieldActionCommandTCB_ResetDrawOffset, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_FLY_READY_INIT_TABLE[] = { FieldActionCommandTCB_FlyReadyInit,
                                                                           FieldActionCommandTCB_FlyReadyMove,
                                                                           FieldActionCommandTCB_SetActionCommandEnd };

const ActorActionCommandFunction ACTION_COMMAND_SET_ANIM10_DUPLICATE2_TABLE[] = {
    FieldActionCommandTCB_SetAnim10Duplicate2, FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DRAW_READY_WAIT_INIT10_TABLE[] = {
    FieldActionCommandTCB_DrawReadyWaitInit10, FieldActionCommandTCB_DrawReadyWaitStop,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DRAW_READY_WAIT_INIT11_TABLE[] = {
    FieldActionCommandTCB_DrawReadyWaitInit11, FieldActionCommandTCB_DrawReadyWait,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DRAW_READY_WAIT_INIT12_TABLE[] = {
    FieldActionCommandTCB_DrawReadyWaitInit12, FieldActionCommandTCB_DrawReadyWait,
    FieldActionCommandTCB_SetActionCommandEnd
};

const ActorActionCommandFunction ACTION_COMMAND_DRAW_READY_WAIT_INIT13_TABLE[] = {
    FieldActionCommandTCB_DrawReadyWaitInit13, FieldActionCommandTCB_DrawReadyWait,
    FieldActionCommandTCB_SetActionCommandEnd
};

static const s32 sWalk3FSteps[] = { 0x5000, 0x6000, 0x5000 };

static const fx32 sJumpHeights1[] = { 0,
                                      FX32_CONST(2),
                                      FX32_CONST(3),
                                      FX32_CONST(4),
                                      FX32_CONST(5),
                                      FX32_CONST(6),
                                      FX32_CONST(6),
                                      FX32_CONST(6),
                                      FX32_CONST(5),
                                      FX32_CONST(5),
                                      FX32_CONST(4),
                                      FX32_CONST(3),
                                      FX32_CONST(2),
                                      0,
                                      0,
                                      0 };

static const s32 sWalk6FSteps[] = { 0x2000, 0x3000, 0x3000, 0x2000, 0x3000, 0x3000 };

static const s32 sWalk12FSteps[] = { 0x1000, 0x1000, 0x2000, 0x1000, 0x1000, 0x2000,
                                     0x1000, 0x1000, 0x2000, 0x1000, 0x1000, 0x2000 };

static const s32 sWalk7FSteps[] = { 0x2500, 0x2480, 0x2480, 0x2480, 0x2480, 0x2480, 0x2480 };

static const fx32 sJumpHeights2[] = { FX32_CONST(2),
                                      FX32_CONST(4),
                                      FX32_CONST(6),
                                      FX32_CONST(8),
                                      FX32_CONST(9),
                                      FX32_CONST(10),
                                      FX32_CONST(10),
                                      FX32_CONST(10),
                                      FX32_CONST(9),
                                      FX32_CONST(8),
                                      FX32_CONST(6),
                                      FX32_CONST(5),
                                      FX32_CONST(3),
                                      FX32_CONST(2),
                                      0,
                                      0 };

static const fx32 sJumpHeights0[] = { FX32_CONST(4),
                                      FX32_CONST(6),
                                      FX32_CONST(8),
                                      FX32_CONST(10),
                                      FX32_CONST(11),
                                      FX32_CONST(12),
                                      FX32_CONST(12),
                                      FX32_CONST(12),
                                      FX32_CONST(11),
                                      FX32_CONST(10),
                                      FX32_CONST(9),
                                      FX32_CONST(8),
                                      FX32_CONST(6),
                                      FX32_CONST(4),
                                      0,
                                      0 };

static const fx32 *sJumpHeightTables[] = { sJumpHeights0, sJumpHeights1, sJumpHeights2 };
