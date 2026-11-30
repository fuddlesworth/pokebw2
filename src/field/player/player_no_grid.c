// The ROM names this file field_player_nogrid.c.
// The field player's movement on a rail: each frame the held direction and the rail ahead decide a command, by
// whether the player walks, cycles or surfs, and the command sets the actor's next animation command. Function names
// from swan (https://github.com/ds-pokemon-hacking/swan, GPL-3.0)
#include "types.h"
#include "constants/obj_codes.h"
#include "constants/sound.h"
#include "field/actor/actor.h"
#include "field/actor/actor_action_command.h"
#include "field/event/event_data.h"
#include "field/map/map.h"
#include "field/map/map_attribute.h"
#include "field/player/player.h"
#include "field/player/player_core.h"
#include "field/player/player_no_grid.h"
#include "field/player/player_state.h"
#include "field/rail/rail_field_rail.h"
#include "gfl/heap/heap.h"
#include "gfl/input/input_key.h"
#include "nitro/mi.h"
#include "system/game/game_data.h"
#include "system/game/game_system.h"
#include "system/sound/sound_system.h"
#include "system/zone/zone_data.h"

// What the player is doing, which the next command depends on
enum {
    NO_GRID_STATE_IDLE,
    NO_GRID_STATE_MOVE,
    NO_GRID_STATE_TURN,
    NO_GRID_STATE_BRAKE,
};

// What the player does next
enum {
    NO_GRID_COMMAND_NONE,
    NO_GRID_COMMAND_IDLE,
    NO_GRID_COMMAND_MOVE,
    NO_GRID_COMMAND_TURN,
    NO_GRID_COMMAND_BRAKE,
    NO_GRID_COMMAND_JUMP,
};

#define NO_GRID_FLAG_SLIDING 0x1
#define NO_GRID_FLAG_SLIDE_END_SPOT 0x2
#define NO_GRID_FLAG_4 0x4
#define NO_GRID_FLAG_SLIDE_A 0x8
#define NO_GRID_FLAG_SLIDE_B 0x10
#define NO_GRID_FLAG_SLIDE_C 0x20
#define NO_GRID_FLAG_SLIDE_PENDING 0x40

// The forced moves of the tiles under the player, which FieldPlayerRail_GetForcedMoveKind returns: by the tile checks
// that find them, ice, the four ways that force a move, the tile that stops it, and the slope down
enum {
    FORCED_MOVE_NONE,
    FORCED_MOVE_ICE,
    FORCED_MOVE_UP,
    FORCED_MOVE_DOWN,
    FORCED_MOVE_LEFT,
    FORCED_MOVE_RIGHT,
    FORCED_MOVE_STOP,
    FORCED_MOVE_SLIP_DOWN,
    FORCED_MOVE_COUNT,
};

typedef struct {
    u8 active;
    u8 kind;
    s16 step;
} StepSound;

typedef struct {
    u8 active : 1;
    u8 held : 1;
    u8 pending : 1;
    u8 mode : 5;
    s16 time;
    u32 dir;
} SlideState;

struct FieldPlayerNoGrid {
    u32 state;
    u32 flags;
    StepSound sound;
    SlideState slide;
    FieldPlayerCore *core;
    Field *field;
    FieldActor *actor;
    RailUnit *railUnit;
};

typedef u16 (*SlideFunction)(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);

static BOOL FieldPlayerRail_CheckAllowUpdate(FieldPlayerNoGrid *noGrid, u16 dir);
static u32 FieldPlayerRail_CheckAction(FieldPlayerNoGrid *noGrid, u32 dir, u32 pressedKeys, u32 heldKeys, BOOL force);
static void FieldPlayerRail_StartAction(FieldPlayerNoGrid *noGrid, u32 command, u32 dir, u32 pressedKeys, u32 heldKeys,
                                        BOOL force);
static void FieldPlayerRail_UpdateFlagsAfterCheck(FieldPlayerNoGrid *noGrid, u32 heldKeys, u32 command);
static u32 FieldPlayerRail_GetHitBits(FieldPlayerNoGrid *noGrid, FieldActor *actor, u16 dir, u32 *tileType);
static void FieldPlayerRail_UpdateSpin(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_StartActionWalk(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckActionWalk(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force);
static u32 FieldPlayerRail_CheckWalkFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckWalkStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckWalkFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckWalkFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartWalkLedgeJump(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                               u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartActionSlow(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckActionSlow(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force);
static u32 FieldPlayerRail_CheckSlowFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckSlowStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckSlowFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckSlowFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartSlowLedgeJump(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                               u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_StartActionRail(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force);
static void FieldPlayerRail_StartRailNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartRailStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force);
static void FieldPlayerRail_StartRailStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartRailTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force);
static void FieldPlayerRail_StartRailBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckActionRail(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force);
static u32 FieldPlayerRail_CheckRailFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckRailStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckRailFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force);
static u32 FieldPlayerRail_CheckRailFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force);
static void FieldPlayerRail_SetFlags(FieldPlayerNoGrid *noGrid, u32 flag);
static void FieldPlayerRail_ClearFlags(FieldPlayerNoGrid *noGrid, u32 flag);
static BOOL FieldPlayerRail_HasFlags(FieldPlayerNoGrid *noGrid, u32 flag);
static void FieldPlayerRail_SetForcedMove(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearForcedMove(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_SetForcedMoveEnded(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearForcedMoveEnded(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearPending(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_SetSpinA(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearSpinA(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_SetSpinB(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearSpinB(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_SetFaceRight(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearFaceRight(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_SetInputHold(FieldPlayerNoGrid *noGrid);
static void FieldPlayerRail_ClearInputHold(FieldPlayerNoGrid *noGrid);
static u32 FieldPlayerRail_GetForcedMoveKind(FieldPlayerNoGrid *noGrid);
static u16 FieldPlayerRail_RunForcedMove(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static void FieldPlayerRail_EndForcedMove(FieldPlayerNoGrid *noGrid);
static u16 FieldPlayerRail_ForcedSlide(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedSlideSpinA(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedSlideSpinB(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedSlideWarnDirection2(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedSlideWarnDirection3(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedSlideFaceRight(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static u16 FieldPlayerRail_ForcedInputHold(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove);
static void FieldPlayerRail_StartSpin(StepSound *sound, u32 kind);
static void FieldPlayerRail_StopSpin(StepSound *sound);
static void FieldPlayerRail_AdvanceSpin(StepSound *sound, FieldActor *actor);
static void FieldPlayerRail_InitInputHold(SlideState *slide);
static void FieldPlayerRail_EnableInputHold(SlideState *slide);
static void FieldPlayerRail_ResetInputHold(SlideState *slide);
static void FieldPlayerRail_UpdateInputHold(SlideState *slide, u16 dir, FieldActor *actor);
static void FieldPlayerRail_EndInputHoldFrame(SlideState *slide);
static u32 FieldPlayerRail_GetInputHoldDirection(SlideState *slide, u16 dir);
static u32 FieldPlayerRail_IsInputHoldKept(SlideState *slide);
static BOOL FieldPlayerRail_HasConnectionAhead(FieldPlayerNoGrid *noGrid, u16 dir);

// The directions the player faces in turn while it spins, by the way it spins
static const u8 SPIN_FACE_DIRS[2][4] = {
    { DIR_UP, DIR_LEFT, DIR_DOWN, DIR_RIGHT },
    { DIR_UP, DIR_RIGHT, DIR_DOWN, DIR_LEFT },
};

// What the player does on each kind of slide, by FieldPlayerRail_GetForcedMoveKind's result
static const SlideFunction SLIDE_FUNCS[FORCED_MOVE_COUNT] = {
    NULL,
    FieldPlayerRail_ForcedSlide,
    FieldPlayerRail_ForcedSlideSpinA,
    FieldPlayerRail_ForcedSlideSpinB,
    FieldPlayerRail_ForcedSlideWarnDirection2,
    FieldPlayerRail_ForcedSlideWarnDirection3,
    FieldPlayerRail_ForcedSlideFaceRight,
    FieldPlayerRail_ForcedInputHold,
};

// The player's actor on a rail, whose object code is filled in
static ZoneNPC sPlayerTemplate = {
    0xff, OBJ_CODE_HERO, MOVE_CODE_RAIL_STAY, ACTOR_EVENT_TYPE_NONE, 0, 0, 0, 0, 0, 0, 0xffff, 0xffff, TRUE
};

FieldPlayerNoGrid *FieldPlayerRail_Create(FieldPlayerCore *core, HeapID heapId) {
    FieldPlayerNoGrid *noGrid = GFL_HeapAllocate(heapId, sizeof(FieldPlayerNoGrid), TRUE, "field_player_nogrid.c", 416);

    noGrid->core = core;
    noGrid->field = FieldPlayerCore_GetField(core);
    noGrid->actor = FieldPlayerCore_GetActor(noGrid->core);
    if (GetActorMoveCode(noGrid->actor) != MOVE_CODE_RAIL_STAY) {
        sPlayerTemplate.modelId = FieldActor_GetObjCode(noGrid->actor);
        FieldActor_Transplant(noGrid->actor, &sPlayerTemplate);
    }
    noGrid->railUnit = FieldActor_GetRailUnit(noGrid->actor);
    {
        RailPosition pos = { 0 };

        SetActorInitedPositionRail(noGrid->actor, &pos);
    }
    FieldPlayerRail_InitInputHold(&noGrid->slide);

    switch (FieldPlayerCore_GetExState(noGrid->core)) {
    case FIELD_PLAYER_EXSTATE_SURF:
        FieldPlayerCore_SetSpecialSequence(noGrid->core, 4);
        FieldPlayerCore_FinishFormChange(noGrid->core);
        break;
    case FIELD_PLAYER_EXSTATE_DIVE:
        FieldPlayerCore_SetSpecialSequence(noGrid->core, 0x100);
        FieldPlayerCore_FinishFormChange(noGrid->core);
        break;
    }
    return noGrid;
}

void FieldPlayerRail_Delete(FieldPlayerNoGrid *noGrid) {
    GFL_HeapFree(noGrid);
}

void FieldPlayerRail_AttachActor(FieldPlayerNoGrid *noGrid, const RailPosition *pos) {
    if (GetActorMoveCode(noGrid->actor) != MOVE_CODE_RAIL_STAY) {
        sPlayerTemplate.modelId = FieldActor_GetObjCode(noGrid->actor);
        FieldActor_Transplant(noGrid->actor, &sPlayerTemplate);
    }
    noGrid->railUnit = FieldActor_GetRailUnit(noGrid->actor);
    SetActorInitedPositionRail(noGrid->actor, pos);
}

void FieldPlayerRail_ClearRailWork(FieldPlayerNoGrid *noGrid) {
    noGrid->railUnit = NULL;
}

void FieldPlayerRail_UpdateMovement(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys) {
    u16 dir = FieldPlayerCore_GetMoveDirectionByKey(noGrid->core, heldKeys);

    if (FieldPlayerRail_CheckAllowUpdate(noGrid, dir)) {
        u32 command;

        FieldPlayerCore_StepFormChange(noGrid->core);
        FieldPlayerRail_UpdateInputHold(&noGrid->slide, dir, noGrid->actor);
        dir = FieldPlayerRail_RunForcedMove(noGrid, dir, 0);
        command = FieldPlayerRail_CheckAction(noGrid, dir, pressedKeys, heldKeys, FALSE);
        FieldPlayerRail_UpdateFlagsAfterCheck(noGrid, heldKeys, command);
        FieldPlayerRail_StartAction(noGrid, command, dir, pressedKeys, heldKeys, FALSE);
        FieldPlayerRail_UpdateSpin(noGrid);
        FieldPlayerRail_EndInputHoldFrame(&noGrid->slide);
    }
}

BOOL FieldPlayerRail_IsBlocked(FieldPlayerNoGrid *noGrid) {
    if (noGrid->state == NO_GRID_STATE_BRAKE) {
        return TRUE;
    }
    return FALSE;
}

BOOL FieldPlayerRail_IsForcedMove(FieldPlayerNoGrid *noGrid) {
    return FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDING) != 0;
}

void FieldPlayerRail_SetRailPosition(FieldPlayerNoGrid *noGrid, const RailPosition *pos) {
    SetActorInitedPositionRail(noGrid->actor, pos);
}

void FieldPlayerCore_GetRailPosition(FieldPlayerNoGrid *noGrid, RailPosition *pos) {
    GetActorRailPosition(noGrid->actor, pos);
}

void FieldPlayerRail_GetRailLocationByDirection(FieldPlayerNoGrid *noGrid, u16 dir, RailPosition *pos) {
    GetActorRailPositionForDirection(noGrid->actor, dir, pos);
}

void FieldPlayerRail_GetWorldPosition(FieldPlayerNoGrid *noGrid, VecFx32 *pos) {
    RailUnit_GetCalculationPosition(noGrid->railUnit, pos);
}

RailUnit *FieldPlayerRail_GetRailWork(FieldPlayerNoGrid *noGrid) {
    return noGrid->railUnit;
}

void FieldPlayerRail_EndBlockedWalk(FieldPlayerNoGrid *noGrid) {
    if (noGrid->state == NO_GRID_STATE_BRAKE) {
        FieldActor *actor = noGrid->actor;
        u16 dir = GetActorFaceDirection(actor);

        FieldActor_FreeActionCommand(actor);
        CheckSetActorFaceDirection(actor, dir);
        FieldActor_SetDrawStatus(actor, DRAW_STATUS_STOP);
        FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
    }
}

static u32 FieldPlayerRail_CheckAction(FieldPlayerNoGrid *noGrid, u32 dir, u32 pressedKeys, u32 heldKeys, BOOL force) {
    u32 command;

    switch (FieldPlayerCore_GetExState(noGrid->core)) {
    case FIELD_PLAYER_EXSTATE_NONE:
        command = FieldPlayerRail_CheckActionWalk(noGrid, pressedKeys, heldKeys, dir, force);
        break;
    case FIELD_PLAYER_EXSTATE_CYCLING:
        command = FieldPlayerRail_CheckActionSlow(noGrid, pressedKeys, heldKeys, dir, force);
        break;
    case FIELD_PLAYER_EXSTATE_SURF:
    case FIELD_PLAYER_EXSTATE_DIVE:
        command = FieldPlayerRail_CheckActionRail(noGrid, pressedKeys, heldKeys, dir, force);
        break;
    }
    return command;
}

static void FieldPlayerRail_StartAction(FieldPlayerNoGrid *noGrid, u32 command, u32 dir, u32 pressedKeys, u32 heldKeys,
                                        BOOL force) {
    switch (FieldPlayerCore_GetExState(noGrid->core)) {
    case FIELD_PLAYER_EXSTATE_NONE:
        FieldPlayerRail_StartActionWalk(noGrid, command, pressedKeys, heldKeys, dir, force);
        break;
    case FIELD_PLAYER_EXSTATE_CYCLING:
        FieldPlayerRail_StartActionSlow(noGrid, command, pressedKeys, heldKeys, dir, force);
        break;
    case FIELD_PLAYER_EXSTATE_SURF:
    case FIELD_PLAYER_EXSTATE_DIVE:
        FieldPlayerRail_StartActionRail(noGrid, command, pressedKeys, heldKeys, dir, force);
        break;
    }
}

static void FieldPlayerRail_UpdateFlagsAfterCheck(FieldPlayerNoGrid *noGrid, u32 heldKeys, u32 command) {
    FieldPlayerCore_CalculationSeparateKeyDirs(noGrid->core, heldKeys);
    FieldPlayerRail_ClearPending(noGrid);
    if (command == NO_GRID_COMMAND_MOVE) {
        FieldPlayerRail_ClearForcedMoveEnded(noGrid);
    }
}

static u32 FieldPlayerRail_GetHitBits(FieldPlayerNoGrid *noGrid, FieldActor *actor, u16 dir, u32 *tileType) {
    return RailActor_GetHitBitsDirection(actor, dir, tileType);
}

static void FieldPlayerRail_UpdateSpin(FieldPlayerNoGrid *noGrid) {
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_A)) {
        FieldPlayerRail_StartSpin(&noGrid->sound, 0);
    } else if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_B)) {
        FieldPlayerRail_StartSpin(&noGrid->sound, 1);
    } else {
        FieldPlayerRail_StopSpin(&noGrid->sound);
    }
    FieldPlayerRail_AdvanceSpin(&noGrid->sound, noGrid->actor);
}

static BOOL FieldPlayerRail_CheckAllowUpdate(FieldPlayerNoGrid *noGrid, u16 dir) {
    FieldActor *actor = noGrid->actor;

    if (IsAllActorActionCommandFinished(actor) == TRUE) {
        return TRUE;
    }
    if (dir != DIR_NONE && noGrid->state == NO_GRID_STATE_BRAKE && dir != GetActorFaceDirection(actor)) {
        return TRUE;
    }
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_A | NO_GRID_FLAG_SLIDE_B) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

static void FieldPlayerRail_StartActionWalk(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force) {
    FieldActor *actor = noGrid->actor;

    switch (command) {
    case NO_GRID_COMMAND_NONE:
        FieldPlayerRail_StartWalkNone(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_IDLE:
        FieldPlayerRail_StartWalkStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_MOVE:
        FieldPlayerRail_StartWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_TURN:
        FieldPlayerRail_StartWalkTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_BRAKE:
        FieldPlayerRail_StartWalkBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_JUMP:
        FieldPlayerRail_StartWalkLedgeJump(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
}

static u32 FieldPlayerRail_CheckActionWalk(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force) {
    u32 command = NO_GRID_COMMAND_NONE;
    FieldActor *actor = noGrid->actor;

    switch (noGrid->state) {
    case NO_GRID_STATE_IDLE:
        command = FieldPlayerRail_CheckWalkFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_MOVE:
        command = FieldPlayerRail_CheckWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_TURN:
        command = FieldPlayerRail_CheckWalkFromTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_BRAKE:
        command = FieldPlayerRail_CheckWalkFromBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
    return command;
}

static u32 FieldPlayerRail_CheckWalkFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force) {
    if (IsAllActorActionCommandFinished(actor) == TRUE) {
        if (dir != DIR_NONE) {
            if (dir != GetActorFaceDirection(actor) && force == FALSE) {
                return NO_GRID_COMMAND_TURN;
            }
            return FieldPlayerRail_CheckWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        }
        return NO_GRID_COMMAND_IDLE;
    }
    return NO_GRID_COMMAND_NONE;
}

static u32 FieldPlayerRail_CheckWalkStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force) {
    u32 hit;

    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckWalkFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }

    hit = FieldPlayerRail_GetHitBits(noGrid, actor, dir, NULL);
    if (force == TRUE && (hit & 2)) {
        hit = 0;
    }
    if (hit == 0) {
        return NO_GRID_COMMAND_MOVE;
    }
    if (hit & 2) {
        RailPosition pos;
        u32 tile;
        u32 tileClass;
        u32 ledgeDirection;

        GetActorRailPositionForDirection(actor, dir, &pos);
        tile = RailActor_GetLocationAttribute(actor, &pos);
        ledgeDirection = DIR_NONE;
        tileClass = GetTileClass(tile);
        GetTileFlags(tile);
        if (MapTile_IsLedgeU(tileClass)) {
            ledgeDirection = DIR_UP;
        } else if (MapTile_IsLedgeD(tileClass)) {
            ledgeDirection = DIR_DOWN;
        } else if (MapTile_IsLedgeL(tileClass)) {
            ledgeDirection = DIR_LEFT;
        } else if (MapTile_IsLedgeR(tileClass)) {
            ledgeDirection = DIR_RIGHT;
        }
        if (ledgeDirection != DIR_NONE && ledgeDirection == dir) {
            return NO_GRID_COMMAND_JUMP;
        }
    }
    return NO_GRID_COMMAND_BRAKE;
}

static u32 FieldPlayerRail_CheckWalkFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckWalkFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static u32 FieldPlayerRail_CheckWalkFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force) {
    u16 faceDirection = GetActorFaceDirection(actor);

    if (dir != DIR_NONE && dir != faceDirection) {
        FieldActor_FreeActionCommand(actor);
        return FieldPlayerRail_CheckWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckWalkFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckWalkStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static void FieldPlayerRail_StartWalkNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
}

static void FieldPlayerRail_StartWalkStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force) {
    if (dir == DIR_NONE) {
        dir = GetActorFaceDirection(actor);
    }
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_FACE));
    noGrid->state = NO_GRID_STATE_IDLE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
}

static void FieldPlayerRail_StartWalkStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    u16 actionCommand;

    if (force == TRUE) {
        actionCommand = ACTION_COMMAND_WALK_2F;
    } else if (heldKeys & PAD_BUTTON_B) {
        actionCommand = ACTION_COMMAND_DASH;
    } else {
        actionCommand = ACTION_COMMAND_WALK_8F;
    }
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, actionCommand));
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
}

static void FieldPlayerRail_StartWalkTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_2F));
    noGrid->state = NO_GRID_STATE_TURN;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_TURN);
}

static void FieldPlayerRail_StartWalkBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F));
    noGrid->state = NO_GRID_STATE_BRAKE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
    if (!FieldPlayerRail_HasConnectionAhead(noGrid, dir)) {
        GFL_SoundSEPlay(SEQ_SE_WALL_HIT);
    }
}

static void FieldPlayerRail_StartWalkLedgeJump(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                               u32 heldKeys, u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_JUMP_2));
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
}

static void FieldPlayerRail_StartActionSlow(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force) {
    FieldActor *actor = noGrid->actor;

    switch (command) {
    case NO_GRID_COMMAND_NONE:
        FieldPlayerRail_StartSlowNone(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_IDLE:
        FieldPlayerRail_StartSlowStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_MOVE:
        FieldPlayerRail_StartSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_TURN:
        FieldPlayerRail_StartSlowTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_BRAKE:
        FieldPlayerRail_StartSlowBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_JUMP:
        FieldPlayerRail_StartSlowLedgeJump(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
}

static u32 FieldPlayerRail_CheckActionSlow(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force) {
    u32 command = NO_GRID_COMMAND_NONE;
    FieldActor *actor = noGrid->actor;

    switch (noGrid->state) {
    case NO_GRID_STATE_IDLE:
        command = FieldPlayerRail_CheckSlowFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_MOVE:
        command = FieldPlayerRail_CheckSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_TURN:
        command = FieldPlayerRail_CheckSlowFromTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_BRAKE:
        command = FieldPlayerRail_CheckSlowFromBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
    return command;
}

static u32 FieldPlayerRail_CheckSlowFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force) {
    if (IsAllActorActionCommandFinished(actor) == TRUE) {
        if (dir != DIR_NONE) {
            if (dir != GetActorFaceDirection(actor) && force == FALSE) {
                return NO_GRID_COMMAND_TURN;
            }
            return FieldPlayerRail_CheckSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        }
        return NO_GRID_COMMAND_IDLE;
    }
    return NO_GRID_COMMAND_NONE;
}

static u32 FieldPlayerRail_CheckSlowStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force) {
    u32 hit;

    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckSlowFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }

    hit = FieldPlayerRail_GetHitBits(noGrid, actor, dir, NULL);
    if (force == TRUE && (hit & 2)) {
        hit = 0;
    }
    if (hit == 0) {
        return NO_GRID_COMMAND_MOVE;
    }
    if (hit & 2) {
        RailPosition pos;
        u32 tile;
        u32 tileClass;
        u32 ledgeDirection;

        GetActorRailPositionForDirection(actor, dir, &pos);
        tile = RailActor_GetLocationAttribute(actor, &pos);
        ledgeDirection = DIR_NONE;
        tileClass = GetTileClass(tile);
        GetTileFlags(tile);
        if (MapTile_IsLedgeU(tileClass)) {
            ledgeDirection = DIR_UP;
        } else if (MapTile_IsLedgeD(tileClass)) {
            ledgeDirection = DIR_DOWN;
        } else if (MapTile_IsLedgeL(tileClass)) {
            ledgeDirection = DIR_LEFT;
        } else if (MapTile_IsLedgeR(tileClass)) {
            ledgeDirection = DIR_RIGHT;
        }
        if (ledgeDirection != DIR_NONE && ledgeDirection == dir) {
            return NO_GRID_COMMAND_JUMP;
        }
    }
    return NO_GRID_COMMAND_BRAKE;
}

static u32 FieldPlayerRail_CheckSlowFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckSlowFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static u32 FieldPlayerRail_CheckSlowFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force) {
    u16 faceDirection = GetActorFaceDirection(actor);

    if (dir != DIR_NONE && dir != faceDirection) {
        FieldActor_FreeActionCommand(actor);
        return FieldPlayerRail_CheckSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckSlowFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckSlowStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static void FieldPlayerRail_StartSlowNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
}

static void FieldPlayerRail_StartSlowStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force) {
    if (dir == DIR_NONE) {
        dir = GetActorFaceDirection(actor);
    }
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_FACE));
    noGrid->state = NO_GRID_STATE_IDLE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
}

static void FieldPlayerRail_StartSlowStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_WALK_2F));
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
}

static void FieldPlayerRail_StartSlowTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_2F));
    noGrid->state = NO_GRID_STATE_TURN;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_TURN);
}

static void FieldPlayerRail_StartSlowBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F));
    noGrid->state = NO_GRID_STATE_BRAKE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
    if (!FieldPlayerRail_HasConnectionAhead(noGrid, dir)) {
        GFL_SoundSEPlay(SEQ_SE_WALL_HIT);
    }
}

static void FieldPlayerRail_StartSlowLedgeJump(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                               u32 heldKeys, u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_JUMP_2));
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
}

static void FieldPlayerRail_StartActionRail(FieldPlayerNoGrid *noGrid, u32 command, u32 pressedKeys, u32 heldKeys,
                                            u16 dir, BOOL force) {
    FieldActor *actor = FieldPlayerCore_GetActor(noGrid->core);

    switch (command) {
    case NO_GRID_COMMAND_NONE:
        FieldPlayerRail_StartRailNone(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_IDLE:
        FieldPlayerRail_StartRailStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_MOVE:
        FieldPlayerRail_StartRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_TURN:
        FieldPlayerRail_StartRailTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_COMMAND_BRAKE:
        FieldPlayerRail_StartRailBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
}

static void FieldPlayerRail_StartRailNone(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
}

static void FieldPlayerRail_StartRailStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                           u16 dir, BOOL force) {
    if (dir == DIR_NONE) {
        dir = GetActorFaceDirection(actor);
    }
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_FACE));
    noGrid->state = NO_GRID_STATE_IDLE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
}

static void FieldPlayerRail_StartRailStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    u16 actionCommand;

    if (force == TRUE) {
        actionCommand = ACTION_COMMAND_WALK_2F;
    } else {
        actionCommand = ACTION_COMMAND_WALK_4F;
    }
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, actionCommand));
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
}

static void FieldPlayerRail_StartRailTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                          u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_2F));
    noGrid->state = NO_GRID_STATE_TURN;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_TURN);
}

static void FieldPlayerRail_StartRailBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(dir, ACTION_COMMAND_STAY_WALK_16F));
    noGrid->state = NO_GRID_STATE_BRAKE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
    if (!FieldPlayerRail_HasConnectionAhead(noGrid, dir)) {
        GFL_SoundSEPlay(SEQ_SE_WALL_HIT);
    }
}

static u32 FieldPlayerRail_CheckActionRail(FieldPlayerNoGrid *noGrid, u32 pressedKeys, u32 heldKeys, u16 dir,
                                           BOOL force) {
    FieldActor *actor = FieldPlayerCore_GetActor(noGrid->core);
    u32 command = NO_GRID_COMMAND_NONE;

    switch (noGrid->state) {
    case NO_GRID_STATE_IDLE:
        command = FieldPlayerRail_CheckRailFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_MOVE:
        command = FieldPlayerRail_CheckRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_TURN:
        command = FieldPlayerRail_CheckRailFromTurn(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    case NO_GRID_STATE_BRAKE:
        command = FieldPlayerRail_CheckRailFromBlocked(noGrid, actor, pressedKeys, heldKeys, dir, force);
        break;
    }
    return command;
}

static u32 FieldPlayerRail_CheckRailFromStand(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                              u32 heldKeys, u16 dir, BOOL force) {
    if (IsAllActorActionCommandFinished(actor) == TRUE) {
        if (dir != DIR_NONE) {
            if (dir != GetActorFaceDirection(actor) && force == FALSE) {
                return NO_GRID_COMMAND_TURN;
            }
            return FieldPlayerRail_CheckRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
        }
        return NO_GRID_COMMAND_IDLE;
    }
    return NO_GRID_COMMAND_NONE;
}

static u32 FieldPlayerRail_CheckRailStep(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys, u32 heldKeys,
                                         u16 dir, BOOL force) {
    u32 hit;
    u32 tile;

    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckRailFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }

    hit = FieldPlayerRail_GetHitBits(noGrid, actor, dir, &tile);
    if (force == TRUE && hit != 0 && !(hit & 0x10)) {
        hit = 0;
    }
    if (tile != TILE_TYPE_NONE) {
        u32 flags;

        GetTileClass(tile);
        flags = GetTileFlags(tile);
        if (hit == 0) {
            if (flags & 2) {
                return NO_GRID_COMMAND_MOVE;
            }
            if (force == TRUE) {
                return NO_GRID_COMMAND_MOVE;
            }
        }
    }
    return NO_GRID_COMMAND_BRAKE;
}

static u32 FieldPlayerRail_CheckRailFromTurn(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                             u32 heldKeys, u16 dir, BOOL force) {
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckRailFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static u32 FieldPlayerRail_CheckRailFromBlocked(FieldPlayerNoGrid *noGrid, FieldActor *actor, u32 pressedKeys,
                                                u32 heldKeys, u16 dir, BOOL force) {
    u16 faceDirection = GetActorFaceDirection(actor);

    if (dir != DIR_NONE && dir != faceDirection) {
        FieldActor_FreeActionCommand(actor);
        return FieldPlayerRail_CheckRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    if (!IsAllActorActionCommandFinished(actor)) {
        return NO_GRID_COMMAND_NONE;
    }
    if (dir == DIR_NONE) {
        return FieldPlayerRail_CheckRailFromStand(noGrid, actor, pressedKeys, heldKeys, dir, force);
    }
    return FieldPlayerRail_CheckRailStep(noGrid, actor, pressedKeys, heldKeys, dir, force);
}

static void FieldPlayerRail_SetFlags(FieldPlayerNoGrid *noGrid, u32 flag) {
    noGrid->flags |= flag;
}

static void FieldPlayerRail_ClearFlags(FieldPlayerNoGrid *noGrid, u32 flag) {
    noGrid->flags &= ~flag;
}

static BOOL FieldPlayerRail_HasFlags(FieldPlayerNoGrid *noGrid, u32 flag) {
    if (noGrid->flags & flag) {
        return TRUE;
    }
    return FALSE;
}

static void FieldPlayerRail_SetForcedMove(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDING);
}

static void FieldPlayerRail_ClearForcedMove(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDING);
}

static void FieldPlayerRail_SetForcedMoveEnded(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDE_END_SPOT);
}

static void FieldPlayerRail_ClearForcedMoveEnded(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDE_END_SPOT);
}

static void FieldPlayerRail_ClearPending(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_4);
}

static void FieldPlayerRail_SetSpinA(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDE_A);
}

static void FieldPlayerRail_ClearSpinA(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDE_A);
}

static void FieldPlayerRail_SetSpinB(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDE_B);
}

static void FieldPlayerRail_ClearSpinB(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDE_B);
}

static void FieldPlayerRail_SetFaceRight(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDE_C);
}

static void FieldPlayerRail_ClearFaceRight(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDE_C);
}

static void FieldPlayerRail_SetInputHold(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_SetFlags(noGrid, NO_GRID_FLAG_SLIDE_PENDING);
}

static void FieldPlayerRail_ClearInputHold(FieldPlayerNoGrid *noGrid) {
    FieldPlayerRail_ClearFlags(noGrid, NO_GRID_FLAG_SLIDE_PENDING);
}

static u32 FieldPlayerRail_GetForcedMoveKind(FieldPlayerNoGrid *noGrid) {
    u32 tile = GetCachedTileUnderActor(noGrid->actor);
    u32 tileClass;

    if (!FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_END_SPOT)) {
        tileClass = GetTileClass(tile);
        if (IsTileSlidingIce(tileClass) == TRUE) {
            return FORCED_MOVE_ICE;
        }
        if (FieldRailTilemap_IsForceMoveUp(tileClass) == TRUE) {
            return FORCED_MOVE_UP;
        }
        if (FieldRailTilemap_IsForceMoveDown(tileClass) == TRUE) {
            return FORCED_MOVE_DOWN;
        }
        if (FieldRailTilemap_IsForceMoveLeft(tileClass) == TRUE) {
            return FORCED_MOVE_LEFT;
        }
        if (FieldRailTilemap_IsForceMoveRight(tileClass) == TRUE) {
            return FORCED_MOVE_RIGHT;
        }
        if (FieldRailTilemap_IsForceMoveStop(tileClass) == TRUE) {
            return FORCED_MOVE_STOP;
        }
        if (FieldRailTilemap_IsSlipDown(tileClass) == TRUE) {
            return FORCED_MOVE_SLIP_DOWN;
        }
    }
    return FORCED_MOVE_NONE;
}

static u16 FieldPlayerRail_RunForcedMove(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    u32 slide;

    if (!IsAllActorActionCommandFinished(noGrid->actor)) {
        return dir;
    }
    if (skipForcedMove == 0 && (slide = FieldPlayerRail_GetForcedMoveKind(noGrid)) != FORCED_MOVE_NONE) {
        return SLIDE_FUNCS[slide](noGrid, dir, skipForcedMove);
    }
    FieldPlayerRail_EndForcedMove(noGrid);
    return dir;
}

static void FieldPlayerRail_EndForcedMove(FieldPlayerNoGrid *noGrid) {
    FieldActor *actor = noGrid->actor;

    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDING | NO_GRID_FLAG_SLIDE_A | NO_GRID_FLAG_SLIDE_B |
                                             NO_GRID_FLAG_SLIDE_PENDING)) {
        ClearActorFlag(actor, 0x18);
    }
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDING)) {
        FieldPlayerRail_ClearForcedMove(noGrid);
        FieldPlayerRail_SetForcedMoveEnded(noGrid);
        FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_NONE);
    }
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_A | NO_GRID_FLAG_SLIDE_B)) {
        FieldPlayerRail_ClearSpinA(noGrid);
        FieldPlayerRail_ClearSpinB(noGrid);
        ChangeActorDirection(actor, GetInverseDirection(GetActorMotionDirection(actor)));
    }
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_C)) {
        FieldPlayerRail_ClearFaceRight(noGrid);
        ChangeActorDirection(actor, DIR_RIGHT);
    }
    if (FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_PENDING)) {
        FieldPlayerRail_ClearInputHold(noGrid);
        FieldPlayerRail_ResetInputHold(&noGrid->slide);
    }
}

static u16 FieldPlayerRail_ForcedSlide(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    FieldActor *actor = noGrid->actor;
    u16 motionDirection = GetActorMotionDirection(actor);

    if (FieldPlayerRail_GetHitBits(noGrid, actor, motionDirection, NULL) != 0) {
        FieldPlayerRail_EndForcedMove(noGrid);
        return dir;
    }
    FieldPlayerRail_SetForcedMove(noGrid);
    FieldPlayerRail_ClearSpinA(noGrid);
    FieldPlayerRail_ClearSpinB(noGrid);
    CheckSetActorFaceDirection(actor, motionDirection);
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(motionDirection, ACTION_COMMAND_WALK_4F));
    SetActorFlag(actor, 0x18);
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
    return motionDirection;
}

static u16 FieldPlayerRail_ForcedSlideSpinA(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    FieldActor *actor = noGrid->actor;
    u16 motionDirection = GetActorMotionDirection(actor);

    if (FieldPlayerRail_GetHitBits(noGrid, actor, motionDirection, NULL) != 0) {
        FieldPlayerRail_EndForcedMove(noGrid);
        return dir;
    }
    FieldPlayerRail_SetForcedMove(noGrid);
    FieldPlayerRail_SetSpinA(noGrid);
    FieldPlayerRail_ClearSpinB(noGrid);
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(motionDirection, ACTION_COMMAND_WALK_4F));
    SetActorFlag(actor, 0x18);
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
    return motionDirection;
}

static u16 FieldPlayerRail_ForcedSlideSpinB(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    FieldActor *actor = noGrid->actor;
    u16 motionDirection = GetActorMotionDirection(actor);

    if (FieldPlayerRail_GetHitBits(noGrid, actor, motionDirection, NULL) != 0) {
        FieldPlayerRail_EndForcedMove(noGrid);
        return dir;
    }
    FieldPlayerRail_SetForcedMove(noGrid);
    FieldPlayerRail_SetSpinB(noGrid);
    FieldPlayerRail_ClearSpinA(noGrid);
    FieldActor_SetActionCommand(actor, GetActionCommandForDirection(motionDirection, ACTION_COMMAND_WALK_4F));
    SetActorFlag(actor, 0x18);
    noGrid->state = NO_GRID_STATE_MOVE;
    FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
    return motionDirection;
}

static u16 FieldPlayerRail_ForcedSlideWarnDirection2(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    if (GetActorMotionDirection(noGrid->actor) == DIR_LEFT) {
        GFL_SoundSEPlay(SEQ_SE_DANSA);
    }
    return FieldPlayerRail_ForcedSlide(noGrid, dir, skipForcedMove);
}

static u16 FieldPlayerRail_ForcedSlideWarnDirection3(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    if (GetActorMotionDirection(noGrid->actor) == DIR_RIGHT) {
        GFL_SoundSEPlay(SEQ_SE_DANSA);
    }
    return FieldPlayerRail_ForcedSlide(noGrid, dir, skipForcedMove);
}

static u16 FieldPlayerRail_ForcedSlideFaceRight(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    u16 result = FieldPlayerRail_ForcedSlide(noGrid, dir, skipForcedMove);

    FieldPlayerRail_SetFaceRight(noGrid);
    return result;
}

static u16 FieldPlayerRail_ForcedInputHold(FieldPlayerNoGrid *noGrid, u16 dir, u32 skipForcedMove) {
    u16 result;

    if (!FieldPlayerRail_HasFlags(noGrid, NO_GRID_FLAG_SLIDE_PENDING)) {
        FieldPlayerRail_SetInputHold(noGrid);
        FieldPlayerRail_EnableInputHold(&noGrid->slide);
    }
    result = FieldPlayerRail_GetInputHoldDirection(&noGrid->slide, dir);
    if (FieldPlayerRail_IsInputHoldKept(&noGrid->slide)) {
        SetActorFlag(noGrid->actor, 0x18);
        FieldActor_SetActionCommand(noGrid->actor, GetActionCommandForDirection(result, ACTION_COMMAND_WALK_16F));
        FieldPlayerCore_SetMoveStatus(noGrid->core, PLAYER_MOVE_STATUS_MOVE);
        result = DIR_NONE;
    } else {
        ClearActorFlag(noGrid->actor, 0x18);
    }
    return result;
}

static void FieldPlayerRail_StartSpin(StepSound *sound, u32 kind) {
    if (sound->active != 1 || kind != sound->kind) {
        GFL_SoundSEPlay(SEQ_SE_FLD_66);
        sound->active = 1;
        sound->kind = kind;
        sound->step = 0;
    }
}

static void FieldPlayerRail_StopSpin(StepSound *sound) {
    if (sound->active != 0) {
        sound->active = 0;
        sound->step = 0;
        GFL_SoundPlayerStop(GFL_SoundSequenceGetPlayerIndex(SEQ_SE_FLD_66));
    }
}

static void FieldPlayerRail_AdvanceSpin(StepSound *sound, FieldActor *actor) {
    if (sound->active != 0) {
        sound->step = (sound->step + 1) % 4;
        SetActorFaceDirection(actor, SPIN_FACE_DIRS[sound->kind][sound->step]);
    }
}

static void FieldPlayerRail_InitInputHold(SlideState *slide) {
    MI_CpuFill8(slide, 0, sizeof(SlideState));
    slide->dir = DIR_NONE;
}

static void FieldPlayerRail_EnableInputHold(SlideState *slide) {
    slide->active = 1;
}

static void FieldPlayerRail_ResetInputHold(SlideState *slide) {
    FieldPlayerRail_InitInputHold(slide);
}

static void FieldPlayerRail_UpdateInputHold(SlideState *slide, u16 dir, FieldActor *actor) {
    if (slide->active) {
        if (slide->mode != 0) {
            if (dir != DIR_NONE) {
                slide->time = 0;
                slide->mode = 0;
                if (slide->held) {
                    slide->dir = dir;
                }
            }
        } else if (dir == DIR_NONE) {
            if (slide->time < 30) {
                slide->time++;
            } else {
                slide->mode = 1;
            }
        }
        if (IsAllActorActionCommandFinished(actor) == TRUE) {
            if (slide->mode == 0) {
                slide->held = 0;
                slide->pending = 0;
            } else {
                slide->held = 1;
                slide->pending = 1;
            }
        }
    }
}

static void FieldPlayerRail_EndInputHoldFrame(SlideState *slide) {
    if (slide->pending) {
        slide->pending = 0;
    }
    if (!slide->held) {
        slide->dir = DIR_NONE;
    }
}

static u32 FieldPlayerRail_GetInputHoldDirection(SlideState *slide, u16 dir) {
    u32 ret;

    if (slide->pending) {
        return 1;
    }
    ret = slide->dir;
    if (ret == DIR_NONE) {
        ret = dir;
    }
    return ret;
}

static u32 FieldPlayerRail_IsInputHoldKept(SlideState *slide) {
    return slide->held;
}

static BOOL FieldPlayerRail_HasConnectionAhead(FieldPlayerNoGrid *noGrid, u16 dir) {
    FieldActor *actor = FieldPlayerCore_GetActor(noGrid->core);
    EventData *eventData = GameData_GetEventData(GSYS_GetGameData(Field_GetGameSystem(noGrid->field)));
    RailPosition pos;

    GetActorRailPositionForDirection(actor, dir, &pos);
    if (GetWarpIDByPlayerPositionRail(eventData, &pos) != WARP_ID_NONE) {
        return TRUE;
    }
    return FALSE;
}
