// The move codes that follow another actor or the player, hide an actor under a field effect, turn it with the player
// and walk it along a wall: the functions that field_actor_movedata.c's tables list for each, and the steps they run.
// The ROM gives this file no name, so field_actor_movecode_pair.c is a guess after the first of them
// (FindPairedTrainerActor is swan's). Its .text starts at 0x02192a4c and its .rodata, sorted by size on its own, at
// 0x021cbeec (Black 2). The code was first written by mariano54 on their parallel-decomp branch

#include "types.h"
#include "constants/directions.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/actor/actor_internal.h"
#include "field/actor/actor_move_code_pair.h"
#include "field/effect/effect.h"
#include "field/event/event_trainer_eye.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "nitro/fx.h"

// A position in fx32 and the grid square that holds it
#define FX32_TO_GRID(pos) ((s16)(((pos) >> 4) / FX32_ONE))
#define GRID_TO_FX32(n) ((n) * FX32_CONST(16))

// The block of the codes that follow another actor or the player
typedef struct {
    u8 state;
    u8 active;
    s16 x;
    s16 z;
    s16 unk6;
    FieldActor *target;
} ActorFollowWork;

typedef struct {
    u8 state;
    u8 kind;
    u8 hasEffect;
    FieldEffectTask *task;
} ActorEffectWork;

typedef struct {
    u8 state;
    s8 dir;
    u8 flag;
} ActorTurnWork;

typedef struct {
    u8 state;
    s32 mode;
    s32 hand;
} ActorWallWalkWork;

// ActorTurnWork's state: turn to the actor's own facing, then to the player's whenever the player turns
enum {
    FACE_DIRECTION_STEP_TURN_SELF,
    FACE_DIRECTION_STEP_WAIT_TURN,
    FACE_DIRECTION_STEP_RESOLVE_PLAYER_DIRECTION,
    FACE_DIRECTION_STEP_TURN_PLAYER_DIRECTION,
    FACE_DIRECTION_STEP_WAIT_PLAYER_TURN,
};

// ActorWallWalkWork's mode: keep a hand on the wall, or turn back and change hands at the edge of the walk area
enum {
    WALL_WALK_LEFT_HAND,
    WALL_WALK_RIGHT_HAND,
    WALL_WALK_REVERSING,
};

// The hand that ActorWallWalkWork keeps on the wall, the second index of the wall tables
enum {
    WALL_HAND_LEFT,
    WALL_HAND_RIGHT,
};

static BOOL FieldActorMove_LookPlayerWaitPlayerStep(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_LookPlayerWaitStep(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_UpdatePlayerTracking(FieldActor *actor, ActorFollowWork *work);
static void FieldActorMove_StartPlayerTracking(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_HasPlayerMoved(FieldActor *actor, ActorFollowWork *work);
static void FieldActorMove_SavePlayerGridPosition(FieldActor *actor, ActorFollowWork *work);
static u32 FieldActorMove_GetPlayerCopyActionCommand(FieldActor *actor);
static BOOL FieldActorMove_StepToPlayerInitGrid(FieldActor *actor);
static BOOL FieldActorMove_LookFellowTurn(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_LookFellowWaitTurn(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_UpdateFellowTracking(FieldActor *actor, ActorFollowWork *work);
static void FieldActorMove_StartFellowTracking(FieldActor *actor, ActorFollowWork *work, FieldActor *other);
static BOOL FieldActorMove_CanTurnToFellow(FieldActor *actor, ActorFollowWork *work);
static BOOL FieldActorMove_TurnToFellow(FieldActor *actor, ActorFollowWork *work);
static void FieldActorMove_InitHide(FieldActor *actor, u32 kind);
static FieldEffectTask *FieldEffectHide_Create(FieldActor *actor, u32 kind);
static BOOL FieldActorMove_HideCreateEffect(FieldActor *actor, ActorEffectWork *work);
static BOOL FieldActorMove_HideKeepEffect(FieldActor *actor, ActorEffectWork *work);
static void FieldActorMove_InitFaceDirection(FieldActor *actor, u32 unused, u32 flag);
static BOOL FieldActorMove_FaceDirectionTurnSelf(FieldActor *actor, ActorTurnWork *work);
static BOOL FieldActorMove_FaceDirectionWaitTurn(FieldActor *actor, ActorTurnWork *work);
static BOOL FieldActorMove_FaceDirectionResolvePlayerDirection(FieldActor *actor, ActorTurnWork *work);
static BOOL FieldActorMove_FaceDirectionTurnPlayerDirection(FieldActor *actor, ActorTurnWork *work);
static BOOL FieldActorMove_FaceDirectionWaitPlayerTurn(FieldActor *actor, ActorTurnWork *work);
static void FieldActorMove_InitWallWalk(FieldActor *actor, s32 mode, s32 hand);
static BOOL FieldActorMove_WallWalkStart(FieldActor *actor, ActorWallWalkWork *work);
static BOOL FieldActorMove_WallWalkStep(FieldActor *actor, ActorWallWalkWork *work);
static BOOL FieldActorMove_WallWalkWaitStep(FieldActor *actor, ActorWallWalkWork *work);
static BOOL FieldActorMove_IsWallBesidePosition(FieldActor *actor, const VecFx32 *pos, u32 dir, u32 hand);
static BOOL FieldActorMove_IsWallBehindPosition(FieldActor *actor, const VecFx32 *pos, u32 dir, u32 hand);
static BOOL FieldActorMove_IsWallBeside(FieldActor *actor, u32 dir, u32 hand);
static BOOL FieldActorMove_IsWallBehind(FieldActor *actor, u32 dir, u32 hand);
static u32 FieldActorMove_GetWallWalkDirection(FieldActor *actor, u32 dir, u32 hand);
static u32 FieldActorMove_HitCheckWallWalkDirection(FieldActor *actor, u32 *dir, u32 hand);
static BOOL FieldActorMove_WallWalkStepOnce(FieldActor *actor, ActorWallWalkWork *work, u32 walkActionCommand);

// The tables are declared in this order because MWCC lays out objects of the same size by where each was declared:
// it is one that gives the ROM's .rodata (found with tools/decomp/rodata_order.py's model)
static BOOL (*const sLookPlayerSteps[])(FieldActor *actor,
                                        ActorFollowWork *work) = { FieldActorMove_LookPlayerWaitPlayerStep,
                                                                   FieldActorMove_LookPlayerWaitStep };

static BOOL (*const sHideSteps[])(FieldActor *actor, ActorEffectWork *work) = { FieldActorMove_HideCreateEffect,
                                                                                FieldActorMove_HideKeepEffect };

static BOOL (*const sFaceDirectionSteps[])(FieldActor *actor, ActorTurnWork *work) = {
    FieldActorMove_FaceDirectionTurnSelf, FieldActorMove_FaceDirectionWaitTurn,
    FieldActorMove_FaceDirectionResolvePlayerDirection, FieldActorMove_FaceDirectionTurnPlayerDirection,
    FieldActorMove_FaceDirectionWaitPlayerTurn
};

static BOOL (*const sLookFellowSteps[])(FieldActor *actor,
                                        ActorFollowWork *work) = { FieldActorMove_LookFellowTurn,
                                                                   FieldActorMove_LookFellowWaitTurn };

static BOOL (*const sWallWalkSteps[])(FieldActor *actor, ActorWallWalkWork *work) = { FieldActorMove_WallWalkStart,
                                                                                      FieldActorMove_WallWalkStep,
                                                                                      FieldActorMove_WallWalkWaitStep };

// By direction and hand, the offsets of the squares the wall walk checks for its wall: beside the actor on the hand's
// side (sWallBesideOffsets) and behind it on that side (sWallBehindOffsets)
static const s32 sWallBehindOffsetsZ[][2] = { { 0x1, 0x1 }, { -0x1, -0x1 }, { 0x1, -0x1 }, { -0x1, 0x1 } };

// The hand a reversing wall walk changes to
static const u32 sOtherHands[] = { WALL_HAND_RIGHT, WALL_HAND_LEFT };

static const s32 sWallBesideOffsetsX[][2] = { { -0x1, 0x1 }, { 0x1, -0x1 }, { 0, 0 }, { 0, 0 } };

static const s32 sWallBesideOffsetsZ[][2] = { { 0, 0 }, { 0, 0 }, { 0x1, -0x1 }, { -0x1, 0x1 } };

static const s32 sWallBehindOffsetsX[][2] = { { -0x1, 0x1 }, { 0x1, -0x1 }, { 0x1, 0x1 }, { -0x1, -0x1 } };

// By direction and hand: the turns away from the wall's hand where a wall blocks the way, and toward it where the
// wall beside ends
static const s32 sWallTurnFromDirs[][2] = {
    { DIR_RIGHT, DIR_LEFT }, { DIR_LEFT, DIR_RIGHT }, { DIR_UP, DIR_DOWN }, { DIR_DOWN, DIR_UP }
};

static const s32 sWallTurnToDirs[][2] = {
    { DIR_LEFT, DIR_RIGHT }, { DIR_RIGHT, DIR_LEFT }, { DIR_DOWN, DIR_UP }, { DIR_UP, DIR_DOWN }
};

void FieldActorMove_InitLookPlayer(FieldActor *actor) {
    ActorFollowWork *work = ClearActorPositionBlock(actor, 8);

    FieldActorMove_UpdatePlayerTracking(actor, work);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_ClearMoving(actor);
    SetActorFlag8000(actor, 0);
}

void FieldActorMove_MoveLookPlayer(FieldActor *actor) {
    ActorFollowWork *work = GetNPCRailPositionPtrAddr(actor);

    if (FieldActorMove_UpdatePlayerTracking(actor, work)) {
        while (sLookPlayerSteps[work->state](actor, work) == TRUE) {
        }
    }
}

void FieldActorMove_DeleteLookPlayer(FieldActor *actor) {
}

static BOOL FieldActorMove_LookPlayerWaitPlayerStep(FieldActor *actor, ActorFollowWork *work) {
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    if (IsActorHidden(actor)) {
        return FALSE;
    }
    if (FieldActorMove_HasPlayerMoved(actor, work) == TRUE) {
        FieldActorMove_SavePlayerGridPosition(actor, work);
        if (FieldActorMove_StepToPlayerInitGrid(actor) == TRUE) {
            FieldActor_SetMoving(actor);
            work->state++;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldActorMove_LookPlayerWaitStep(FieldActor *actor, ActorFollowWork *work) {
    if (FieldActionCommandTCB_Update(actor) == TRUE) {
        FieldActor_ClearMoving(actor);
        work->state = 0;
    }
    return FALSE;
}

static BOOL FieldActorMove_UpdatePlayerTracking(FieldActor *actor, ActorFollowWork *work) {
    if (FindPlayerFieldActor(GetActorMModelSystem(actor)) == NULL) {
        work->active = 0;
        return FALSE;
    }
    if (work->active == 0) {
        FieldActorMove_StartPlayerTracking(actor, work);
    }
    return TRUE;
}

static void FieldActorMove_StartPlayerTracking(FieldActor *actor, ActorFollowWork *work) {
    FieldActor *player = FindPlayerFieldActor(GetActorMModelSystem(actor));

    work->active = 1;
    work->x = GetGPositionX(player);
    work->z = GetGPositionZ(player);
    work->unk6 = 0xff;
}

static BOOL FieldActorMove_HasPlayerMoved(FieldActor *actor, ActorFollowWork *work) {
    FieldActor *player = FindPlayerFieldActor(GetActorMModelSystem(actor));

    if (player != NULL) {
        s32 x = GetGPositionX(player);
        s32 z = GetGPositionZ(player);

        if (x != work->x || z != work->z) {
            return TRUE;
        }
    }
    return FALSE;
}

static void FieldActorMove_SavePlayerGridPosition(FieldActor *actor, ActorFollowWork *work) {
    FieldActor *player = FindPlayerFieldActor(GetActorMModelSystem(actor));

    work->x = GetGPositionX(player);
    work->z = GetGPositionZ(player);
}

static u32 FieldActorMove_GetPlayerCopyActionCommand(FieldActor *actor) {
    u16 actionCommand = FieldActor_GetActionCommand(FindPlayerFieldActor(GetActorMModelSystem(actor)));

    switch (actionCommand) {
    case ACTION_COMMAND_DASH + DIR_UP:
        return ACTION_COMMAND_WALK_4F + DIR_UP;
    case ACTION_COMMAND_DASH + DIR_DOWN:
        return ACTION_COMMAND_WALK_4F + DIR_DOWN;
    case ACTION_COMMAND_DASH + DIR_LEFT:
        return ACTION_COMMAND_WALK_4F + DIR_LEFT;
    case ACTION_COMMAND_DASH + DIR_RIGHT:
        return ACTION_COMMAND_WALK_4F + DIR_RIGHT;
    case ACTION_COMMAND_DASH_UPHILL + DIR_UP:
        return ACTION_COMMAND_WALK_UPHILL_4F + DIR_UP;
    case ACTION_COMMAND_DASH_UPHILL + DIR_DOWN:
        return ACTION_COMMAND_WALK_UPHILL_4F + DIR_DOWN;
    case ACTION_COMMAND_DASH_UPHILL + DIR_LEFT:
        return ACTION_COMMAND_WALK_UPHILL_4F + DIR_LEFT;
    case ACTION_COMMAND_DASH_UPHILL + DIR_RIGHT:
        return ACTION_COMMAND_WALK_UPHILL_4F + DIR_RIGHT;
    }
    return actionCommand;
}

static BOOL FieldActorMove_StepToPlayerInitGrid(FieldActor *actor) {
    FieldActor *player = FindPlayerFieldActor(GetActorMModelSystem(actor));
    s32 x = GetGPositionX(actor);
    s32 z = GetGPositionZ(actor);
    s32 playerInitX = FieldActor_GetInitGPositionX(player);
    s32 playerInitZ = FieldActor_GetInitGPositionZ(player);
    u32 actionCommand;

    if (x != playerInitX || z != playerInitZ) {
        actionCommand = FieldActorMove_GetPlayerCopyActionCommand(actor);
        if (actionCommand == ACTION_COMMAND_NONE) {
            return FALSE;
        }
        StartDirectionActionCommand(actor, GetDirectionFromPositionToPosition(x, z, playerInitX, playerInitZ),
                                    actionCommand);
        return TRUE;
    }
    return FALSE;
}

void FieldActorMove_InitLookFellow(FieldActor *actor) {
    ActorFollowWork *work = ClearActorPositionBlock(actor, 12);

    FieldActorMove_UpdateFellowTracking(actor, work);
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_ClearMoving(actor);
    work->active = 0;
}

void FieldActorMove_MoveLookFellow(FieldActor *actor) {
    ActorFollowWork *work = GetNPCRailPositionPtrAddr(actor);

    if (FieldActorMove_UpdateFellowTracking(actor, work)) {
        while (sLookFellowSteps[work->state](actor, work) == TRUE) {
        }
    }
}

void FieldActorMove_DeleteLookFellow(FieldActor *actor) {
}

void FieldActorMove_ClearFellowTracking(FieldActor *actor) {
    ActorFollowWork *work = GetNPCRailPositionPtrAddr(actor);

    work->active = 0;
}

static BOOL FieldActorMove_LookFellowTurn(FieldActor *actor, ActorFollowWork *work) {
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    if (FieldActorMove_CanTurnToFellow(actor, work) == TRUE) {
        if (FieldActorMove_TurnToFellow(actor, work) == TRUE) {
            FieldActor_SetMoving(actor);
            work->state++;
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldActorMove_LookFellowWaitTurn(FieldActor *actor, ActorFollowWork *work) {
    if (!FieldActionCommandTCB_Update(actor)) {
        return FALSE;
    }
    FieldActor_ClearMoving(actor);
    work->state = 0;
    return FALSE;
}

FieldActor *FindPairedTrainerActor(FieldActor *actor) {
    FieldActor *other;
    u32 index = 0;
    u16 evType = GetActorEvType(actor);
    u16 zoneId = GetActorZoneID(actor);
    MMSystem *mmSystem = GetActorMModelSystem(actor);
    u16 trainerId = GetNPCTrainerID(actor);

    switch (evType) {
    case ACTOR_EVENT_TYPE_TRAINER:
    case ACTOR_EVENT_TYPE_TRAINER_ALL_DIRS:
    case ACTOR_EVENT_TYPE_3:
    case ACTOR_EVENT_TYPE_TRAINER_LOOK_AROUND:
    case ACTOR_EVENT_TYPE_TRAINER_SPIN_COUNTERCLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_SPIN_CLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_WALK_SPIN_COUNTERCLOCKWISE:
    case ACTOR_EVENT_TYPE_TRAINER_WALK_SPIN_CLOCKWISE:
    case ACTOR_EVENT_TYPE_SPIN_COUNTERCLOCKWISE:
        while (NextActor(mmSystem, &other, &index) == TRUE) {
            if (actor != other && zoneId == GetActorZoneID(other) && trainerId == GetNPCTrainerID(other)) {
                return other;
            }
        }
        break;
    }
    return NULL;
}

static BOOL FieldActorMove_UpdateFellowTracking(FieldActor *actor, ActorFollowWork *work) {
    u16 zoneId;
    u16 trainerId;
    u32 index;
    FieldActor *other;
    MMSystem *mmSystem;

    mmSystem = GetActorMModelSystem(actor);
    index = 0;
    zoneId = GetActorZoneID(actor);
    trainerId = GetNPCTrainerID(actor);
    while (NextActor(mmSystem, &other, &index) == TRUE) {
        if (actor != other && zoneId == GetActorZoneID(other) && trainerId == GetNPCTrainerID(other)) {
            if (work->active == 0) {
                FieldActorMove_StartFellowTracking(actor, work, other);
            }
            return TRUE;
        }
    }
    work->active = 0;
    return FALSE;
}

static void FieldActorMove_StartFellowTracking(FieldActor *actor, ActorFollowWork *work, FieldActor *other) {
    work->active = 1;
    work->x = GetGPositionX(other);
    work->z = GetGPositionZ(other);
    work->unk6 = 0xff;
    work->target = other;
}

static BOOL FieldActorMove_CanTurnToFellow(FieldActor *actor, ActorFollowWork *work) {
    FieldActor *target = work->target;
    s32 x = GetGPositionX(actor);
    s32 z = GetGPositionZ(actor);
    s32 targetInitX = FieldActor_GetInitGPositionX(target);
    s32 targetInitZ = FieldActor_GetInitGPositionZ(target);

    if (x != targetInitX || z != targetInitZ) {
        if (IsActorFlag16(target) == TRUE || !CheckActorMovementFlag(target, 0x1808)) {
            return TRUE;
        }
    }
    return FALSE;
}

static BOOL FieldActorMove_TurnToFellow(FieldActor *actor, ActorFollowWork *work) {
    s32 x = GetGPositionX(actor);
    s32 z = GetGPositionZ(actor);
    s32 targetX = GetGPositionX(work->target);
    s32 targetZ = GetGPositionZ(work->target);
    s32 targetInitX = FieldActor_GetInitGPositionX(work->target);
    s32 targetInitZ = FieldActor_GetInitGPositionZ(work->target);
    s32 dir;

    if (x == targetX && z == targetZ) {
        return FALSE;
    }
    dir = GetDirectionFromPositionToPosition(x, z, targetInitX, targetInitZ);
    x += GetDirectionVectorCompX(dir);
    z += GetDirectionVectorCompZ(dir);
    if (x != targetX || z != targetZ) {
        StartDirectionActionCommand(actor, dir, ACTION_COMMAND_WALK_8F);
        return TRUE;
    }
    return FALSE;
}

static void FieldActorMove_InitHide(FieldActor *actor, u32 kind) {
    ActorEffectWork *work = ClearActorPositionBlock(actor, 8);

    work->kind = kind;
    FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
    FieldActor_ClearMoving(actor);
    SetActorMovementFlag(actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
    VecFx32 offset = { 0, -32 * FX32_ONE, 0 };

    SetActorWPositionOffset(actor, &offset);
}

void FieldActorMove_InitHideKind0Code33(FieldActor *actor) {
    FieldActorMove_InitHide(actor, 0);
}

void FieldActorMove_InitHideKind1Code34(FieldActor *actor) {
    FieldActorMove_InitHide(actor, 1);
}

void FieldActorMove_InitHideKind1Code35(FieldActor *actor) {
    FieldActorMove_InitHide(actor, 1);
}

void FieldActorMove_InitHideKind0Code36(FieldActor *actor) {
    FieldActorMove_InitHide(actor, 0);
}

void FieldActorMove_InitHideKind2Code55(FieldActor *actor) {
    FieldActorMove_InitHide(actor, 2);
}

void FieldActorMove_MoveHide(FieldActor *actor) {
    ActorEffectWork *work = GetNPCRailPositionPtrAddr(actor);

    while (sHideSteps[work->state](actor, work) == TRUE) {
    }
}

void FieldActorMove_DeleteHide(FieldActor *actor) {
    FieldEffectTask *task = FieldActorMove_GetHideEffect(actor);

    if (task != NULL) {
        FieldEffects_DeleteObject(task);
    }
}

void FieldActorMove_RecoverHide(FieldActor *actor) {
    ActorEffectWork *work = GetNPCRailPositionPtrAddr(actor);

    work->state = 0;
    FieldActorMove_SetHideEffect(actor, NULL);
    if (work->hasEffect == 0) {
        VecFx32 offset = { 0, -32 * FX32_ONE, 0 };

        SetActorWPositionOffset(actor, &offset);
        SetActorMovementFlag(actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
    }
}

static FieldEffectTask *FieldEffectHide_Create(FieldActor *actor, u32 kind) {
    return HideTask_Start(Field_GetFieldEffects(GetMMSystemField(GetActorMModelSystem(actor))), actor, kind);
}

static BOOL FieldActorMove_HideCreateEffect(FieldActor *actor, ActorEffectWork *work) {
    if (work->hasEffect == 0) {
        FieldActorMove_SetHideEffect(actor, FieldEffectHide_Create(actor, work->kind));
    }
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    work->state++;
    return FALSE;
}

static BOOL FieldActorMove_HideKeepEffect(FieldActor *actor, ActorEffectWork *work) {
    if (work->hasEffect == 0) {
        if (FieldActorMove_GetHideEffect(actor) == NULL) {
            if (FieldActor_IsDrawReady(actor) == TRUE) {
                FieldActorMove_SetHideEffect(actor, FieldEffectHide_Create(actor, work->kind));
            }
        }
        SetActorMovementFlag(actor, ACTOR_MOVEMENT_FLAG_HIDE_SHADOW);
    }
    return FALSE;
}

void FieldActorMove_SetHideEffect(FieldActor *actor, FieldEffectTask *task) {
    ActorEffectWork *work = GetNPCRailPositionPtrAddr(actor);

    work->task = task;
}

FieldEffectTask *FieldActorMove_GetHideEffect(FieldActor *actor) {
    ActorEffectWork *work = GetNPCRailPositionPtrAddr(actor);

    return work->task;
}

void FieldActorMove_SetHideNoEffect(FieldActor *actor) {
    ActorEffectWork *work = GetNPCRailPositionPtrAddr(actor);

    work->hasEffect = 1;
}

static void FieldActorMove_InitFaceDirection(FieldActor *actor, u32 unused, u32 flag) {
    ActorTurnWork *work = ClearActorPositionBlock(actor, 4);

    work->dir = DIR_NONE;
    work->flag = flag;
    CheckSetActorFaceDirection(actor, DIR_UP);
}

void FieldActorMove_InitFaceDirectionSet0(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 0, 0);
}

void FieldActorMove_InitFaceDirectionSet1(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 1, 0);
}

void FieldActorMove_InitFaceDirectionSet2(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 2, 0);
}

void FieldActorMove_InitFaceDirectionSet3(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 3, 0);
}

void FieldActorMove_InitFaceDirectionFlagSet0(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 0, 1);
}

void FieldActorMove_InitFaceDirectionFlagSet1(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 1, 1);
}

void FieldActorMove_InitFaceDirectionFlagSet2(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 2, 1);
}

void FieldActorMove_InitFaceDirectionFlagSet3(FieldActor *actor) {
    FieldActorMove_InitFaceDirection(actor, 3, 1);
}

void FieldActorMove_MoveFaceDirection(FieldActor *actor) {
    ActorTurnWork *work = GetNPCRailPositionPtrAddr(actor);

    while (sFaceDirectionSteps[work->state](actor, work) == TRUE) {
    }
}

static BOOL FieldActorMove_FaceDirectionTurnSelf(FieldActor *actor, ActorTurnWork *work) {
    u32 dir = GetActorFaceDirection(actor);

    StartDirectionActionCommand(actor, dir, ACTION_COMMAND_FACE);
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    work->state = FACE_DIRECTION_STEP_WAIT_TURN;
    return TRUE;
}

static BOOL FieldActorMove_FaceDirectionWaitTurn(FieldActor *actor, ActorTurnWork *work) {
    if (FieldActionCommandTCB_Update(actor) == TRUE) {
        work->state = FACE_DIRECTION_STEP_RESOLVE_PLAYER_DIRECTION;
        return TRUE;
    }
    return FALSE;
}

static BOOL FieldActorMove_FaceDirectionResolvePlayerDirection(FieldActor *actor, ActorTurnWork *work) {
    if (work->dir == DIR_NONE) {
        FieldActor *player = FindPlayerFieldActor(GetActorMModelSystem(actor));

        if (player != NULL) {
            work->dir = GetActorMotionDirection(player);
        }
    }
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    work->state = FACE_DIRECTION_STEP_TURN_PLAYER_DIRECTION;
    return TRUE;
}

static BOOL FieldActorMove_FaceDirectionTurnPlayerDirection(FieldActor *actor, ActorTurnWork *work) {
    u32 actionCommand = GetActionCommandForDirection(
        GetActorMotionDirection(FindPlayerFieldActor(GetActorMModelSystem(actor))), ACTION_COMMAND_FACE);

    FieldActor_SetLocalActionCommand(actor, actionCommand);
    work->state = FACE_DIRECTION_STEP_WAIT_PLAYER_TURN;
    return TRUE;
}

static BOOL FieldActorMove_FaceDirectionWaitPlayerTurn(FieldActor *actor, ActorTurnWork *work) {
    if (!FieldActionCommandTCB_Update(actor)) {
        return FALSE;
    }
    FieldActor_ClearMoving(actor);
    FieldActor_ClearMoveEnd(actor);
    work->state = FACE_DIRECTION_STEP_RESOLVE_PLAYER_DIRECTION;
    return FALSE;
}

static void FieldActorMove_InitWallWalk(FieldActor *actor, s32 mode, s32 hand) {
    ActorWallWalkWork *work = ClearActorPositionBlock(actor, 12);

    work->mode = mode;
    work->hand = hand;
}

void FieldActorMove_InitWallWalkLeftHand(FieldActor *actor) {
    FieldActorMove_InitWallWalk(actor, WALL_WALK_LEFT_HAND, WALL_HAND_LEFT);
}

void FieldActorMove_InitWallWalkRightHand(FieldActor *actor) {
    FieldActorMove_InitWallWalk(actor, WALL_WALK_RIGHT_HAND, WALL_HAND_RIGHT);
}

void FieldActorMove_InitWallWalkLeftHandReversing(FieldActor *actor) {
    FieldActorMove_InitWallWalk(actor, WALL_WALK_REVERSING, WALL_HAND_LEFT);
}

void FieldActorMove_InitWallWalkRightHandReversing(FieldActor *actor) {
    FieldActorMove_InitWallWalk(actor, WALL_WALK_REVERSING, WALL_HAND_RIGHT);
}

void FieldActorMove_MoveWallWalk(FieldActor *actor) {
    ActorWallWalkWork *work = GetNPCRailPositionPtrAddr(actor);

    while (sWallWalkSteps[work->state](actor, work) == TRUE) {
    }
}

static BOOL FieldActorMove_WallWalkStart(FieldActor *actor, ActorWallWalkWork *work) {
    FieldActor_ClearMoving(actor);
    work->state++;
    return TRUE;
}

static BOOL FieldActorMove_WallWalkStep(FieldActor *actor, ActorWallWalkWork *work) {
    FieldActorMove_WallWalkStepOnce(actor, work, ACTION_COMMAND_WALK_8F);
    work->state++;
    return TRUE;
}

static BOOL FieldActorMove_WallWalkWaitStep(FieldActor *actor, ActorWallWalkWork *work) {
    if (FieldActionCommandTCB_Update(actor) == TRUE) {
        FieldActor_ClearMoving(actor);
        work->state = 0;
    }
    return FALSE;
}

static BOOL FieldActorMove_IsWallBesidePosition(FieldActor *actor, const VecFx32 *pos, u32 dir, u32 hand) {
    u32 tileType;
    BOOL blocked = FALSE;
    VecFx32 target = *pos;
    s16 x = FX32_TO_GRID(pos->x);
    s16 z = FX32_TO_GRID(pos->z);

    x += sWallBesideOffsetsX[dir][hand];
    z += sWallBesideOffsetsZ[dir][hand];
    target.x = GRID_TO_FX32(x);
    target.z = GRID_TO_FX32(z);
    if (GetTileTypeAtPositionByActor(actor, &target, &tileType) == TRUE) {
        if (MapTile_BlocksCollision(tileType)) {
            blocked = TRUE;
        }
    }
    return blocked;
}

static BOOL FieldActorMove_IsWallBehindPosition(FieldActor *actor, const VecFx32 *pos, u32 dir, u32 hand) {
    u32 tileType;
    BOOL blocked = FALSE;
    VecFx32 target = *pos;
    s16 x = FX32_TO_GRID(pos->x);
    s16 z = FX32_TO_GRID(pos->z);

    x += sWallBehindOffsetsX[dir][hand];
    z += sWallBehindOffsetsZ[dir][hand];
    target.x = GRID_TO_FX32(x);
    target.z = GRID_TO_FX32(z);
    if (GetTileTypeAtPositionByActor(actor, &target, &tileType) == TRUE) {
        if (MapTile_BlocksCollision(tileType)) {
            blocked = TRUE;
        }
    }
    return blocked;
}

static BOOL FieldActorMove_IsWallBeside(FieldActor *actor, u32 dir, u32 hand) {
    VecFx32 pos;

    CopyActorWPosition(actor, &pos);
    return FieldActorMove_IsWallBesidePosition(actor, &pos, dir, hand);
}

static BOOL FieldActorMove_IsWallBehind(FieldActor *actor, u32 dir, u32 hand) {
    VecFx32 pos;

    CopyActorWPosition(actor, &pos);
    return FieldActorMove_IsWallBehindPosition(actor, &pos, dir, hand);
}

static u32 FieldActorMove_GetWallWalkDirection(FieldActor *actor, u32 dir, u32 hand) {
    if (!FieldActorMove_IsWallBeside(actor, dir, hand)) {
        if (!FieldActorMove_IsWallBehind(actor, dir, hand)) {
            return DIR_NONE;
        }
        dir = sWallTurnToDirs[dir][hand];
    }
    return dir;
}

static u32 FieldActorMove_HitCheckWallWalkDirection(FieldActor *actor, u32 *dir, u32 hand) {
    *dir = FieldActorMove_GetWallWalkDirection(actor, *dir, hand);
    if (*dir != DIR_NONE) {
        return ActorRouteCollCheckOneTileInDirection(actor, *dir);
    }
    return 0;
}

static BOOL FieldActorMove_WallWalkStepOnce(FieldActor *actor, ActorWallWalkWork *work, u32 walkActionCommand) {
    u32 actionCommand;
    u32 hand = work->hand;
    u32 dir = GetActorMotionDirection(actor);
    u32 result = FieldActorMove_HitCheckWallWalkDirection(actor, &dir, hand);

    if (dir == DIR_NONE) {
        dir = GetActorMotionDirection(actor);
        actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F);
        FieldActor_SetLocalActionCommand(actor, actionCommand);
        return FALSE;
    }
    if (result == 0) {
        actionCommand = GetActionCommandForDirection(dir, walkActionCommand);
        FieldActor_SetMoving(actor);
        FieldActor_SetLocalActionCommand(actor, actionCommand);
        return TRUE;
    }
    if ((result & 1) && work->mode == WALL_WALK_REVERSING) {
        dir = GetInverseDirection(GetActorMotionDirection(actor));
        hand = sOtherHands[hand];
        work->hand = hand;
        result = FieldActorMove_HitCheckWallWalkDirection(actor, &dir, hand);
        if (dir == DIR_NONE) {
            dir = GetActorMotionDirection(actor);
            actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F);
            FieldActor_SetLocalActionCommand(actor, actionCommand);
            return FALSE;
        }
        if (result == 0) {
            actionCommand = GetActionCommandForDirection(dir, walkActionCommand);
            FieldActor_SetMoving(actor);
            FieldActor_SetLocalActionCommand(actor, actionCommand);
            return TRUE;
        }
    }
    if (result & 2) {
        dir = sWallTurnFromDirs[dir][hand];
        result = FieldActorMove_HitCheckWallWalkDirection(actor, &dir, hand);
        if (dir == DIR_NONE) {
            dir = GetActorMotionDirection(actor);
            actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F);
            FieldActor_SetLocalActionCommand(actor, actionCommand);
            return FALSE;
        }
        if (result == 0) {
            actionCommand = GetActionCommandForDirection(dir, walkActionCommand);
            FieldActor_SetMoving(actor);
            FieldActor_SetLocalActionCommand(actor, actionCommand);
            return TRUE;
        }
    }
    dir = GetActorMotionDirection(actor);
    actionCommand = GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F);
    FieldActor_SetLocalActionCommand(actor, actionCommand);
    return FALSE;
}
